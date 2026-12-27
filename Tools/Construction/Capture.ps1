param([string]$label,$mode='ConstructionStudy',$n=1,$tier=2,$res='1280',$height='720',$exe='C:/Program Files/Epic Games/UE_5.7/Engine/Binaries/Win64/UnrealEditor.exe',[switch]$Reel)
$ErrorActionPreference='Stop'
$project="$pwd/Genisis.uproject"
$out="$pwd/Saved/M4/$label"
New-Item $out -ItemType Directory -Force|Out-Null
$options=@('-game','-windowed','-ForceRes','-NoLiveCoding','-NoSound','-NoSplash','-unattended','-OfflineLock','-Lakeside',"-Fidelity=$tier",'-LakeRange=3',"-LakePopulation=$n","-LakeOutput=$out","-abslog=$out/log.txt",'-RenderOffscreen','-LakeField',"-$mode","-ResX=$res","-ResY=$height",'-UseFixedTimeStep','-fps=30')
if($Reel){$options+='-Reel'}
if($mode -eq 'ConstructionContacts'){$options+='-MotionAudit'}
if($exe -like '*UnrealEditor*'){$options=@($project)+$options}
$started=Get-Date
$proc=Start-Process $exe -ArgumentList $options -WindowStyle Hidden -PassThru -Wait
if($proc.ExitCode -or !(Test-Path "$out/log.txt") -or (Select-String 'Fatal error|LogTemp: Error' "$out/log.txt" -Quiet)){throw "view failed: $out"}

if($mode -eq 'ConstructionTour' -and !(Select-String 'Construction snapshot round trip PASS' "$out/log.txt" -Quiet)){throw 'Missing reload result'}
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
    "PASS four plans, both scales, strike alignment and grip. Inspect the 56 action frames for interruption and release."
}
if($Reel){
    $total=if($mode -eq 'ConstructionTour'){1440}else{800}
    foreach($n in 0..($total-1)){
        $frame=Get-Item ("$out/Frame{0:d4}.png" -f $n)
        if($frame.LastWriteTime -lt $started){throw "Stale frame $n"}
    }
}
