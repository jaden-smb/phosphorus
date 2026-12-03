#!/usr/bin/env python3
"""Paste a prepared project source into Studio using its normal clipboard command.
No project files are written directly by this harness.
"""
import argparse, os, pathlib, subprocess, time
p=argparse.ArgumentParser(); p.add_argument('source'); p.add_argument('script'); p.add_argument('log'); a=p.parse_args()
clip=subprocess.Popen(['wl-copy','--foreground','--type','text/plain'],stdin=subprocess.PIPE)
clip.stdin.write(pathlib.Path(a.source).read_bytes()); clip.stdin.close()
time.sleep(.25)
try:
    with open(a.log,'w') as log:
        r=subprocess.run(['./build/phxstudio','--project','/tmp/phx-ide-audit/lantern_relay','--fresh','--scale','1',
                          '--script',a.script],env=dict(os.environ,SDL_VIDEODRIVER='x11'),stdout=log,stderr=subprocess.STDOUT)
        raise SystemExit(r.returncode)
finally:
    clip.terminate(); clip.wait(timeout=5)
