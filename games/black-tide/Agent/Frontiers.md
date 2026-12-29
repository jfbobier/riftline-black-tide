# Frontiers contracts

Start **Ash Dividend** or **Tidal Lock** from the game root with the matching OpenXR or Desktop launcher. Each contract has five connected stops. They run as practice sessions, with retries inside the session and no changes to the campaign save. The main menu still starts the campaign.

## Harrow Foundry

[Ash Dividend](../contracts/ash-dividend.rift) follows an arms shipment from the intake scale through the rolling line. The presses, crane, ladle and pouring metal use the same time functions as the local lights. A working stamp near the first stretch of each lane can crush enemies or damage Finch. The distant crane and molten steel are scenery. Use the left grip to take nearby cases or cylinders. Release to throw, shoot cylinders to detonate them or break glass with a shot.

## Calder Station

[Tidal Lock](../contracts/tidal-lock.rift) follows a rescue beacon into a prison ship's shadow. Point a hand along the desired direction and tap its jet. You will coast when you release it. Turn the controller around and fire to slow down, or grab a nearby rail. The horizon stays level. Left-stick walking assist is available throughout. The decks, airlocks and outer flight limits keep you in the mission.

| Action | Quest-style OpenXR | Desktop |
| --- | --- | --- |
| Left and right jets | Y and B, individually or together | Y and B, aimed with the mouse |
| Boost | Click left stick | Shift |
| Stop on a rail or nearby surface | Squeeze that hand near the surface | G or R near the surface |
| Pull yourself along | Hold a grip and move the hand | Use WASD to assist travel |
| Brake in free space | Squeeze both grips | C |
| Fire and shield | Right and left triggers | Left and right mouse |
| Pick up, switch weapon or cut alarm | A | E |
| Reflex | Click right stick | F |
| Pause | Left menu | P |

The left grip can also take a nearby loose prop. Hold to carry, release to throw. Guns continue to drift after a kill. The grip actions replace grapple and recall for this contract. Boost follows active jets, then existing momentum, then the headset direction when stationary. One press gives one impulse. Start with short taps. The optional `--comfort` launch flag reduces thrust, boost and hand-pull speed.

## Build and check

Run from the root of the Black Tide checkout after `build.cmd`. The harness uses its own OpenXR client process. Stop numbers are local to a contract.

```powershell
.\rift.cmd test combat.single-press
.\rift.cmd sdk describe tactics --json
.\rift.cmd sdk describe flight --json
.\rift.cmd sdk describe input --contract=games/black-tide/contracts/tidal-lock.rift --json
.\rift.cmd level validate games/black-tide/contracts/ash-dividend.rift --playtest
.\rift.cmd level validate games/black-tide/contracts/tidal-lock.rift --playtest
.\rift.cmd capture --contract=games/black-tide/contracts/tidal-lock.rift --stop=1 --stereo --dx12 --low
.\rift.cmd test campaign
```

The replay pilot uses walking assist to check the mission route. The separate [flight checks](../src/replay.hpp) drive both controllers through the game input and simulation code. They cover drift, one-shot boost, rail capture, hand pulling, braking, vertical limits, sealed doors and head clearance. The tracking simulator checks stereo submission and firing. Check hand reach, button mapping, tracking loss and sustained comfort on the intended headset.

## Change map

* [Tactics](../../../engine/include/rift/sdk/tactics.hpp) selects activities, records contacts, assigns roles and scores cover. [Squad integration](../src/squad.hpp) samples the team at 5 Hz. Each update runs before movement workers read the snapshot. [Game logic](../src/game.hpp) checks firing lanes, navigates with Detour and the level's corner graph, and applies local RVO2 corrections.
* [Flight](../../../engine/include/rift/sdk/flight.hpp) handles velocity, grips and resolving permitted movement. [Station logic](../src/eva.hpp) supplies nearby surfaces, rail positions and body limits. [Controller bindings](../src/controls.hpp) select the map at launch.
* [Environment models](../src/expansion.hpp), [light placement](../src/render.hpp) and [moon and haze shaders](../src/scene.hlsl) share the FOUNDRY and ORBIT presets in [the contract reader](../src/contract.hpp).
* The game reads the seven .rmesh batches and maps.rmat in [assets/expansion](../assets/expansion/). To rebake, obtain the six original models from [the credits](../../../CREDITS.md#frontiers-models). Use both 1K Poly Haven glTF projects with local buffers, base colours, tangent normals, crane trim and packed occlusion, roughness and metal textures. Use the four Grab3D GLBs. Match the source names in [materials.json](../tools/materials.json) and check original model hashes in [models.json](../assets/expansion/models.json). Follow [the material conversion steps](../../../engine/TRANSPORT.md#model-conversion). The old .btm files and BakeExpansion.py preserve the flat-colour bake for reproducibility.
* [Reference views](reference-views.json) cover three campaign sections and the opening of both contracts. See [the agent workflow](../../../engine/TRANSPORT.md#agent-reference-workflow). Check the reported backend, inspect the worst tiles and preserve a baseline before changing the shaders.
