# A real-time stress check on the reference PC, separate from the portable suite.
param([Parameter(Mandatory)][string]$Label,[string]$Game='',
      [string]$Engine='C:/Program Files/Epic Games/UE_5.7/Engine')
$ErrorActionPreference='Stop'
& "$PSScriptRoot/Capture.ps1" -Label $Label -Game $Game -Engine $Engine -PaceDialogue -Scene Town -Rate 25 -Seconds 30
$stream=Import-Csv -LiteralPath "Saved/Release/$Label/frames.csv"
$base=@($stream | Where-Object phase -eq 'base')
$end=$stream[-1]
if($base.Count -ne 1 -or $base[0].roofs -ne '30' -or $base[0].calls -ne '0' -or
   $end.requests -ne '0' -or !($stream | Where-Object talking -eq '1' | Select-Object -First 1)){
    throw 'Expected a full offline settlement and a natural conversation'
}
$duration=[double]$end.wall_s-[double]$base[0].wall_s
$steps=([int]$end.calls-[int]$base[0].calls)/$duration
$world=([int]$end.world_s-[int]$base[0].world_s)/$duration
Write-Output ("25x, {0:F3} steps/s, {1:F3} advancing world seconds/s" -f $steps,$world)
if($steps -lt 24.5 -or $steps -gt 25.5 -or $world -gt $steps -or $world -le 0){
    throw 'Outside 2% of the requested step rate during fast dialogue. Inspect the independent wall and world clocks.'
}
