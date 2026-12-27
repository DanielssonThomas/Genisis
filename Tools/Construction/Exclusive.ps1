param($label,[scriptblock]$job)
$ErrorActionPreference="Stop"
if(!(Test-Path -LiteralPath 'Genisis.uproject')){throw 'Run from the worktree root'}
New-Item -ItemType Directory -Force "$pwd/../Genisis-Coordination",Saved/M4 | Out-Null
$lock="$pwd/../Genisis-Coordination/HeavyWork.lock"
$engine='C:/Program Files/Epic Games/UE_5.7/Engine'
$project="$pwd/Genisis.uproject"
$editor="$engine/Binaries/Win64/UnrealEditor-Cmd.exe"
$blender="$env:LOCALAPPDATA/Programs/Blender Foundation/blender-5.3.1-windows-x64/blender.exe"
while($true){
 try{$stream=[IO.FileStream]::new($lock,'CreateNew','ReadWrite','Read',4096,[IO.FileOptions]::DeleteOnClose);break}
 catch [IO.IOException]{Start-Sleep 5}
}
try{
 $stream.Write([Text.Encoding]::UTF8.GetBytes((@{pid=$PID;start=(Get-Process -Id $PID).StartTime;task=$label;session="M4";root="$pwd"}|ConvertTo-Json)))
 $stream.Flush()
 function Test-Workload {
  $busy=Get-CimInstance Win32_Process | Where-Object { $_.Name -match '^(UnrealEditor(-Cmd)?|Genisis|Blender|UnrealBuildTool|ShaderCompileWorker|cl)\.exe$' }
  if($busy){$busy | Select-Object ProcessId,Name,CommandLine | Out-File -Append Saved/M4/competition.txt}
  return [bool]$busy
 }
 while(Test-Workload){Start-Sleep 6}
 function Build-Editor {
 & "$engine/Build/BatchFiles/Build.bat" GenisisEditor Win64 Development "-Project=$project" -WaitMutex -NoHotReloadFromIDE *> "Saved/M4/$label-build.txt"
 if($LASTEXITCODE){throw "build failed"}
 }
 & $job
}finally{$stream.Dispose()}
