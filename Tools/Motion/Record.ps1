param([int[]]$Studies=1..11,[ValidateRange(0,3)][int]$Tier=3,[ValidateRange(2,30)][int]$Population=8,[string]$Label='Study',[string]$Game='',
      [string]$Engine=(& "$PSScriptRoot/../Engine.ps1"))
. "$PSScriptRoot/../Integration/UnrealLog.ps1"
$ErrorActionPreference='Stop'
$root=(Resolve-Path "$PSScriptRoot/../..").Path
$base=@('-windowed','-ForceRes','-NoLiveCoding','-NoSound','-NoSplash','-unattended',
    '-OfflineLock','-Lakeside','-MotionAudit',"-Fidelity=$Tier",'-LakeRange=3','-RenderOffscreen',
    '-UseFixedTimeStep','-fps=30','-ResX=1280','-ResY=720')
if(!$Game){
    $Game="$Engine/Binaries/Win64/UnrealEditor.exe"
    $base=@("`"$root/Genisis.uproject`"",'-game')+$base
}
foreach($s in $Studies){
    $path="$root/Saved/Lake/$Label$s"
    New-Item -ItemType Directory -Force $path|Out-Null
    $log="$path/log.txt"
    $options=$base+@("-MotionStudy=$s","-LakeOutput=`"$path`"","-abslog=`"$log`"")
    if($s -in 9,10,16){$options+=@('-LakeField','-LakeMature',"-LakePopulation=$Population")}
    $start=Get-Date
    $proc=Start-Process $Game -ArgumentList $options -WindowStyle Hidden -PassThru
    $proc.WaitForExit()
    $done=Select-String "Study finished $s frames=(\d+) calls=0" $log
    if($proc.ExitCode -or !$done -or (Find-UnrealLogError (Get-Content -Raw -LiteralPath $log) -AdditionalPattern 'Failed to find object')){
        throw "Failed $path"
    }
    $count=[int]$done.Matches[0].Groups[1].Value
    $raw=for($f=0;$f -lt $count;$f++){
        $file=Get-Item ("$path/{0:d4}.bgra" -f $f)
        if($file.Length -ne 3686400 -or $file.LastWriteTime -lt $start){throw "Missing sample $file"}
        $file.FullName
    }
    & "$Engine/Binaries/ThirdParty/Python3/3.13/Win64/python.exe" "$PSScriptRoot/Encode.py" $path $count
    if($LASTEXITCODE){throw "Encoding failed $path"}
    Remove-Item -LiteralPath $raw
    "Recorded $path.mp4 ($count frames)"
}
