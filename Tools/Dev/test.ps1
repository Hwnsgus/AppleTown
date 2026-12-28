# Runs automation tests without touching the player's save. Example: Tools\Dev\test.ps1 SubProject.Startup+SubProject.Cafe
param([string]$Tests='SubProject',[string]$Engine='D:\EpicGames\UE_5.7',[int]$Seconds=600,[string]$Log='DevTest')
$root=(Resolve-Path "$PSScriptRoot\..\..").Path
$log="$root\Saved\Logs\$Log.log"
$run=Start-Process "$Engine\Engine\Binaries\Win64\UnrealEditor-Cmd.exe" -PassThru -WindowStyle Hidden -ArgumentList "`"$root\SubProject.uproject`" -unattended -nop4 -nosplash -NoPause -nullrhi -nosound -TownNoSave -ExecCmds=`"Automation RunTests $Tests; Quit`" -TestExit=`"Automation Test Queue Empty`" -abslog=`"$log`""
if(-not $run.WaitForExit($Seconds*1000)){ $run.Kill(); 'Timed out' }
Select-String -Path $log -Pattern 'Test Completed|LogAutomationController: Error|Fatal error|Assertion failed' | ForEach-Object Line
