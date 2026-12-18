"""Aggregate scroll count & GPU driver counters only. No coordinates or content."""
import ctypes as ct
import sys
import time

cg = ct.CDLL('/System/Library/Frameworks/CoreGraphics.framework/CoreGraphics')
counter = cg.CGEventSourceCounterForEventType
counter.argtypes = [ct.c_int32, ct.c_uint32]
counter.restype = ct.c_uint32
fn = ct.CDLL(None, use_errno=True).sysctlbyname
fn.argtypes = [ct.c_char_p, ct.c_void_p, ct.POINTER(ct.c_size_t), ct.c_void_p, ct.c_size_t]
fn.restype = ct.c_int

def value(name):
    v = ct.c_uint64()
    n = ct.c_size_t(8)
    if fn(('debug.' + name).encode(),ct.byref(v),ct.byref(n),None,0) or n.value not in (4,8):
        raise OSError(ct.get_errno(), name)
    return v.value

sizes = ['7405568','7864320','11730944','15','28508160']
def read():
    wheel = counter(0,22)   # kCGEventSourceStateCombinedSessionState, kCGEventScrollWheel
    keys = ['nvaccel_iop_ok_h1','nvaccel_iop_ok_h0','nvrmfb_vram_grants','nvaccel_swdiag_async_present_waits',
            'nvaccel_swdiag_async_present_us','nvaccel_swdiag_async_present_over_16ms',
            'nvaccel_surface_gpu_timeouts','nvaccel_pageoff_unlocked_waits','nvrmfb_flip_latch_late',
            'nvrmfb_flip_latch_timeouts','nvaccel_iop_async_drop','nvaccel_iop_fail']
    if value('nvrmfb_ce_fault') or value('nvrmfb_ce_held') or value('nvaccel_swdiag_on') != 1:
        raise SystemExit('diagnostic status changed')
    if not all(value('nvrmfb_ce'+s+'_trial') == 2 for s in sizes):
        raise SystemExit('five modes no longer active')
    return [wheel]+[value(k) for k in keys]+[sum(value('nvrmfb_ce'+s+'_'+k) for s in sizes) for k in ('ok','skip')]

if __name__ == '__main__':
    seconds = max(2, min(120, int(sys.argv[1])))
    print('elapsed duration scroll h1 h0 grants waits us over16 timeout pageoff late latchTO drop fail hits skips',flush=True)
    prev=read()
    start=t=time.monotonic()
    for i in range(seconds*4):
        time.sleep(max(0, start+(i+1)*.25-time.monotonic()))
        cur=read()
        now=time.monotonic()
        delta=[x-y for x,y in zip(cur,prev)]
        if min(delta)<0 or not .175<=now-t<=.325:
            raise SystemExit('counter reset or sampling delay')
        print('%.6f %.6f'%(now-start,now-t),*delta,flush=True)
        prev,t=cur,now
