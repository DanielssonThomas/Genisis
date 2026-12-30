param(
    [ValidateSet('Stills','Bench','Study','Pilot','Fit','Winter','Swap','Film','Hare','Zoom','Click','Live','Quarry','Relief','Uniform','Sampling','Angles','Garden','Field','Turn','Orbit','FieldRun','FieldBench','Proof','Atlas','Targets','Track','All')]
    [string]$Mode='Stills',
    [string]$Engine='',
    [string]$Game='',
    [ValidateRange(0,3)][int]$Tier=3,
    [string]$Project='',
    [int]$Seed=731,
    [ValidateRange(0,3)][int]$Range=3,
    [ValidateRange(1,30)][int]$Population=8,
    [ValidateRange(0,3)][int]$WildlifeView=0,
    [ValidateRange(0,3)][int]$MotionView=0,
    [switch]$CampZoom,
    [switch]$ConstructionBench,
    [switch]$Mature,
    [switch]$Offscreen,
    [switch]$LargeUI,
    [switch]$Walker,
    [switch]$DisturbPointer,
    [switch]$M1Light,
    [switch]$LegacyAtlas,
    [switch]$Layers,
    [string]$Label='Review'
)
. "$PSScriptRoot/../Integration/UnrealLog.ps1"
$ErrorActionPreference='Stop'
$root=(Resolve-Path "$PSScriptRoot/../..").Path
$base=@('-windowed','-ForceRes','-NoLiveCoding','-NoSound','-NoSplash','-unattended',
    '-OfflineLock','-Lakeside',"-Fidelity=$Tier","-LakeRange=$Range","-LakePopulation=$Population")
if(!$Engine -and (!$Game -or $Mode -in 'Bench','FieldBench','Zoom','All')){
    $Engine=(& "$PSScriptRoot/../Engine.ps1")
}
if(!$Game){
    $Game="$Engine/Binaries/Win64/UnrealEditor.exe"
    if(!$Project){$Project="$root/Genisis.uproject"}
    $base=@("`"$Project`"",'-game')+$base
}
$python="$Engine/Binaries/ThirdParty/Python3/3.13/Win64/python.exe"
$cases=if($Mode -eq 'All'){'Stills','Study','Bench','Pilot','Fit','Winter','Swap','Film','Hare','Zoom','Click','Live','Quarry','Relief','Uniform','Sampling','Angles','Garden','Field','Turn','Orbit','FieldRun'}else{$Mode}
foreach($case in $cases){
    $out="$root/Saved/Lake/$Label$case"
    New-Item -ItemType Directory -Force $out|Out-Null
    $log="$out/log.txt"
    $benchmark=$case -in 'Bench','FieldBench'
    $video=$case -in 'Track','Film','Hare','Zoom','Click','Live','Turn','Orbit','FieldRun'
    $options=$base+@("-LakeOutput=`"$out`"","-abslog=`"$log`"")
    if($WildlifeView){$options+="-WildlifeView=$WildlifeView"}
    if($MotionView){$options+="-MotionView=$MotionView"}
    if($Offscreen){$options+='-RenderOffscreen'}
    if($ConstructionBench){$options+='-ConstructionBench'}
    if($Walker){$options+='-LakeWalker'}
    if($DisturbPointer){
        if($case -notin 'Targets','Track'){throw 'Pointer interference requires Targets or Track'}
        $options+='-LakeDisturbPointer'
    }
    if($LargeUI){$options+='-UIScale=1.35'}
    if($Mature){$options+='-LakeMature'}
    if($M1Light){$options+='-LakeM1Light'}
    if($case -ne 'Stills'){$options+="-Lake$case"}
    if($case -eq 'Atlas'){
        $options+="-LakeSeed=$Seed"
        if($LegacyAtlas){$options+='-LakeLegacyAtlas'}
        if($Layers){$options+='-LakeLayers'}
    }
    if($case -eq 'FieldBench'){$options+=@('-LakeField','-LakeBench')}
    if($case -eq 'FieldRun' -or ($case -eq 'Zoom' -and $CampZoom)){$options+='-LakeField'}
    if($case -eq 'Winter'){$options+='-LakeFit'}
    if(($video -and $case -ne 'Live') -or $case -in 'Fit','Winter','Pilot'){$options+=@('-UseFixedTimeStep','-fps=30')}
    if($video){$options+=@('-ResX=1280','-ResY=720')}else{$options+=@('-ResX=1920','-ResY=1080')}
    Write-Output "Running $case into $out"
    $started=Get-Date
    $proc=Start-Process $Game -ArgumentList $options -WindowStyle Hidden -PassThru
    if($benchmark){
        $samples=while(!$proc.HasExited){
            $proc.Refresh()
            $proc.WorkingSet64|Add-Content "$out/resident.txt" -Encoding ASCII
            nvidia-smi --query-gpu=memory.used --format=csv,noheader,nounits
            Start-Sleep -Seconds 1
        }
        $samples|Set-Content "$out/vram.txt" -Encoding ASCII
    }
    $proc.WaitForExit()

    if($proc.ExitCode -or !(Test-Path $log) -or
       (Find-UnrealLogError (Get-Content -Raw -LiteralPath $log) -AdditionalPattern 'Lake (selection|disk reload) FAIL|Failed to compile Material|missing bUsedWithMorphTargets')){
        throw "$case failed. See $log"
    }
    if($benchmark){
        & $python "$PSScriptRoot/Measure.py" $out
        if($LASTEXITCODE){throw 'Missing timing samples or provider activity'}
    }
    if($case -in 'Stills','Swap'){
        if((Select-String 'Lake selection PASS' $log).Count -ne 3 -or !(Select-String -Quiet 'Lake disk reload PASS' $log)){
            throw "Incomplete selection or save result in $log"
        }
    }
    if($case -in 'Track','Targets'){
        $required=if($case -eq 'Track'){6}else{22}
        if((Select-String 'Target PASS' $log).Count -ne $required){throw "Incomplete target checks in $log"}
        if($DisturbPointer){
            $moves=if($case -eq 'Targets'){16}else{2}
            if((Select-String 'Pointer interference .*valid=1 pixel=4,4 ' $log).Count -ne $moves){
                throw "Pointer interference missing in $log"
            }
        }
    }
    if($case -eq 'Pilot' -and !(Select-String -Quiet 'Pilot gauge=100.000 bones=17 head=4 grip=1 cord=1 walk=1.000' $log)){
        throw 'Missing gauge, skeleton, grip, cord or walk'
    }
    if($case -eq 'Atlas'){
        if($Layers){
            foreach($layer in 'Bare','Pigment'){
                if((Get-Item "$out/$layer.png").LastWriteTime -lt $started){throw 'Missing ground layer'}
            }
        }
        foreach($view in 'World','Survey'){
            if((Get-Item "$out/$view$Seed.png").LastWriteTime -lt $started){throw 'Missing atlas view'}
        }
    }
    if($case -eq 'Quarry'){
        foreach($count in 13,9,6,3,0){
            if((Get-Item ("$out/Stone{0:d2}.png" -f $count)).LastWriteTime -lt $started){throw 'Stale quarry frame'}
        }
    }
    if($case -in 'Garden','Field','Angles','Proof'){
        $expected=@{Garden=11;Field=6;Angles=16;Proof=14}[$case]
        $got=@(Get-ChildItem "$out/*.png"|Where-Object LastWriteTime -ge $started)
        if($got.Count -ne $expected){throw "Missing or stale $case shots"}
    }
    if($case -eq 'FieldRun' -and !(Select-String -Quiet 'Field t=[0-9]+ calls=0 lines=[2-9][0-9]*' $log)){
        throw 'Expected the offline camp to exchange at least two lines'
    }
    if($case -eq 'Live'){
        $last=$null
        $skipped=0
        $stream=[IO.File]::Create("$out/run.bgra")
        try{
            for($i=0;$i -lt 322;$i++){
                $file=Get-Item ("$out/Live{0:d4}.bgra" -f $i) -ErrorAction SilentlyContinue
                if($file -and $file.LastWriteTime -ge $started){
                    $last=[IO.File]::ReadAllBytes($file.FullName)
                }else{$skipped++}
                if($last.Length -ne 1280*720*4){throw "Missing or incorrect live sample $i"}
                $stream.Write($last,0,$last.Length)
            }
        }finally{$stream.Dispose()}
        "Wall-clock capture repeated $skipped of 322 samples"|Tee-Object -FilePath "$out/cadence.txt"
        ffmpeg -loglevel error -y -f rawvideo -pixel_format bgra -video_size 1280x720 -framerate 30 -i "$out/run.bgra" -c:v libx264 -preset fast -crf 15 -pix_fmt yuv420p -movflags +faststart "$out.mp4"
        if($LASTEXITCODE){throw 'Live encoding failed'}
    }elseif($video){
        if($case -eq 'Click' -and !(Select-String -Quiet 'Lake selection PASS' $log)){throw 'Missing click'}
        $frames=@{Track=370;Film=322;Hare=139;Zoom=361;Click=70;Turn=240;Orbit=450;FieldRun=240}[$case]
        for($i=0;$i -lt $frames;$i++){
            $frame=Get-Item ("$out/Frame{0:d4}.png" -f $i)
            if($frame.LastWriteTime -lt $started){throw "Stale frame $i"}
        }
        ffmpeg -loglevel error -y -framerate 30 -i "$out/Frame%04d.png" -frames:v $frames -c:v libx264 -preset fast -crf 15 -pix_fmt yuv420p -movflags +faststart "$out.mp4"
        if($LASTEXITCODE){throw "Encoding $case failed"}
        if($case -eq 'Zoom'){
            & $python "$PSScriptRoot/Continuity.py" "$out.mp4"
            if($LASTEXITCODE){throw 'Review the zoom discontinuity'}
        }
    }
}
