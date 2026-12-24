param([ValidateSet("before","after")][string]$Name="after", [string]$Engine="C:/Program Files/Epic Games/UE_5.7/Engine")
$ErrorActionPreference='Stop'
$root=Split-Path $PSScriptRoot
$dir="$root/Saved/Routes"
$arguments="-OpenTraceFile=`"$dir/$Name.utrace`" -unattended -autoquit -noui -nullrhi -abslog=`"$dir/$Name-insights.log`" -ExecOnAnalysisCompleteCmd=`"TimingInsights.ExportTimerStatistics $dir/$Name-timers.csv -startTime=5 -endTime=25`""
$process=Start-Process "$Engine/Binaries/Win64/UnrealInsights.exe" -WindowStyle Hidden -ArgumentList $arguments -Wait -PassThru
if ($process.ExitCode) {throw 'Failed to analyze trace'}
Import-Csv "$dir/$Name-timers.csv" | Where-Object { $_.Name -match '^(CampStep|CampVisuals|ShadowDepths|TemporalSuperResolution.*|BasePass|PostProcessing)$' } |
    Select-Object Name,Count,Incl,I.Avg,I.Max
