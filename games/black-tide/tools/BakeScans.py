# SPDX-License-Identifier: MIT
"""Build the game's photogrammetry from the pinned asset catalog."""
import sys
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parents[3] / "engine" / "tools"))
import scenery

if __name__ == "__main__":
    scenery.main(Path(__file__).resolve().parents[1] / "assets" / "scans" / "manifest.json")
