param([Parameter(Mandatory)][ValidateSet('Package','Replay','Gates','SourceGates','Film','After')][string]$Job)
. "$PSScriptRoot/../Integration/UnrealLog.ps1"
$ErrorActionPreference='Stop'
$engine=(& "$PSScriptRoot/../Engine.ps1")
$python="$engine/Binaries/ThirdParty/Python3/3.13/Win64/python.exe"
Push-Location (Resolve-Path "$PSScriptRoot/../..")
try{
    if($Job -eq 'Package'){
        & "$engine/Build/BatchFiles/Build.bat" GenisisEditor Win64 Development "-Project=$pwd/Genisis.uproject" -WaitMutex -NoHotReloadFromIDE
        if($LASTEXITCODE){throw 'build failed'}

        & "$engine/Build/BatchFiles/RunUAT.bat" BuildCookRun "-project=$pwd/Genisis.uproject" -noP4 -platform=Win64 -clientconfig=Development -unattended -utf8output -map=/Game/Maps/Clearing -build -cook -stage -pak -archive "-archivedirectory=$pwd/Saved/Ecology" -NoCompileEditor
        if($LASTEXITCODE){throw 'Package failed'}
    }
    if($Job -eq 'Replay'){
        $game="$pwd/Saved/Ecology/Windows/Genisis/Binaries/Win64/Genisis.exe"
        foreach($t in 0..3){& ./Tools/Ecology/Capture.ps1 -Mode Replay -Tier $t -Game $game}
        foreach($t in 0,2){& ./Tools/Ecology/Capture.ps1 -Mode Detail -Tier $t -Game $game}
        foreach($seed in 731,473,882,97,1907){
            & ./Tools/Lakeside/Capture.ps1 -Mode Atlas -Tier 2 -Seed $seed -Label "Final$seed" -Offscreen -Game $game
        }
        & ./Tools/Lakeside/Capture.ps1 -Mode Zoom -Tier 2 -CampZoom -Offscreen -Label Final -Game $game
    }
    if($Job -in 'Gates','SourceGates'){
        $source=$Job -eq 'SourceGates'
        $label=if($source){'Source'}else{''}
        $game=if($source){"$engine/Binaries/Win64/UnrealEditor.exe"}else{"$pwd/Saved/Ecology/Windows/Genisis/Binaries/Win64/Genisis.exe"}
        foreach($gate in 'Tick','Storage','Inspection'){
            $log="$pwd/Saved/Ecology/$label$gate.log"
            $options=@('-OfflineLock','-windowed','-ResX=1920','-ResY=1080','-ForceRes','-unattended','-NoSound',"-${gate}Check","-abslog=$log")
            if($source){$options=@("$pwd/Genisis.uproject",'-game','-NoLiveCoding','-NoSplash')+$options}
            if($gate -eq 'Tick'){$options+='-CheckpointDelay=250'}
            $proc=Start-Process $game -ArgumentList $options -WindowStyle Hidden -PassThru -Wait
            Select-String 'gate: |PASS|FAIL' $log | Select-Object -Last 4 -ExpandProperty Line
            if($proc.ExitCode -or !(Select-String -Quiet "$gate gate: PASS" $log) -or (Find-UnrealLogError (Get-Content -Raw -LiteralPath $log) -AdditionalPattern 'gate: FAIL')){throw $gate}
        }
        if($source){return}
        foreach($t in 0..3){& ./Tools/Lakeside/Capture.ps1 -Mode Targets -Label "Source$t" -Tier $t -LargeUI:($t -eq 0)}
        foreach($t in 0,3){& ./Tools/Lakeside/Capture.ps1 -Game $game -Mode Targets -Label "Pack$t" -Tier $t -LargeUI:($t -eq 0)}
        & ./Tools/Lakeside/Capture.ps1 -Mode Stills -Tier 2 -Label Source
        & ./Tools/Lakeside/Capture.ps1 -Game $game -Mode Stills -Tier 2 -Label Pack
        foreach($build in 'Source','Pack'){
            $binary=if($build -eq 'Pack'){$game}else{''}
            & ./Tools/Lakeside/Capture.ps1 -Game $binary -Mode Track -Tier 2 -Label $build
        }
    }
    if($Job -eq 'Film'){
        $game="$pwd/Saved/Ecology/Windows/Genisis/Binaries/Win64/Genisis.exe"
        & ./Tools/Ecology/Capture.ps1 -Mode Fox -Game $game
        & ./Tools/Ecology/Capture.ps1 -Mode Tour -Game $game

        & ./Tools/Ecology/Film.ps1
    }
    if($Job -eq 'After'){
        & ./Tools/Ecology/Compare.ps1 After
        & $python Tools/Ecology/Metrics.py
    }
}finally{Pop-Location}
