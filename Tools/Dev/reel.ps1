# -Clips "enter sea0" keeps only those. Records play clips offscreen into Saved\DecorQA\<Name>\Saved\Reel\<clip>\0000.jpg at a fixed 30 frames a second.
param([string]$Name='Reel',[string]$Engine='D:\EpicGames\UE_5.7',[string]$Clips='',[int]$Width=1944,[int]$Height=2304,[int]$Seconds=900)
$root=(Resolve-Path "$PSScriptRoot\..\..").Path
$user="$root\Saved\DecorQA\$Name"; $log="$root\Saved\Logs\$Name.log"
$run=Start-Process "$Engine\Engine\Binaries\Win64\UnrealEditor.exe" -PassThru -WindowStyle Hidden -ArgumentList "`"$root\SubProject.uproject`" -game -RenderOffscreen -windowed -ForceRes -ResX=$Width -ResY=$Height -UseFixedTimeStep -FPS=30 -unattended -nosplash -NoScreenMessages -TownNoSave -nosound -UserDir=`"$user`" -ExecCmds=`"Town.Reel $Clips`" -abslog=`"$log`""
if(-not $run.WaitForExit($Seconds*1000)){ $run.Kill(); 'Timed out' }
Select-String -Path $log -Pattern 'LogTemp: Display: Reel|LogTemp: Error|Fatal error|Assertion failed' | ForEach-Object Line
