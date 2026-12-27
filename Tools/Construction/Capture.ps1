param([string]$label,$mode='ConstructionStudy',$n=1,$tier=2,$res='1280',$height='720',$exe='C:/Program Files/Epic Games/UE_5.7/Engine/Binaries/Win64/UnrealEditor.exe',[switch]$Reel)
$ErrorActionPreference='Stop'
$project="$pwd/Genisis.uproject"
$out="$pwd/Saved/M4/$label"
New-Item $out -ItemType Directory -Force|Out-Null
$options=@('-game','-windowed','-ForceRes','-NoLiveCoding','-NoSound','-NoSplash','-unattended','-OfflineLock','-Lakeside',"-Fidelity=$tier",'-LakeRange=3',"-LakePopulation=$n","-LakeOutput=$out","-abslog=$out/log.txt",'-RenderOffscreen','-LakeField',"-$mode","-ResX=$res","-ResY=$height",'-UseFixedTimeStep','-fps=30')
if($Reel){$options+='-Reel'}
if($exe -like '*UnrealEditor*'){$options=@($project)+$options}
$started=Get-Date
$proc=Start-Process $exe -ArgumentList $options -WindowStyle Hidden -PassThru -Wait
if($proc.ExitCode -or !(Test-Path "$out/log.txt") -or (Select-String 'Fatal error|LogTemp: Error' "$out/log.txt" -Quiet)){throw "view failed: $out"}

if($mode -eq 'ConstructionTour' -and !(Select-String 'Construction snapshot round trip PASS' "$out/log.txt" -Quiet)){throw 'Missing reload result'}
if($Reel){
    $total=if($mode -eq 'ConstructionTour'){1440}else{800}
    foreach($n in 0..($total-1)){
        $frame=Get-Item ("$out/Frame{0:d4}.png" -f $n)
        if($frame.LastWriteTime -lt $started){throw "Stale frame $n"}
    }
}
