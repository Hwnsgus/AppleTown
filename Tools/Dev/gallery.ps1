# Captures screens offscreen into Saved\DecorQA\<Name>. Example: Tools\Dev\gallery.ps1 Town.StartupGallery Look1
param([string]$Command='Town.StartupGallery',[string]$Name='Look',[string]$Engine='D:\EpicGames\UE_5.7',[int]$Seconds=420)
$root=(Resolve-Path "$PSScriptRoot\..\..").Path
$user="$root\Saved\DecorQA\$Name"; $log="$root\Saved\Logs\$Name.log"
$run=Start-Process "$Engine\Engine\Binaries\Win64\UnrealEditor.exe" -PassThru -WindowStyle Hidden -ArgumentList "`"$root\SubProject.uproject`" -game -RenderOffscreen -windowed -ForceRes -ResX=1920 -ResY=1080 -unattended -nosplash -NoScreenMessages -TownNoSave -nosound -UserDir=`"$user`" -ExecCmds=`"$Command`" -abslog=`"$log`""
if(-not $run.WaitForExit($Seconds*1000)){ $run.Kill(); 'Timed out' }
Select-String -Path $log -Pattern 'Gallery finished|LogTemp: Error|Fatal error|Assertion failed' | ForEach-Object Line
Get-ChildItem -Recurse $user -Filter *.png | ForEach-Object FullName
