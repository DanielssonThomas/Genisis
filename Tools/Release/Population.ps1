param([ValidateRange(512,1000000)][int]$Calls=9600, [switch]$Quick, [switch]$Regions)
$ErrorActionPreference='Stop'
if($Quick){$Calls=512}
$root=Split-Path (Split-Path $PSScriptRoot)
$vswhere="${env:ProgramFiles(x86)}/Microsoft Visual Studio/Installer/vswhere.exe"
$tools=& $vswhere -latest -products '*' -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath
if(!$tools){throw 'MSVC x64 tools missing'}
Import-Module "$tools/Common7/Tools/Microsoft.VisualStudio.DevShell.dll"
Enter-VsDevShell -VsInstallPath $tools -SkipAutomaticLocation -DevCmdArguments '-arch=x64 -host_arch=x64'
Push-Location $root
try {
    New-Item Intermediate -ItemType Directory -Force | Out-Null
    $report="Intermediate/Population-$Calls.csv"
    cl.exe /nologo /EHsc /std:c++20 /O2 /fp:precise Tools/Release/Population.cpp /Fo:Intermediate/Population.obj /Fe:Intermediate/Population.exe
    if($LASTEXITCODE){throw 'Population compile failed'}
    if($Regions){
        $report="Intermediate/Regions-$Calls.csv"
        & ./Intermediate/Population.exe $Calls $report regions
        if($LASTEXITCODE){throw 'Regional comparison failed. Stop growth.'}
        $miss=Import-Csv $report | Where-Object growth_gate -eq 'hold' | Select-Object -First 1
        if($miss){Write-Warning "Stop growth at $($miss.residents) residents, $($miss.camps) camps, seed $($miss.seed), call window ending $($miss.calls)."}
        Write-Output "Paired timings and checkpoint comparisons in $root/$report"
        return
    }
    & ./Intermediate/Population.exe $Calls $report
    if($LASTEXITCODE){throw 'Population diagnostic failed'}
    $rows=Import-Csv $report
    $highest=$null
    $firstFailure=$null
    foreach($count in 8,30,50,100,200,500){
        $probe=@($rows | Where-Object requested -eq $count)
        if($count -gt 30){
            if($probe.Count -ne 1 -or $probe[0].accepted -ne 30 -or $probe[0].status -ne 'unsupported' -or $probe[0].p50_us){
                throw "Incorrect cap report for $count"
            }
            continue
        }
        foreach($seed in 44,473){
            $trace=@($probe | Where-Object seed -eq $seed)
            $last=0
            foreach($row in $trace){
                if($row.accepted -ne $count -or [int]$row.residents -ne $count -or $row.status -ne 'verified' -or
                   [int]$row.calls -le $last -or [int]$row.delta_s -le 0 -or
                   [int]$row.samples -ne ([int]$row.calls-$last) -or [int]$row.bytes -le 0 -or
                   [double]$row.snapshot_us -le 0 -or [double]$row.restore_us -le 0 -or
                   [double]$row.steps_per_s -le 0 -or [double]$row.p50_us -le 0 -or
                   [double]$row.p95_us -lt [double]$row.p50_us -or [double]$row.p99_us -lt [double]$row.p95_us){
                    throw "Invalid population interval for $seed/$count at $last"
                }
                if(!$firstFailure -and ([double]$row.p95_us -gt 2000 -or [int]$row.ge16667_us -gt 0)){
                    $firstFailure="$count adults, seed $seed, calls $($last+1)-$($row.calls), p95 $($row.p95_us) us, max $($row.max_us) us"
                }
                $last=[int]$row.calls
            }
            if($last -ne $Calls -or [int]$trace[-1].world_s -le 0){throw "Incomplete trace for $seed/$count"}
        }
        if(!$firstFailure){$highest=$count}
    }
    if(!$highest){$highest='none'}
    if(!$firstFailure){$firstFailure='none'}
    Write-Output "Portable timing over $Calls calls per seed. Highest passing roster = $highest. First miss = $firstFailure."
    Write-Output "Portable population results in $root/$report"
} finally {
    Pop-Location
}
