# Black Tide verification

## Black Tide Frontiers v0.8.0

The game includes both five-stop contracts and the full campaign. The engine snapshot uses Riftline SDK 1.2.0. See the [lighting and physics guide](engine/TRANSPORT.md) for the tier controls and the [Frontiers guide](games/black-tide/Agent/Frontiers.md) for flight and contract replays.

### What passed

- The independent SDK and platform suites passed. Both repositories use the same 154 engine files.
- The game self-test logged 137 passes. Both campaign replays reached the final stop. With 0.46 seconds of simulated reaction time, the pilot completed 75 stops in 67.9 simulated minutes. Each added contract passed a five-stop replay. Automated pilots do not establish how long a human playthrough takes.
- Separate physics checks covered taking and throwing a case, shooting glass and a cylinder, retiring collision bodies, off-centre hits, a floating weapon and the foundry press. The flight checks exercised the two jets, handholds, braking and boost.
- D3D12 Low and Ultra lighting checks passed, including the hidden-area mask. In the calibration scenes, zero pixels crossed the mismatch threshold when comparing instanced stereo to separate eye draws and when comparing full-detail visibility to the unculled view.
- The OpenXR simulator submitted 32 stereo frames per run with a tracked controller and a shot. The station and market Ultra sessions recorded 64 inline DXR dispatches apiece, one per eye per frame.

### Radeon 780M timings

Each run used 800 × 880 pixels per eye. Timings cover measured GPU rendering samples. They exclude video encoding, streaming and headset compositing.

| Location | Preset | GPU samples | Median | 95th percentile |
| --- | --- | ---: | ---: | ---: |
| Harrow Foundry | DX12 Low | 29 | 22.65 ms | 38.20 ms |
| Calder Station | DX12 Ultra | 29 | 29.71 ms | 51.62 ms |
| Kite Market | DX11 Low | 20 | 41.09 ms | 61.79 ms |
| Kite Market | DX12 Low | 29 | 36.38 ms | 48.04 ms |
| Kite Market | DX12 Ultra | 29 | 68.33 ms | 87.93 ms |

A 100 Hz display has a 10 ms frame interval. All five medians exceed that interval on this device. These runs did not measure an RTX 5090, Apple Vision Pro, DLSS execution or a physical headset.

### Reference lighting

The [camera manifest](games/black-tide/Agent/reference-views.json) covers the upper city, Kite Market, the wreck, Harrow Foundry and Calder Station. Each view produced a game capture and a PBRT scene. The Falcor process could not load the NVIDIA CUDA driver in WSL. Strict mode reported the failure. Automatic mode used Mitsuba on the CPU for all five reference images at 320 × 180 and 32 samples per pixel. A repeat foundry baseline at 160 × 90 and eight samples gave zero change in the error metric.

The [interactive report](https://github.com/jfbobier/riftline-black-tide/releases/download/v0.8.0/Black-Tide-v0.8.0-Lighting.html) shows the captures and exposure-matched differences. The [reference package](https://github.com/jfbobier/riftline-black-tide/releases/download/v0.8.0/Black-Tide-v0.8.0-Reference-Checks.zip) contains the raw data. These simplified diffuse scenes omit some game geometry, effects and skies. They help locate differences in illumination but cannot establish visual quality on their own.

## Earlier DLSS Quality checks

The [DLSS test guide](engine/DLSS.md) separates input diagnostics from actual Super Resolution. The standalone math test checks two asymmetric projections, subpixel jitter, clip-space reprojection and history resets after a pose jump, section change or resize.

On the Radeon 780M, the OpenXR simulator passed a 32-frame instanced run at Kite Market with the ability scenario and a 32-frame dual-pass run in the wreck. Each used a 533 × 586 diagnostic input and 800 × 880 output per eye. The readback checks sampled depth, HDR color and UV motion for both eyes at startup and frame 23. All samples passed the validity checks. Motion was zero on the initial history reset and present on both eyes by frame 23.

With the runtime absent, the game continued on DX12. With the pinned NVIDIA runtime installed, Streamline verified its plugin signatures and returned no supported adapter on this laptop. That run also completed 32 stereo frames with tracked input. The actual RTX evaluation, headset image quality, VRAM usage and frame times are unverified.

## Frame scheduling and native Direct3D 12

MSVC built the Windows x64 client, native graphics module and standalone engine. The engine test exercises cached shader recovery, nested jobs and failure propagation, shadow invalidation, detail selection, shading rates and resolution control. The game passed 116 checks. Its two automated campaign runs reached stop 75 in 57.62 and 67.83 minutes of simulated time.

* The lighting suite passed 45 checks per run on D3D11, native D3D12 and the D3D11On12 compatibility path. A dedicated assertion checks indirect character rendering. The fixed camera showed zero pixels outside the culling comparison tolerance. The instanced and separate-eye views also matched within tolerance. These comparisons cover specific poses.
* Native D3D12 verified all 20 scans across 75 stops, including 599 near, 516 mid-distance and 1,574 distant placements and 225 skyline cards.
* The OpenXR simulator passed the upper city and Kite Market ability scenarios, separate-eye rendering in the wreck and an explicit bridge run. Each submitted 32 stereo frames with tracked aim, trigger input and no reported Khronos core validation errors or warnings.
* A 136-frame native D3D12 run at Kite Market reused 270 of 272 static shadow layers, recorded 136 late pose updates, 272 indirect world draws, 8,024 indirect character spans and 135 compute-queue weather dispatches. The device supplied 8-pixel shading-rate tiles. Submission counts do not measure the degree of overlap between queues.

### Kite Market GPU timing

The test used an AMD Radeon 780M with driver 32.0.32031.5009 and the OpenXR simulator at 800 × 880 per eye. Each row reports 72 GPU timestamp samples for both eyes together. The tests used stop 28, the Low preset, stereo instancing, a fixed simulation step and no OpenXR validation layer. The reference is an instrumented v0.5.0 build with per-pass timestamps. The current build records the whole render interval. Native D3D12 uses fixed peripheral shading.

| Run | Build | Backend | Internal scale | Median | 95th percentile |
| --- | --- | --- | --- | ---: | ---: |
| 1 | v0.5.0 | D3D11 | 100% | 36.40 ms | 40.77 ms |
| 2 | current | D3D11 | 100% | 29.61 ms | 34.14 ms |
| 3 | current | D3D12 | 100% | 26.33 ms | 31.08 ms |
| 4 | v0.5.0 | D3D11 | 100% | 36.04 ms | 40.71 ms |
| 5 | current | D3D12 | 100% | 28.65 ms | 32.32 ms |
| 6 | current | D3D11 | 100% | 30.01 ms | 32.54 ms |
| 7 | current | D3D12 | 62.5% | 20.90 ms | 24.69 ms |

Fixed-resolution rows cover frames 44–115 of 136. The final row covers frames 320–391 of a separate 400-frame adaptive run. The internal scale reached its lower limit while the runtime's output stayed at 800 × 880. The GPU still exceeded a 10 ms display interval. Rows 1–3 and 4–6 are repeated trials. Each starts with the reference build, then reverses the order of the two current backends in the second trial. In these repeats, median GPU time fell by 17–19% on D3D11 and 21–28% on native D3D12. Timing varies with laptop load, scene and render settings.

For the current client, use the [profiling commands](engine/PERFORMANCE.md#profiling) with `-ValidationLayerDirectory ''` for timings. Run with default validation settings separately for correctness. These tests exclude headset transport and compositor latency. Physical headset performance, comfort and the RTX 5090 at 100 Hz remain unverified.

## Radiance checks on the Radeon 780M

The standalone engine check covers cascade snapping, asymmetric stereo, atmospheric scattering, extraction of rectangular emitters and shader caching. The cache test changes a simulated driver identity, edits an included file, switches stereo variants and truncates an entry. It checks that the next load recompiles and the following load hits.

* The campaign passed 116 checks including two automated 75-stop playthroughs.
* `Riftline.exe --capture --lighting` and the same command with `--low --dx12` each passed 41 checks. These compare fixed poses with and without individual effects. The stereo test renders two asymmetric cameras separately, then with instancing. A synthetic hidden-area mask covers one corner of only the left eye. Both eyes had zero pixels above the tolerance of nine summed RGB code values at 1280 × 720 in both configurations.
* The first D3D11 lighting test on driver 32.0.32031.5009 compiled all 18 shaders in 4744.83 ms. A repeat read 18 cached shaders in 12.77 ms. All 21 BMP files from the two runs matched byte for byte. The times exclude scene loading and GPU resource creation. See [shader cache behavior](engine/RADIANCE.md#shader-cache).
* `--capture --scans --dx12` checked 20 scans at 75 stops, 225 skyline cards and rendered 21 frames. `--capture --lighting --low --dual-pass --no-ggx --no-area --no-weather --no-ao --no-atmosphere --one-shadow` also passed.
* The OpenXR simulator submitted 32 frames per run at 800 × 880 per eye, including firing and the action sequence on stop 28. Six runs passed OpenXR core validation. The last run forced separate eye rendering. These medians cover short runs during probe capture. They include neither a streaming headset nor a 5090.

| Stop | Graphics | Normal median | Low median |
| --- | --- | --- | --- |
| 1 · Upper city | D3D11 | 69.5 ms | 34.3 ms |
| 28 · Market | D3D11 | 104.0 ms | 44.7 ms |
| 51 · Wreck | D3D11On12 | 51.3 ms | 35.9 ms with `-DualPass` |

To reproduce the stereo runs, use the harness commands below with `-Width 800 -Height 880`, then repeat with `-Low`. Select `-DX12` for stop 51. For cache checks, set `RIFTLINE_SHADER_CACHE` to an empty writable directory and run the same lighting command twice. Compare `Shader cache` lines in the two logs.

## Earlier Reflections build

### What ran

These are Windows x64 checks on the laptop's AMD Radeon 780M. Headset comfort, real controller ergonomics, remote streaming latency and actual NVIDIA frame times still need a human headset test. There is no measured 100 Hz claim.

### Reflections and combat motion

* The Windows build passed 116 self-test checks, including both full campaign replays, collision normal selection and clearing impacts on checkpoint restore. The replays reached stop 75 in 57.62 and 67.83 simulated minutes.
* `Riftline.exe --capture --lighting` and `Riftline.exe --capture --lighting --low --dx12` each passed 14 checks. These include six completed cubemaps per scene, moving and static emitters, a rifle recoil pose with under 4 mm of wrist drift, visible changes to weapon reflections, projected decals, local lighting and a synthetic hidden-area triangle. Compare Market with NoProbes, NoClusters and Recoil. Compare Impact and Mask with Clean. The fixture hides the recall symbol to expose the mark.
* `Riftline.exe --capture --scans --dx12` verified scan placement at all 75 stops and rendered 21 desktop images. Capture mode fills all 36 faces immediately. Live play spreads this work over 36 frames and fades each completed cube in. Distant meshes and box projection approximate the scene, so the environment reflected in a weapon can differ from the full-detail view. Reflections exclude moving actors.
* The standalone OpenXR probe passed both graphics paths. The game harness submitted 32 stereo frames per stop at 800 × 880 per eye on stops 1, 28 and 51. Stop 28 exercised the controller actions and stop 51 used D3D11On12. The validation logs showed no warnings or errors. The simulator did not advertise XR_KHR_visibility_mask. A synthetic fixture exercised mask validation and GPU rendering separately. Runtime mask changes still need a supporting headset.
* These runs checked correctness on the integrated Radeon 780M. The short stereo runs recorded median GPU times between 45 and 67 ms while other checks were running and probes were being captured. They do not measure steady-state play on an RTX 5090 or streaming to Vision Pro.

### Scenery and scan conversion

* `Riftline.exe --capture --scans --dx12` validates the 75 checkpoint placement lists and writes 21 BMPs, including market close-ups and a normal gameplay frame. Use an empty working directory for captures. At the starting head position, the 75 lists contained 599 near, 516 middle and 1,574 distant scan instances plus 225 skyline cards. Counts are before frustum culling. A mesh can appear multiple times in a section.
* `python games/black-tide/tools/BakeScans.py /tmp/rift-models --check` checked vertex attributes, indices, dimensions and image files for all 20 models. The sources contain 5,599,918 triangular faces before cropping. One copy of every baked model totals 308,878 / 123,520 / 72,284 triangles across the near / middle / distant lists. These catalog totals are not frame or speed measurements.
* Verified source digests and embedded attribution. Fresh downloads of Cabinet and Boiler, converted by the standalone engine, matched the game's six files byte-for-byte on the same Arch WSL toolchain. Different versions of the unwrap and image libraries may produce different files.
* The engine smoke test covers shared distance thresholds, hysteresis, azimuth choice and silhouette vertex layout. Four towers have eight projected views each. This is a scenery optimization for distant upright objects. It has no effect on AI, collision or the campaign routes.
* The simulator ran `--vr --low --window-test` at 1, 26 and 51 with both virtual controllers, music enabled, and no reported Khronos validation warnings or errors. It rendered 660 × 712 per eye. This checks the OpenXR path on the laptop. It does not establish frame rates at headset resolution.
* For visual review, inspect the market from street level, especially end panels on the scanned produce stands and shadows under the light bars. Some source photos include baked lighting and open backs. The simplified meshes and 45-degree skyline snapshots can show transitions. Distant silhouette cards are for the skyline only.

### Engine and tools

* `build.cmd engine-check` configured the platform independently and passed the engine test. This exercises navigation, physics and parallel animation without loading any game files.
* The adaptive score self-test passed 114 checks. The `--serial --self-test` run passed 113, omitting the worker participation assertion. Both campaign pilots matched the threaded results for time, distance, shots, alarm cuts, losses and final checkpoint. These checks compare behavior. They are not a speed comparison.
* Checks include a Jolt fall and floor impact, retirement of articulated bodies and debris, parallel animation blending, step contact, RVO2 avoidance, a Detour path around cover, loading 48 binaural filters and checking the right-channel response for a source to the right.
* [Forge](games/black-tide/README.md) found no isolated cells or missing Detour approaches in the 75 campaign stops. The three additional contracts passed inspection and scripted completion. The D3D12 desktop capture produced 60 images of these 15 stops.
* Seed 81 with 12 candidates on Dead Current generated the same grid from Windows and Arch WSL. The generated contract survived Blender 5.3.1 build and export under WSL, matched the original text after normalizing line endings and passed a replay after export.

### Campaign and combat

The built-in `--self-test` uses [the campaign pilot](games/black-tide/src/replay.hpp), [combat checks](games/black-tide/src/drive_checks.hpp) and [the training pilot](games/black-tide/tools/PursuitPilot.hpp). Failures terminate with a nonzero exit code. Search for PASS, Replay and Exit in Riftline.log.

| Automated run | Simulated time | Distance | End |
|---|---:|---:|---|
| Immediate response, direct aims | 57.62 min | 6.70 km | All 75 stops |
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
| D3D12 with D3D11On12 | 1280 × 1400 and 3840 × 2160 | Stops 28 and 75, pose, fire, stereo readback and clean shutdown |
| Powers | 1280 × 1400 | Both grips, both stick clicks, vertical right stick, tracked left aim, positive boost height and Reflex time |

The stairs and powers tests select separate input scenarios in the bundled simulator. The ability test verifies action delivery and the initial boost and time change. A scripted controller sequence cannot establish real gesture reliability, alignment, haptics, balance or comfort. Some optional bindings depend on the active controller profile. The simulator is a functional check and its capture timings include local runtime overhead.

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

## Adaptive score

Run `Riftline.exe --self-test` for the music checks alongside the campaign. The suite exercises ten loop boundaries, sustained crossfire, the boss, victory, a lone shot, pause, ducking, Reflex and returning to an interrupted track. Live XAudio2 runs loaded the correct exploration cue at stops 1, 28 and 75. Simulated controller input moved the score to Simulacra, Red and The Fury respectively. The controller takes elapsed time and gameplay state. The music thread streams stereo PCM in 20 ms blocks to XAudio2 and retains each decoder position while its cue is silent. The procedural score remains available if a file fails to load.

Use `Riftline.exe --score-preview` in a scratch working directory for a 108-second mix driven by scripted threat changes. This mode writes `score.f32` as 44.1 kHz interleaved stereo float PCM and records every transition in `Riftline.log`. It uses no audio device. The preview covers three 32-second scenarios and a 12-second resolution. Each scenario introduces a patrol at 8 seconds, incoming fire at 16 and Reflex at 20, then lets the encounter subside. A normal play session has no fixed music timeline.

## Reproduce the OpenXR checks

Run `.\engine\harness\Verify.ps1 -Game -FourK` in the full Windows package. Run `.\engine\harness\Verify.ps1` in the standalone engine package. See [the harness guide](engine/harness/README.md) for per-case commands and diagnostics.

The original simulator retained D3D11 preview resources and D3D12 quad pipeline objects until process detach. On this laptop that caused a crash after the game's normal exit. The shipped simulator releases these resources at teardown. It includes both controller scenarios and defaults to pose commands. The original flat2vrharness checkout was left untouched. The patch files in `tools` document the earlier builds and are unnecessary with this package.

## Gameplay preview

[Showcase.cpp](games/black-tide/tools/Showcase.cpp) records the six lessons at a fixed simulation step of 1/30 second. The pilot moves, aims, fires, uses powers and advances after each passed lesson. The training arena places the targets. The 41.6-second Kinetics preview contains 1,249 frames at 1920 × 1080. Video cadence is independent of real-time performance. The published v0.2.0 video predates the adaptive score. New recordings use the live game's music director offline. See [music attribution](MUSIC-CREDITS.txt) before sharing.

Run [Record-Preview.cmd](tools/Record-Preview.cmd) from an empty working directory with at least 15 GB free, MSVC, the Windows SDK and an FFmpeg build with libx264 and AAC. If FFmpeg is outside the command path, set `RIFT_FFMPEG` to its full path. The script creates a helper, raw RGBA and PCM files, a log and a 1920 × 1080 MP4 at 30 frames per second. Playing and rebuilding the game require no FFmpeg installation.
