[CmdletBinding()]
param([switch]$CompareGraphics,[switch]$Environment)
$ErrorActionPreference='Stop'
$root=Split-Path $PSScriptRoot
if ($Environment){
    $engine=(Get-ItemProperty 'HKCU:/Software/Epic Games/Unreal Engine/Builds').'5.7' + '/Engine'
    $output="$root/Saved/Environment"
    New-Item $output -ItemType Directory -Force | Out-Null
    $baseline=$null
    foreach($tier in 3,0,1,2){
        $log="$output/sky$tier.log"
        $start=Get-Date
        & "$engine/Binaries/Win64/UnrealEditor-Cmd.exe" "$root/Genisis.uproject" -game -NoLiveCoding -OfflineLock -NoSound -unattended -windowed -ForceRes -ResX=1920 -ResY=1080 "-Fidelity=$tier" -GroveReview -EnvironmentReview "-abslog=$log"
        if($LASTEXITCODE -or (Select-String -Quiet 'Failed to compile Material|Fatal error|Ensure condition failed|LogTemp: Error:' $log)){throw "Environment review failed at tier $tier"}
        $states=@(Select-String 'Graphics invariant PASS frame .*' $log | ForEach-Object {$_.Matches[0].Value})
        if($states.Count -ne 6){throw "Missing simulation checks at tier $tier"}
        if($baseline -and (Compare-Object $baseline $states)){throw "Simulation state differs at tier $tier"}
        $baseline=$states
        foreach($shot in 'Morning','Clearing','Firelight'){
            $source=Get-Item "$root/Saved/Screenshots/WindowsEditor/$shot.png"
            if($source.LastWriteTime -lt $start){throw "Stale image $shot"}
            Copy-Item $source.FullName "$output/$shot-$tier.png"
        }
        "Environment tier $tier PASS"
    }
}
if ($CompareGraphics){
    $engine=(Get-ItemProperty 'HKCU:/Software/Epic Games/Unreal Engine/Builds').'5.7' + '/Engine'
    $output="$root/Saved/Graphics"
    New-Item $output -ItemType Directory -Force | Out-Null
    foreach($tier in 0..3){
        $options=@("$root/Genisis.uproject",'-game','-NoLiveCoding','-OfflineLock','-NoSound','-unattended','-windowed','-ForceRes','-ResX=1920','-ResY=1080',"-Fidelity=$tier")
        $shots="$root/Saved/Screenshots/WindowsEditor"
        $start=Get-Date
        & "$engine/Binaries/Win64/UnrealEditor-Cmd.exe" @options -GroveReview -DetailReview "-abslog=$output/review$tier.log"
        if($LASTEXITCODE){throw "Grove review failed at tier $tier"}
        $views=@('GroveSun0','GroveSun1','GroveRain1','GroveSun2','Winter','Unclothed')
        if($tier -eq 3){$views+=@('Portrait','Seated','Gathering','Hauling','Walking','Running')}
        foreach($shot in $views){
            $source=Get-Item "$shots/$shot.png"
            if($source.LastWriteTime -lt $start){throw "Stale image $shot"}
            Copy-Item $source.FullName "$output/$shot-$tier.png"
        }
        if(Select-String -Quiet 'Failed to compile Material|Fatal error|Ensure condition failed|LogTemp: Error:' "$output/review$tier.log"){throw "Check graphics log for tier $tier"}
        if($tier -in 1,2){continue}
        & "$engine/Binaries/Win64/UnrealEditor-Cmd.exe" @options -Route=1 -QuickRoute -ProfileGraphics -NoVsync "-Samples=$output/route$tier.csv" "-abslog=$output/route$tier.log"
        if($LASTEXITCODE -or (Get-Item "$output/route$tier.csv").LastWriteTime -lt $start){throw "Route failed at tier $tier"}
        $frames=Import-Csv "$output/route$tier.csv"
        "Tier $tier mean frame ms $(($frames | Measure-Object frame -Average).Average)"
    }
    if((Get-FileHash "$output/GroveSun0-0.png").Hash -eq (Get-FileHash "$output/GroveSun0-3.png").Hash){throw 'Identical quality captures'}
    return
}
if($Environment){return}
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
