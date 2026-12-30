# Capture both command lines without writing assets or launching either tool.
$ErrorActionPreference='Stop'
$calls=[System.Collections.Generic.List[object]]::new()
function New-Item {}
function Copy-Item {}
function ExportStub { $global:LASTEXITCODE=0 }
function Start-Process($FilePath,$ArgumentList,$WindowStyle,[switch]$PassThru,[switch]$Wait) {
    $calls.Add($ArgumentList)
    [pscustomobject]@{ExitCode=0}
}
function Select-String([switch]$Quiet) {
    if($Quiet){return $true}
}
& "$PSScriptRoot/Assets.ps1" -Family all -Blender ExportStub -Engine "StubEngine" | Out-Null
if($calls.Count -ne 2){throw 'Expected cast and woodland imports'}
foreach($options in $calls){
    if($options -contains '-NullRHI' -or $options -notcontains '-AllowCommandletRendering' -or
       $options -notcontains '-RenderOffscreen'){
        throw "Material imports require offscreen rendering. Received $options"
    }
}
Write-Output 'Lakeside material command lines passed'
