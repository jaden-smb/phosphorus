#!/usr/bin/env python3
"""Run the generated GBA profile with extra ECS stores and forced arena exhaustion."""

import os
from pathlib import Path
import re
import subprocess
import sys

run_dir = Path(sys.argv[1]).resolve()
env = dict(os.environ, PHX_PROFILE="gba", PHX_MAX_FRAMES="130")
for mode in ("extras", "object", "arrays"):
    run = subprocess.run([str(run_dir / "game")], cwd=run_dir,
                         env=dict(env, PHX_ECS_BUDGET_TEST=mode),
                         stdout=subprocess.PIPE, stderr=subprocess.STDOUT, text=True)
    diagnostic = re.search(r"ECS component arena exhausted \(\d+/\d+ bytes used, max_entities=\d+\):"
                           r" [^\n]*EcsBudgetComponent<", run.stdout)
    if run.returncode == 1 and diagnostic:
        print(f"  ok   GBA ECS {mode}: diagnosed arena exhaustion (exit 1)")
    elif mode == "extras" and run.returncode == 0 and "ECS extra stores ready" in run.stdout:
        print("  ok   GBA ECS extras: all extra stores fit")
    else:
        sys.exit(f"{run.stdout}\n  FAIL GBA ECS {mode}: child return code {run.returncode}")
