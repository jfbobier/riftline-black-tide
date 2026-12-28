# Black Tide · Overdrive · Verification

## What ran

These are Windows x64 checks on the laptop's AMD Radeon 780M. Headset comfort, real controller ergonomics, remote streaming latency and actual NVIDIA frame times still need a human headset test. There is no measured 100 Hz claim.

### Campaign and combat

The built-in `--self-test` uses [the campaign pilot](src/replay.hpp), [combat checks](src/drive_checks.hpp) and [the training pilot](tools/PursuitPilot.hpp). Failures terminate with a nonzero exit code. Search for PASS, Replay and Exit in Riftline.log.

| Automated run | Simulated time | Distance | End |
|---|---:|---:|---|
| Immediate response, direct aims | 57.66 min | 6.70 km | All 75 stops |
| 0.46 s reaction delay, imperfect aim, alarm cuts and pickups | 67.83 min | 6.77 km | All 75 stops |

These runs use game time and scripted choices. They check campaign reachability and pacing. Neither predicts a particular player's completion time, enjoyment or difficulty. The pilots can find a path and read the world state directly.

* Movement checks include cover collision, line of sight, a hidden guard, flankers, alarms and a tracked head or hand entering solid scenery. The suite checks distinct floor plans and routes to objectives and exits. It walks the 15 multi-level crossings, then separately tests street-to-bridge and bridge-to-roof boosts, checking camera clearance and landing height.
* Combat checks include normal and slowed clocks, holding a button without retriggering, return paths blocked by a deck, catch versus sustained block, offhand aim, disarming, jab detection, stun, area damage, carrying and releasing an arc cell, thermal mode, friendly turret fire, dash collision, hover and Comfort mode.
* Campaign checks cover the presence of all five lieutenants, different payouts for capture and death, upgrade choices, Last Chance, checkpoint retry, both endings, loading a previous save and rejecting contradictory bounty outcomes. All six drills run through ordinary input with the same hit and damage calculations as the campaign.
* The executable decodes 59 voice clips and 11 effects via stb_vorbis without opening a sound device during the self-test. It checks speech duration and amplitude and tests deferred lines. Separate window runs initialized XAudio2, the voice bank and ambience. Listening on the actual headset is still required to judge placement and levels.

### OpenXR and rendering

The test runtime is a Windows build of OpenXR Simulator 1.7.1 from the supplied flat2vrharness checkout, with a Touch-style profile and asymmetric fields of view. The Khronos core layer checked 32 stereo submissions per run. The test script rejects validation warnings and errors. Each run reads back both eyes at frames 3 and 23, verifies tracked aim, head direction and firing, and checks shutdown.

| Check | Per-eye buffer | Test action |
|---|---|---|
| Street and market | 3840 × 2160 | Stops 1 and 28, trigger and head motion |
| Market and wreck | 1280 × 1400 | Stops 28 and 75 |
| Two levels of the same crossing | 1280 × 1400 | Underpass at 0 m, bridge at 3.82 m |
| Stairs | 1280 × 1400 | Forward left stick and 30° snap turn, elevation increases |
| Powers | 1280 × 1400 | Both grips, both stick clicks, vertical right stick, tracked left aim, positive boost height and Reflex time |

The last two tests use separate simulator builds with scripted input. The ability test verifies action delivery and the initial boost and time change. A scripted controller sequence cannot establish real gesture reliability, alignment, haptics, balance or comfort. Some optional bindings depend on the active controller profile. The simulator is a functional check and its capture timings include local runtime overhead.

The desktop capture pass produced 121 BMPs, including the six practice exercises, thermal vision, the upgrade screen, level angles, deck comparisons and equipment. The renderer loaded 22 environment meshes and seven character and equipment rigs. A reduced-quality pass runs separately. The image captures and preview use a desktop camera. The soundtrack uses the game's audio banks mixed offline.

## Repeat the checks

From the game folder in PowerShell, put diagnostic files in a separate working folder. Tests and practice starts leave campaign saves untouched.

```powershell
$exe = (Resolve-Path .\Riftline.exe).Path
New-Item -ItemType Directory -Path .\checks -Force | Out-Null
Push-Location .\checks
& $exe --self-test | Out-Null
Get-Content .\Riftline.log
& $exe --capture | Out-Null
Get-Content .\Riftline.log
Pop-Location
```

Each command starts a new log. Use `--capture --low` for 1280 × 720 images with reduced effects. The `--window-test` switch with `--desktop` or `--vr` runs about four seconds. Use `--stop=28` or `--stop=75` to switch scenes.

For the optional simulator, supply a local Windows manifest and, if available, the Khronos SDK's x64 validation layer folder. The test script sets environment variables for its child process only. Each run writes a timestamped subdirectory inside `xr-capture` by default.

```powershell
.\tools\Test-OpenXR.ps1 -Manifest 'C:\path\to\sim.json' -Width 3840 -Height 2160 -Stop 1
.\tools\Test-OpenXR.ps1 -Manifest 'C:\path\to\sim.json' -Stop 28 -Deck underpass -ValidationLayerDirectory 'C:\path\to\x64\bin\api_layers'
.\tools\Test-OpenXR.ps1 -Manifest 'C:\path\to\sim.json' -Stop 28 -Deck skybridge -ValidationLayerDirectory 'C:\path\to\x64\bin\api_layers'
.\tools\Test-OpenXR.ps1 -Manifest 'C:\path\to\sim.json' -Stop 75
```

On this laptop, the unmodified simulator retained D3D11 preview resources until process detach and crashed inside the AMD driver after normal game shutdown. [The teardown patch](tools/simulator-teardown.patch) releases those resources during instance destruction. It was applied to a scratch build at revision 692a66d. The original harness was left untouched. This optional patch is specific to that simulator.

To check stick input, build a separate copy of the simulator with the thumbstick patch and point the script at that build's manifest. Add `-ExpectStickMotion -Stop 27 -StairTest` to the simulator command. Keep the standard simulator for regular checks.

To check the abilities, use a third build with [simulator-abilities.patch](tools/simulator-abilities.patch) in place of the stick patch. Run the same script with `-Stop 28 -ExerciseActions`. Supply the validation folder for the Khronos layer checks. These tests do not register a new system runtime.

## Gameplay preview

[Showcase.cpp](tools/Showcase.cpp) records the six lessons at a fixed simulation step of 1/30 second. The pilot moves, aims, fires, uses powers and advances after each passed lesson. The training arena places the targets. The 41.6-second preview was captured during development. The release moves the style score and some prompts to keep the captions and target markers clear. It also displays all three upgrades at the mission briefing. Video cadence is independent of real-time performance.

Run [Record-Preview.cmd](tools/Record-Preview.cmd) from an empty working directory with at least 15 GB free, MSVC, the Windows SDK and an FFmpeg build with libx264 and AAC. If FFmpeg is outside the command path, set `RIFT_FFMPEG` to its full path. The script creates a helper, raw RGBA and PCM files, a log and a 1920 × 1080 MP4 at 30 frames per second. Playing and rebuilding the game require no FFmpeg installation.
