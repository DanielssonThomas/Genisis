"""Stream verified, uncompressed viewport samples to the local encoder."""
import subprocess,sys
from pathlib import Path
src=Path(sys.argv[1])
cmd='ffmpeg -v error -y -f rawvideo -pixel_format bgra -video_size 1280x720 -framerate 30 -i - -c:v libx264 -preset fast -crf 15 -pix_fmt yuv420p -movflags +faststart'
with subprocess.Popen(cmd.split()+[str(src)+'.mp4'],stdin=subprocess.PIPE) as encoder:
    for frame in range(int(sys.argv[2])):
        encoder.stdin.write((src/f'{frame:04d}.bgra').read_bytes())
    encoder.stdin.close()
    assert encoder.wait()==0
