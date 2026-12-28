# Third-party software

See [CREDITS.md](CREDITS.md) for the source models and animation, original sound packs, surface textures, CC BY 4.0 attribution and CC0 dedications.

Riftline's game and engine source, HLSL, original geometry, procedural materials, type, audio synthesis and launch scripts are under the [MIT license](LICENSE). The Windows executable was compiled with MSVC and the Windows SDK. The following components have their own terms.

## Khronos OpenXR SDK 1.1.53

The unmodified Windows x64 loader DLL, import library and three interface headers are from the [official release](https://github.com/KhronosGroup/OpenXR-SDK-Source/releases/tag/release-1.1.53). Copyright 2017–2025 The Khronos Group Inc. and the contributors identified in the source. The upstream Windows package includes the [Apache 2.0 license](vendor/openxr/LICENSE). The interface headers and several loader sources carry the Apache-2.0 OR MIT identifier. All upstream notices and per-file license choices remain in effect.

The [matching SDK source archive](vendor/openxr/OpenXR-SDK-1.1.53.zip) contains the generated loader source, third-party notices, build files and all accompanying licenses from [the release tag](https://github.com/KhronosGroup/OpenXR-SDK/tree/release-1.1.53). JsonCpp's [license](vendor/openxr/JsonCpp-LICENSE) is included separately. The CMake option `-DDYNAMIC_LOADER=ON` selects a DLL build. See the SDK's own README for details.

| File | SHA-256 |
|---|---|
| Official openxr_loader_windows-1.1.53.zip | `8e9648aeaad235aada2cdd6b1c3bb834437d68a87130c5435bae5e9ab13f5764` |
| openxr_loader.dll | `fed37528996fd91960abe747ee7abb0b7d940827556acbb88c36696950e28528` |
| SDK source archive as downloaded | `9c67c2d158f8b71a19d9d0b1e73043681cc4df6e90d207417a964b8d6aee1766` |

## Vorbis decoder

[stb_vorbis.c](vendor/stb_vorbis.c) v1.25 by Sean Barrett and contributors, retrieved from [nothings/stb](https://github.com/nothings/stb/blob/master/stb_vorbis.c). The full MIT license and public domain alternative are included at the end of the source file. The game uses the MIT option. The file SHA-256 is `97a8febc738e6a29fafc8d8bc557c7f17ad3db7ba6544485f59395cc6008b764`.

## Optional simulator test

The [teardown](tools/simulator-teardown.patch), [movement](tools/simulator-sticks.patch) and [ability](tools/simulator-abilities.patch) patches target the OpenXR Simulator 1.7.1 source at revision 692a66d used for testing. Their small amount of surrounding source context is covered by the [simulator MIT license](tools/Simulator-LICENSE). The simulator itself is a separate development tool and is absent from the game distribution.

## System components

Windows, the Microsoft compiler and system libraries, GPU drivers, the user's headset runtime and any streaming bridge remain under their respective licenses. The game doesn't distribute a headset runtime, graphics driver or streaming client.
