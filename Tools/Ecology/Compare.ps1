param([string]$Label='After')
$ErrorActionPreference='Stop'
$root=(Resolve-Path "$PSScriptRoot/../..").Path
$editor="C:/Program Files/Epic Games/UE_5.7/Engine/Binaries/Win64/UnrealEditor.exe"
foreach($tier in 2,0,1,3){
    foreach($mode in 'Views','Bench'){
        if($mode -eq 'Views' -and $tier -ne 2){continue}
        $n=if($tier -eq 1 -or $tier -eq 3){30}else{8}
        $out="$root/Saved/Ecology/$Label$tier$mode"
        New-Item -ItemType Directory -Force $out|Out-Null
        $options=@("$root/Genisis.uproject",'-game','-windowed','-ForceRes','-NoLiveCoding','-NoSound','-NoSplash','-unattended',
            '-RenderOffscreen','-OfflineLock','-Lakeside',"-Fidelity=$tier",'-LakeRange=3',"-LakePopulation=$n",'-LakeField',"-Eco$mode",
            "-LakeOutput=$out","-abslog=$out/log.txt",'-ResX=1920','-ResY=1080')
        if($n -eq 30){$options+='-LakeMature'}
        if(Get-Process UnrealEditor*,Genisis*,blender -ErrorAction Ignore){throw "Concurrent process"}
        Write-Output "$out $(Get-Date)"
        $proc=Start-Process $editor -ArgumentList $options -WindowStyle Hidden -PassThru
        $gpu=while(!$proc.HasExited){
            nvidia-smi --query-gpu=memory.used --format=csv,noheader,nounits
            Start-Sleep 1
        }
        $gpu|Set-Content "$out/gpu.txt"
        if($proc.ExitCode -or !(Select-String -Quiet 'Eco done calls=0' "$out/log.txt")){throw "Inspect $out"}
    }
}
