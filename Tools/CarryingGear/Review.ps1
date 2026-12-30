param(
    [string]$Engine='C:/Program Files/Epic Games/UE_5.7/Engine',
    [ValidateRange(0,3)][int[]]$Tier=0..3,
    [Parameter(Mandatory)][ValidatePattern('^[a-zA-Z0-9_-]+$')][string]$Label
)
$ErrorActionPreference='Stop'
$root=(Resolve-Path "$PSScriptRoot/../..").Path
$project=(Get-Item "$root/*.uproject").FullName
foreach($level in $Tier){
    $out="$root/Saved/CarryingGear/$Label-$level"
    if(Test-Path -LiteralPath $out){throw "Existing trial $out"}
    New-Item -ItemType Directory -Path $out | Out-Null
    $argsList=@("`"$project`"",'-game','-NoLiveCoding','-NoSound','-OfflineLock','-NoSplash',
        '-unattended','-RenderOffscreen','-windowed','-ForceRes','-ResX=1920','-ResY=1080',
        '-Lakeside','-GearReview',"-Fidelity=$level","-LakeOutput=`"$out`"","-abslog=`"$out/run.log`"",
        "-UserDir=`"$out/User`"")
    $process=Start-Process "$Engine/Binaries/Win64/UnrealEditor.exe" -ArgumentList $argsList -WindowStyle Hidden -PassThru
    if(!$process.WaitForExit(360000)){
        $process.Kill($true)
        $process.WaitForExit()
        throw "Timeout $out"
    }
    $log=Get-Content "$out/run.log" -Raw
    if($process.ExitCode -or $log -notmatch "GearReview PASS tier=$level calls=0" -or
       $log -match 'GearReview FAIL|Graphics invariant FAIL|Rendering changed simulation state|: Error:'){
        throw "Gear review failed $out"
    }
    foreach($name in 'Pockets','BasketEmpty','BasketFull','Pack','Excess','Reload','Unequipped','SetDown','Inspector'){
        if(!(Test-Path -LiteralPath "$out/$name.png" -PathType Leaf)){throw "Missing $out/$name.png"}
    }
}
