# Controlled targets in the first settled generation-two field.
param([string]$Game='', [string]$Label='Combined', [ValidateRange(0,3)][int]$Tier=2,
    [string]$Engine='')
. "$PSScriptRoot/UnrealLog.ps1"
$ErrorActionPreference='Stop'
$root=(Get-Location).Path
$out="$root/Saved/Validation/$Label/Settlement$Tier"
New-Item -ItemType Directory -Force $out | Out-Null
$log="$out/log.txt"
$options=@('-OfflineLock','-NoVSync','-NoSound','-NoSplash','-NoAnalytics','-unattended','-windowed',
    '-ForceRes','-ResX=1920','-ResY=1080','-Lakeside','-LakeTargets','-LakeField','-SettlementTargets',
    "-Fidelity=$Tier","-LakeOutput=`"$out`"","-abslog=`"$log`"")
if(!$Game){
    if(!$Engine){$Engine=& "$PSScriptRoot/../Engine.ps1"}
    $Game="$Engine/Binaries/Win64/UnrealEditor.exe"
    $options=@("`"$root/Genisis.uproject`"",'-game','-NoLiveCoding')+$options
}
$start=Get-Date
$p=Start-Process -FilePath $Game -ArgumentList $options -PassThru -WindowStyle Hidden -Wait
if($p.ExitCode -or (Get-Item $log).LastWriteTime -lt $start -or
   (Find-UnrealLogError (Get-Content -Raw -LiteralPath $log) -AdditionalPattern 'Target FAIL|Failed to compile Material') -or
   @(Select-String 'Target PASS .*calls=0' $log).Count -ne 31){
    throw "Settlement targeting failed, see $log"
}
foreach($image in 'Claim','Frame','Finished','Soil','Herbs','Fox'){
    if((Get-Item "$out/$image.png").LastWriteTime -lt $start){throw "Missing or stale $image"}
}
Write-Output "PASS $Label tier $Tier, 31 settlement checks"
