"""Read-only sampling of driver counters. No capture of pixels, input or process data."""
import ctypes as c,sys,time
lib=c.CDLL(None,use_errno=True)
fn=lib.sysctlbyname
fn.argtypes=[c.c_char_p,c.c_void_p,c.POINTER(c.c_size_t),c.c_void_p,c.c_size_t]
fn.restype=c.c_int
def get(key):
    v=c.c_uint64()
    n=c.c_size_t(8)
    if fn(key,c.byref(v),c.byref(n),None,0) or n.value not in (4,8):raise OSError(c.get_errno(),key)
    return v.value
names='nvrmfb_vram_grants nvrmfb_vram_grant_bytes nvrmfb_vram_release_bytes nvrmfb_vram_mapped_bytes nvrmfb_flip_n nvaccel_iop_ok_h0 nvaccel_iop_ok_h1 nvaccel_pageoff_unlocked_waits nvaccel_surface_gpu_timeouts nvrmfb_flip_latch_timeouts nvrmfb_ce_trial nvrmfb_ce_fault nvrmfb_ce_held nvrmfb_ce_ok nvrmfb_ce_skip'.split()
fields='trial ok skip grants clear_us total_us late_hit'.split()
names+=['nvrmfb_ce15_'+x for x in fields]+['nvrmfb_ce_busy','nvrmfb_flip_latch_late','nvaccel_iop_fail']
names+='nvaccel_swdiag_on nvaccel_swdiag_async_present_waits nvaccel_swdiag_async_present_us nvaccel_swdiag_async_present_over_16ms nvaccel_swdiag_pageoff_unlocked_us nvrmfb_flip_us_sum nvrmfb_large_n nvrmfb_large_clear_us nvaccel_iop_async_flips nvaccel_iop_async_refused nvaccel_iop_async_drop'.split()
for n in ['7405568','7864320','11730944','28508160']:
    names+=['nvrmfb_ce'+n+'_'+x for x in fields]
names+='nvrmfb_large_bytes nvaccel_swdiag_async_present_timeouts nvaccel_swdiag_pageoff_unlocked_timeouts nvaccel_surface_gpu_waits nvaccel_iop_late nvaccel_pageoff_unlocked_wait nvrmfb_flip_latch nvrmfb_vram_refused_rm nvrmfb_vram_refused_frag nvrmfb_vram_refused_budget'.split()
for n in ['15','7405568','7864320','11730944','28508160']:
    names+=['nvrmfb_ce'+n+'_'+x for x in ('attempts','inspected','verified','api','gate_us','prefix')]
keys=[('debug.'+k).encode() for k in names]
duration=min(max(4,int(sys.argv[1])),420)
interval=max(.0028,float(sys.argv[2]))
# Convert monotonic intervals to approximate local time without mid-run NTP jumps.
origin=time.time()-time.monotonic()
print('time span',*names,flush=True)
end=time.monotonic()+duration
while time.monotonic()<end:
    t=time.monotonic()
    values=[get(k) for k in keys]
    print('%.6f %.6f'%(origin+t,time.monotonic()-t),*values)
    if values[11] or values[12]:raise SystemExit('CE fault or held')
    time.sleep(interval)
