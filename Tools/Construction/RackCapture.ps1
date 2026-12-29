# Luna runs this inside the machine lock with a fresh Development editor.
param([string]$Editor='C:/Program Files/Epic Games/UE_5.7/Engine/Binaries/Win64/UnrealEditor.exe')
$ErrorActionPreference='Stop'
$root=(Resolve-Path "$PSScriptRoot/../..").Path
$project=(Get-Item "$root/Genisis.uproject").FullName
$camp=Get-Item "$root/Intermediate/Rack219.camp"
$proof="$PSScriptRoot/RackEvidence.ps1"
$run="$root/Saved/Validation/Rack219/$([guid]::NewGuid().ToString('N'))"
$folder="$run/Observations"
$log="$run/Editor.log"
New-Item -ItemType Directory -Path "$run/User" -Force | Out-Null
Write-Host "Rack evidence $run"
Get-FileHash -Algorithm SHA256 $camp.FullName
$options=@("`"$project`"",'-game','-windowed','-ForceRes','-ResX=1280','-ResY=720',
    '-NoLiveCoding','-NoSound','-NoSplash','-NoAnalytics','-unattended','-NoVSync',
    '-RenderOffscreen','-UseFixedTimeStep','-fps=30','-OfflineLock','-InteriorCheck','-Rack219',
    "-UserDir=`"$run/User`"","-abslog=`"$log`"","-RackOutput=`"$folder`"")
$proc=Start-Process -FilePath $Editor -WorkingDirectory $root -ArgumentList $options -WindowStyle Hidden -PassThru -Wait
if($proc.ExitCode -or !(Test-Path -LiteralPath $log) -or
   (Select-String -LiteralPath $log -Pattern 'Fatal error|LogTemp: Error' -Quiet)){
    throw "Rack capture failed. See $log"
}
& $proof -Folder $folder
Get-FileHash -Algorithm SHA256 "$folder/Full.png","$folder/Empty.png","$folder/Loads.csv"
