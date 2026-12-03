#!/usr/bin/env python3
"""Audit-only X11 input/readback, restricted to a window with the supplied title.

Uses installed Xlib and ImageMagick; changes no author files. Run a Studio Play
launch with SDL_VIDEODRIVER=x11, then use --title 'Phosphorus Adventure'.
With --exe PATH it launches that exported game itself from /tmp.
"""
import argparse
import ctypes as C
import os
import pathlib
import subprocess
import time

p = argparse.ArgumentParser()
p.add_argument('--title', default='Lantern Relay')
p.add_argument('--exe')
p.add_argument('--resume', action='store_true')
p.add_argument('--timeout', type=int, default=50)
p.add_argument('--close-studio-only', action='store_true')
p.add_argument('--out', required=True)
a = p.parse_args()
out = pathlib.Path(a.out).resolve()
out.mkdir(parents=True, exist_ok=True)
child = None
if a.exe:
    env = dict(os.environ, SDL_VIDEODRIVER='x11', SDL_RENDER_DRIVER='software', PHX_MAX_FRAMES='30000')
    child = subprocess.Popen([str(pathlib.Path(a.exe).resolve())], cwd='/tmp', env=env,
                             stdout=open(out / 'standalone-runtime.txt', 'w'), stderr=subprocess.STDOUT)

x = C.CDLL('libX11.so.6')
D = C.c_void_p
W = C.c_ulong
x.XOpenDisplay.argtypes = [C.c_char_p]; x.XOpenDisplay.restype = D
x.XDefaultRootWindow.argtypes = [D]; x.XDefaultRootWindow.restype = W
x.XQueryTree.argtypes = [D, W, C.POINTER(W), C.POINTER(W), C.POINTER(C.POINTER(W)), C.POINTER(C.c_uint)]
x.XFetchName.argtypes = [D, W, C.POINTER(C.c_char_p)]
x.XFree.argtypes = [C.c_void_p]
x.XKeysymToKeycode.argtypes = [D, W]; x.XKeysymToKeycode.restype = C.c_uint
x.XSendEvent.argtypes = [D, W, C.c_int, C.c_long, C.c_void_p]
x.XFlush.argtypes = [D]
d = x.XOpenDisplay(None)
if not d: raise SystemExit('No X11 display connection')
root = x.XDefaultRootWindow(d)

def windows(w):
    r, parent, kids, n = W(), W(), C.POINTER(W)(), C.c_uint()
    if not x.XQueryTree(d, w, C.byref(r), C.byref(parent), C.byref(kids), C.byref(n)): return []
    ids = [kids[i] for i in range(n.value)]
    if kids: x.XFree(kids)
    result = []
    for k in ids:
        name = C.c_char_p()
        if x.XFetchName(d, k, C.byref(name)) and name.value:
            title = name.value.decode(errors='replace'); x.XFree(name)
            if title == a.title: result.append(k)
        result += windows(k)
    return result

deadline = time.monotonic() + a.timeout
found = []
while time.monotonic() < deadline:
    found = windows(root)
    if found: break
    if child and child.poll() is not None: raise SystemExit(f'Game exited before window: {child.returncode}')
    time.sleep(.2)
if len(found) != 1: raise SystemExit(f'Expected one exact-title test window; found {found}')
w = found[0]
print(f'Exact-title test window: {a.title!r}, XID={w:#x}', flush=True)

if a.close_studio_only:
    subprocess.run(['import', '-window', hex(w), str(out / 'studio-before-close.png')], check=True)
    class Data(C.Union):
        _fields_ = [('l', C.c_long * 5), ('b', C.c_char * 20)]
    class Client(C.Structure):
        _fields_ = [('type', C.c_int), ('serial', W), ('send_event', C.c_int),
                    ('display', D), ('window', W), ('message_type', W),
                    ('format', C.c_int), ('data', Data)]
    class CloseEvent(C.Union):
        _fields_ = [('client', Client), ('pad', C.c_long * 24)]
    x.XInternAtom.argtypes = [D, C.c_char_p, C.c_int]; x.XInternAtom.restype = W
    ev = CloseEvent()
    ev.client.type = 33; ev.client.display = d; ev.client.window = w
    ev.client.message_type = x.XInternAtom(d, b'WM_PROTOCOLS', 0)
    ev.client.format = 32
    ev.client.data.l[0] = x.XInternAtom(d, b'WM_DELETE_WINDOW', 0)
    x.XSendEvent(d, w, 0, 0, C.byref(ev)); x.XFlush(d)
    print('Sent normal window-close request to the exact-title audit window', flush=True)
    raise SystemExit(0)

xt = C.CDLL('libXtst.so.6')
xt.XTestFakeKeyEvent.argtypes = [D, C.c_uint, C.c_int, W]
x.XSetInputFocus.argtypes = [D, W, C.c_int, W]

class Key(C.Structure):
    _fields_ = [('type', C.c_int), ('serial', W), ('send_event', C.c_int), ('display', D),
                ('window', W), ('root', W), ('subwindow', W), ('time', W),
                ('x', C.c_int), ('y', C.c_int), ('x_root', C.c_int), ('y_root', C.c_int),
                ('state', C.c_uint), ('keycode', C.c_uint), ('same_screen', C.c_int)]
class Event(C.Union):
    _fields_ = [('key', Key), ('padding', C.c_long * 24)]

def key(sym, down):
    x.XSetInputFocus(d, w, 2, 0)
    xt.XTestFakeKeyEvent(d, x.XKeysymToKeycode(d, sym), int(down), 0)
    x.XFlush(d)

def tap(sym):
    key(sym, True); time.sleep(.20); key(sym, False); time.sleep(.35)
def shot(name):
    subprocess.run(['import', '-window', hex(w), str(out / name)], check=True)
    print('captured', name, flush=True)

time.sleep(1)
shot('runtime-title.png')
if a.resume: tap(0xff54)  # Down: Continue
# The project uses UI::button's canonical A (Z), not the template's Start shortcut.
tap(ord('z'))
time.sleep(1)
shot('runtime-level.png')
if not a.resume:
    key(0xff53, True)
    tap(ord('z'))
    time.sleep(.35)
    key(0xff53, False)
    shot('runtime-movement.png')
    tap(0xff0d)
    shot('runtime-pause.png')
    tap(0xff54); tap(0xff54)
    shot('runtime-save-selected.png')
    tap(ord('z'))
    time.sleep(.5)
    shot('runtime-saved-title.png')
tap(0xff1b)
if child:
    print('standalone exit code', child.wait(timeout=15), flush=True)
