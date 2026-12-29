# ![Black Tide](games/black-tide/brand/black-tide-banner.jpg)

<p align="center">
  <a href="https://github.com/jfbobier/riftline-black-tide/releases/download/v0.10.0/Black-Tide-v0.10.0-Windows-x64.zip"><strong>Download Spatial Audio v0.10.0 for Windows x64</strong></a> ·
  <a href="https://youtu.be/u6DBoWiZygs">Watch gameplay</a> ·
  <a href="#play">Play</a> ·
  <a href="#controls">Controls</a> ·
  <a href="#build-and-modify">Build</a> ·
  <a href="games/black-tide/brand/README.md">Brand kit</a> ·
  <a href="CREDITS.md">Credits</a>
</p>

**A solo bounty hunt for native OpenXR and desktop.** You are Finch. Iron Civic is offering 80,000 credits for Elias Voss, the man who flooded Pier Nine. Hunt him from the upper city through the neon stalls of Kite Market and into an orbital wreck.

Shoot into the wall behind a patrol, step sideways and recall the rounds through their backs. Catch a bolt with your other hand and send it back through a window. Bring a lieutenant in alive for triple the pay.

The three-act campaign has 15 missions and 75 checkpoints. It runs on the custom C++20 Riftline Engine with native OpenXR and a mouse and keyboard mode. The game and engine code use the [MIT license](LICENSE). See the [asset credits](CREDITS.md) and [third-party notices](THIRD-PARTY.md) for the included art, audio and dependencies.

Extract the complete Windows package before starting a launcher. The game's source includes a matching copy of [Riftline Engine](https://github.com/jfbobier/riftline-engine) and its [OpenXR harness](engine/harness/README.md) so you can build offline. If you downloaded the source alone, run `build.cmd` from the repository root.

[Release notes](https://github.com/jfbobier/riftline-black-tide/releases/tag/v0.10.0) · [Validation report](https://github.com/jfbobier/riftline-black-tide/releases/download/v0.10.0/Black-Tide-v0.10.0-Validation.md) · [Frame timings](https://github.com/jfbobier/riftline-black-tide/releases/download/v0.10.0/Black-Tide-v0.10.0-Timings.csv) · [SHA-256 checksums](https://github.com/jfbobier/riftline-black-tide/releases/download/v0.10.0/Black-Tide-v0.10.0-SHA256.txt)

[Agent quickstart](engine/Agent/Start.md) · [Game integration](games/black-tide/Agent/README.md) · [Level authoring](games/black-tide/README.md) · [Engine architecture](engine/README.md) · [OpenXR harness](engine/harness/README.md) · [Checks](TESTING.md) · [Windows icon](games/black-tide/brand/black-tide.ico)

[![Watch Black Tide gameplay on YouTube · Upper city, Kite Market and the wreck](docs/campaign.jpg)](https://youtu.be/u6DBoWiZygs)

[Watch earlier gameplay on YouTube](https://youtu.be/u6DBoWiZygs) · [Download v0.2.0 gameplay MP4](https://github.com/jfbobier/riftline-black-tide/releases/download/v0.2.0/Black-Tide-Kinetics-Gameplay.mp4) · [Riftline Engine](https://github.com/jfbobier/riftline-engine)

## Spatial audio in v0.10.0

The Windows build includes [Riftline SDK 1.4.0](engine/SDK.md#spatial-audio), 24 English market lines and the new Black Tide artwork. [Listen to the 27-second headphone demo](https://github.com/jfbobier/riftline-black-tide/releases/download/v0.10.0/Black-Tide-v0.10.0-Spatial-Audio.ogg), [watch the in-engine video](https://github.com/jfbobier/riftline-black-tide/releases/download/v0.10.0/Black-Tide-v0.10.0-Spatial-Audio.mp4) or [download the brand kit](https://github.com/jfbobier/riftline-black-tide/releases/download/v0.10.0/Black-Tide-v0.10.0-Brand-Kit.zip).

Start **Visit Kite Market - OpenXR.cmd** with stereo headphones. Stop beside a counter and turn your head as a seller and a customer talk. They will interrupt a sale to warn one another and speak again when the shutter opens. Listen for the pitch of a car changing as it crosses the street overhead. Try firing the Warden outside, under a bridge and inside a room. Nearby walls produce early echoes and enclosed spaces keep a longer tail. Harrow Foundry rings longer. Calder Station has no airborne reflections.

See [listening tests and the offline demo](games/black-tide/Agent/Activity.md#spatial-audio) and [voice credits](CREDITS.md#market-dialogue). If another device is already applying headphone virtualization, use `--speakers` to hear equal-power stereo with room effects.

## City Life in v0.9.0

[Download the 20-second in-engine demo](https://github.com/jfbobier/riftline-black-tide/releases/download/v0.9.0/Black-Tide-v0.9.0-City-Life.mp4) or start **Visit Kite Market - OpenXR.cmd** or **Visit Kite Market - Desktop.cmd**. Look for two trading counters in the lower city. Sellers pass packages to customers, react to visible threats and nearby gunfire, close up and return after the lane falls quiet. These civilians are outside the target roster. On the upper streets, listen for air traffic, watch gusts push the rain and follow the maintenance machines. The station has its own repair crews and moving rock fragments beyond the hull.

See [the activity guide](games/black-tide/Agent/Activity.md) for the scene checks, [SDK 1.4.0](engine/SDK.md#background-activity) for the shared routines and [credits](CREDITS.md#market-residents) for the models. Pass `--no-activity` to disable the background cast, service robots, traffic and meteor passes.

## Lighting and physics in v0.8.0

Squeeze the left grip near a cargo case or a cylinder, aim and release to throw it. A fast hit can stun a guard. Shoot glass to clear a firing lane or rupture a cylinder near enemies. Watch the working press in Harrow Foundry. In zero gravity, dropped guns and cargo drift. Directional hits bend a guard's torso and knees, and shots push hanging cloth.

Use `--low` for the laptop. The **RTX Ultra** launchers for the campaign and both contracts request native DX12, ray queries, and a 100 Hz target. They use DLSS Quality if the optional NVIDIA runtime is present and adaptive resolution otherwise. The setting does not guarantee a frame rate. Read [hardware tiers and limitations](engine/TRANSPORT.md#hardware-tiers) and [the asset credits](CREDITS.md#frontiers-models).

Download the [interactive lighting report](https://github.com/jfbobier/riftline-black-tide/releases/download/v0.8.0/Black-Tide-v0.8.0-Lighting.html) or the [reference scenes](https://github.com/jfbobier/riftline-black-tide/releases/download/v0.8.0/Black-Tide-v0.8.0-Reference-Checks.zip) to inspect the two contracts and three campaign locations. The [agent guide](engine/TRANSPORT.md#agent-reference-workflow) explains how to render the [five representative views](games/black-tide/Agent/reference-views.json) and check regressions. Falcor is an offline tool. The game runs without Python and without a separate path tracer.

The graphics and physics changes are original Riftline implementations. [The Forge](https://github.com/ConfettiFX/The-Forge) informed the GPU visibility and reflection passes. [Wicked Engine](https://github.com/turanszkij/WickedEngine) informed probe lighting, layered materials and volumetric scattering. [NVIDIA Falcor](https://github.com/NVIDIAGameWorks/Falcor) informed light selection and supplies the optional offline path tracer. The tool supports [falcorcomp](https://falcorcomp.readthedocs.io/en/stable/src/getting_started/installation.html) as a Falcor distribution and [Mitsuba 3](https://github.com/mitsuba-renderer/mitsuba3) for CPU reference rendering. [Jolt Physics](https://github.com/jrouwe/JoltPhysics) powers rigid bodies, joints and impulses. The material baker uses [meshoptimizer](https://github.com/zeux/meshoptimizer) and [trimesh](https://github.com/mikedh/trimesh). Each external tool retains its own license.

## Frontiers contracts

Frontiers adds two standalone five-stop contracts to the Windows package. Start **Ash Dividend** or **Tidal Lock** with its OpenXR or Desktop launcher in the game folder. Both run separately from the campaign save.

* In **Ash Dividend**, trace Voss' weapons through Harrow Foundry. The crane carries a glowing ladle above the intake. Light from the presses and molten steel changes with each stroke and pour.
* In **Tidal Lock**, find six missing crew on Calder Station. Point a controller and hold **Y** for left thrust or **B** for right thrust. Click the left stick to boost. Grip a yellow rail to stop and pull yourself along it. Squeeze both grips to brake in open space.

| Harrow Foundry | Calder Station |
| --- | --- |
| ![Harrow Foundry with crane and molten steel](docs/ash-dividend.jpg) | ![Calder Station under two moons](docs/tidal-lock.jpg) |

Read the [controls, SDK entry points and test commands](games/black-tide/Agent/Frontiers.md) and [model credits](CREDITS.md#frontiers-models). Riftline's squad AI now shares sightings, investigates noises, tries to flank under covering fire and checks for allies before shooting. [Furkan Baytak's Unreal AI system](https://github.com/FurkanBaytak/Unreal-Engine-5.4-EnemyAI-System) informed the patrol and interruption rules. [Blaž Čerpnjak's Unity opponent](https://github.com/blaz-cerpnjak/intelligent-opponent-shooter-game-unity) informed the investigation and lost-contact states. The implementation is original C++ with no imported assets or code from those projects.

## Riftline SDK and DLSS Quality

Black Tide builds on [Riftline SDK](engine/SDK.md). The [game integration guide](games/black-tide/Agent/README.md) covers controller actions, weapon tuning, live configuration and profiling. Try `rift sdk describe input --json` or `rift test combat.single-press` from the extracted game directory.

[Download the standalone engine and OpenXR harness](https://github.com/jfbobier/riftline-black-tide/releases/download/v0.10.0/Riftline-Engine-SDK-1.4.0.zip)

### Optional DLSS Quality preview

On an RTX GPU, run **Play OpenXR - DLSS Quality.cmd** to try Super Resolution with native Direct3D 12. The launcher offers to download the optional NVIDIA Streamline runtime. Declining starts adaptive DX12. Frame generation stays off. The [setup and RTX testing guide](engine/DLSS.md) explains how to check whether DLSS ran.

## Performance and other launchers

For a high-end PCVR setup, start with **Play OpenXR - Adaptive DX12.cmd**. It requests the runtime's recommended dimensions and adjusts internal resolution to target 100 Hz. The output resolution stays fixed. Change the refresh rate in your OpenXR runtime to match your headset.

The renderer uses GPU visibility tests, meshlet detail selection, cached static shadows and a larger worker pool. Native Direct3D 12 adds asynchronous weather simulation and hardware variable-rate shading where available. Both renderers sample head and aim poses again just before drawing. See the [performance guide](engine/PERFORMANCE.md) and [test results](TESTING.md).

## Radiance v0.5.0

[Earlier Windows build](https://github.com/jfbobier/riftline-black-tide/releases/download/v0.5.0/Black-Tide-Radiance-Windows-x64.zip) · [v0.5.0 release notes](https://github.com/jfbobier/riftline-black-tide/releases/tag/v0.5.0) · [Interactive comparison gallery](https://github.com/jfbobier/riftline-black-tide/releases/download/v0.5.0/Black-Tide-Radiance.html) · [Adaptive music preview](https://github.com/jfbobier/riftline-black-tide/releases/download/v0.3.0/Black-Tide-Adaptive-Score.mp4)

Black Tide now draws rectangular shop lights from the fixtures in each level. Watch for long highlights on the Warden and colored reflections on the mercenaries’ armor. Rain hits the top of bridges and stalls. The upper city gains a scattering sky and softer distance haze, while sparks in the wreck follow its lower gravity.

![Kite Market in the Radiance build](docs/radiance.jpg)

The laptop launcher keeps the new lighting at reduced settings. It uses two shadow layers, smaller probes and fewer horizon samples. On capable GPUs, OpenXR uses instanced stereo for the main scene, reflections and particles. Each eye retains a separate projection, visibility mask and post-processing pass. `--dual-pass` forces separate scene draws.

The first launch compiles shaders into `%LOCALAPPDATA%\Riftline\Shaders`. Later launches check the active graphics driver and shader dependencies and rebuild stale entries automatically. Check `Riftline.log` for shader cache hits and compilation time.

### Rendering credits

Riftline uses the fitted coefficients from [selfshadow/ltc_code](https://github.com/selfshadow/ltc_code) for rectangular lights. Credit goes to Eric Heitz, Jonathan Dupuy, Stephen Hill and David Neubelt for [Real-Time Polygonal-Light Shading with Linearly Transformed Cosines](https://eheitzresearch.wordpress.com/415-2/), ACM Transactions on Graphics (Proceedings of ACM SIGGRAPH 2016) 35(4), 2016.

The other six implementations are original Riftline code informed by [Filament](https://github.com/google/filament) for GGX filtering, [MJP’s Shadows](https://github.com/TheRealMJP/Shadows) for stable cascades, [UnrealEngineSkyAtmosphere](https://github.com/sebh/UnrealEngineSkyAtmosphere) for sky scattering, [Wicked Engine](https://github.com/turanszkij/WickedEngine) for rain and particles, [Intel XeGTAO](https://github.com/GameTechDev/XeGTAO) for horizon integration and [StereoKit](https://github.com/StereoKit/StereoKit) for instanced stereo. See the [implementation notes](engine/RADIANCE.md) and [upstream notices](engine/vendor/radiance).

## Lighting and combat in Reflections

![A mercenary and Finch’s Warden in Kite Market](docs/reflections.jpg)

Start **Visit Kite Market** and turn the Warden under the shop signs. Watch the colored reflections move along the pistol and armor. Fire at a freight container to see the hot rim cool to a chipped mark. Watch a mercenary's head and support hand as the rifle kicks.

Six reflection probes capture the static scenery along each route. They fill over the first 36 frames of live play. A 3D light grid combines the brightest local emitters, bolt trails and impact flashes. The detailed preset blends neighbouring probes and checks the light path through the voxel field. Laptop mode uses smaller probes and four lights per cell. Both modes filter fine material highlights and use the headset's hidden-area mesh when its OpenXR runtime supplies one.

Download the [earlier Reflections gallery](https://github.com/jfbobier/riftline-black-tide/releases/download/v0.4.0/Black-Tide-Reflections.html) and open it locally to compare the lighting, recoil and decals introduced in v0.4.0. For repeatable close-ups and feature comparisons, run `Riftline.exe --capture --lighting` from a separate capture folder.

## Godot credits

Thanks to the [Godot Engine](https://godotengine.org/) contributors, Juan Linietsky and Ariel Manzur for the MIT-licensed rendering, OpenXR and animation references. See [implementation notes and upstream source links](engine/GODOT.md) and the [Godot MIT license](engine/Godot-LICENSE.txt).

## Street Level

![Kite Market in the Windows renderer](docs/kite-market.jpg)

Twenty [credited 3D scans](CREDITS.md#3d-scans) bring different details to each district. For a short tour, run a practice stop with `Riftline.exe --desktop --stop=26` or substitute `--vr --native` for desktop.

* **Spillway 07, stop 1.** Look past the stacked freight to the rusted pump, open switchgear, and the blue shutoff above the service pipes.
* **Kite Market, stops 26–28.** A produce cart, seafood and noodle light symbols, plated salmon, a carved restaurant entrance and a scanned stall run along the wet shopping street. Follow the glowing chevrons into the accessible buildings. The approach displays are scenery.
* **Peregrine, stop 51.** Look inside the service cradles in the broken hull. A cutaway aircraft engine, pressure valves and a marine boiler sit between the ribs.

The street signs use fewer words. Objective prompts, deliberate wayfinding, captions, interactable labels and the pause map remain available. The earlier v0.2.0 release, trailer and contract thumbnails predate this scenery pass.

## Adaptive music

In this build, play the three field contracts to hear how the score changes by district. During a patrol, wait for enemies to spot you. Trade fire, activate Reflex and break contact. The music follows the threat level, darkens in slow motion and backs off for voices. Returning tracks continue from their previous position. The campaign and practice arenas use the same system.

| Act | Exploration | Alert | Combat |
|---|---|---|---|
| Upper city | Intervention | Resonance | Simulacra |
| Lower city | Machina | Neon | Red (no vocals) |
| Wreck | Descent | Nightfall | Monomyth – The Fury |

Aphelion plays on completion. All ten cues are adapted from [Scott Buckley's music](CREDITS.md#adaptive-music) under CC BY 4.0. For videos using this score, include the [track credits](MUSIC-CREDITS.txt) in your description. Use `--procedural-music` to play with the original synthesized score. The earlier v0.2.0 video and release predate these additions.

## Three field contracts

![In-game views of the three contracts](docs/contracts.jpg)

Each of these side missions has five new stops and its own ending. Run the corresponding **Laptop** or **OpenXR** launcher. They leave campaign saves alone.

| Contract | Setting | Opening move |
|---|---|---|
| Dead Current | Upper city pump district | Isolate the grid before the district floods. |
| The Last Fare | Lower city night market | Forge a transit pass and follow the passenger trail. |
| Black Relay | Wreck | Trace the distress signal aboard the ship. |

Try pulling a rifle away from a guard near a staircase. Watch the other mercenaries change lanes and listen for a callout. Defeated enemies fall against the steps, and shots leave physical casings. Navigation and crowd steering use Recast, Detour and RVO2. Animation uses ozz and leg placement. Jolt handles linked bodies and fragments.

To create another mission without compiling, start with [the command-line authoring guide](games/black-tide/README.md). It also explains how to run the tools in WSL.

## Start with the gauntlet

Extract the entire folder. Run **Training - Laptop.cmd** with mouse and keyboard or **Training - OpenXR.cmd** with Touch-style controllers. The six drills take place in Kite Market. They use the campaign combat rules and leave saves alone. Use **Y** or **Q** for the next drill, **A** or **E** to retry. The range loops deliberately. Quit with Esc and use a Play launcher for the campaign.

| Drill | What to try |
|---|---|
| Return Trip | Shoot two Warden rounds past the guard into the wall. Hold right grip or R to see the gold return paths. Move until the lines cross his chest, then let go. |
| Special Delivery | Watch the bolt. Raise your left trigger or right mouse button just before impact. Aim with the left controller or mouse and release to send the shot back. |
| Alive Pays Better | Use left grip or G on Silk to steal the rifle. Get within five metres. Release, wait a beat and pull again while the CUFF sign is up. |
| Short Circuit | Click the right stick or press F. In slow motion, shoot the ARC cell between the androids. |
| Roof Run | Click the left stick or press C at the bridge prompt. Once on the span, look toward a roof and boost again. You can also walk up. |
| Close Account | Point at the android and push the right stick up or press V. Step in as it staggers and strike again. |

**Try this in the campaign.** Lure a patrol toward a GAS tank, put a round in the far wall, then slip sideways. You can recall that round through the tank while aiming your other hand at a rifleman. Disarm him before the crew regroups. Mixed techniques build a score multiplier up to ×8. Change moves within 4.26 seconds to keep it climbing. Repeating a move three times resets the multiplier. Score and bounty credits are separate.

## Cross Kite Market

For a quick run, extract the entire folder. Open **Cross Kite Market - OpenXR.cmd** for native resolution or **Cross Kite Market - Desktop.cmd** for mouse and keyboard. Both start practice at stop 28, Recorder Den. Pull the trigger or click to start. Your campaign save stays untouched.

1. **Read the skyline.** Look for a roof shooter on the left and the upper office window on the right. Both can shoot into the approach. The sills protect a crouching gunner. Catch them when they stand to fire.
2. **Walk under KITE 28.** The barricade ahead directs you right into Block A. Turn back inside the lobby and take the illuminated stairs.
3. **Cross the bridge.** At the top, turn toward the other building. Look down past the parapet at the street you just walked along. A separate flight inside A goes up to an optional observation roof. Retrace your steps to return to the bridge.
4. **Take the roof of Block B.** Go up the stairs on the outside wall and follow the roof toward the rear. Take two flights down, cross the ground floor and leave through the back to recover the recording.

Each of the 15 missions connects five objectives. One section per mission now uses two buildings with a ground floor, an upper gallery and a walkable roof. Street and bridge share the same horizontal coordinates. The two interior floors and roof also overlap. You can walk back and forth until you seal the next checkpoint. Guards can follow you up and down, while posted shooters hold the windows and roofs.

**Follow the gold markers.** The arrow points to your next turn and shows the remaining route distance. Watch for UPSTAIRS or DOWNSTAIRS in the towers and ASCEND or DESCEND elsewhere. Pause with B or P to check the map. White marks your position and facing. Amber stripes mark stairs, teal marks raised floors and grey-green marks ground-floor rooms. The square marks your current destination. In paired buildings the map shows the current level, labelled STREET, SKYBRIDGE or ROOF. Enemy positions stay hidden.

**When the route turns cyan**, walk through the raised shutter and continue forward. The door seals behind you. Your view, movement and weapon carry into the next section as the radio updates. You can still be attacked on the way to the door. The final extraction of each mission leads to a new briefing. Act endings include a choice.

Guards are in place before you arrive. A rifleman can duck behind cargo, peek out, fire and withdraw. Other mercenaries and androids take separate routes around obstacles and try to get behind you. You can slip past enemies. The firing lanes go both ways, so use the stacked cargo, service buildings and partitions as cover. Low barriers stop movement but leave your head exposed.

An optional alarm box sits beside the crossing. Move close and press **A** on the right controller or **E** on desktop to disable it and earn 150 credits. Crossing with the alarm active alerts the yard squad. Disabling it leaves the guards able to spot you, hear nearby shots and warn one another. The red side warnings signal imminent off-axis fire. In the towers, ABOVE or BELOW indicates a difference of more than two metres. Headphone mode uses a bank of 48 directional filters baked offline with Steam Audio. Use `--speakers` for standard panning.

The **Visit Kite Market** launchers still take you to Lantern Loft at stop 27. Use the **Cross Kite Market** launchers for Recorder Den or run either command below.

```powershell
.\Riftline.exe --vr --native --stop=28
.\Riftline.exe --desktop --stop=28
```

## Cast and equipment

The game now draws the cast and weapons with indexed meshes, GPU skinning and tangent-space materials. Watch for a change in the mercenary's stance before a burst, or a raised pair of forearm emitters when an android closes in. Disabled enemies fall and stop taking hits. A pickup can be recovered while the body is falling.

The Warden has a tracked gloved hand, a moving slide, an engraved panel and the infinity sight. The RX-8 cycles as it fires. The Prism has animated coils and muzzle pieces. In VR the glove follows your right aim pose. The left controller aims the gauntlet, redirects captured fire and operates the shield. The hand is posed for holding a weapon and does not use optical finger tracking.

Overdrive reads earlier BLACKTIDE1 saves. To continue an old game, close both games and **copy** the desired `BlackTide-N.sav` into an unused slot in the extracted Overdrive folder. Keep the original. Overdrive writes BLACKTIDE2 saves with upgrade ranks, live and dead warrants and score. Older builds cannot load these new saves. New mechanics start at the next playable encounter. Previous warrants and upgrade choices are not awarded retroactively.

## Play

Extract **the entire folder** to a writable location. Keep the executable, OpenXR loader, `games` and `engine` folders together. The game reads the shader source and materials on launch. The build runs offline.

For Vision Pro, establish your existing PCVR connection first. Select its audio output in Windows. Check that the Windows OpenXR runtime exposes the headset and both tracked controllers, then use **Play OpenXR - Adaptive DX12.cmd** or **Play OpenXR - Native.cmd** for fixed-scale Direct3D 11. The renderer follows the runtime's suggested adapter, per-eye fields of view, predicted poses and resolution. The game uses OpenXR directly. The headset bridge and refresh rate are managed by your runtime.

| Launcher | Rendering |
|---|---|
| Play OpenXR - Comfort.cmd | Reduced dash distance, no jetpack lifts or airborne transfers |
| Play OpenXR - Native.cmd | 100% of the runtime's recommended dimensions, full effects |
| Play OpenXR - Balanced.cmd | Starts at 82% per dimension with adaptive resolution and full effects |
| Play OpenXR - Performance.cmd | Starts at 66% per dimension with adaptive resolution, simpler shadows and wet surfaces |
| Play OpenXR - DX12.cmd | Native Direct3D 12 with fixed resolution |
| Play OpenXR - Adaptive DX12.cmd | Native Direct3D 12 with a 100 Hz target and adaptive resolution |
| Play OpenXR - DLSS Quality.cmd | Experimental NVIDIA Super Resolution with independent eye histories and no Frame Generation |
| Play Desktop - DX12.cmd | Native Direct3D 12 desktop rendering |
| Play Desktop.cmd | Mouse and keyboard, up to 1600 × 900 |
| Play Desktop - Laptop.cmd | Lighter desktop mode, up to 1152 × 648 |

Opening `Riftline.exe` directly tries balanced OpenXR, then desktop if VR initialization fails. The dedicated OpenXR launchers show the error if VR is unavailable. The desktop window mirrors the left eye in VR.

## Controls

| Action | Touch-style OpenXR controllers | Desktop |
|---|---|---|
| Aim | Right hand, blue sight line | Mouse |
| Engage, fire, choose, retry | Right trigger | Left mouse |
| Shield, timed catch, release to redirect | Left trigger | Right mouse |
| Preview Warden paths, release to recall | Right grip | R |
| Pull, disarm, cuff, carry and throw | Left grip | G |
| Reflex time dilation | Click right stick | F |
| Jet boost, hold to hover | Click left stick | C |
| Dash | Right stick down | Shift |
| Melee | Right stick up or short forward jab with right hand | V or middle mouse |
| Choose upgrade during briefing | Y cycles, trigger commits | 1, 2 or 3, click commits |
| Repeat or advance drill | A or Y | E or Q |
| Move relative to head or camera | Left stick | W A S D |
| Turn | Right stick left or right, 30° per tap | Mouse |
| Disable nearby alarm or take highlighted gun | A | E |
| Switch pistol and captured weapon | Y | Q |
| Recenter | X | Space |
| Pause and review briefing | B or keyboard P | P |
| Resume | B or P | P or click |
| Quit | Esc or close the PC window | Esc |

Use a fresh trigger press to engage, choose a panel or retry. Release the right thumbstick between turns. Hold to keep firing in combat. Face forward at startup. The primary profile is `/interaction_profiles/oculus/touch_controller`. The game calibrates your eye height to 1.67 m for seated or standing use. A real metre of head or hand movement covers a metre in the game. Loss of the right aim pose suspends combat. Movement is continuous at up to 2.56 m/s horizontally. Walk onto stairs with the stick. Your view rises or descends smoothly without forced pitch or per-step bob. You can turn physically. If you lean into a solid obstacle, the view goes dark until you step back. The game disallows shooting through cover with the controller. A controller with two sticks is recommended. A basic controller without movement axes will not support traversal.

## Finch's kit

| Weapon | Source | Body / critical damage | Use |
|---|---|---|---|
| Warden W-09 | Finch's permanent sidearm | 3 / 8 | Unlimited ammunition, 0.275 s between shots. Go for heads and drone optics. |
| RX-8 machine gun | Mercenaries | 1 / 3 | Starts at 84 rounds. Hold the trigger to cut down a patrol. |
| Prism laser | Androids and sniper drones | 2 / 3 per tick | Starts at 90 ticks. Track a target for about 4.5 seconds of sustained fire. |

Look toward a floating pickup to select it. Pickups last 19 seconds. Move within about 6 metres with an unobstructed view to recover one. Taking a gun replaces the one in your captured slot. Holstering preserves the rounds, and an empty weapon returns you to the Warden. Spare ammunition travels to the next checkpoint.

Strafe away from warning beams or bring up the shield before incoming fire lands. A bolt intercepted in the first 0.42 seconds restores a little armor and shield energy. Release to recharge. A depleted shield needs 1.45 seconds to recover. Defeating hostiles, securing an objective and reaching a checkpoint also restore armor.

## Fighting like Finch

**Warden recall.** The pistol can keep four live anchors in nearby surfaces for 24 seconds of world time. The newest replaces the oldest. Return paths lead to the current muzzle and stop at solid cover. The gold paths are a preview. On release, a round can hit several enemies and trigger a device. Recall also works while carrying a captured weapon.

**Shield catch.** Raising the shield within 0.215 seconds of impact stores one shot. Release within 3.25 seconds to direct it with your left hand. An early block still protects you. The shield drains while held. A melee strike staggers its target and recovers shield energy. Stick input works without a physical swing.

**Gauntlet.** Point at a guard to steal the rifle, at a dropped weapon to bring it in, or at a drone to pull it into an electric discharge. A second pull can drag an unarmed opponent off balance. Stun, step in, then use the pistol butt to finish. Watch who is nearby before pulling a drone.

| Device | Shoot it or use the gauntlet |
|---|---|
| GAS | Explodes. Shield or get clear before detonation. Hold a pull to carry it and release to throw. |
| ARC | Stuns nearby enemies and deals extra damage to androids. Also throwable. |
| GRID | Cuts lighting and gives Finch thermal vision for eight seconds. |
| LINK | A friendly sentry fires at visible enemies within 14 metres for ten simulation seconds. |

**Reflex.** Activate when at least half charged. The world runs at 15% while you aim, move and fire at full speed. A full initial charge lasts 3.86 seconds. Critical hits, timed blocks, successful returns, captures and melee finishes help refill it. Dash follows your movement input or goes forward if you stand still.

**Jetpack.** Hold boost to hover at the apex. The pack refuels on the ground. On the central approach to any of the 15 bridge crossings, the BRIDGE prompt offers an assisted launch. Look toward a tower at midspan to choose your next landing. If the approach is obstructed, clear it or take the stairs. In the upper city, watch for falling debris. In the market, ride a passing taxi across the gap. Wreck crossings and the last five stops have reduced gravity. These are short traversal sequences with fixed landing areas. The regular route stays open.

**Comfort.** Start with the Comfort launcher for shorter dashes and ground travel. The standard game uses vertical motion without forced camera rotations. Add `--extreme` for faster transfers and longer dashes, or `--comfort` for ground travel in other launchers. Keep clear of furniture and use right stick up for melee when space is limited.

## Dead or alive

These five optional warrants are separate from the contract on Voss. Each lieutenant replaces a member of a crew already on patrol. Taking a target alive pays the full bounty. A kill pays one third. To capture, stun or reduce the target to half health, then use the gauntlet within five metres. A finishing strike on a vulnerable lieutenant also takes them alive.

| Stop | Warrant | Live payout | Watch for |
|---|---|---:|---|
| 7 | Rook | 8,000 | Armored against ordinary hits |
| 28 | Silk | 12,000 | A fast shot from a window |
| 38 | Bishop | 15,000 | An extra scout drone |
| 58 | Mantis | 18,000 | Fast movement |
| 74 | Cain | 25,000 | Two bursts at once |

**Upgrade before you engage.** Beginning with mission 2, choose one improvement at each mission briefing. The trigger commits the highlighted option. Each path has five steps. You can earn 14 upgrades on a fresh run. Fully upgraded paths are skipped. A retry keeps the upgrade.

| Discipline | In order |
|---|---|
| Warden | Fifth round, sixth round, armor penetration on recall, stun on recall, blast at each anchor |
| Gauntlet | Longer pull, wider catch window, extra shield from melee, area stun, electric finisher |
| Reflex | Longer duration, faster charge, weak-point markers, one lethal rescue per encounter, extra time on kills |

## The hunt

| Act | Stops | Route |
|---|---|---|
| I · High Water | 1–25 | Spillway 07, turbine banks, relay gardens, Crown Exchange, cloud terminal |
| II · After Dark | 26–50 | Kite Market, taxi canyon, ice arcade, Last Light clinic, launch arcade |
| III · The Peregrine | 51–75 | Breached hull, memorial deck, broken centrifuge, signal spine, command fracture |

### Places to try

* **Spillway 07, stop 1** has two ways up to the pump controls. The outside flight gives a view back along the crossing.
* **Lantern Loft, stop 27** is inside Kite Market. Go through the pink-lit doors for the interior stair or explore the lateral flight. Cut the alarm near the bridge to delay the call for help.
* **Recorder Den, stop 28** takes you under and across KITE 28, then over the adjacent building. Both roofs overlook the approach.
* **Sky Lane, stop 31** crosses a taxi lane on a pair of high walkways. Use the parapet for cover.
* **Command Bridge, stop 75** leads up through the hull and around an open shaft to the confrontation with Voss.

Choose any practice start with `--stop=N`. Within a mission, the street elements, some cover, transfer passages and final objective bays share geometry. Window displays along the approach remain scenery. Look for doorways in the main building complex. The paired crossings use a shared route with variations in handedness, entrance position, storey height, bridge width, lighting and cover. The other 60 sections use individual single-surface floor plans. Stairs connect the levels in both systems. There is no jumping, climbing over rails, teleportation or backtracking through sealed passages. See [test notes](TESTING.md) for the two simulated campaign times.

The **bold** stops have the paired buildings. To jump to one, use `--stop=2`, `7`, `13`, `17`, `22`, `28`, `32`, `38`, `42`, `47`, `52`, `58`, `64`, `68` or `74`.

| Mission | Stops | Route in playing order |
|---|---|---|
| 01 · Spillway 07 | 1–5 | Intake hall → **Gauge house** → Sluice control → Floodwall → Tug office |
| 02 · Turbine banks | 6–10 | Steam wells → **Runner room** → Pump sixty → Reversal → Blowdown |
| 03 · Relay gardens | 11–15 | Garden relay → Dish array → **Roofline** → Receiver → Director tower |
| 04 · Crown exchange | 16–20 | Trade floor → **Notary** → Filing stacks → Publishing → Courier roof |
| 05 · Cloud terminal | 21–25 | Tram well → **Lift motor** → Decoy platform → Down platform → Lift crown |
| 06 · Kite market | 26–30 | Nori kitchen → Lantern loft → **Recorder den** → School crossing → Dispatcher |
| 07 · Taxi canyon | 31–35 | Sky lane → **Cab rank** → Toll booths → Repeater bridge → Touchdown |
| 08 · Ice arcade | 36–40 | Cold lockers → Freezer → **Namesake** → Cold dock → Collector office |
| 09 · Last light clinic | 41–45 | Oxygen ward → **Triage** → Rescue station → Theatre → Isolation |
| 10 · Launch arcade | 46–50 | Check in → **Launch control** → Fuel gantry → Burn lane → Tower |
| 11 · Peregrine hull | 51–55 | Debris shield → **Hull cut** → Airlock → Breach → Dish cradle |
| 12 · Memorial deck | 56–60 | Crew archive → Black box → **Salvage aisle** → Witness deck → Evidence vault |
| 13 · Broken centrifuge | 61–65 | Couplers → Inner ring → Probe → **Bearing** → Spindle |
| 14 · Signal spine | 66–70 | Dead switch → Command link → **Long bus** → Backup feed → Return path |
| 15 · Command fracture | 71–75 | Flood override → Mine deck → Blast doors → **Honor guard** → Command bridge |

### Objectives

* **Capture** the marked gold zone by standing inside for 2.6 seconds. Killing the patrol is optional.
* **Radio clues** identify a beacon. Read the message and shoot the matching panel from inside the link area.
* **Scanners** need 5.2 seconds of steady aim on the moving cyan core near the terminal. Digit panels need individual shots from left to right in the displayed sequence.
* **Escorts** require shooting red torpedoes before they reach the yellow shuttle. During mine interception, spare the blue supply pods for repairs.
* **Sieges** require destroying three gold fuses along the route. During a duel break both side locks, then fire into the rig.
* **Choices** at the first two act breaks trade a rescue for a delivery contract. A rescue adds 20 maximum armor and one shuttle hull point. Delivery pays 5,000 credits and adds 12 rounds or charge units to future pickups. A final decision determines the ending.

## Saves, practice and audio

Reaching the next checkpoint saves progress, choices, captured weapon and ammunition beside the executable in `BlackTide-1.sav`. On defeat, retry the current stop at full armor and shield. Quit and relaunch to resume the most recent checkpoint. A completed save retains its ending. Choose another slot from 1 to 9 for a new hunt.

The following commands run from the extracted folder in PowerShell. Selecting a stop starts a practice run with the pistol and disables saving.

```powershell
.\Riftline.exe --vr --native --slot=2
.\Riftline.exe --desktop --low --stop=27
.\Riftline.exe --vr --native --stop=51
.\Riftline.exe --desktop --stop=75
```

Briefings appear at mission starts. Pause to review the current objective or clue. The default mix includes positional effects, English callouts and captions, a reactive score and ambience. Listen for flankers, a sniper taking aim, or the last mercenary calling for backup. The crew can react when you take their rifle, disappear above them, catch a shot or recall rounds. Combat speech plays one line at a time. The 59 combat clips and 24 market lines are synthesized in advance and stored as Ogg Vorbis. No model, network connection or FFmpeg process runs while you play.

| Option | Effect |
|---|---|
| `--range` | Six no-save training exercises |
| `--no-barks` | Disable combat lines, their captions and market speech |
| `--no-market-voices` | Silence stall conversations and warnings while keeping combat voices |
| `--no-echo` | Disable room reflections and decay |
| `--speakers` | Pan world sounds in stereo without headphone filters |
| `--no-music` | Mute the musical and ambient beds |
| `--procedural-music` | Use the original synthesized music and ambience |
| `--radio` | Use an installed Windows speech voice for additional briefing narration |
| `--mute` | Disable audio output, keep visual indicators |
| `--stats` | Write local combat totals, ability use and score to Riftline.log at section changes |

## Performance

A 100 Hz display allows 10 ms per frame. Leave room for encoding, transport and composition. The game logs the adapter, runtime, render resolution, median and 95th percentile GPU times in `Riftline.log`. These GPU measurements cover the game's drawing work, including both eyes and the preview when active. End-to-end headset performance needs measurement on your own setup.

If you miss frame time, try Balanced and then Performance. For a custom scale run `.\Riftline.exe --vr --scale=0.75`. Scale ranges from 0.25 to 1.40 per dimension within runtime limits. The default path needs two views and `XR_KHR_D3D11_enable`. With `--dx12` the engine requests `XR_KHR_D3D12_enable` and falls back to D3D11 if that extension is absent. Keep `Riftline12.dll` beside the executable for native Direct3D 12. The compatibility path uses D3D11On12 when the module is missing or `--dx12 --bridge` is requested. Use `--fixed` to disable automatic scaling or `--adaptive --target-hz=90` for a 90 Hz target. The game leaves runtime registration untouched.

## Build and modify

Install the x64 MSVC C++20 toolchain, a Windows 10 or 11 SDK and the Visual Studio C++ CMake tools including Ninja. Close the executable, then run `.\build.cmd`. The script locates the compiler with vswhere or uses an existing x64 Native Tools prompt. The offline build replaces `Riftline.exe` and `Riftline12.dll`. Use `build.cmd engine-check` to build and exercise the engine in isolation. `RIFT_JOBS` sets build concurrency (default 6) and `RIFT_BUILD` sets the build directory. The engine and game are separate CMake targets in one repository.

[Engine sources](engine/) include the OpenXR and Direct3D devices, graphics timing, job scheduler, geometry, navigation, animation, lighting volumes, physics and spatial filters. [Black Tide](games/black-tide/) supplies the game loop, scene renderer, combat, narrative, content and tools. All Python commands below run from the repository root. Python is optional for authoring.

| Source files under the two targets | Responsibility |
|---|---|
| main.cpp, vr.hpp | Win32, launch modes, OpenXR views and input, haptics |
| story.hpp, game.hpp, replay.hpp | Script, combat, checkpoints and campaign tests |
| drive.hpp, abilities.hpp, gear.hpp | Powers, bounty rules, gauntlet, traversal, visual effects |
| range.hpp, drive_checks.hpp, ../tools/PursuitPilot.hpp | Practice arenas, regression tests and scripted player inputs |
| districts.hpp, route.hpp | Section footprints, stair heights, cover, sight tests, navigation graph |
| crossing.hpp, skywalk.hpp | Paired buildings, openings, connected floors, collision and architectural details |
| passage.hpp, interiors.hpp | Architecture, transfer shutters, fixtures and route markers |
| core.hpp, mesh.hpp, foundry.hpp, places.hpp | Math, geometry, lettering, city and wreck |
| cast.hpp, models.hpp | Characters, traffic, weapons and interface |
| render.hpp, materials.hpp, scene.hlsl, timing.hpp | Direct3D 11, scan loading, lighting and GPU timestamps |
| rigs.hpp, ../tools/Bake.py | Skinning, motion transfer, weapon alignment, offline GLB conversion |
| streets.hpp, lightfield.hpp, ../tools/BuildCity.py | Environment meshes, placement, light propagation and GLB conversion |
| audio.hpp, chatter.inc, ../tools/BakeVoices.py | XAudio2 mixer, Ogg playback, reactions, music and offline speech production |

### Editing floor plans

[The crossing table](games/black-tide/src/crossing.hpp) selects 15 stops by their one-based number. The entry bank, bridge centre depth, floor spacing, bridge width, lobby position and cover variant are set per stop. Define openings and solids alongside walkable anchors in `Towers::build`. Rendering in [skywalk.hpp](games/black-tide/src/skywalk.hpp) follows the same dimensions. Positions passed to the walker include height at the feet. A vertical graph link needs a connecting stair. A ray uses the actual floor slabs, sills and treads.

[The route table](games/black-tide/src/districts.hpp) supplies all 75 district names and the base layouts. A crossing overrides the central footprint for its stop. Each string has five or six rows with seven cells per row. Each row spans 4.8 m along the route. A column spans 2.56 m. Spaces separate rows. The first row is nearest the entrance. Use a dot for street, `i` for an interior, `c` for a service counter, `#` for solid structure and `o` for a shaft. The plus sign marks a high deck and `I` is an upper room. Use `^` and `v` for stairs rising or descending along the route, `a` and `b` for interior flights, `>>` or `<<` for a flight rising sideways across two columns. Rebuild and run `Riftline.exe --self-test` after changing a plan.

The renderer prepares the next section's mesh and light field on a worker thread. It uploads both on the rendering thread before the crossing if they are ready. A sealed seven-metre passage overlaps the two sections. The player and tracked poses change local coordinates together in the passage. Save files retain the last checkpoint and inventory. They do not record an exact position in a room.

### Lighting and shadow quality

The two eyes share the same scene, world light grid and light-space shadow maps. At each checkpoint, the game estimates static emitter area and solid coverage in a 52 × 32 × 224 volume. Sixteen propagation steps spread colored energy through adjacent 40 cm cells. Imported fixtures use approximate lighting and occlusion volumes. Nearby surfaces, the cast and the mist sample this grid. This diffuse approximation cannot resolve objects smaller than a cell. At 80 cm spacing, 14 sky rays estimate the dominant incoming direction and visibility. At full quality a seven-sample visibility ray through the blocker field attenuates nearby moving lights. Both eyes use the same volume. This is voxel ray marching. The sun and spotlights still use depth maps.

At full quality, three 1792² shadow maps follow the player with texel-snapped centres. A blocker search controls penumbra width. Two additional 1024² depth maps follow the active market floodlights. Each eye has a half-resolution planar reflection, rain ripples and a roughness-dependent filter. Depth-weighted horizon occlusion and HDR bloom finish the image. The Performance and Laptop presets use two 1024² sun maps, a smaller filter, reduced horizon sampling and simplified reflections. They skip the two market shadow maps.

The light grid can leak around thin walls. Projected shadows and screen-space effects can lose fine details or shimmer at grazing angles. The sky and distant neon windows are artistic approximations. The visual style mixes scanned surfaces with stylized assets and bright combat cues.

### Rebuilding the score

The game ships with stereo Ogg Vorbis loops. To rebuild, use Python 3, NumPy, curl and FFmpeg with libvorbis. From the repository root in WSL, run `python3 games/black-tide/tools/BakeMusic.py /tmp/riftline-masters --download`. Omit `--download` to use cached MP3s. The [source manifest](games/black-tide/assets/music/sources.json) pins the composer's downloads, original file hashes and edit times. The [bake script](games/black-tide/tools/BakeMusic.py) checks each digest, levels the audio, joins each loop across 1.6 seconds, and embeds credits in the Ogg files.

### Rebuilding the voices

The English source lines are in `games/black-tide/src/chatter.inc`. Use Python 3.11 with `piper-tts==1.3.0` and NumPy in a virtual environment. Have FFmpeg with libvorbis on PATH. Download [en_US-libritts-high.onnx and its .onnx.json](https://huggingface.co/rhasspy/piper-voices/tree/main/en/en_US/libritts/high) into the same directory, then pass the ONNX file as the argument to `python games/black-tide/tools/BakeVoices.py`. Use a scratch copy if keeping the shipped recordings. Piper uses stochastic synthesis, so regenerated clips can differ. Recompile after changing the dialogue. Credits, license and model checksums are in [CREDITS.md](CREDITS.md#english-combat-voices).

### Rebuilding the models

The compiled pack and the original GLB files are included. No model conversion is needed to play or to compile the game. To change them, use Python 3 with NumPy and Pillow, then run `python games/black-tide/tools/Bake.py` from the repository root. It reads `games/black-tide/assets/actors/source` and regenerates `models.rig` and twelve pairs of material maps in `games/black-tide/assets/actors`. The script is specific to the included models and skeletons. Use `--geometry-only` to leave the maps untouched. The renderer reads these files on its next launch.

Run `python games/black-tide/tools/BuildCity.py` to rebuild the separate scenery library. It reads the GLBs in `games/black-tide/assets/city/source` and generates `streets.bin` and 22 texture pairs in `games/black-tide/assets/city`. Its catalog lists model dimensions in metres. Keep the order synchronized with the `Kind` enum in `games/black-tide/src/streets.hpp`. The `--geometry-only` option works for this converter too.

The [engine scenery guide](engine/SCANS.md) covers source preparation, equipment and material maps, distance tiers and skyline silhouettes. The game supplies the [20-entry manifest](games/black-tide/assets/scans/manifest.json). Run the following commands from the checkout in WSL using the Python environment described in that guide.

```sh
python games/black-tide/tools/BakeScans.py /tmp/rift-models --check
python games/black-tide/tools/BakeScans.py /tmp/rift-models --download --only Bazaar Produce
python games/black-tide/tools/BuildCity.py --skyline
```

Omit `--only Bazaar Produce` to rebuild every scan. The first command only checks the baked files. Optional source downloads require curl and network access. No download is needed to compile or play. Edit placement in [streets.hpp](games/black-tide/src/streets.hpp) and matching housings in [places.hpp](games/black-tide/src/places.hpp). The converter does not change routes or create collision volumes.

The environments also use [22 CC0 models with source files](CREDITS.md#city-edition-environments). The original game and engine code remain MIT-licensed. The HD art includes CC BY 4.0 material. Keep the creator credits, source links and license notices when sharing builds or derivatives.

See the [MIT game license](LICENSE), [art and animation credits](CREDITS.md), [software notices and OpenXR source](THIRD-PARTY.md), and [tests and remaining limits](TESTING.md).
