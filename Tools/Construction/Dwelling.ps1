# Invoke inside the existing machine lock after Build-Editor.
param([Parameter(Mandatory)][ValidatePattern('^[a-zA-Z0-9_-]+$')][string]$Label,
    [switch]$Overhead,
    [switch]$Reverse,
    [switch]$EntranceStudy,
    [switch]$LegacyEntrance,
    [switch]$Spacious,
    [switch]$CheckedSites,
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
if($EntranceStudy){$flags+='-EntranceStudy'}
if($LegacyEntrance){$flags+='-LegacyEntrance'}
if($Overhead){$flags+='-DwellingOverhead'}
if($Reverse){$flags+='-DwellingReverse'}
if($Spacious){$flags+='-SpaciousRooms'}
if($CheckedSites){
    if(!$Spacious){throw 'Use -CheckedSites with -Spacious'}
    $flags+='-CheckedRoomSites'
}
$process=Start-Process $executable -ArgumentList $flags -PassThru -WindowStyle Hidden
if(!$process.WaitForExit(600000)){
    if(!$process.HasExited){$process.Kill();$process.WaitForExit()}
    throw "Dwelling survey timed out, see $log"
}
if($process.ExitCode -or !(Select-String -LiteralPath $log -SimpleMatch 'Dwelling survey complete:' -Quiet) -or
   (Find-UnrealLogError (Get-Content -Raw -LiteralPath $log) -AdditionalPattern 'Failed to compile Material')){
    throw "Missing or failed offline survey, see $log"
}
if($EntranceStudy){
    foreach($kind in 'Pivot','Flap'){
        if($kind -eq 'Pivot' -and !$LegacyEntrance){
            $feet=Import-Csv "$folder/$kind/feet.csv" -Header frame,actor,x0,y0,z0,x1,y1,z1
            if($feet.Count -lt 3){throw 'Missing platform samples'}
            foreach($foot in $feet){
                if([double]$foot.x0 -lt -265 -or [double]$foot.x1 -gt -185 -or
                   [double]$foot.y0 -lt 60 -or [double]$foot.y1 -gt 180){
                    throw "Boot outside landing at $($foot.frame)"
                }
            }
        }
        $frames=Import-Csv "$folder/$kind/motion.csv"
        if($frames.Count -lt 420){throw "Missing $kind frames"}
        $previous=$null
        foreach($sample in $frames){
            if($kind -eq 'Pivot' -and !$LegacyEntrance -and $sample.actor -eq '-1' -and
               [double]$sample.opening -gt 0 -and [double]$sample.root_x -lt -185 -and
               [double]$sample.root_y -lt 111){throw "Operator returned during swing at $($sample.frame)"}
            if($previous -and $previous.actor -eq $sample.actor -and $sample.actor -ne '-1' -and
               [double]$sample.root_x -lt -185 -and
               [Math]::Abs([double]$sample.root_z-[double]$previous.root_z) -gt 15){
                throw "Abrupt landing transition at $($sample.frame)"
            }
            $previous=$sample
        }
        foreach($action in 'open','pause','reload','cross','close','sleep','leave','exit','return','yield','guest'){
            if(!(Test-Path -LiteralPath "$folder/$kind/$action.png")){throw "Missing $kind $action"}
        }
        foreach($leaving in '0','1'){
            $route=$frames | Where-Object leaving -EQ $leaving
            foreach($phase in 'opening','crossing','closing'){
                if(!($route | Where-Object phase -EQ $phase)){throw "Missing $kind $leaving $phase"}
            }
        }
        $reach=$frames | Where-Object { [double]$_.contact_cm -ge 0 }
        # A palm must meet the 3 cm radius willow handle on both approaches.
        foreach($side in '0','1'){
            $grip=$reach | Where-Object { $_.leaving -eq $side -and $_.phase -eq 'opening' }
            if(!$grip -or ($grip | Where-Object {[double]$_.contact_cm -gt 3})){
                throw "$kind hand missed its grip from side $side"
            }
        }
        $reach | Measure-Object -Property contact_cm -Minimum -Maximum
    }
    return
}
if($Spacious){
    $options=if($CheckedSites){'--checked'}else{'--fixed'}
    & $python -B "$PSScriptRoot/RoomCheck.py" $folder $options
    if($LASTEXITCODE){throw "New room geometry mismatch in $folder"}
}
if($CheckedSites){& $python -B "$PSScriptRoot/Dwelling.py" $folder --checked}
else{& $python -B "$PSScriptRoot/Dwelling.py" $folder}
if($LASTEXITCODE){throw "Incomplete report in $folder"}
