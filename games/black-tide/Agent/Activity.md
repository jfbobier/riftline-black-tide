# Background activity

The data lives in [life.hpp](../src/life.hpp). Each simulation step advances witnesses with world time. The render workers read the same state, so Reflex slows movement consistently and a pause holds the scene still. These actors have no health, damage, loot or targeting entries. The game does not use their random samples for combat.

- [Market](../src/places.hpp) replaces selected shop bays with trading counters. [Resident poses](../src/rigs.hpp) sample the same trade phase as the parcel. Perception starts on the street side of the collision rail. An awake hostile must be in range, visible and within the observer's field of view. Walls shorten the audible range. A repeated warning extends shelter time.
- [Service equipment](../src/citylife.hpp) uses its own duty cycle. A rotating double brush runs along the edge of the street. Repair units position their tools, strike an arc and withdraw. Their work continues through a firefight. The station omits street sweeping.
- [Traffic](../src/streets.hpp) shares poses with the running lights, sound cues and nearest moving lamp. The [weather renderer](../../../engine/include/rift/weather.hlsli) and sky share the scene clock. Outdoor rain uses the roof depth map. The enclosed foundry and space scenes have no rain.
- The scene captures cover open, trade, alarm, evacuation, closed and return views. Use a fresh output folder and run the built game with `--capture --life --dx12 --low` for the named BMPs. `--no-activity` provides a comparison. The normal lighting test also checks mask and stereo consistency.

## Record a demonstration

Run from an empty working directory with the game executable on its absolute path. Add `--life-clip` to `--capture --life --dx12 --low` for a 20-second scripted camera pass. It writes 480 uncompressed 1280 × 720 frames (about 1.8 GB) and a stereo 44.1 kHz signed 16-bit audio track. The cameras visit traffic, cleaning, welding, a transaction interrupted by a deliberately placed mercenary, and the station. The audio uses the game's procedural bed and events with stereo panning. For a 24 fps MP4 with FFmpeg, run

```powershell
ffmpeg -framerate 24 -i Life%04d.bmp -f s16le -ar 44100 -ac 2 -i Life.s16le -c:v libx264 -crf 16 -pix_fmt yuv420p -c:a aac -movflags +faststart Life.mp4
```

## Rebuild the resident pack

Normal builds use the checked-in pack. To regenerate, download the rigged versions linked in [residents.json](../assets/actors/residents.json) and check their SHA-256 digests. Name the files `farmer-woman.glb`, `construction-worker.glb` and `hiker.glb`. From the folder containing those inputs, run [BakeResidents.py](../tools/BakeResidents.py) with Python 3, NumPy, Pillow and meshoptimizer. The baker writes the three meshes, six clips per skeleton and 768-pixel material maps to `assets/actors`. Texture slot 12 is reserved by the original rig pack.
