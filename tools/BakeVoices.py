# SPDX-License-Identifier: MIT
"""Regenerate the English radio bank. Usage: python BakeVoices.py en_US-libritts-high.onnx"""
import re, sys, subprocess
from pathlib import Path
import numpy as np
from piper.voice import PiperVoice, SynthesisConfig

root = Path(__file__).resolve().parents[1]
voice = PiperVoice.load(sys.argv[1])
roles = [3, 7, 4, 5, 10, 20]
output = root / "assets" / "voices"
output.mkdir(exist_ok=True,parents=True)
lines = (root / "src/chatter.inc").read_text(encoding="utf8")
for name, role, text in re.findall(r'LINE\((\w+), (\d), "([^"]+)"\)', lines):
    role = int(role)
    script = SynthesisConfig(speaker_id=roles[role], length_scale=.918 if role<3 else 1.,
                             noise_scale=.485,noise_w_scale=.38)
    parts = [s.audio_float_array for s in voice.synthesize(text,script)]
    x = np.concatenate([np.r_[p,np.zeros(1330)] for p in parts])
    trim = np.flatnonzero(np.abs(x)>.015)
    x = x[max(0,trim[0]-1102):trim[-1]+2280]
    # Light compression and radio bandwidth. No model runs during gameplay.
    hz = voice.config.sample_rate
    speed = [1.015,.96,1.032,.975,.888,.924][role]
    y = np.interp(np.arange(0,len(x)-1,hz*speed/44100),np.arange(len(x)),x)
    y -= np.convolve(y,np.ones(245)/245,mode="same")*(.92 if role!=3 else .38)
    if role != 3:
        kernel = np.hanning(17)
        y = np.convolve(y,kernel/kernel.sum(),mode="same")
        y += np.roll(y,399)*.093
    t = np.arange(len(y))/44100.
    if role==4:
        y = y*(.74+.37*np.sin(t*236))+.23*np.roll(y,670)
    y = np.tanh(y*min(8,.185/max(.01,np.sqrt(np.mean(y*y)))))
    y *= np.clip(np.minimum(t,t[-1]-t)*120,0,1)
    assert .25 < t[-1] < 7, (name,t[-1])
    subprocess.run(["ffmpeg","-y","-loglevel","error","-f","s16le","-ar","44100","-ac","1",
                    "-i","pipe:0","-c:a","libvorbis","-q:a","4",str(output/(name+".ogg"))],
                   input=(y*26500).astype('<i2').tobytes(),check=True)
    print(name,round(t[-1],2),flush=True)
