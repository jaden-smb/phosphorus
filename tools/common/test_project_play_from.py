#!/usr/bin/env python3
"""Add a distinguishable later level to the headless Play from here project."""
import json
from pathlib import Path
import shutil
import sys

project = Path(sys.argv[1])
assets = project / "assets"
map_name = "miner's cave"
level = json.loads((assets / "level.tmj").read_text())
player = next(obj for layer in level["layers"] for obj in layer.get("objects", [])
              if obj["name"] == "player")
player["name"] = "cave_player"
(assets / f"{map_name}.tmj").write_text(json.dumps(level))

flow_path = assets / "flow.json"
flow = json.loads(flow_path.read_text())
first_level = next(i for i, row in enumerate(flow["records"]) if row["kind"] == "level")
flow["records"].insert(first_level + 1, {"name": "cavern", "kind": "level", "map": map_name})
flow_path.write_text(json.dumps(flow))

fixture = Path(__file__).resolve().parents[2] / "tests/fixtures/project_play_from.cpp"
shutil.copyfile(fixture, project / "src/main.cpp")
