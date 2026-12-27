# Builds the editor, or the game with -Game. Close the Unreal Editor first.
param([switch]$Game,[string]$Engine='D:\EpicGames\UE_5.7')
$project=(Resolve-Path "$PSScriptRoot\..\..\SubProject.uproject").Path
$target=if($Game){'SubProject'}else{'SubProjectEditor'}
& "$Engine\Engine\Build\BatchFiles\Build.bat" $target Win64 Development "-Project=$project" -WaitMutex -NoHotReloadFromIDE '-CompilerVersion=14.44.35207' |
    Select-String -Pattern 'error C|: error|warning C|fatal|Result:' | Select-Object -First 40 | ForEach-Object Line
