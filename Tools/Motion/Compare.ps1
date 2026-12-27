param([Parameter(Mandatory)][string]$Label)
$ErrorActionPreference='Stop'
$capture="$PSScriptRoot/../Lakeside/Capture.ps1"
& $capture -Mode FieldBench -Offscreen -Label "${Label}8"
& $capture -Mode FieldBench -Offscreen -Label "${Label}30" -Population 30 -Tier 2
& $capture -Mode FieldBench -Offscreen -Label "${Label}Aged" -Population 30 -Tier 2 -Mature
& $capture -Mode Bench -Offscreen -Label "${Label}Close" -MotionView 1
& $capture -Mode FieldBench -Offscreen -Label "${Label}Valley" -MotionView 2 -Population 30
& $capture -Mode FieldBench -Offscreen -Label "${Label}Mixed" -MotionView 3 -Population 30 -Tier 2
