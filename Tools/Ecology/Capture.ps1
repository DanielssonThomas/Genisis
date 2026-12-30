param([ValidateSet('Views','Detail','Replay','Fox','Tour')]$Mode='Detail',[int]$Tier=2,[string]$Game='',[string]$Label='Final')
. "$PSScriptRoot/../Integration/UnrealLog.ps1"
$ErrorActionPreference='Stop'
$root=(Resolve-Path "$PSScriptRoot/../..").Path
$out="$root/Saved/Ecology/$Label$Tier$Mode"
New-Item -ItemType Directory -Force $out|Out-Null
$log="$out/log.txt"
$options=@('-windowed','-ForceRes','-NoLiveCoding','-NoSound','-NoSplash','-unattended','-RenderOffscreen',
    '-OfflineLock','-Lakeside',"-Fidelity=$Tier",'-LakeRange=3','-LakePopulation=8','-LakeField',"-Eco$Mode",
    "-LakeOutput=$out","-abslog=$log")
if(!$Game){
    $Game=((& "$PSScriptRoot/../Engine.ps1") + '/Binaries/Win64/UnrealEditor.exe')
    $options=@("$root/Genisis.uproject",'-game')+$options
}
$film=$Mode -in 'Fox','Tour'
if($film){
    if((Get-PSDrive C).Free -lt 21GB){throw 'Not enough room for uncompressed capture'}
    $options+=@('-ResX=1280','-ResY=720','-UseFixedTimeStep','-fps=24')
}else{$options+=@('-ResX=1920','-ResY=1080')}
$started=Get-Date
"Running $out at $started"
$proc=Start-Process $Game -ArgumentList $options -WindowStyle Hidden -PassThru -Wait
if($proc.ExitCode -or !(Test-Path $log) -or
   (Find-UnrealLogError (Get-Content -Raw -LiteralPath $log) -AdditionalPattern 'Failed to compile Material|Failed to find object')){
    throw "Inspect $log"
}
if($film){
    $frames=if($Mode -eq 'Tour'){4140}else{540}
    $files=@(Get-ChildItem "$out/*.bgra"|Where-Object {$_.LastWriteTime -ge $started -and $_.Length -eq 3686400})
    if($files.Count -ne $frames){throw "Missing frames in $out"}
    ffmpeg -y -v error -f image2 -pixel_format bgra -video_size 1280x720 -framerate 24 -vcodec rawvideo -i "$out/%04d.bgra" -frames:v $frames -c:v libx264 -preset fast -crf 16 -pix_fmt yuv420p -movflags +faststart "$out.mp4"
    if($LASTEXITCODE){throw 'Movie encoding failed'}
    if($Mode -eq 'Tour' -and (Select-String 'Tour .* calls=0' $log).Count -lt 170){throw 'Offline tour incomplete'}
}elseif($Mode -eq 'Replay'){
    if(!(Select-String 'Ecology replay t=.+ calls=0' $log)){throw 'Replay failed'}
    & "$root/Intermediate/Replay.exe" "$out/run.txt"
    if($LASTEXITCODE){throw 'Replay did not reproduce'}
    if($Tier -gt 0 -and (Get-FileHash "$out/simulation.txt").Hash -ne (Get-FileHash "$root/Saved/Ecology/${Label}0Replay/simulation.txt").Hash){
        throw 'Divergent simulation across presets'
    }
}else{
    $count=if($Mode -eq 'Detail'){17}else{8}
    if(@(Get-ChildItem "$out/*.png"|Where-Object LastWriteTime -ge $started).Count -ne $count){throw 'Missing stills'}
}
