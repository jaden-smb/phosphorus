#!/usr/bin/env python3
"""Boot only the audit ROM in a fresh mGBA configuration; capture its own X11 window."""
import ctypes as C
import os, pathlib, subprocess, time
out = pathlib.Path(__file__).resolve().parent / 'gba-fixed-font'
out.mkdir(exist_ok=True)
(out / 'native').mkdir(exist_ok=True)
rom = '/tmp/phx-ide-audit/lantern_relay/dist/lantern_relay-gba/lantern_relay.gba'
env = dict(os.environ, QT_QPA_PLATFORM='xcb', XDG_CONFIG_HOME='/tmp/phx-ide-mgba-config')
with open(out / 'emulator.txt', 'w') as log:
    proc = subprocess.Popen(['mgba-qt', '-3', '-C', 'screenshotPath=' + str(out / 'native'), rom], env=env, stdout=log, stderr=subprocess.STDOUT)
    x = C.CDLL('libX11.so.6'); D=C.c_void_p; W=C.c_ulong
    x.XOpenDisplay.argtypes=[C.c_char_p]; x.XOpenDisplay.restype=D
    x.XDefaultRootWindow.argtypes=[D]; x.XDefaultRootWindow.restype=W
    x.XQueryTree.argtypes=[D,W,C.POINTER(W),C.POINTER(W),C.POINTER(C.POINTER(W)),C.POINTER(C.c_uint)]
    x.XInternAtom.argtypes=[D,C.c_char_p,C.c_int]; x.XInternAtom.restype=W
    x.XGetWindowProperty.argtypes=[D,W,W,C.c_long,C.c_long,C.c_int,W,C.POINTER(W),C.POINTER(C.c_int),C.POINTER(W),C.POINTER(W),C.POINTER(C.c_void_p)]
    x.XFree.argtypes=[C.c_void_p]
    x.XFetchName.argtypes=[D,W,C.POINTER(C.c_char_p)]
    x.XSetInputFocus.argtypes=[D,W,C.c_int,W]
    x.XKeysymToKeycode.argtypes=[D,W]; x.XKeysymToKeycode.restype=C.c_uint
    x.XFlush.argtypes=[D]
    xt=C.CDLL('libXtst.so.6'); xt.XTestFakeKeyEvent.argtypes=[D,C.c_uint,C.c_int,W]
    d=x.XOpenDisplay(None); root=x.XDefaultRootWindow(d)
    atom=x.XInternAtom(d,b'_NET_WM_PID',0)
    def owned(w):
        r,pa,k,n=W(),W(),C.POINTER(W)(),C.c_uint()
        if not x.XQueryTree(d,w,C.byref(r),C.byref(pa),C.byref(k),C.byref(n)): return []
        ids=[k[i] for i in range(n.value)]
        if k: x.XFree(k)
        result=[]
        for q in ids:
            typ,fmt,count,left,data=W(),C.c_int(),W(),W(),C.c_void_p()
            x.XGetWindowProperty(d,q,atom,0,1,0,0,C.byref(typ),C.byref(fmt),C.byref(count),C.byref(left),C.byref(data))
            if data:
                if count.value and C.cast(data,C.POINTER(W))[0]==proc.pid: result.append(q)
                x.XFree(data)
            result+=owned(q)
        return result
    time.sleep(3)
    wins=owned(root)
    print('mGBA process:',proc.pid,'owned X11 windows:',wins,flush=True)
    try:
        for i,w in enumerate(wins):
            name=C.c_char_p()
            if x.XFetchName(d,w,C.byref(name)) and name.value:
                title=name.value.decode(errors='replace')
                print('Window:',title,flush=True); x.XFree(name)
                if title.startswith('mGBA - '):
                    def tap(sym):
                        x.XSetInputFocus(d,w,2,0)
                        xt.XTestFakeKeyEvent(d,x.XKeysymToKeycode(d,sym),1,0); x.XFlush(d)
                        time.sleep(.25)
                        xt.XTestFakeKeyEvent(d,x.XKeysymToKeycode(d,sym),0,0); x.XFlush(d)
                        time.sleep(.75)
                    tap(0xffc9) # F12: mGBA's native screenshot action
                    tap(ord('x')) # mGBA default A: game UI confirm
                    time.sleep(2)
                    tap(0xffc9)
                    print('Native screenshot files:',[p.name for p in (out/'native').glob('*.png')],flush=True)
            result=subprocess.run(['import','-window',hex(w),str(out/f'boot-{i}.png')])
            print('readback result:',result.returncode,flush=True)
        time.sleep(2)
    finally:
        proc.terminate(); proc.wait(timeout=10)
        print('Closed only the probe-created mGBA process',flush=True)
