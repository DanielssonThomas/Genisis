# Invoke inside the existing machine lock after Build-Editor.
param([Parameter(Mandatory)][ValidatePattern('^[a-zA-Z0-9_-]+$')][string]$Label,
    [switch]$Overhead,
    [switch]$Reverse,
    [switch]$Spacious,
    [ValidateRange(0,3)][int]$Fidelity=3)
. "$PSScriptRoot/../Integration/UnrealLog.ps1"
$ErrorActionPreference='Stop'
if($Overhead -and $Reverse){throw 'Choose one supplemental camera per run'}
if(!$engine -or !$project){throw 'Invoke within the machine lock with $engine and $project set'}
$python="$engine/Binaries/ThirdParty/Python3/3.13/Win64/python.exe"
if(!(Test-Path -LiteralPath $python -PathType Leaf)){throw "Engine Python missing: $python"}
$root=Split-Path -LiteralPath $project
$folder="$root/Saved/Validation/$Label"
if(Test-Path -LiteralPath $folder){throw 'Choose a new survey label'}
$executable="$engine/Binaries/Win64/UnrealEditor.exe"
$log="$root/Saved/Validation/$Label.log"
if(Test-Path -LiteralPath $log){throw 'Choose a new survey label'}
$flags=@("`"$project`"",'-game','-NoLiveCoding','-NoSound','-NoSplash','-NoAnalytics','-unattended',
    '-OfflineLock','-UseFixedTimeStep','-fps=30',"-Fidelity=$Fidelity",'-RenderOffscreen',
    '-windowed','-ForceRes','-ResX=1920','-ResY=1080','-DwellingSurvey','-ExecCmds=Dwelling.Survey',
    "-DwellingOutput=`"$folder`"","-abslog=`"$log`"")
if($Overhead){$flags+='-DwellingOverhead'}
if($Reverse){$flags+='-DwellingReverse'}
if($Spacious){$flags+='-SpaciousRooms'}
$process=Start-Process $executable -ArgumentList $flags -PassThru -WindowStyle Hidden
if(!$process.WaitForExit(600000)){
    if(!$process.HasExited){$process.Kill();$process.WaitForExit()}
    throw "Dwelling survey timed out, see $log"
}
if($process.ExitCode -or !(Select-String -LiteralPath $log -SimpleMatch 'Dwelling survey complete:' -Quiet) -or
   (Find-UnrealLogError (Get-Content -Raw -LiteralPath $log) -AdditionalPattern 'Failed to compile Material')){
    throw "Missing or failed offline survey, see $log"
}
if($Spacious){
    & $python -B "$PSScriptRoot/RoomCheck.py" $folder
    if($LASTEXITCODE){throw "New room geometry mismatch in $folder"}
}
& $python -B "$PSScriptRoot/Dwelling.py" $folder
if($LASTEXITCODE){throw "Incomplete report in $folder"}
