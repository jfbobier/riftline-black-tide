# Riftline · Black Tide

## Original work

The campaign, characters, dialogue, original procedural geometry, vector lettering, synthesis, music patterns, shaders, game and engine code are original work released under the [MIT license](LICENSE). The surface scans and Kenney recordings below are available under the [Creative Commons CC0 1.0 dedication](https://creativecommons.org/publicdomain/zero/1.0/). Thank you to the artists who made them available.

## City edition environments

Mint published each of these 22 models under [CC0 1.0](https://creativecommons.org/publicdomain/zero/1.0/). Each title links to the individual source page. The local GLB links point to the unmodified downloads with embedded textures. The material index is the filename prefix in [assets/city](assets/city). The resolution column gives the edge length in pixels of the converted square maps.

| Index | Model by Mint | Source file | Resolution |
|---:|---|---|---:|
| 0 | [Japanese Ramen Shop](https://mint.gg/free-3d-models/japanese-ramen-shop) | [GLB](assets/city/source/japanese-ramen-shop.glb) | 2048 |
| 1 | [Ramen Shop Interior](https://mint.gg/free-3d-models/ramen-shop-interior) | [GLB](assets/city/source/ramen-shop-interior.glb) | 2048 |
| 2 | [Japanese Convenience Store](https://mint.gg/free-3d-models/japanese-convenience-store) | [GLB](assets/city/source/japanese-convenience-store.glb) | 1536 |
| 3 | [Chinese Restaurant](https://mint.gg/free-3d-models/chinese-restaurant) | [GLB](assets/city/source/chinese-restaurant.glb) | 1536 |
| 4 | [Indonesian Warung Stall](https://mint.gg/free-3d-models/indonesian-warung-stall) | [GLB](assets/city/source/indonesian-warung-stall.glb) | 1536 |
| 5 | [Indian Kirana Grocery Shop](https://mint.gg/free-3d-models/indian-kirana-grocery-shop) | [GLB](assets/city/source/indian-kirana-grocery-shop.glb) | 1536 |
| 6 | [Indian Market Shop Row](https://mint.gg/free-3d-models/indian-market-shop-row) | [GLB](assets/city/source/indian-market-shop-row.glb) | 1024 |
| 7 | [Cyberpunk City Building](https://mint.gg/free-3d-models/cyberpunk-city-building) | [GLB](assets/city/source/cyberpunk-city-building.glb) | 1024 |
| 8 | [Hong Kong Apartment Tower](https://mint.gg/free-3d-models/hong-kong-apartment-tower) | [GLB](assets/city/source/hong-kong-apartment-tower.glb) | 1536 |
| 9 | [Glass Skyscraper Tower](https://mint.gg/free-3d-models/glass-skyscraper-tower) | [GLB](assets/city/source/glass-skyscraper-tower.glb) | 1024 |
| 10 | [Modern Office Skyscraper](https://mint.gg/free-3d-models/modern-office-skyscraper) | [GLB](assets/city/source/modern-office-skyscraper.glb) | 1024 |
| 11 | [Cyberpunk City Block](https://mint.gg/free-3d-models/cyberpunk-city-block) | [GLB](assets/city/source/cyberpunk-city-block.glb) | 1024 |
| 12 | [Cyberpunk Motorcycle](https://mint.gg/free-3d-models/cyberpunk-motorcycle) | [GLB](assets/city/source/cyberpunk-motorcycle.glb) | 1536 |
| 13 | [Sci-Fi Hover Car](https://mint.gg/free-3d-models/sci-fi-hover-car) | [GLB](assets/city/source/sci-fi-hover-car.glb) | 768 |
| 14 | [Outdoor Vending Machine](https://mint.gg/free-3d-models/outdoor-vending-machine) | [GLB](assets/city/source/outdoor-vending-machine.glb) | 1024 |
| 15 | [Street Electrical Box](https://mint.gg/free-3d-models/street-electrical-box) | [GLB](assets/city/source/street-electrical-box.glb) | 1024 |
| 16 | [Outdoor AC Condenser](https://mint.gg/free-3d-models/outdoor-ac-condenser) | [GLB](assets/city/source/outdoor-ac-condenser.glb) | 768 |
| 17 | [Sci-Fi Antenna Dish](https://mint.gg/free-3d-models/sci-fi-antenna-dish) | [GLB](assets/city/source/sci-fi-antenna-dish.glb) | 1024 |
| 18 | [Sci-Fi Cargo Crate](https://mint.gg/free-3d-models/sci-fi-cargo-crate) | [GLB](assets/city/source/sci-fi-cargo-crate.glb) | 1024 |
| 19 | [Sci-Fi Cryo Pod](https://mint.gg/free-3d-models/sci-fi-cryo-pod) | [GLB](assets/city/source/sci-fi-cryo-pod.glb) | 1536 |
| 20 | [Sci-Fi Computer Terminal](https://mint.gg/free-3d-models/sci-fi-computer-terminal) | [GLB](assets/city/source/sci-fi-computer-terminal.glb) | 1024 |
| 21 | [Sci-Fi Airlock Door](https://mint.gg/free-3d-models/sci-fi-airlock-door) | [GLB](assets/city/source/sci-fi-airlock-door.glb) | 1024 |

[BuildCity.py](tools/BuildCity.py) fits the models to world scale, transforms normals, calculates tangents and packs indexed triangles, color, normal, roughness and metallic maps. The converter omits the condenser's secondary transparent grille. [streets.hpp](src/streets.hpp) places and animates the meshes. The shader adds surface variation, emissive regions and weathering. Signs, shop fittings, lighting, rails, infrastructure, hovercar trim and original lettering are part of the game's MIT-licensed work.

### Lighting design references

Epic's explanations of [emissive lighting in Lumen](https://dev.epicgames.com/documentation/en-us/unreal-engine/lumen-global-illumination-and-reflections-in-unreal-engine) and [contact hardening in Virtual Shadow Maps](https://dev.epicgames.com/documentation/en-us/unreal-engine/virtual-shadow-maps-in-unreal-engine) informed the visual goals. Riftline implements its own world-space light grid, projected shadows and distance-dependent shadow filters in C++ and HLSL. The game contains no Unreal Engine code, content or runtime components.

## HD models and animation

The new source models are in [assets/actors/source](assets/actors/source). [Bake.py](tools/Bake.py) converts them to a D3D11 vertex and animation pack plus tangent-space texture sets. The following credits apply to the original files and to the corresponding parts of their adaptations. [CC BY 4.0](https://creativecommons.org/licenses/by/4.0/) materials retain their attribution requirements. The [full license text](assets/actors/source/cc-by.txt) is included.

| Contribution | Artist and source | Terms and changes |
|---|---|---|
| Warden | Mint, [Sci-Fi Energy Blaster Pistol](https://mint.gg/free-3d-models/sci-fi-energy-blaster-pistol) | CC0. Scaled, reoriented and rigged for recoil. Added sights, slide details, gold trim and the infinity readout. |
| Android | Mint, [Robot Soldier](https://mint.gg/free-3d-models/robot-soldier) | CC0. Added skeleton, motion transfer, wrist emitters, recoloring and animated optics. |
| Pilot rig | Mint, [Bipedal Mech Robot](https://mint.gg/free-3d-models/bipedal-mech-robot) | CC0. Adapted into the moving boss assembly, combined with original cockpit, armament and shield locks. |
| Prism | vinish.dev, [Plasma Rifle](https://vinish.dev/free-3d-models/premium-sci-fi-weapons) | CC BY 4.0. Shortened, recolored and re-lit. Adapted the firing clip and added a charge display. |
| RX-8 | nisu, [M4A1 Assault Rifle](https://opengameart.org/content/m4a1-assault-rifle) | CC0. Selected body and sight meshes from the adapted weapon, changed proportions and added moving parts, shroud and rear display. |
| Right glove | DJMaesen, [fps animated smg](https://sketchfab.com/3d-models/fps-animated-smg-ea3dad7478624495a5a46f40127b0579) | CC BY 4.0. Adapted posed right glove and sleeve from the static grip export. Scaled and shortened the cuff. |
| Mercenary | DanlyVostok (1799danly), [Military tactical suit (LowPolyGameReady)](https://sketchfab.com/3d-models/military-tactical-suit-lowpolygameready-ef698ce36b1545a78ce592dd3db4c7ed) | CC BY 4.0. Selected clothing and balaclava meshes, remapped the skeleton, fitted a respirator and helmet, and posed the arms around the RX-8. |
| Combat helmet | Mint, [Military Combat Helmet](https://mint.gg/free-3d-models/military-combat-helmet) | CC0. Fitted to the animated head above a new visor and breathing mask. |
| Motion donor | BAMEN, [FREE Military Soldier RIGGED](https://sketchfab.com/3d-models/free-military-soldier-rigged-e9c56308a67d4a3db62e914fafa4d198) | CC BY 4.0. Used the donor skeleton to transfer motion including a retargeted fall from the supplied death clip. The source GLB also contains clips adapted from the [Quaternius](https://quaternius.com/) Universal Animation Library 1 and 2 Standard sets, CC0. |
| Walking and crouching | Ian Mason, Sebastian Starke and Taku Komura, [100STYLE Dataset](https://zenodo.org/records/8127870) | CC BY 4.0. The donor has extracted, looped and retargeted motions. We resampled forward and lateral steps and adapted the joint trajectories to both enemy types. |

The adapted tactical suit, motion donor, arms and RX-8 source GLBs came from the [3d-fps model directory at revision a8ae6dc](https://github.com/cktang88/3d-fps/tree/a8ae6dc11cb0cd89e75b234fda37de2d0987c499/public/assets/models), including work from [Operation Steel Tide](https://github.com/AetherRadar/operation-steel-tide). See the [3d-fps notice](assets/actors/source/3d-fps-license.txt) and [Operation Steel Tide notice](assets/actors/source/steel-license.txt). The arm export was renamed `hands.glb`. Those projects' MIT notices apply to their respective original contributions. The separately credited source artwork keeps its own license.

## Scanned materials

| Material and source | Creators | File stem |
|---|---|---|
| [Metal Plate 02](https://polyhaven.com/a/metal_plate_02) | Rob Tuytel | `metal_plate_02` |
| [Concrete Wall 008](https://polyhaven.com/a/concrete_wall_008) | Charlotte Baglioni, photography · Dario Barresi, processing | `concrete_wall_008` |
| [Brushed Concrete](https://polyhaven.com/a/brushed_concrete) | Dimitrios Savva, photography · Dario Barresi, processing | `brushed_concrete` |

Poly Haven distributes the [assets under CC0](https://polyhaven.com/license). Each set contains the original 2048 × 2048 diffuse map (`diff_2k`), DirectX normal map (`nor_dx_2k`) and 1024 × 1024 packed ambient occlusion, roughness and metallic channels (`arm_1k`). All nine JPEGs are in [assets](assets). The engine generates mipmaps and applies color, wear, and wetness at render time.

## Sound recordings by Kenney

| Pack | Files from the pack |
|---|---|
| [Impact Sounds 1.0](https://kenney.nl/assets/impact-sounds) · [license](assets/audio/kenney-impact-sounds-license.txt) | `impactMetal_heavy_000`, `impactPlate_light_000` |
| [Sci-Fi Sounds 1.0](https://kenney.nl/assets/sci-fi-sounds) · [license](assets/audio/kenney-sci-fi-sounds-license.txt) | `computerNoise_000`, `explosionCrunch_000`, `forceField_000`, `laserLarge_000`, `laserSmall_000`, `lowFrequency_explosion_000`, `spaceEngine_000`, `spaceEngineLow_000`, `thrusterFire_000` |

The selected Ogg files came from the [GeorgeQLe asset mirror](https://github.com/GeorgeQLe/assets-sfx-combat) and are included in [assets/audio/source](assets/audio/source). The game decodes the original Vorbis files on launch and resamples up to five seconds of each into a mono 44.1 kHz mixing bank. [The mixer](src/audio.hpp) changes pitch and levels, combines effects with synthesized transients, and layers the loops with three musical patterns. The optional radio reader uses an installed Windows speech voice.

## English combat voices

The 59 Ogg clips in [assets/voices](assets/voices) use original English dialogue from [chatter.inc](src/chatter.inc). The sound adaptations are offered under [CC BY 4.0](https://creativecommons.org/licenses/by/4.0/) where applicable. When redistributing them, retain this attribution and mark subsequent changes.

* **Riftline · Black Tide · Overdrive** — synthesized voices, script, direction, radio treatment, synthetic android effects and mixing. The original scripts and processing code are MIT-licensed.
* **Piper en_US-libritts-high** — [voice model, configuration and maintainers](https://huggingface.co/rhasspy/piper-voices/tree/main/en/en_US/libritts/high) and [training notes](https://huggingface.co/rhasspy/piper-voices/blob/main/en/en_US/libritts/high/MODEL_CARD). The speaker IDs are 3, 7, 4, 5, 10 and 20. These generated lines are fictional.
* **LibriTTS** — Heiga Zen, Viet Dang, Rob Clark, Yu Zhang, Ron J. Weiss, Ye Jia, Zhifeng Chen and Yonghui Wu, 2019. [LibriTTS corpus at OpenSLR](https://www.openslr.org/60/), [CC BY 4.0](https://creativecommons.org/licenses/by/4.0/). The voice training corpus and model are external production inputs.

[BakeVoices.py](tools/BakeVoices.py) renders the dialogue on CPU using [Piper](https://github.com/OHF-Voice/piper1-gpl) 1.3.0. It trims silence, alters delivery rate and pitch, applies filtering, modulation, echo, compression and fades, and encodes mono Ogg Vorbis with FFmpeg at quality 4. The game includes the resulting clips. Piper, its voice model and FFmpeg are separate offline tools. See the [CC BY 4.0 license text](assets/actors/source/cc-by.txt).

| External input | SHA-256 |
|---|---|
| en_US-libritts-high.onnx | `9127a559e11603f10b366d1a20ac7426826081dbc521de4c2420c57728d73f0f` |
| en_US-libritts-high.onnx.json | `2efdc6d7f954588b8180132cbd9b8001933fdd00932c92bc92fd0d2028a9eb3d` |

## Software

See the [software notices](THIRD-PARTY.md) for Khronos OpenXR, JsonCpp, stb_vorbis, system components and optional simulator patches.
