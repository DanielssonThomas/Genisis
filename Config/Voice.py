"""Single offline utterance. Data is read from a private job file, never a command."""
import os
import random
import re
import sys
import textwrap
from pathlib import Path

import numpy as np
import onnxruntime as ort
from kokoro_onnx import Kokoro

def synthesize(job):
    root = Path(sys.executable).resolve().parent.parent
    voice_id, text = job.read_text(encoding="utf-8-sig").split("\n", 1)
    key = int(voice_id)
    rng = random.Random(key)
    options = ort.SessionOptions()
    options.intra_op_num_threads = 4
    options.inter_op_num_threads = 1
    model = ort.InferenceSession(str(root / "kokoro-v1.0.int8.onnx"), options,
                                 providers=["CPUExecutionProvider"])
    engine = Kokoro.from_session(model, str(root / "voices-v1.0.bin"))
    sex = "f" if key & 32 else "m"
    pool = sorted(v for v in engine.get_voices() if v[0] in "ab" and v[1] == sex)
    slot = key & 31
    lead = pool.pop(slot % len(pool))
    backing = pool.pop((slot // 12 + slot * 5) % len(pool))
    accent = rng.choice(pool)
    weight = .53 + slot * .005
    style = (weight * engine.get_voice_style(lead) +
             (.89 - weight) * engine.get_voice_style(backing) +
             .11 * engine.get_voice_style(accent))
    pace = rng.uniform(.91, 1.12)
    pitch = rng.uniform(.95, 1.06)
    text = re.sub(r"[@{}*_#]", "", text)
    chunks = textwrap.wrap(text, width=220, break_on_hyphens=False)
    parts = []
    for chunk in chunks:
        samples, rate = engine.create(chunk, voice=style, speed=pace, lang="en-gb" if lead[0]=="b" else "en-us")
        assert rate == 24000
        parts.append(samples)
    audio = np.concatenate(parts)
    audio = np.interp(np.arange(0, len(audio), pitch), np.arange(len(audio)), audio)
    import wave, io, winsound
    buffer = io.BytesIO()
    with wave.open(buffer, "wb") as out:
        out.setparams((1, 2, 24000, 0, "NONE", "NONE"))
        out.writeframes((np.clip(audio, -1, 1) * 32767).astype("<i2").tobytes())
    winsound.PlaySound(buffer.getvalue(), winsound.SND_MEMORY)

if __name__ == "__main__":
    synthesize(Path(sys.argv[1]))
