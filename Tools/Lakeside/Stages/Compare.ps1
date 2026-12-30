# One process per call. Enclose each invocation in the shared machine lock.
param(
    [ValidateRange(0,3)][int]$Tier=3,
    [switch]$Generated,
    [switch]$Cost,
    [ValidateSet('Views','Cohort','Order','Boundaries','Injury','Automatic','Loss','Handling','Transitions')][string]$Study='Views',
    [ValidatePattern('^[A-Za-z0-9_-]+$')][string]$Label='Family',
    [string]$Engine=(& "$PSScriptRoot/../../Engine.ps1")
)
. "$PSScriptRoot/../../Integration/UnrealLog.ps1"
$ErrorActionPreference='Stop'
$root=(Resolve-Path "$PSScriptRoot/../../..").Path
if($Cost -and $Study -ne 'Views'){throw 'Measure the comparison loop without screenshots'}
if($Generated -and $Study -notin 'Cohort','Order','Views','Transitions'){throw 'This study requires the Lakeside cast'}
$mode=if($Cost){'Cost'}else{$Study}
$rig=if($Generated){'Generated'}else{'Cast'}
$out="$root/Saved/Lake/$Label-$rig-$Tier-$mode"
$log="$out/run.log"
if(Test-Path -LiteralPath $out){throw "Use a fresh comparison label for $out"}
New-Item -ItemType Directory -Force $out | Out-Null
$hd=$Study -in 'Cohort','Order','Boundaries'
$width=if($hd){1920}else{1280}
$height=if($hd){1080}else{720}
$options=@("`"$root/Genisis.uproject`"",'-game','-Lakeside','-OfflineLock','-NoSound','-NoSplash','-NoLiveCoding','-unattended',
    '-windowed','-ForceRes','-RenderOffscreen',"-ResX=$width","-ResY=$height","-Fidelity=$Tier",'-NoVsync',
    '-LakeFamily',"-LakeOutput=`"$out`"","-abslog=`"$log`"")
if(!$Cost -and $Study -eq 'Views'){$options+='-MotionAudit'}
if($Generated){$options+='-FamilyGenerated'}
if($Study -ne 'Views'){$options+="-FamilyStudy=$Study",'-MotionAudit'}
if($Cost){$options+='-FamilyCost'}else{$options+='-UseFixedTimeStep','-fps=30'}
$proc=Start-Process "$Engine/Binaries/Win64/UnrealEditor.exe" -ArgumentList $options -WindowStyle Hidden -PassThru -Wait
if($proc.ExitCode -or !(Select-String -Quiet "Family $mode end offline=0 generated=$([int]$Generated.IsPresent)" $log)){
    throw "Family editor run failed in $log"
}
if(Find-UnrealLogError (Get-Content -Raw -LiteralPath $log) -AdditionalPattern 'Rendering changed simulation state|Pose validation|Failed to load.+Growth'){
    throw "Check runtime invariants in $log"
}
if($Cost){
    if(!(Get-Content "$out/samples.csv" -TotalCount 1)){throw "No frame samples in $out"}
}else{
    $count=@{Views=5;Transitions=14;Cohort=18;Order=6;Boundaries=16;Injury=360;Automatic=360;Loss=360;Handling=360}[$mode]
    if((Get-ChildItem "$out/*.png").Count -ne $count){throw "Check matched captures in $out"}
    if($count -eq 360){
        & ffmpeg -loglevel error -n -framerate 30 -i "$out/Frame%04d.png" -frames:v $count -c:v libx264 -preset fast -crf 15 -pix_fmt yuv420p -movflags +faststart "$out.mp4"
        if($LASTEXITCODE){throw "Encoding $mode failed"}
    }
}
Write-Output "Family $mode verified $out"
