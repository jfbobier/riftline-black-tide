# Black Tide development

Read [the game integration guide](games/black-tide/Agent/README.md) and [the engine API guide](engine/Agent/AGENTS.md). Use `rift sdk describe input --json` to see the current bindings. Run `build.cmd` after game code changes and start regression checks with `rift test combat.single-press`. The full test matrix is in [the recipes](engine/Agent/Recipes/checks.md). Keep the offline engine tree synchronized with the standalone checkout and record its hashes in engine.lock.json.
