# Black Tide · Authoring a contract

[Back to the game](../../README.md) · [Engine API](../../engine/README.md) · [Contract parser](src/contract.hpp) · [Inspector](src/inspect.hpp)

![Three field contracts captured in game](../../docs/contracts.jpg)

## Agent workflow

Use the game as the authority for collision, sight tests and objectives. No graphical editor, network service, hosted model or headset is required. The Python driver can run under Arch WSL on a Windows-mounted working directory with executable interoperability enabled. Run these commands from the repository root after building or extracting the game.

```sh
game=games/black-tide
tool=$game/tools/forge.py
seed=$game/contracts/dead-current.rift
python3 "$tool" inspect "$seed" --out agent-output/base
python3 "$tool" generate "$seed" --seed 81 --tries 12 --out agent-output/v1
python3 "$tool" playtest agent-output/v1/generated.rift --out agent-output/replay
python3 "$tool" capture agent-output/v1/generated.rift --out agent-output/images
```

The driver needs only the standard library and the Windows executable. A native Windows agent can skip Python and run the inspector directly. For example, in PowerShell, from the project root

```powershell
$game = (Resolve-Path .\Riftline.exe).Path
$contract = (Resolve-Path .\games\black-tide\contracts\the-last-fare.rift).Path
New-Item -ItemType Directory -Force agent-output | Out-Null
Push-Location agent-output
& $game --inspect --playtest "--contract=$contract" | Out-Null
Get-Content levels.json -Raw | ConvertFrom-Json | Select-Object rejected,replay
Pop-Location
```

To play a draft use `Riftline.exe --desktop --low --contract=agent-output/v1/generated.rift` from the root. Replace `--desktop --low` with `--vr --native` for OpenXR. Add `--stop=3` to practice the third stop. Relative contract paths are interpreted from the current directory. Quote the whole switch when a path contains spaces.

### Reading the report

* `inspect` tests the footprint, actual route to the objective, onward route to the exit and reachable walkable cells. Leave out the contract to analyze the 75 campaign stops. In `levels.json`, schema 1, each solid gives a centre, full dimensions and floor flag. Coordinates are metres, +X right, +Y up, −Z forward. The Detour polyline records an independent route to the objective. A missing Detour path is a useful warning even when the game's movement graph finds a route.
* `samples` holds horizontal metres, forward distance, visible threats and a low-cover flag. In `exposure.svg` brighter red tiles mean more enemy sightlines at eye height. Gold bars are cover at knee height. Cyan traces the route, red circles indicate enemies and the gold square is the objective. These are spawn-time samples on the selected ground surface. Inspect other floors in 3D.
* `generate` uses a seeded search. It mirrors plans, swaps wall and room tiles, and ranks each stop independently. It preserves the authored story, objective types and number of stops. It favors routes, low cover and traversable rooms while penalizing exposed starts. Inspect `selection.json` for the winning candidate indices. A generated file is a draft even after it passes.
* `playtest` and `generate` use a scripted player with a 0.46 s response delay. Require exit 0, `rejected == 0` and `replay == true`. The inspector alone returns null for replay. The driver emits a compact JSON report on stdout. Exit 1 means rejected or failed replay and exit 2 means the tool failed. Keep a separate output folder per concurrent run.
* `capture` renders four views per stop using the low preset. Check entrances, cover visibility, stair headroom, spawn pressure and the map. The scripted player knows the world state and cannot judge readability, difficulty or fun. Run a human playtest before accepting a draft.

## File format

Copy [Dead Current](contracts/dead-current.rift), [The Last Fare](contracts/the-last-fare.rift) or [Black Relay](contracts/black-relay.rift). The text has no executable commands. Use ASCII, one field per line. The game skips empty lines and lines starting with a semicolon. Keep each grid contiguous and its stop header on the four lines immediately before the grid for the authoring tools.

1. Start with `RIFT1`, followed by `CITY`, `MARKET`, `WRECK`, `FOUNDRY` or `ORBIT`. `FOUNDRY` uses Harrow Foundry machinery and lighting. `ORBIT` enables flight, grip surfaces, station lighting and the orbital input map. See [Frontiers](Agent/Frontiers.md).
2. Add the contract title (24 characters), location (18) and ending (143).
3. Repeat five times. Give a stop name (21), encounter type, objective (28), radio line (105), five or six rows of seven tiles, then `END`. All five footprints must differ.
4. Use `HOLD`, `SCAN`, `CODE`, `SIEGE`, `CONVOY`, `SALVO` or `DUEL`. The preset supplies encounter assets and rules. The third stop includes a bounty.

Each cell measures 2.56 m across and 4.8 m forward. The first row is nearest the entrance. Use `.` for street, `i` for interiors, `c` for counters, `#` for structure, `o` for shafts, `+` for a raised deck and `I` for an upper room. Use `^` and `v` for forward stairs, `a` and `b` for indoor flights and adjacent pairs `<<` or `>>` for sideways flights. Custom grids use the single-surface floor planner. The campaign's stacked bridge and roof layouts use [separate geometry](src/crossing.hpp).

## Optional Blender round trip

Use Blender's Python module in WSL, or run the script in Blender background mode with `--` before the subcommand. The module was tested with Blender 5.3.1 and Python 3.13.

```sh
tool=games/black-tide/tools
dir=agent-output/v1
uv run --no-project --python 3.13 --with bpy==5.3.1 python "$tool/blocks.py" build "$dir/generated.rift" "$dir/levels.json" "$dir/blockout.blend"
uv run --no-project --python 3.13 --with bpy==5.3.1 python "$tool/blocks.py" export "$dir/blockout.blend" "$dir/edited.rift"
python3 "$tool/forge.py" playtest "$dir/edited.rift" --out agent-output/edited
```

The five collections show collision volumes, actor positions, paths and objectives. To change a layout from a Blender script, set the `tile` custom property of the corresponding marker. Its `stop`, `row` and `column` properties are zero-based. Export reads those markers. Changes to arbitrary mesh vertices, collision boxes or preview transforms do not affect the game. Reinspect the export to regenerate geometry.
