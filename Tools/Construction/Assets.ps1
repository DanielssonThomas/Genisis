param([switch]$Reimport)
if(!$Reimport){
 & $blender -b --factory-startup --python-exit-code 1 --python "$pwd/Art/Architecture/Workshop.py" *> "Saved/M4/$label-art.txt"
 if($LASTEXITCODE){throw 'Blender failed'}
}
$log="$pwd/Saved/M4/$label-import.log"
& $editor $project -run=pythonscript "-script=$pwd/Tools/Construction/Import.py" '-ini:Engine:[ConsoleVariables]:Interchange.FeatureFlags.Import.FBX=False' -unattended -NoSound -NoSplash -NoLiveCoding -NullRHI "-abslog=$log" *> "Saved/M4/$label-import.txt"
if($LASTEXITCODE -or !(Select-String 'M4 verified' $log -Quiet)){throw "Import failed in $log"}
