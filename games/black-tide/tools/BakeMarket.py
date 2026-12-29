# SPDX-License-Identifier: MIT
"""Run with the same en_US-libritts-high.onnx and environment as BakeVoices.py."""
import subprocess
import sys
from pathlib import Path

import numpy as np
from piper.voice import PiperVoice, SynthesisConfig

# The stall keeper opens, the buyer answers. The dock worker and courier
# can switch sides at the second stall, so both have purchase and sales lines.
voices = [12, 8, 16]
script = [
    ("Still warm. Want one?", None, "Two for five, love.", None,
     "You want the usual?", None, "Get down!", "You okay over there?", "Back in business."),
    ("Last batch of the day.", "I'll take two.", "Five for the pair.", "Deal. Here you go.",
     "Need another filter?", "Yeah, same as yesterday.", "Take cover!", "They're coming!", "We're open again."),
    ("Fresh off the lift.", "Two, please.", "Five credits for both.", "Keep the change.",
     "Same as last time?", "Yeah. One for the road.", "Move, move!", "Watch out!", "Everybody all right?"),
]
model = PiperVoice.load(sys.argv[1])
out = Path(__file__).resolve().parents[1] / "assets" / "voices" / "market"
out.mkdir(parents=True, exist_ok=True)
for role, lines in enumerate(script):
    for line, text in enumerate(lines):
        if not text:
            continue
        alarm = line in (6, 7)
        cfg = SynthesisConfig(speaker_id=voices[role], length_scale=.83 if alarm else .95,
                              noise_scale=.48, noise_w_scale=.41)
        samples = [s.audio_float_array for s in model.synthesize(text, cfg)]
        x = np.concatenate([np.r_[s, np.zeros(960)] for s in samples])
        keep = np.flatnonzero(np.abs(x) > .009)
        x = x[max(0, keep[0]-640):keep[-1]+1600]
        # Close, unprocessed speech. Let the listener's surroundings colour it at runtime.
        x -= np.convolve(x, np.ones(241)/241, mode="same")
        x = np.tanh(x * min(12, .185 / max(.01, np.sqrt(np.mean(x*x)))))
        t = np.arange(len(x))/model.config.sample_rate
        x *= np.clip(np.minimum(t, t[-1]-t)*110, 0, 1)
        assert .2 < t[-1] < 3, (text, t[-1])
        path = out / f"{role}-{line}.ogg"
        subprocess.run(["ffmpeg", "-loglevel", "error", "-y", "-f", "s16le", "-ar",
                        str(model.config.sample_rate), "-ac", "1", "-i", "pipe:0",
                        "-c:a", "libvorbis", "-q:a", "5", str(path)],
                       input=(x*28500).astype("<i2").tobytes(), check=True)
        print(path.name, round(t[-1], 2), text, flush=True)
