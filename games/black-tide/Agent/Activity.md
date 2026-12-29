# Background activity

The data lives in [life.hpp](../src/life.hpp). Each simulation step advances witnesses with world time. The render workers read the same state, so Reflex slows movement consistently and a pause holds the scene still. These actors have no health, damage, loot or targeting entries. The game does not use their random samples for combat.

- [Market](../src/places.hpp) replaces selected shop bays with trading counters. [Resident poses](../src/rigs.hpp) sample the same trade phase as the parcel. Perception starts on the street side of the collision rail. An awake hostile must be in range, visible and within the observer's field of view. Walls shorten the audible range. A repeated warning extends shelter time.
- [Service equipment](../src/citylife.hpp) uses its own duty cycle. A rotating double brush runs along the edge of the street. Repair units position their tools, strike an arc and withdraw. Their work continues through a firefight. The station omits street sweeping.
- [Traffic](../src/streets.hpp) shares poses with the running lights, sound cues and nearest moving lamp. The [weather renderer](../../../engine/include/rift/weather.hlsli) and sky share the scene clock. Outdoor rain uses the roof depth map. The enclosed foundry and space scenes have no rain.
- The scene captures cover open, trade, alarm, evacuation, closed and return views. Use a fresh output folder and run the built game with `--capture --life --dx12 --low` for the named BMPs. `--no-activity` provides a comparison. The normal lighting test also checks mask and stereo consistency.

## Record a demonstration

Run from an empty working directory with the game executable on its absolute path. Add `--life-clip` to `--capture --life --dx12 --low` for a 20-second scripted camera pass. It writes 480 uncompressed 1280 × 720 frames (about 1.8 GB) and a stereo 44.1 kHz signed 16-bit audio track. The cameras visit traffic, cleaning, welding, a transaction interrupted by a deliberately placed mercenary, and the station. The audio uses the game's procedural bed and spatial mixer. The dialogue is enabled for the trade and evacuation shot. For a 24 fps MP4 with FFmpeg, run

```powershell
ffmpeg -framerate 24 -i Life%04d.bmp -f s16le -ar 44100 -ac 2 -i Life.s16le -c:v libx264 -crf 16 -pix_fmt yuv420p -c:a aac -movflags +faststart Life.mp4
```

## Spatial audio

[Soundscape](../src/soundscape.hpp) maps the listener, moving cars, trading partners, tools and weapon events into [Riftline scenes](../../../engine/SDK.md#spatial-audio). The audio worker consumes immutable mono clips. Civilian dialogue yields to combat callouts. Conversation timing and voice choice use no combat randomness. The ambient dialogue is in English and has no subtitles.

Run `Riftline.exe --audio-preview` in a scratch directory to render a 27-second stereo comparison without an audio device or GPU. Use headphones with any additional spatial processing off. The vehicle crosses overhead at 0–4 s, market trading and evacuation run at 4–18 s, and the same two shots repeat on an open street at 18 s, indoors at 21 s and in the foundry at 24 s. Add `--speakers` for a stereo panning comparison.

```powershell
ffmpeg -f s16le -ar 44100 -ac 2 -i Acoustics.s16le -c:a libvorbis -q:a 7 Acoustics.ogg
```

`--self-test` runs the shorter device-free checks. They compare left and right power during a pass, stall dialogue, alarms, gunshot decay, vacuum and muting. To rebuild the market bank, use the environment and model documented for [the combat recordings](../../../CREDITS.md#english-combat-voices). Run `python games/black-tide/tools/BakeMarket.py en_US-libritts-high.onnx`. The small Vorbis files ship with the game.

## Rebuild the resident pack

Normal builds use the checked-in pack. To regenerate, download the rigged versions linked in [residents.json](../assets/actors/residents.json) and check their SHA-256 digests. Name the files `farmer-woman.glb`, `construction-worker.glb` and `hiker.glb`. From the folder containing those inputs, run [BakeResidents.py](../tools/BakeResidents.py) with Python 3, NumPy, Pillow and meshoptimizer. The baker writes the three meshes, six clips per skeleton and 768-pixel material maps to `assets/actors`. Texture slot 12 is reserved by the original rig pack.
