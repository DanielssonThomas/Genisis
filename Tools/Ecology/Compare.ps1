param([string]$Label='After',[ValidateRange(0,3)][int]$Range=3,
      [ValidateRange(0,3)][int[]]$Tiers=@(2,0,1,3),[switch]$TimingOnly)
$ErrorActionPreference='Stop'
$root=(Resolve-Path "$PSScriptRoot/../..").Path
$editor="C:/Program Files/Epic Games/UE_5.7/Engine/Binaries/Win64/UnrealEditor.exe"
foreach($tier in $Tiers){
    foreach($mode in 'Views','Bench'){
        if($mode -eq 'Views' -and ($TimingOnly -or $tier -ne 2)){continue}
        $n=if($tier -eq 1 -or $tier -eq 3){30}else{8}
        $out="$root/Saved/Ecology/$Label$tier$mode"
        New-Item -ItemType Directory -Force $out|Out-Null
        $options=@("$root/Genisis.uproject",'-game','-windowed','-ForceRes','-NoLiveCoding','-NoSound','-NoSplash','-unattended',
            '-RenderOffscreen','-OfflineLock','-Lakeside',"-Fidelity=$tier","-LakeRange=$Range","-LakePopulation=$n",'-LakeField',"-Eco$mode",
            "-LakeOutput=$out","-abslog=$out/log.txt",'-ResX=1920','-ResY=1080')
        if($n -eq 30){$options+='-LakeMature'}
        while($busy=Get-Process UnrealEditor*,Genisis*,blender -ErrorAction Ignore){
            $busy | Select-Object Name,Id
            Start-Sleep 3
        }
        Write-Output "$out $(Get-Date)"
        $proc=Start-Process $editor -ArgumentList $options -WindowStyle Hidden -PassThru
        $gpu=while(!$proc.HasExited){
            $other=Get-Process UnrealEditor*,Genisis*,blender -ErrorAction Ignore | Where-Object Id -ne $proc.Id
            if($other){$other | Select-Object Name,Id | Out-File "$out/competition.txt" -Append}
            nvidia-smi --query-gpu=memory.used --format=csv,noheader,nounits
            Start-Sleep 1
        }
        $gpu|Set-Content "$out/gpu.txt"
        if($proc.ExitCode -or !(Select-String -Quiet 'Eco done calls=0' "$out/log.txt")){throw "Inspect $out"}
    }
}
