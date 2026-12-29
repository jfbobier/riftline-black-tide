# Riftline · Black Tide

## Original work

The campaign, characters, dialogue, original procedural geometry, vector lettering, synthesis, music patterns, shaders, game and engine code are original work released under the [MIT license](LICENSE). The surface scans and Kenney recordings below are available under the [Creative Commons CC0 1.0 dedication](https://creativecommons.org/publicdomain/zero/1.0/). Thank you to the artists who made them available.

## Market residents

The three background characters and their walk and run animations come from Grab3D under [CC0 1.0](https://creativecommons.org/publicdomain/zero/1.0/).

| Model | Source |
| --- | --- |
| Produce seller | [Farmer Woman](https://grab3d.com/models/characters/farmer-woman/) |
| Shift worker | [Construction Worker](https://grab3d.com/models/characters/construction-worker/) |
| Customer | [Hiker](https://grab3d.com/models/characters/hiker/) |

The [resident converter](games/black-tide/tools/BakeResidents.py) simplifies each skinned mesh, repacks the surface maps, resamples locomotion and authors breathing, reaching, protective and crouching poses. [Source digests](games/black-tide/assets/actors/residents.json) identify the rigged GLBs. The service robots, work loops, transaction and weather changes and their synthesized sounds are original to Riftline and Black Tide.

## Frontiers models

The artists released these six models under [CC0 1.0](https://creativecommons.org/publicdomain/zero/1.0/).

| Location | Original work | Artist or publisher |
| --- | --- | --- |
| Harrow Foundry | [Overhead Crane](https://polyhaven.com/a/overhead_crane) | Timothy3D, Poly Haven |
| Harrow Foundry | [Drill Press 01](https://polyhaven.com/a/drill_press_01) | Viktor, Poly Haven |
| Calder Station | [ISS](https://grab3d.com/models/sci-fi/iss/) | Grab3D |
| Calder Station | [Space Capsule](https://grab3d.com/models/sci-fi/space-capsule/) | Grab3D |
| Calder Station | [Space Telescope](https://grab3d.com/models/sci-fi/space-telescope/) | Grab3D |
| Calder Station | [Cargo Shuttle](https://grab3d.com/models/sci-fi/cargo-shuttle/) | Grab3D |

[Poly Haven asset license](https://polyhaven.com/license). Each Grab3D source page lists the license. We applied the model transforms, reduced the triangle counts, sampled material colours, assigned Riftline materials and separated the crane's moving winch. The current [Riftline baker](engine/tools/bake_material.py) preserves mapped surfaces and builds three levels of detail per batch from the [manifest](games/black-tide/tools/materials.json). See [the resulting inventory](games/black-tide/assets/expansion/surfaces.json), the [former flat-colour baker](games/black-tide/tools/BakeExpansion.py) and [source digests and triangle counts](games/black-tide/assets/expansion/models.json). The original levels, animated press banks, molten steel, moon shaders and handrails are part of Black Tide.

## 3D scans

The scans below are adaptations of models shared under [CC BY 4.0](https://creativecommons.org/licenses/by/4.0/) or [CC0 1.0](https://creativecommons.org/publicdomain/zero/1.0/). The author of *Supermarket Fruit* also lists [CC BY 3.0](https://creativecommons.org/licenses/by/3.0/) in the description. The original Sketchfab pages and authors are linked individually. The game uses the embedded GLB versions distributed by [Allen Institute for AI via Objaverse](https://huggingface.co/datasets/allenai/objaverse). The [source catalog](games/black-tide/assets/scans/manifest.json) includes the download links, file hashes, licensing and conversion settings.

For Black Tide we cropped bases and backgrounds where needed, resized the meshes, removed fragments, reduced the geometry, rebuilt the UVs, projected color and normal detail and adjusted brightness, roughness and metal response. The game places, lights and sometimes stretches these models to fit physical cover. No creator endorsement is implied. Keep the credits and license links with the game.

| Game ID | Original scan | Credit | Terms |
|---|---|---|---|
| Bazaar | [London Zoo Indian Stall](https://sketchfab.com/3d-models/london-zoo-indian-stall-118fbe3dfaeb45e78250e66fdbcb6406) | [artfletch](https://sketchfab.com/artfletch) | CC BY 4.0 |
| Produce | [Supermarket Fruit](https://sketchfab.com/3d-models/supermarket-fruit-aeeddc5692234bb793460be149e611db) | [SyntaX](https://sketchfab.com/syntaxcg) | CC BY 4.0 |
| Portico | [Restaurant Facade 01](https://sketchfab.com/3d-models/restaurant-facade-01-4720a3d5c9344090936183cb3a273e76) | [joeshu](https://sketchfab.com/joeshu) | CC BY 4.0 |
| Shutters | [A Shop in Friedrichshain, Berlin](https://sketchfab.com/3d-models/a-shop-in-friedrichshain-berlin-db31aa66748d4146b52def68294b86ee) | [Azad Balabanian](https://sketchfab.com/azadbal) | CC BY 4.0 |
| Melons | [Watermelons](https://sketchfab.com/3d-models/watermelons-5adb698e7afa4054bce8faa29418bfa2) | [Keith Ito](https://sketchfab.com/keithito) | CC BY 4.0 |
| Teishoku | [Japanese set meal:日本の定食](https://sketchfab.com/3d-models/japanese-set-meal-d94ba23210b94af2b72124fc6fd62f41) | [kazugoru](https://sketchfab.com/kazugoru) | CC BY 4.0 |
| Refuse | [Trash bags scan](https://sketchfab.com/3d-models/trash-bags-scan-47f19fd492fc4707bf3222c697dcbaca) | [daftvid](https://sketchfab.com/daftvid) | CC BY 4.0 |
| Cabinet | [Electric box scan No. 1](https://sketchfab.com/3d-models/electric-box-scan-no-1-d3782e5dca504e5f8cd9d601e84f6c71) | [3Dystopia](https://sketchfab.com/Dystopia) | CC BY 4.0 |
| Switchgear | [Electric box scan No. 11](https://sketchfab.com/3d-models/electric-box-scan-no-11-253d13523bfc44f8b74563295f22ac78) | [3Dystopia](https://sketchfab.com/Dystopia) | CC BY 4.0 |
| Bypass | [Industrial Valve](https://sketchfab.com/3d-models/industrial-valve-df2d9aaa9d504d00af2ab383b7190f16) | [craggle](https://sketchfab.com/craggle) | CC BY 4.0 |
| Stopcock | [Pipe Wheel 3D scan](https://sketchfab.com/3d-models/pipe-wheel-3d-scan-5b8d5bb5ecdd4d8a80f71eabd4d08249) | [grafi](https://sketchfab.com/zdenkoroman) | CC BY 4.0 |
| Compressor | [Gast vacuum pump 3d scan](https://sketchfab.com/3d-models/gast-vacuum-pump-3d-scan-e0226b665cde4b68a3687f5daed2dafd) | [Seth Hamer](https://sketchfab.com/SethHamer) | CC BY 4.0 |
| Powerplant | [Diesel engine Junkers Jumo-205](https://sketchfab.com/3d-models/diesel-engine-junkers-jumo-205-adafd57701964db3b347b5bfeaa8d168) | [3dhdscan](https://sketchfab.com/3dhdscan) | CC BY 4.0 |
| Extinguisher | [Fire Extinguisher Old Rusty 3D Scan](https://sketchfab.com/3d-models/fire-extinguisher-old-rusty-3d-scan-70a4fdec06c64372ba3a96ae49257ce1) | [grafi](https://sketchfab.com/zdenkoroman) | CC BY 4.0 |
| Blocks | [Construction Pallet - Photoscan (Optimized)](https://sketchfab.com/3d-models/construction-pallet-photoscan-optimized-ee1dc525a33d499bbad75c4e110050cd) | [GameDev Nick  / Coozy](https://sketchfab.com/GameDevNick) | CC BY 4.0 |
| Downpipe | [Pipe scan No. 6](https://sketchfab.com/3d-models/pipe-scan-no-6-03521f8244b649239a9be612966085a5) | [3Dystopia](https://sketchfab.com/Dystopia) | CC BY 4.0 |
| Scree | [RUBBLE PILE - SCAN](https://sketchfab.com/3d-models/rubble-pile-scan-be4004fb62df4f6ab4869e1f7c339867) | [Colin.Greenall](https://sketchfab.com/Colin.Greenall) | CC BY 4.0 |
| Stacker | [Stacker Crate \| Photogrammetry](https://sketchfab.com/3d-models/stacker-crate-photogrammetry-2b051c607f964e0ebb9c872177e4da4d) | [JCodes](https://sketchfab.com/JCodes) | CC BY 4.0 |
| Dispatch | [Pallet+Boxes+Forklift  .::RAWscan::.](https://sketchfab.com/3d-models/palletboxesforklift-rawscan-c2cf485ab7ca42c78807e72d8952cc5a) | [Andrea Spognetta (Spogna)](https://sketchfab.com/spogna) | CC BY 4.0 |
| Boiler | [Boiler from the puffer “VIC 32”](https://sketchfab.com/3d-models/boiler-from-the-puffer-vic-32-884ed11e38054aa48a3db1d9025c881d) | [Scottish Maritime Museum](https://sketchfab.com/ScottishMaritimeMuseum) | CC0 1.0 |

The skyline atlases are eight projected views per building, derived from Mint models 7–10 in the table below.

## City edition environments

Mint published each of these 22 models under [CC0 1.0](https://creativecommons.org/publicdomain/zero/1.0/). Each title links to the individual source page. The local GLB links point to the unmodified downloads with embedded textures. The material index is the filename prefix in [games/black-tide/assets/city](games/black-tide/assets/city). The resolution column gives the edge length in pixels of the converted square maps.

| Index | Model by Mint | Source file | Resolution |
|---:|---|---|---:|
| 0 | [Japanese Ramen Shop](https://mint.gg/free-3d-models/japanese-ramen-shop) | [GLB](games/black-tide/assets/city/source/japanese-ramen-shop.glb) | 2048 |
| 1 | [Ramen Shop Interior](https://mint.gg/free-3d-models/ramen-shop-interior) | [GLB](games/black-tide/assets/city/source/ramen-shop-interior.glb) | 2048 |
| 2 | [Japanese Convenience Store](https://mint.gg/free-3d-models/japanese-convenience-store) | [GLB](games/black-tide/assets/city/source/japanese-convenience-store.glb) | 1536 |
| 3 | [Chinese Restaurant](https://mint.gg/free-3d-models/chinese-restaurant) | [GLB](games/black-tide/assets/city/source/chinese-restaurant.glb) | 1536 |
| 4 | [Indonesian Warung Stall](https://mint.gg/free-3d-models/indonesian-warung-stall) | [GLB](games/black-tide/assets/city/source/indonesian-warung-stall.glb) | 1536 |
| 5 | [Indian Kirana Grocery Shop](https://mint.gg/free-3d-models/indian-kirana-grocery-shop) | [GLB](games/black-tide/assets/city/source/indian-kirana-grocery-shop.glb) | 1536 |
| 6 | [Indian Market Shop Row](https://mint.gg/free-3d-models/indian-market-shop-row) | [GLB](games/black-tide/assets/city/source/indian-market-shop-row.glb) | 1024 |
| 7 | [Cyberpunk City Building](https://mint.gg/free-3d-models/cyberpunk-city-building) | [GLB](games/black-tide/assets/city/source/cyberpunk-city-building.glb) | 1024 |
| 8 | [Hong Kong Apartment Tower](https://mint.gg/free-3d-models/hong-kong-apartment-tower) | [GLB](games/black-tide/assets/city/source/hong-kong-apartment-tower.glb) | 1536 |
| 9 | [Glass Skyscraper Tower](https://mint.gg/free-3d-models/glass-skyscraper-tower) | [GLB](games/black-tide/assets/city/source/glass-skyscraper-tower.glb) | 1024 |
| 10 | [Modern Office Skyscraper](https://mint.gg/free-3d-models/modern-office-skyscraper) | [GLB](games/black-tide/assets/city/source/modern-office-skyscraper.glb) | 1024 |
| 11 | [Cyberpunk City Block](https://mint.gg/free-3d-models/cyberpunk-city-block) | [GLB](games/black-tide/assets/city/source/cyberpunk-city-block.glb) | 1024 |
| 12 | [Cyberpunk Motorcycle](https://mint.gg/free-3d-models/cyberpunk-motorcycle) | [GLB](games/black-tide/assets/city/source/cyberpunk-motorcycle.glb) | 1536 |
| 13 | [Sci-Fi Hover Car](https://mint.gg/free-3d-models/sci-fi-hover-car) | [GLB](games/black-tide/assets/city/source/sci-fi-hover-car.glb) | 768 |
| 14 | [Outdoor Vending Machine](https://mint.gg/free-3d-models/outdoor-vending-machine) | [GLB](games/black-tide/assets/city/source/outdoor-vending-machine.glb) | 1024 |
| 15 | [Street Electrical Box](https://mint.gg/free-3d-models/street-electrical-box) | [GLB](games/black-tide/assets/city/source/street-electrical-box.glb) | 1024 |
| 16 | [Outdoor AC Condenser](https://mint.gg/free-3d-models/outdoor-ac-condenser) | [GLB](games/black-tide/assets/city/source/outdoor-ac-condenser.glb) | 768 |
| 17 | [Sci-Fi Antenna Dish](https://mint.gg/free-3d-models/sci-fi-antenna-dish) | [GLB](games/black-tide/assets/city/source/sci-fi-antenna-dish.glb) | 1024 |
| 18 | [Sci-Fi Cargo Crate](https://mint.gg/free-3d-models/sci-fi-cargo-crate) | [GLB](games/black-tide/assets/city/source/sci-fi-cargo-crate.glb) | 1024 |
| 19 | [Sci-Fi Cryo Pod](https://mint.gg/free-3d-models/sci-fi-cryo-pod) | [GLB](games/black-tide/assets/city/source/sci-fi-cryo-pod.glb) | 1536 |
| 20 | [Sci-Fi Computer Terminal](https://mint.gg/free-3d-models/sci-fi-computer-terminal) | [GLB](games/black-tide/assets/city/source/sci-fi-computer-terminal.glb) | 1024 |
| 21 | [Sci-Fi Airlock Door](https://mint.gg/free-3d-models/sci-fi-airlock-door) | [GLB](games/black-tide/assets/city/source/sci-fi-airlock-door.glb) | 1024 |

[BuildCity.py](games/black-tide/tools/BuildCity.py) fits the models to world scale, transforms normals, calculates tangents and packs indexed triangles, color, normal, roughness and metallic maps. The converter omits the condenser's secondary transparent grille. [streets.hpp](games/black-tide/src/streets.hpp) places and animates the meshes. The shader adds surface variation, emissive regions and weathering. Signs, shop fittings, lighting, rails, infrastructure, hovercar trim and original lettering are part of the game's MIT-licensed work.

### Lighting design references

Epic's explanations of [emissive lighting in Lumen](https://dev.epicgames.com/documentation/en-us/unreal-engine/lumen-global-illumination-and-reflections-in-unreal-engine) and [contact hardening in Virtual Shadow Maps](https://dev.epicgames.com/documentation/en-us/unreal-engine/virtual-shadow-maps-in-unreal-engine) informed the visual goals. Riftline implements its own world-space light grid, projected shadows and distance-dependent shadow filters in C++ and HLSL. The game contains no Unreal Engine code, content or runtime components.

## HD models and animation

The new source models are in [games/black-tide/assets/actors/source](games/black-tide/assets/actors/source). [Bake.py](games/black-tide/tools/Bake.py) converts them to a D3D11 vertex and animation pack plus tangent-space texture sets. The following credits apply to the original files and to the corresponding parts of their adaptations. [CC BY 4.0](https://creativecommons.org/licenses/by/4.0/) materials retain their attribution requirements. The [full license text](games/black-tide/assets/actors/source/cc-by.txt) is included.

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

The adapted tactical suit, motion donor, arms and RX-8 source GLBs came from the [3d-fps model directory at revision a8ae6dc](https://github.com/cktang88/3d-fps/tree/a8ae6dc11cb0cd89e75b234fda37de2d0987c499/public/assets/models), including work from [Operation Steel Tide](https://github.com/AetherRadar/operation-steel-tide). See the [3d-fps notice](games/black-tide/assets/actors/source/3d-fps-license.txt) and [Operation Steel Tide notice](games/black-tide/assets/actors/source/steel-license.txt). The arm export was renamed `hands.glb`. Those projects' MIT notices apply to their respective original contributions. The separately credited source artwork keeps its own license.

## Scanned materials

| Material and source | Creators | File stem |
|---|---|---|
| [Metal Plate 02](https://polyhaven.com/a/metal_plate_02) | Rob Tuytel | `metal_plate_02` |
| [Concrete Wall 008](https://polyhaven.com/a/concrete_wall_008) | Charlotte Baglioni, photography · Dario Barresi, processing | `concrete_wall_008` |
| [Brushed Concrete](https://polyhaven.com/a/brushed_concrete) | Dimitrios Savva, photography · Dario Barresi, processing | `brushed_concrete` |

Poly Haven distributes the [assets under CC0](https://polyhaven.com/license). Each set contains the original 2048 × 2048 diffuse map (`diff_2k`), DirectX normal map (`nor_dx_2k`) and 1024 × 1024 packed ambient occlusion, roughness and metallic channels (`arm_1k`). All nine JPEGs are in [assets](games/black-tide/assets). The engine generates mipmaps and applies color, wear, and wetness at render time.

## Adaptive music

Music by [Scott Buckley](https://www.scottbuckley.com.au/), used under [Creative Commons Attribution 4.0 International](https://creativecommons.org/licenses/by/4.0/). The original tracks retain their license. The Riftline contributors selected excerpts, normalized loudness, joined the loop ends, encoded stereo Ogg Vorbis and synchronized transitions and filtering to the game. These game edits are offered under the same CC BY 4.0 license. The original procedural music remains available.

| Cue | Original recording | Game file |
|---|---|---|
| Upper city / Exploration | [Intervention](https://www.scottbuckley.com.au/library/intervention/) | [intervention.ogg](games/black-tide/assets/music/intervention.ogg) |
| Upper city / Alert | [Resonance](https://www.scottbuckley.com.au/library/resonance/) | [resonance.ogg](games/black-tide/assets/music/resonance.ogg) |
| Upper city / Combat | [Simulacra](https://www.scottbuckley.com.au/library/simulacra/) | [simulacra.ogg](games/black-tide/assets/music/simulacra.ogg) |
| Lower city / Exploration | [Machina](https://www.scottbuckley.com.au/library/machina/) | [machina.ogg](games/black-tide/assets/music/machina.ogg) |
| Lower city / Alert | [Neon](https://www.scottbuckley.com.au/library/neon/) | [neon.ogg](games/black-tide/assets/music/neon.ogg) |
| Lower city / Combat | [Red (No Vocals Alternative Mix)](https://www.scottbuckley.com.au/library/red/) | [red.ogg](games/black-tide/assets/music/red.ogg) |
| Wreck / Exploration | [Descent](https://www.scottbuckley.com.au/library/descent/) | [descent.ogg](games/black-tide/assets/music/descent.ogg) |
| Wreck / Alert | [Nightfall](https://www.scottbuckley.com.au/library/nightfall/) | [nightfall.ogg](games/black-tide/assets/music/nightfall.ogg) |
| Wreck / Combat | [Monomyth – The Fury](https://www.scottbuckley.com.au/library/the-fury/) | [fury.ogg](games/black-tide/assets/music/fury.ogg) |
| Completion | [Aphelion](https://www.scottbuckley.com.au/library/aphelion/) | [aphelion.ogg](games/black-tide/assets/music/aphelion.ogg) |

The [source manifest](games/black-tide/assets/music/sources.json) records each audio master, SHA-256 and edit boundaries. Keep the [music credits](MUSIC-CREDITS.txt) with the game. For a YouTube video that includes the score, copy the relevant credits into the description. See [the composer's usage guidance](https://www.scottbuckley.com.au/library/using-this-music/).

## Sound recordings by Kenney

| Pack | Files from the pack |
|---|---|
| [Impact Sounds 1.0](https://kenney.nl/assets/impact-sounds) · [license](games/black-tide/assets/audio/kenney-impact-sounds-license.txt) | `impactMetal_heavy_000`, `impactPlate_light_000` |
| [Sci-Fi Sounds 1.0](https://kenney.nl/assets/sci-fi-sounds) · [license](games/black-tide/assets/audio/kenney-sci-fi-sounds-license.txt) | `computerNoise_000`, `explosionCrunch_000`, `forceField_000`, `laserLarge_000`, `laserSmall_000`, `lowFrequency_explosion_000`, `spaceEngine_000`, `spaceEngineLow_000`, `thrusterFire_000` |

The selected Ogg files came from the [GeorgeQLe asset mirror](https://github.com/GeorgeQLe/assets-sfx-combat) and are included in [games/black-tide/assets/audio/source](games/black-tide/assets/audio/source). The game decodes the original Vorbis files on launch and resamples up to five seconds of each into a mono 44.1 kHz mixing bank. [The mixer](games/black-tide/src/audio.hpp) changes pitch and levels, combines effects with synthesized transients, and layers the loops with three musical patterns. The optional radio reader uses an installed Windows speech voice.

## Market dialogue

[BakeMarket.py](games/black-tide/tools/BakeMarket.py) contains the original English lines and produces 24 mono Vorbis clips with Piper 1.3.0 and the [en_US-libritts-high voice model](https://huggingface.co/rhasspy/piper-voices/tree/main/en/en_US/libritts/high). The speakers use IDs 12, 8 and 16. The baker trims silence, adjusts pacing and dynamics, and leaves directional filtering and room reflections to the game. The [LibriTTS dataset credits, license, model hashes and production dependencies](#english-combat-voices) below also apply to this bank. The existing Steam Audio and CIPIC filter credits apply to the runtime spatializer.

## English combat voices

The 59 Ogg clips in [games/black-tide/assets/voices](games/black-tide/assets/voices) use original English dialogue from [chatter.inc](games/black-tide/src/chatter.inc). The sound adaptations are offered under [CC BY 4.0](https://creativecommons.org/licenses/by/4.0/) where applicable. When redistributing them, retain this attribution and mark subsequent changes.

* **Riftline · Black Tide · Overdrive** — synthesized voices, script, direction, radio treatment, synthetic android effects and mixing. The original scripts and processing code are MIT-licensed.
* **Piper en_US-libritts-high** — [voice model, configuration and maintainers](https://huggingface.co/rhasspy/piper-voices/tree/main/en/en_US/libritts/high) and [training notes](https://huggingface.co/rhasspy/piper-voices/blob/main/en/en_US/libritts/high/MODEL_CARD). The speaker IDs are 3, 7, 4, 5, 10 and 20. These generated lines are fictional.
* **LibriTTS** — Heiga Zen, Viet Dang, Rob Clark, Yu Zhang, Ron J. Weiss, Ye Jia, Zhifeng Chen and Yonghui Wu, 2019. [LibriTTS corpus at OpenSLR](https://www.openslr.org/60/), [CC BY 4.0](https://creativecommons.org/licenses/by/4.0/). The voice training corpus and model are external production inputs.

[BakeVoices.py](games/black-tide/tools/BakeVoices.py) renders the dialogue on CPU using [Piper](https://github.com/OHF-Voice/piper1-gpl) 1.3.0. It trims silence, alters delivery rate and pitch, applies filtering, modulation, echo, compression and fades, and encodes mono Ogg Vorbis with FFmpeg at quality 4. The game includes the resulting clips. Piper, its voice model and FFmpeg are separate offline tools. See the [CC BY 4.0 license text](games/black-tide/assets/actors/source/cc-by.txt).

| External input | SHA-256 |
|---|---|
| en_US-libritts-high.onnx | `9127a559e11603f10b366d1a20ac7426826081dbc521de4c2420c57728d73f0f` |
| en_US-libritts-high.onnx.json | `2efdc6d7f954588b8180132cbd9b8001933fdd00932c92bc92fd0d2028a9eb3d` |

## Software

See the [software notices](THIRD-PARTY.md) for Khronos OpenXR, JsonCpp, stb_vorbis, system components and optional simulator patches.
## Headphone responses

The [directional bank](games/black-tide/assets/audio/spatial.ir) was produced with [Steam Audio 4.8.1](https://github.com/ValveSoftware/steam-audio/releases/tag/v4.8.1) using the default HRTF, derived from the CIPIC HRTF database. Copyright (c) 2001 The Regents of the University of California. All Rights Reserved. Keep [the full notice](games/black-tide/assets/audio/CIPIC-LICENSE.txt) with the filters. [BakeHrtf.cpp](engine/tools/BakeHrtf.cpp) selects 48 directions and normalizes, truncates and fades the stereo responses.

To regenerate, set `STEAMAUDIO` to the unpacked SDK directory containing `include` and `lib`. From the repository root in an x64 MSVC command prompt, run

```bat
cl /nologo /std:c++20 /O2 /EHsc /MT /I"%STEAMAUDIO%\include" engine\tools\BakeHrtf.cpp "%STEAMAUDIO%\lib\windows-x64\phonon.lib"
set "PATH=%STEAMAUDIO%\lib\windows-x64;%PATH%"
BakeHrtf.exe games\black-tide\assets\audio\spatial.ir
```
