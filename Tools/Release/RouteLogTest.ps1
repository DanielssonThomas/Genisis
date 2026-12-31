# Drive the production population validator without launching an editor or model.
param([Parameter(Mandatory)][string]$Engine)
$ErrorActionPreference='Stop'
$root=Split-Path (Split-Path $PSScriptRoot)
$prefix='[2026.12.30-15.38.52:323][  0]LogTemp: '
$startup=@(
    "${prefix}Error test: UE::UnifiedErrorTest::Empty: [Empty error]"
    "${prefix}Error with param: UE::UnifiedErrorTest::WithInt: [Error with int -7]"
    "${prefix}Error with context: UE::UnifiedErrorTest::Empty: [Empty error]"
) -join "`n"

& "$PSScriptRoot/../Integration/GateLogTest.ps1" -Startup $startup

function Start-Process {
    param($FilePath,$ArgumentList,$WindowStyle,[switch]$PassThru)
    if($finite -and $ArgumentList -notmatch '-RouteCamps=1 -FiniteRoute'){throw 'Missing finite route selection'}
    if($ArgumentList -notmatch '-abslog="([^"]+)"'){throw 'Missing log argument'}
    # Ensure synthetic output timestamps follow the freshness check even on coarse clocks.
    Start-Sleep -Milliseconds 50
    $file=$Matches[1]
    "Route 1920x1080 scale=100 vsync=0 shadows=3 rate=1 `n$fixture" | Set-Content -LiteralPath $file
    @('leg,time','0,226','1,262',"2,$middle",'3,334','4,370','4,406') | Set-Content -LiteralPath ([IO.Path]::ChangeExtension($file,'csv'))
    $stub=[pscustomobject]@{HasExited=$true; ExitCode=0}
    $stub | Add-Member ScriptMethod WaitForExit {return $true}
    return $stub
}

function Test-PopulationLog([string]$fixture,[bool]$accept,[int]$middle=0,[switch]$finite){
    $label='LogTest_'+[guid]::NewGuid().ToString('N')
    $folder="$root/Saved/Routes/$label"
    $accepted=$true
    try {
        try {
            $options=@{}
            if($finite){$options=@{Camps=1;FiniteRoute=$true}}
            & "$root/Tools/Route.ps1" population @options -MatchWindow:($middle -ne 0) -Policy offline -Label $label -Engine $Engine | Out-Null
        } catch {
            if($finite){
                if($_.Exception.Message -notlike 'Missing finite route identity*'){throw}
            } elseif($middle){
                if($_.Exception.Message -notlike 'Mismatched simulation window:*'){throw}
            } elseif($_.Exception.Message -notlike "Route error in $folder/offline.log -- *"){throw}
            $reason=$_.InvocationInfo.Line; $accepted=$false
        }
        if($accepted -ne $accept){throw "Expected accepted=$accept for middle=$middle ($reason) $fixture"}
    } finally {
        foreach($ext in 'csv','log','vram','json'){
            $path="$folder/offline.$ext"
            if(Test-Path -LiteralPath $path){Remove-Item -LiteralPath $path}
        }
        if((Test-Path -LiteralPath $folder) -and !(Get-ChildItem -LiteralPath $folder -Force)){Remove-Item -LiteralPath $folder}
    }
}
Test-PopulationLog 'LogTemp: Display: Ready' $true
Test-PopulationLog 'LogTemp: Display: Ready' $false -finite
Test-PopulationLog 'LogTemp: Display: Finite route terrain=4' $true -finite
foreach($bad in 'LogTemp: Error: save failed','Replay write failed','Fatal error','Ensure condition failed'){
    Test-PopulationLog $bad $false
}
Test-PopulationLog $startup $true
Test-PopulationLog $startup $true 298
Test-PopulationLog $startup $false 299
foreach($bad in 'LogTemp: Error: UE::UnifiedErrorTest::Empty: [Empty error]','LogTemp: Error unknown',
    'LogStreaming: Error: Missing asset','LogTemp: Error: disk full','Replay write failed','Fatal error','Ensure condition failed'){
    Test-PopulationLog "$startup`n$bad" $false
}
Test-PopulationLog ($startup.Replace('[  0]','[  1]')) $false
Test-PopulationLog ($startup.Replace('int -7','int -8')) $false
'PASS population log acceptance and error rejection'
