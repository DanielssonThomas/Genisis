# Luna runs this inside the machine lock with a fresh Development editor.
param([ValidateRange(1,3600)][int]$TimeoutSeconds=600,[string]$Editor=((& "$PSScriptRoot/../Engine.ps1") + '/Binaries/Win64/UnrealEditor.exe'))
. "$PSScriptRoot/../Integration/UnrealLog.ps1"
$ErrorActionPreference='Stop'
$root=(Resolve-Path "$PSScriptRoot/../..").Path
$project=(Get-Item "$root/Genisis.uproject").FullName
$camp=Get-Item "$root/Intermediate/Rack219.camp"
$proof="$PSScriptRoot/RackEvidence.ps1"
$run="$root/Saved/Validation/Rack219/$([guid]::NewGuid().ToString('N'))"
$folder="$run/Observations"
$log="$run/Editor.log"
foreach($directory in "$root/Saved","$root/Saved/Validation","$root/Saved/Validation/Rack219"){
    $parent=New-Item -ItemType Directory -Path $directory -Force
    if($parent.Attributes -band [IO.FileAttributes]::ReparsePoint){throw "Redirected validation directory: $directory"}
}
New-Item -ItemType Directory -Path $run | Out-Null
New-Item -ItemType Directory -Path "$run/User" | Out-Null
Write-Host "Rack evidence $run"
Get-FileHash -Algorithm SHA256 $camp.FullName
$options=@("`"$project`"",'-game','-windowed','-ForceRes','-ResX=1280','-ResY=720',
    '-NoLiveCoding','-NoSound','-NoSplash','-NoAnalytics','-unattended','-NoVSync',
    '-RenderOffscreen','-UseFixedTimeStep','-fps=30','-OfflineLock','-InteriorCheck','-Rack219',
    "-UserDir=`"$run/User`"","-abslog=`"$log`"","-RackOutput=`"$folder`"")
$proc=Start-Process -FilePath $Editor -WorkingDirectory $root -ArgumentList $options -WindowStyle Hidden -PassThru
if(!$proc.WaitForExit($TimeoutSeconds*1000)){
    # Keep the original process handle. Never target a reused PID or other editor.
    if(!$proc.HasExited){
        try {$proc.Kill()}
        catch [System.InvalidOperationException] {if(!$proc.HasExited){throw}}
        if(!$proc.WaitForExit(10000)){throw "Editor still exiting after timeout. See $log"}
    }
    throw "Rack capture exceeded $TimeoutSeconds seconds. See $log"
}
if($proc.ExitCode -or !(Test-Path -LiteralPath $log) -or
   (Find-UnrealLogError (Get-Content -Raw -LiteralPath $log))){
    throw "Rack capture failed. See $log"
}
& $proof -Folder $folder
Get-FileHash -Algorithm SHA256 "$folder/Full.png","$folder/Empty.png","$folder/Loads.csv"
