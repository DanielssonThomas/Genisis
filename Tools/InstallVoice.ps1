# Recreate the optional offline voice runtime in a source checkout.
param([string]$Python = ((& "$PSScriptRoot/Engine.ps1") + '/Binaries/ThirdParty/Python3/3.13/Win64/python.exe'))
$ErrorActionPreference='Stop'
$root=Split-Path $PSScriptRoot
$runtime=Join-Path $root 'Saved/VoiceRuntime'
New-Item $runtime -ItemType Directory -Force | Out-Null
function Get-VoiceAsset([string]$url,[string]$name,[string]$digest){
    $file=Join-Path $runtime $name
    if(!(Test-Path -LiteralPath $file)){
        Invoke-WebRequest -Uri $url -OutFile $file
    }
    if((Get-FileHash -LiteralPath $file).Hash -ne $digest){throw "Unexpected file hash for $file"}
}
$base='https://github.com/thewh1teagle/kokoro-onnx/releases/download/model-files-v1.0'
Get-VoiceAsset "$base/kokoro-v1.0.int8.onnx" 'kokoro-v1.0.int8.onnx' '6E742170D309016E5891A994E1CE1559C702A2CCD0075E67EF7157974F6406CB'
Get-VoiceAsset "$base/voices-v1.0.bin" 'voices-v1.0.bin' 'BCA610B8308E8D99F32E6FE4197E7EC01679264EFED0CAC9140FE9C29F1FBF7D'
Get-VoiceAsset 'https://www.python.org/ftp/python/3.11.9/python-3.11.9-embed-amd64.zip' 'python.zip' '009D6BF7E3B2DDCA3D784FA09F90FE54336D5B60F0E0F305C37F400BF83CFD3B'
Expand-Archive "$runtime/python.zip" "$runtime/Python" -Force
Add-Content "$runtime/Python/python311._pth" '../Lib' -Encoding ascii
& $Python -m pip install --target "$runtime/Lib" --no-compile --python-version 3.11 --only-binary=:all: 'kokoro-onnx==0.4.9' 'numpy==2.3.5' 'onnxruntime==1.32.0'
if($LASTEXITCODE){throw 'Voice dependencies failed'}
$package=Join-Path $root 'Saved/Package/Windows/Genisis'
if(Test-Path -LiteralPath $package){
    Copy-Item "$root/Config/Voice.py" "$package/Config/Voice.py" -Force
    robocopy $runtime "$package/Saved/VoiceRuntime" /E /XF python.zip
    if($LASTEXITCODE -ge 8){throw 'Could not stage local voices'}
}
