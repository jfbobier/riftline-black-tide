# Black Tide SDK integration

Use [the engine API](../../../engine/Agent/API.json) for common types. Run `rift sdk describe input --json` in the game root for the bindings compiled into the client. The [test recipes](../../../engine/Agent/Recipes/checks.md) include simulation, lighting, OpenXR, tuning and capture commands.

See [City Life](Activity.md) for market residents, service robots, traffic, weather and capture commands. [Frontiers](Frontiers.md) covers the foundry, station, Zero-G controls and squad coordination.

| Task | Start here |
| --- | --- |
| Change a Quest binding or a Finch action | [controls.hpp](../src/controls.hpp) |
| Change weapon rate, flash, pulse, walking speed or Reflex time scale | [arsenal.ini](../config/arsenal.ini) |
| Change NPC intent, steering or combat | [game.hpp](../src/game.hpp) and [abilities.hpp](../src/abilities.hpp) |
| Update a mission layout | [contracts](../contracts/) and [inspection](../src/inspect.hpp) |
| Tune civilian reactions or maintenance routes | [life.hpp](../src/life.hpp) and [citylife.hpp](../src/citylife.hpp) |
| Update animation or the drawn weapon | [rigs.hpp](../src/rigs.hpp) and [models.hpp](../src/models.hpp) |
| Change reload or test behavior | [agent.hpp](../src/agent.hpp) |
| Change rendering, stereo or a backend | [render.hpp](../src/render.hpp) and [main.cpp](../src/main.cpp) |

## Edit while playing

From the game root, create a temporary live override and launch a practice session.

```powershell
Set-Content -Path .\live.ini -Encoding ascii -Value 'ai.steerHz=12.5','r.targetHz=100'
.\Riftline.exe --desktop --low --stop=28 --live=live.ini --watch --report
```

Edit the file in another process. Try `ai.distantHz=3` to reduce planning frequency beyond 18 metres or `r.ao=false` to inspect ambient occlusion. The preset lives in [default.ini](../config/default.ini). A local `rift.user.ini` beside the executable supplies persistent overrides. Use `--config=path` for another user file and `--set=r.targetHz=90` for a command-line override. Each setting has a [change policy](../../../engine/Agent/CVars.md).

`--watch` monitors settings and the arsenal. `--live=path` enables the same watcher and applies the live file last. `--arsenal=path` selects a complete alternative weapon file. Intervals are 0.02 to 2 seconds, flashes 0 to 0.2 seconds and haptic pulses 0 to 1. Walking speed is 0.2 to 6 metres per second and Reflex uses a 0.01 to 1 world-time multiplier. All 11 fields are required. Changes apply together before the next frame after two stable readings. A bad edit preserves the previous values. Check Riftline.log for the reason and Capabilities.json for effective settings. Replacing an asset can stall a frame. Use `--watch-assets` during development to reload the three sets of diffuse, normal and ARM maps in [materials.hpp](../src/materials.hpp). Mesh and shader changes still require a restart.

## Reproduce a build

Run `build.cmd engine-check`, `build.cmd` and `engine\tools\Verify-SDK.ps1` from the game root. The game keeps a full offline engine snapshot. [The lock](../../../engine.lock.json) records the base commit plus exact Git blob IDs including unpublished engine changes. After updating both trees, run the following in WSL from their shared parent directory.

```sh
python3 Riftline-Engine/engine/tools/lock_snapshot.py Riftline-Engine Riftline-Black-Tide-Overdrive
```

The helper compares both trees before writing the lock. CI rebuilds the SDK, checks generated files and the bundled tree, compares serial and parallel input tests and runs the campaign. Run hardware checks locally. On an NVIDIA target, inspect the runtime's effective upscaler and the actual stereo evaluation result.
