param([switch]$Edit,[switch]$ReadBack,[switch]$ImportOnly,[switch]$BakeOnly,
      [ValidateSet('animal','plants','all')]$Family='all')
$ErrorActionPreference='Stop'
$root=(Resolve-Path "$PSScriptRoot/../..").Path
$engine='C:/Program Files/Epic Games/UE_5.7/Engine'
if(!$ReadBack -and !$ImportOnly){
    $blender="$env:LOCALAPPDATA/Programs/Blender Foundation/blender-5.3.1-windows-x64/blender.exe"
    $options=@('-b','--factory-startup','--python-exit-code','1','--python',"$PSScriptRoot/Bake.py",'--',$Family)
    if($Edit){$options+='edit'}
    & $blender @options
    if($LASTEXITCODE){throw 'Blender export failed'}
}
if($BakeOnly){return}
foreach($pass in 'Import','ReadBack'){
    if($ReadBack -and $pass -eq 'Import'){continue}
    $log="$root/Saved/Ecology/$pass.log"
    $options=@("$root/Genisis.uproject","-ExecutePythonScript=$PSScriptRoot/Import.py",
        '-ini:Engine:[ConsoleVariables]:Interchange.FeatureFlags.Import.FBX=False','-unattended',
        '-NoSound','-NoSplash','-NoLiveCoding','-NullRHI',"-abslog=$log")
    if($pass -eq 'ReadBack'){$options+='-ReadBack'}
    if($Family -eq 'animal'){$options+='-OnlyFox'}
    if($Family -eq 'plants'){$options+='-OnlyPlants'}
    $proc=Start-Process "$engine/Binaries/Win64/UnrealEditor-Cmd.exe" -ArgumentList $options -WindowStyle Hidden -PassThru -Wait
    if($proc.ExitCode -or !(Select-String 'Ecology imports verified' $log -Quiet)){throw "Inspect $log"}
}
