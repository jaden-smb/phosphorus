#!/usr/bin/env python3
"""Check store accounting and the partial reports emitted on ECS exhaustion."""

import json
import os
from pathlib import Path
import re
import subprocess
import sys
import tempfile

build = Path(sys.argv[1]).resolve()


def measure(profile, mode=""):
    run_dir = build / f"run-{profile}"
    with tempfile.TemporaryDirectory() as tmp:
        path = Path(tmp) / "budget.json"
        env = dict(os.environ, PHX_PROFILE=profile, PHX_MAX_FRAMES="130",
                   PHX_ECS_BUDGET_TEST=mode, PHX_BUDGET_REPORT=str(path))
        if not mode:
            del env["PHX_ECS_BUDGET_TEST"]
        run = subprocess.run([str(run_dir / "game")], cwd=run_dir, env=env,
                             stdout=subprocess.PIPE, stderr=subprocess.STDOUT, text=True)
        if not path.is_file():
            sys.exit(f"{run.stdout}\n  FAIL {profile} {mode}: missing budget report")
        return run, json.loads(path.read_text(encoding="utf-8"))


def require(ok, run, reason):
    if not ok:
        sys.exit(f"{run.stdout}\n  FAIL {reason} (exit {run.returncode})")


for profile in ("desktop", "gba", "psp"):
    run, report = measure(profile)
    stores = report["ecs"]["stores"]
    names = {s["name"].rsplit("::", 1)[-1] for s in stores}
    used, capacity = report["arena"]["used"], report["arena"]["capacity"]
    require(run.returncode == 0 and report["target"] == profile and
            {"Transform", "PrefabRef", "PlatformerController"} <= names and
            len(names) == len(stores) and all(s["bytes"] > 0 and not s["failed"] for s in stores) and
            sum(s["bytes"] for s in stores) < used <= capacity,
            run, f"{profile}: store costs must fit in the measured arena")
    print(f"  ok   {profile}: budget lists {len(stores)} unique component stores")

for mode in ("extras", "object", "arrays"):
    run, report = measure("gba", mode)
    probe = [s for s in report["ecs"]["stores"] if "EcsBudgetComponent<" in s["name"]]
    if mode == "extras":
        require(run.returncode == 0 and len(probe) == 8 and
                all(not s["failed"] and s["bytes"] > 12 * report["entities"]["max"] for s in probe),
                run, "GBA ECS extras: count both indices, component data and store objects")
        print("  ok   GBA ECS extras: all extra stores fit and are measured")
        continue
    diagnostic = re.search(r"ECS component arena exhausted \(\d+/\d+ bytes used, max_entities=\d+\):"
                           r" [^\n]*EcsBudgetComponent<", run.stdout)
    arena = report["arena"]
    require(run.returncode == 1 and diagnostic and len(probe) == 1 and probe[0]["failed"] and
            (probe[0]["bytes"] == 0 if mode == "object" else probe[0]["bytes"] > 0) and
            arena["used"] * 100 > arena["capacity"] * 80 and report["log"]["errors"] >= 1,
            run, f"GBA ECS {mode}: N-01 diagnostic and current arena must survive the failed allocation")
    print(f"  ok   GBA ECS {mode}: diagnosed arena exhaustion and saved partial budget (exit 1)")
