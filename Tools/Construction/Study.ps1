param([Parameter(Mandatory)][string]$tag,[ValidateSet("Live","Frozen","Bare")][string]$mode="Live")
. "$PSScriptRoot/../Integration/UnrealLog.ps1"
$dest="$pwd/Saved/Lake/$tag"
New-Item $dest -ItemType Directory -Force | Out-Null
$options=@($project,'-game','-windowed','-ForceRes','-NoLiveCoding','-NoSound','-NoSplash','-unattended','-OfflineLock','-Lakeside','-Fidelity=2','-LakeRange=3','-LakePopulation=30',"-LakeOutput=$dest","-abslog=$dest/log.txt",'-RenderOffscreen','-LakeField','-LakeBench','-ConstructionBench','-ResX=1920','-ResY=1080')
if($mode -ne "Live"){$options+="-ConstructionFreeze"}
if($mode -eq "Bare"){$options+="-ConstructionBare"}
if(!$engine -or !$project){throw "Run inside Tools/Construction/Exclusive.ps1"}
if(Test-Path "$dest/timing.csv"){throw "Use a fresh measurement label"}
while(Test-Workload){Start-Sleep 4}
$process=Start-Process "$engine/Binaries/Win64/UnrealEditor.exe" -ArgumentList $options -WindowStyle Hidden -PassThru -Wait
if($process.ExitCode -or !(Test-Path "$dest/timing.csv") -or (Find-UnrealLogError (Get-Content -Raw -LiteralPath "$dest/log.txt"))){throw "Failed $tag"}
