# Test the packaged Development build with independent, disposable profiles.
# Run from the project root. A legacy file is always copied before starting the game.
[CmdletBinding()]
param(
    [switch]$Stage,
    [string[]]$LegacySave=@(),
    [switch]$SkipScreens,
    [ValidateSet('1280','1920')][string]$Width='1920'
)

$ErrorActionPreference='Stop'
$root=(Resolve-Path -LiteralPath "$PSScriptRoot\..\..").Path
$folder=if ($Stage) { 'Saved\CatalogStage\Windows' } else { 'Builds\Orchard\Windows' }
$exe=(Resolve-Path -LiteralPath "$root\$folder\SubProject.exe").Path
$runId='CatalogQA_'+(Get-Date -Format 'yyyyMMdd_HHmmss_fff')
$run=(New-Item -ItemType Directory -Path "$root\Saved\DecorQA\$runId").FullName
Write-Output "Results under $run"

function Invoke-CatalogCheck {
    param([string]$Profile,[string]$Step,[string]$Flags,[string]$Command,[string]$Expectation)
    $user=Join-Path $run $Profile
    $log=Join-Path $run ($Profile+'_'+$Step+'.log')
    [void](New-Item -ItemType Directory -Force -Path $user)
    $params='-unattended -nop4 -nosplash -NoPause -nosound -UserDir="{0}" -abslog="{1}" -ExecCmds="{2}" {3}' -f $user,$log,$Command,$Flags
    $game=Start-Process -FilePath $exe -ArgumentList $params -PassThru -WindowStyle Hidden
    if (-not $game.WaitForExit(300000)) {
        $game.Kill()
        throw "Timeout in $log"
    }
    $failed=Select-String -LiteralPath $log -Pattern 'Log\w+: Error:|Cannot read Orchard|Fatal error|Assertion failed|CatalogProfile failed'
    $ok=Select-String -LiteralPath $log -Pattern $Expectation
    if ($game.ExitCode -ne 0 -or $failed -or -not $ok) {
        $failed | Select-Object -First 5 -ExpandProperty Line
        throw "Check failed. See $log"
    }
    $ok | ForEach-Object { Write-Output ("$Profile " + ($_.Line -replace '^.*LogTemp: Display: ','')) }
}

function Test-CatalogSave {
    param([string]$Name,[string]$Source)
    $options='-nullrhi -TownTestProfile'
    if ($Source) {
        $file=Get-Item -LiteralPath $Source
        if ($file.PSIsContainer -or $file.Extension -ne '.sav') { throw "Expected a .sav file" }
        $saved=(New-Item -ItemType Directory -Path "$run\$Name\Saved\SaveGames").FullName
        Copy-Item -LiteralPath $file.FullName -Destination "$saved\OriginalCheck.sav"
        Copy-Item -LiteralPath $file.FullName -Destination "$saved\Orchard.sav"
        $options+=' -TownLegacy'
    }
    Invoke-CatalogCheck $Name 'Write' $options 'Town.CatalogProfile' 'CatalogProfile v\d+ to v\d+ autosave OK'
    Invoke-CatalogCheck $Name 'Read' "$options -TownReadBack" 'Town.CatalogProfile' 'CatalogProfile v\d+ to v\d+ relaunch OK'
}

Test-CatalogSave 'Fresh' ''
for ($i=0; $i -lt $LegacySave.Count; $i++) {
    Test-CatalogSave "Legacy$i" $LegacySave[$i]
}
if (-not $SkipScreens) {
    $height=if ($Width -eq '1920') { 1080 } else { 720 }
    $capture="-RenderOffscreen -windowed -ForceRes -ResX=$Width -ResY=$height -NoScreenMessages -TownNoSave"
    $end="CatalogGallery finished at "+$Width+"x"+$height
    Invoke-CatalogCheck 'Book' 'HUD' $capture 'Town.CatalogGallery' $end
    Invoke-CatalogCheck 'Make' 'HUD' "$capture -TownCraftCheck" 'Town.CatalogGallery' $end
    $expected=@('Book\CatalogEmpty','Book\CatalogBefore','Book\CatalogAfter','Book\CatalogHome','Book\CatalogComplete','Make\CatalogRecipe','Make\CatalogCrafted')
    foreach ($entry in $expected) {
        $parts=$entry.Split('\')
        $frame=Join-Path $run ($parts[0]+'\Saved\TownGallery\'+$parts[1]+'.png')
        if ((Get-Item -LiteralPath $frame).Length -le 0) { throw "Missing frame $frame" }
    }
}
Write-Output 'Catalog checks passed.'
