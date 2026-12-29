# Invoke inside the existing Construction/Exclusive.ps1 job after Build-Editor.
param([Parameter(Mandatory)][ValidatePattern('^[a-zA-Z0-9_-]+$')][string]$Label)
$ErrorActionPreference='Stop'
if(!$engine -or !$project){throw 'Use Tools/Construction/Exclusive.ps1 from the project root'}
$folder="$pwd/Saved/Validation/$Label"
if(Test-Path -LiteralPath $folder){throw 'Choose a new survey label'}
$executable="$engine/Binaries/Win64/UnrealEditor.exe"
$log="$pwd/Saved/Validation/$Label.log"
if(Test-Path -LiteralPath $log){throw 'Choose a new survey label'}
$flags=@("`"$project`"",'-game','-NoLiveCoding','-NoSound','-NoSplash','-NoAnalytics','-unattended',
    '-OfflineLock','-UseFixedTimeStep','-fps=30','-Fidelity=3','-RenderOffscreen',
    '-windowed','-ForceRes','-ResX=1920','-ResY=1080','-DwellingSurvey','-ExecCmds=Dwelling.Survey',
    "-DwellingOutput=`"$folder`"","-abslog=`"$log`"")
$process=Start-Process $executable -ArgumentList $flags -PassThru -WindowStyle Hidden
if(!$process.WaitForExit(600000)){
    if(!$process.HasExited){$process.Kill();$process.WaitForExit()}
    throw "Dwelling survey timed out, see $log"
}
if($process.ExitCode -or !(Select-String -LiteralPath $log -SimpleMatch 'Dwelling survey complete:' -Quiet) -or
   (Select-String -LiteralPath $log -Pattern 'Fatal error|LogTemp: Error|Ensure condition failed|Failed to compile Material' -Quiet)){
    throw "Missing or failed offline survey, see $log"
}
python -B Tools/Construction/Dwelling.py $folder
if($LASTEXITCODE){throw "Incomplete report in $folder"}
