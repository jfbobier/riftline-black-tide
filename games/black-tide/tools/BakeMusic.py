# SPDX-License-Identifier: MIT
"""Rebuild the credited in-game loops from the official MP3s, offline by default."""
import argparse
import hashlib
import json
from pathlib import Path
import subprocess
import numpy as np

rate = 44100
folder = Path(__file__).resolve().parents[1] / "assets/music"
tracks = json.loads((folder / "sources.json").read_text("utf8"))
license_url = "https://creativecommons.org/licenses/by/4.0/"

def bake(track, cache, download):
    key = track["key"]
    source = cache / (key + ".mp3")
    if download and not source.exists():
        cache.mkdir(parents=True, exist_ok=True)
        subprocess.run(["curl","-fLsS","--retry","2","-H","Accept: audio/mpeg",
                        "-o",str(source),track["url"]],check=True)
    if hashlib.sha256(source.read_bytes()).hexdigest() != track["sha256"]:
        raise ValueError(f"Unexpected source audio for {key}. Check sources.json before replacing the master.")
    ff = ["ffmpeg","-nostdin","-loglevel","error","-threads","1"]
    data = subprocess.check_output(ff + ["-ss", str(track["from"]), "-t",
        str(track["to"]-track["from"]), "-i", str(source), "-vn", "-af",
        "loudnorm=I=-17:TP=-2.5:LRA=9", "-ac","2","-ar",str(rate),"-f","f32le","-"])
    audio = np.frombuffer(data,dtype="<f4").reshape(-1,2)
    if abs(len(audio)/rate - track["to"]+track["from"]) > .15:
        raise ValueError("Short decode of "+key)
    # Join the tail to the beginning offline, so a sample-accurate decoder
    # rewind continues the waveform with no startup fade or silent padding.
    overlap = round(1.6*rate)
    phase = np.linspace(0,np.pi/2,overlap,dtype="f4")[:,None]
    join = np.cos(phase)*audio[-overlap:] + np.sin(phase)*audio[:overlap]
    loop = np.vstack([audio[overlap:-overlap], join])
    loop *= min(1.0,.92/float(np.abs(loop).max()))
    if not np.isfinite(loop).all(): raise ValueError(key)
    tmp = folder/(key+".partial.ogg")
    subprocess.run(ff+["-y","-f","f32le","-ac","2","-ar",str(rate),"-i","-",
        "-map_metadata","-1","-c:a","libvorbis","-q:a","5",
        "-metadata","TITLE="+track["title"]+" (Black Tide game edit)",
        "-metadata","ARTIST=Scott Buckley","-metadata","LICENSE="+license_url,
        "-metadata","SOURCE="+track["page"],str(tmp)],input=loop.tobytes(),check=True)
    tmp.replace(folder/(key+".ogg"))
    print(key, round(len(loop)/rate,2), "s",flush=True)

if __name__ == "__main__":
    cli=argparse.ArgumentParser(description=__doc__)
    cli.add_argument("cache",type=Path,help="Local folder for the MP3s, outside the source tree")
    cli.add_argument("--download",action="store_true",help="Fetch missing masters from the credited artist")
    args=cli.parse_args()
    for item in tracks: bake(item,args.cache,args.download)
