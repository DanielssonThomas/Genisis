$ErrorActionPreference='Stop'
Push-Location "$PSScriptRoot/../../Saved/Ecology"
try{
    $style="fontfile='C\:/Windows/Fonts/georgia.ttf':fontcolor=white:fontsize=27:x=42:y=h-68:box=1:boxcolor=0x14291c@0.80:boxborderw=12"
    $tour="drawtext=$($style):text='River valley    /    Seed 473    /    Offline play':enable='lt(t,4)'"
    $study="drawtext=$($style):text='Red fox    /    Controlled motion study':enable='lt(t,4)'"
    ffmpeg -y -v error -i Final2Tour.mp4 -i Final2Fox.mp4 -filter_complex "[0:v]$tour[a];[1:v]$study[b];[a][b]concat=n=2:v=1:a=0[v]" -map '[v]' -threads 6 -preset fast -crf 16 -c:v libx264 -pix_fmt yuv420p -movflags +faststart Valley.mp4
    if($LASTEXITCODE){throw 'Film composition failed'}
    $frames=ffprobe -v error -select_streams v:0 -show_entries stream=nb_frames -of csv=p=0 Valley.mp4
    if($frames -ne '4680'){throw "Unexpected film length $frames"}
}finally{Pop-Location}
