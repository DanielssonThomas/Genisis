param([string]$label,$mode='ConstructionStudy',$n=1,$tier=2,$res='1280',$height='720',$exe=((& "$PSScriptRoot/../Engine.ps1") + '/Binaries/Win64/UnrealEditor.exe'),[switch]$Reel)
. "$PSScriptRoot/../Integration/UnrealLog.ps1"
$ErrorActionPreference='Stop'
$project="$pwd/Genisis.uproject"
$out="$pwd/Saved/M4/$label"
New-Item $out -ItemType Directory -Force|Out-Null
$options=@('-game','-windowed','-ForceRes','-NoLiveCoding','-NoSound','-NoSplash','-unattended','-OfflineLock','-Lakeside',"-Fidelity=$tier",'-LakeRange=3',"-LakePopulation=$n","-LakeOutput=$out","-abslog=$out/log.txt",'-RenderOffscreen','-LakeField',"-$mode","-ResX=$res","-ResY=$height",'-UseFixedTimeStep','-fps=30')
if($Reel){$options+='-Reel'}
if($mode -in 'ConstructionContacts','ConstructionStory'){$options+='-MotionAudit'}
if($exe -like '*UnrealEditor*'){$options=@($project)+$options}
$started=Get-Date
$proc=Start-Process $exe -ArgumentList $options -WindowStyle Hidden -PassThru -Wait
if($proc.ExitCode -or !(Test-Path "$out/log.txt") -or (Find-UnrealLogError (Get-Content -Raw -LiteralPath "$out/log.txt"))){throw "view failed: $out"}

if($mode -eq 'ExtensionRun'){
    foreach($line in 'Bay in-transit restore PASS','Bay live PASS','Bay supply .*delivered=6'){
        if(!(Select-String $line "$out/log.txt" -Quiet)){throw "Missing offline bay evidence: $line"}
    }
}
if($mode -in 'ExtensionStudy','ExtensionRun'){
    $prefix=if($mode -eq 'ExtensionRun'){'Run'}else{'Bay'}
    foreach($index in 0..8){
        $picture=Get-Item ("$out/$prefix{0:D2}.png" -f $index)
        if(!$picture.Length -or $picture.LastWriteTime -lt $started){throw "Missing or stale bay panel $index"}
    }
}
if($mode -eq 'ExtensionStudy'){
    if(!(Select-String 'Sleeping bay restore PASS' "$out/log.txt" -Quiet)){throw 'Missing bay reload'}
}
if($mode -eq 'ConstructionTour' -and !(Select-String 'Construction snapshot round trip PASS' "$out/log.txt" -Quiet)){throw 'Missing reload result'}
if($mode -eq 'ConstructionAtlas' -and !$Reel){
    foreach($panel in 0..15){
        $frame=Get-Item ("$out/Plate{0:D2}.png" -f $panel)
        if(!$frame.Length -or $frame.LastWriteTime -lt $started){throw "Missing or stale panel $panel"}
    }
    $before,$deck,$after=foreach($panel in 0,4,15){
        $row=@(Select-String "Lot survey $panel plants=(\d+) supplies=([1-9]\d*) positions=([A-F0-9]{8})" "$out/log.txt")
        if($row.Count -ne 1){throw "Missing or duplicate lot survey for panel $panel"}
        Write-Host $row[0].Line
        $g=$row[0].Matches[0].Groups
        [pscustomobject]@{plants=[int]$g[1].Value;supplies=$g[2].Value;positions=$g[3].Value}
    }
    if(!$before.plants -or $before.plants -ne $after.plants){throw 'Ground cover did not return after collapse'}
    if($deck.plants){throw "$($deck.plants) decorative plants through the deck"}
    foreach($reading in $deck,$after){
        if($reading.supplies -ne $before.supplies -or $reading.positions -ne $before.positions){throw 'Supply slots moved or disappeared'}
    }
}
if($mode -eq 'ConstructionContacts'){
    foreach($design in 0..3){
        foreach($female in 0..1){
            $section=2*$design+$female
            foreach($beat in 16,34,51,68,88,101,110){
                $frame=Get-Item ("$out/Contact{0}-{1:D3}.png" -f $section,$beat)
                if($frame.LastWriteTime -lt $started){throw "Stale contact frame $frame"}
            }
            $samples=Select-String "Joint design=$design female=$female phase=5 beat=[0-9.]+ xy=([0-9.]+) height=([0-9.]+) delta=([-0-9.]+) grip=([0-9.]+)" "$out/log.txt"
            if(!$samples){throw "Missing wall contact for $section"}
            foreach($sample in $samples){
                $m=$sample.Matches[0].Groups
                if([double]$m[1].Value -gt 12 -or [math]::Abs([double]$m[3].Value) -gt 20 -or [double]$m[4].Value -gt 1){
                    throw "Post or grip outside expected contact at $($sample.Line)"
                }
            }
        }
    }
    $releases=@(Select-String 'Resident [0-9]+ task=0 action=14 load=0' "$out/log.txt").Count
    if($releases -ne 8){throw "Only $releases of 8 deliveries played SetDown"}
    "PASS four plans, both scales, strike alignment, grip and eight releases. Inspect the 56 action frames for interruption."
}
if($mode -eq 'ConstructionStory'){
    if(!(Select-String 'Lot survey 494 plants=0 supplies=[1-9]' "$out/log.txt" -Quiet)){throw 'Check ground cover in the occupied home'}
    $end=Select-String 'Story end frames=(\d+) calls=0 steps=1200 seconds=\d+ roofs=[1-9]' "$out/log.txt"
    if(!$end -or !(Select-String 'Story transit reload PASS t=\d+ load=1' "$out/log.txt" -Quiet)){throw 'Missing story or transit checkpoint'}
    $sight=@(Select-String 'Story sight step=\d+ first=0/7' "$out/log.txt").Count
    if($sight -ne 90){throw "Followed settler was first in $sight of the 90 pickup frames"}
    foreach($check in 'task=5 load=1','delivered=6 work=1[3-7]','work=180 shelter=1','task=9 .*shelter=1','task=1 .*work=180','rain=1'){
        if(!(Select-String "Story frame=.*$check" "$out/log.txt" -Quiet)){throw "Missing story evidence $check"}
    }
    foreach($check in 'task=5 action=2 load=1','task=0 action=14 load=0'){
        if(@(Select-String "Resident 7 $check" "$out/log.txt").Count -lt 2){throw "Missing a carry or release during the two 1x trips: $check"}
    }
    $end.Line
}
if($Reel){
    $total=if($mode -eq 'ConstructionTour'){1440}elseif($mode -eq 'ConstructionStory'){[int]$end.Matches[0].Groups[1].Value}else{800}
    foreach($n in 0..($total-1)){
        $frame=Get-Item ("$out/Frame{0:d4}.png" -f $n)
        if($frame.LastWriteTime -lt $started){throw "Stale frame $n"}
    }
}
