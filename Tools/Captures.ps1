[CmdletBinding()]
param()
$ErrorActionPreference='Stop'
$root=Split-Path $PSScriptRoot
$package="$root/Saved/Package/Windows"
$output="$root/Saved/Milestone4"
New-Item $output -ItemType Directory -Force | Out-Null
if (Get-Process Genisis -ErrorAction SilentlyContinue){throw 'Finish game runs first'}
foreach ($check in 'StormCheck','ObserverCheck','GroveReview','DecisionCheck','VillageCheck','StorageCheck'){
    Write-Output "$(Get-Date -Format o) $check"
    $log="$output/$check.log"
    $argsText="-windowed -ResX=1920 -ResY=1080 -ForceRes -NoVsync -NoSound -NoAnalytics -unattended -NoSplash -OfflineLock -$check -abslog=`"$log`""
    $exe=if($check -eq 'StormCheck'){"$package/Genisis.exe"}else{"$package/Genisis/Binaries/Win64/Genisis.exe"}
    $run=Start-Process $exe -ArgumentList $argsText -WindowStyle Hidden -PassThru
    if(!$run.WaitForExit(170000)){throw "$check timeout"}
    if($run.ExitCode -or !(Test-Path $log)){throw "Check $log"}
    if(Select-String -Quiet 'LogTemp: Error:|Fatal error|Ensure condition failed|gate: FAIL|fixtures: FAIL' $log){Write-Warning "Review $log"}
}
$images="$package/Genisis/Saved/Screenshots/Windows"
foreach ($id in 'Observer12','Weather360','Observer10008','Chronicle','GroveRain1','GroveHUD','VillageDay'){
    Copy-Item -LiteralPath "$images/$id.png" -Destination $output
}
