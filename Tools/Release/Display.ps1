# Run inside the single heavy-work lock. Exercise the real menu across restarts.
param([Parameter(Mandatory)][ValidatePattern('^[a-zA-Z0-9_-]+$')][string]$Label,
      [string]$Game='', [string]$Engine='',
      [ValidateRange(80,135)][int]$Scale=100)
. "$PSScriptRoot/../Integration/UnrealLog.ps1"
$ErrorActionPreference='Stop'
$root=(Get-Location).Path
if(!(Test-Path -LiteralPath "$root/Genisis.uproject")){throw 'Launch from the project root'}
$source=!$Game
if($source -and !$Engine){$Engine=(& "$PSScriptRoot/../Engine.ps1")}
if($source){$Game="$Engine/Binaries/Win64/UnrealEditor.exe"}
$folder="$root/Saved/Release/$Label"
if(Test-Path -LiteralPath $folder){throw "Choose a fresh label. $folder exists"}
$config=if($source){'WindowsEditor'}else{'Windows'}
$profilePath="$folder/Profile"
$settings="$profilePath/Saved/Config/$config"
New-Item $settings -ItemType Directory | Out-Null
@'
[/Script/Engine.GameUserSettings]
Version=5

[Genisis.Display]
Fidelity=2
Scale=1
Textures=3
Geometry=0
Shadow=1
Horizon=2
RenderPreset=3
EnvironmentEffects=12
'@ | Set-Content -LiteralPath "$settings/GameUserSettings.ini" -Encoding ASCII
foreach($stage in 1..4){
    $log="$folder/run$stage.log"
    $argsList=@('-OfflineLock','-NoVSync','-NoSound','-NoSplash','-NoAnalytics','-unattended','-windowed',
        '-ForceRes','-ResX=1920','-ResY=1080','-DisplayCheck',"-DisplayStage=$stage",
        "-DisplayOutput=`"$folder`"","-UserDir=`"$profilePath`"","-abslog=`"$log`"",
        ('-UIScale='+($Scale/100).ToString([cultureinfo]::InvariantCulture)))
    if($source){$argsList=@("`"$root/Genisis.uproject`"",'-game','-NoLiveCoding')+$argsList}
    $process=Start-Process $Game -ArgumentList $argsList -WindowStyle Hidden -PassThru
    if(!$process.WaitForExit(180000)){
        if(!$process.HasExited){$process.Kill();$process.WaitForExit()}
        throw "Timed out on stage $stage"
    }
    $evidence="$folder/Display$stage.txt"
    if($process.ExitCode -or !(Test-Path -LiteralPath $evidence)){throw "Stage $stage exit $($process.ExitCode), missing receipt"}
    Get-Content -LiteralPath $evidence
    if((Get-Content -LiteralPath $evidence -Tail 1) -ne 'PASS'){throw "Display stage $stage failed"}
    if((Test-Path -LiteralPath $log) -and (Find-UnrealLogError (Get-Content -Raw -LiteralPath $log) -AdditionalPattern 'Failed to compile Material|Failed to find object .*/Game/')){
        throw "Runtime failure in $log"
    }
    Copy-Item -LiteralPath "$settings/GameUserSettings.ini" -Destination "$folder/Profile$stage.ini"
}
Write-Output "PASS $Label, migration, independent controls, four profiles, custom recall, dialogue and restart"
