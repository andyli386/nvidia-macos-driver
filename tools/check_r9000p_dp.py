"""Read-only R9000P display check after installing the DP standby build."""
import ctypes as c
import subprocess as sp
import sys
def run(*args):
    return sp.run(args, text=True, capture_output=True, timeout=12, check=True).stdout
print(run('/usr/sbin/sysctl','kern.boottime'),end='')
line=next((s for s in run('/usr/bin/kmutil','showloaded').splitlines() if 'com.nullmoth.NVRMFB ' in s),'')
print(line)
loaded='53BD06AF-3A9F-3E04-A59B-5B9205849F5C' in line.upper()
heads=[int(run('/usr/sbin/sysctl','-n','debug.nvaccel_heads_'+x)) for x in ('published','registered','piped')]
print('published/registered/piped:',heads)
cg=c.CDLL('/System/Library/Frameworks/CoreGraphics.framework/CoreGraphics')
cg.CGDisplayCopyDisplayMode.restype=c.c_void_p
cg.CGDisplayModeGetRefreshRate.argtypes=[c.c_void_p]
cg.CGDisplayModeGetRefreshRate.restype=c.c_double
cg.CGDisplayModeRelease.argtypes=[c.c_void_p]
online=[]
for typ in ['Online','Active']:
    ids=(c.c_uint32*16)();n=c.c_uint32()
    if getattr(cg,'CGGet'+typ+'DisplayList')(16,ids,c.byref(n)):sys.exit('CoreGraphics query failed')
    screens=[]
    for i in ids[:n.value]:
        m=cg.CGDisplayCopyDisplayMode(i)
        hz=cg.CGDisplayModeGetRefreshRate(m) if m else 0
        if m:cg.CGDisplayModeRelease(m)
        screens.append(('internal' if cg.CGDisplayIsBuiltin(i) else 'external',round(hz,2)))
    print(typ,screens)
    online.append(sorted(screens))
print('DP standby candidate loaded:',loaded)
if not loaded:sys.exit(2)
if heads!=[3,3,3] or online[0]!=online[1]:sys.exit('Check framebuffer registration and desktop handoff')
print('Inspect physical resolution and input state separately')
