param(
    [ValidateSet('Apple','Plum','Mango','Coconut','Banana')]
    [string[]]$Species=@('Apple','Plum','Mango','Coconut','Banana'),
    [switch]$Generate,[switch]$Preview,[switch]$ReadBack,[switch]$BakeOnly
)
# Default to the editable Blender files. Only -Generate may replace the scenes.
$ErrorActionPreference='Stop'
$root=(Resolve-Path "$PSScriptRoot/../../..").Path
$out="$root/Saved/Ecology/Orchard"
$null=New-Item -ItemType Directory -Force -Path $out
if(!$ReadBack){
    $blender="$env:LOCALAPPDATA/Programs/Blender Foundation/blender-5.3.1-windows-x64/blender.exe"
    $options=@('-b','--factory-startup','--python-exit-code','1','--python',"$PSScriptRoot/Bake.py",'--')+$Species
    if(!$Generate){$options+='edit'}
    if($Preview){$options+='preview'}
    $oldConfig=$env:BLENDER_USER_CONFIG
    try {
        $env:BLENDER_USER_CONFIG="$out/BlenderProfile"
        & $blender @options
        if($LASTEXITCODE){throw 'Orchard export failed'}
    } finally { $env:BLENDER_USER_CONFIG=$oldConfig }
}
if($BakeOnly){return}
$engine=(& "$root/Tools/Engine.ps1")
foreach($pass in 'Import','ReadBack'){
    if($ReadBack -and $pass -eq 'Import'){continue}
    $log="$out/$pass.log"
    $options=@("`"$root/Genisis.uproject`"","-ExecutePythonScript=`"$PSScriptRoot/Import.py`"",
        '-ini:Engine:[ConsoleVariables]:Interchange.FeatureFlags.Import.FBX=False','-unattended',
        '-NoSound','-NoSplash','-NoLiveCoding','-NullRHI',"-abslog=`"$log`"","-UserDir=`"$out/Profile`"")
    if($pass -eq 'ReadBack'){$options+='-ReadBack'}
    foreach($name in $Species){$options+="-Orchard$name"}
    $proc=Start-Process "$engine/Binaries/Win64/UnrealEditor-Cmd.exe" -ArgumentList $options -WindowStyle Hidden -PassThru -Wait
    if($proc.ExitCode -or !(Select-String 'Orchard verified' $log -Quiet)){throw "Inspect $log"}
    Select-String 'Orchard ' $log | Where-Object Line -Match 'triangles=' | ForEach-Object Line
}
