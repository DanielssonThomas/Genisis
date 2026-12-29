# One process per call. Enclose each invocation in the shared machine lock.
param(
    [ValidateRange(0,3)][int]$Tier=3,
    [switch]$Generated,
    [switch]$Cost,
    [ValidatePattern('^[A-Za-z0-9_-]+$')][string]$Label='Family',
    [string]$Engine='C:/Program Files/Epic Games/UE_5.7/Engine'
)
$ErrorActionPreference='Stop'
$root=(Resolve-Path "$PSScriptRoot/../../..").Path
$mode=if($Cost){'Cost'}else{'Views'}
$rig=if($Generated){'Generated'}else{'Cast'}
$out="$root/Saved/Lake/$Label-$rig-$Tier-$mode"
$log="$out/run.log"
if(Test-Path -LiteralPath $out){throw "Use a fresh comparison label for $out"}
New-Item -ItemType Directory -Force $out | Out-Null
$options=@("`"$root/Genisis.uproject`"",'-game','-Lakeside','-OfflineLock','-NoSound','-NoSplash','-NoLiveCoding','-unattended',
    '-windowed','-ForceRes','-RenderOffscreen','-ResX=1280','-ResY=720',"-Fidelity=$Tier",'-NoVsync',
    '-LakeFamily',"-LakeOutput=`"$out`"","-abslog=`"$log`"")
if($Generated){$options+='-FamilyGenerated'}
if($Cost){$options+='-FamilyCost'}else{$options+='-UseFixedTimeStep','-fps=30'}
$proc=Start-Process "$Engine/Binaries/Win64/UnrealEditor.exe" -ArgumentList $options -WindowStyle Hidden -PassThru -Wait
if($proc.ExitCode -or !(Select-String -Quiet "Family $mode end offline=0 generated=$([int]$Generated.IsPresent)" $log)){
    throw "Family editor run failed in $log"
}
if($Cost){
    if(!(Get-Content "$out/samples.csv" -TotalCount 1)){throw "No frame samples in $out"}
}elseif((Get-ChildItem "$out/*.png").Count -ne 5){throw "Check matched captures in $out"}
Write-Output "Family $mode verified $out"
