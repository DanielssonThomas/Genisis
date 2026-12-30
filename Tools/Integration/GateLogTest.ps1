# Exercise the integration runner against synthetic editor output, without launching a game.
param([Parameter(Mandatory)][string]$Startup)
$ErrorActionPreference='Stop'
$label='GateLog_'+[guid]::NewGuid().ToString('N')
$folder="$PWD/Saved/Validation/$label"
$file="$folder/Tick.log"
function Start-Process {
    param($FilePath,$ArgumentList,$WindowStyle,[switch]$PassThru)
    if($ArgumentList -notcontains ('-abslog="{0}"' -f $file)){throw 'Unexpected log path'}
    Start-Sleep -Milliseconds 50
    Set-Content -LiteralPath $file -Value $fixture
    $stub=[pscustomobject]@{ExitCode=0}
    $stub | Add-Member ScriptMethod WaitForExit {return $true}
    return $stub
}
function Test-GateLog([string]$fixture,[bool]$expected){
    $accepted=$true
    try {
        & "$PSScriptRoot/Gates.ps1" -Checks Tick -Label $label -Game "$PSScriptRoot/Gates.ps1" | Out-Null
    } catch {
        if($_.Exception.Message -ne "Tick exit 0 at $file"){throw}
        $accepted=$false
    }
    if($accepted -ne $expected){throw "Expected accepted=$expected for $fixture"}
}
try {
    $pass='LogTemp: Display: Tick gate: PASS'
    Test-GateLog $pass $true
    Test-GateLog "$Startup`n$pass" $true
    Test-GateLog $Startup $false
    foreach($bad in 'LogTemp: Error: save failed','LogStreaming: Error: missing asset','Fatal error',
        'Ensure condition failed','Tick gate: FAIL','Failed to compile Material','Failed to find object /Game/Bad',
        $Startup.Replace('[  0]','[  1]'),$Startup.Replace('int -7','int -8')){
        Test-GateLog "$Startup`n$bad`n$pass" $false
    }
    'PASS integration log acceptance and error rejection'
} finally {
    if(Test-Path -LiteralPath $file){Remove-Item -LiteralPath $file}
    if((Test-Path -LiteralPath $folder) -and !(Get-ChildItem -LiteralPath $folder -Force)){Remove-Item -LiteralPath $folder}
}
