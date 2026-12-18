"""Summarize stable intervals of observe-ce81.py traces without mixing probes and benchmarks."""
from pathlib import Path
from collections import Counter
import datetime,statistics,sys
from itertools import groupby
def clock(tm):
    return datetime.datetime.fromtimestamp(tm).strftime('%H:%M:%S.%f')[:-3]
def run(file):
    with Path(file).open() as f:
        keys=f.readline().split();k={v:i for i,v in enumerate(keys)}
        a=[(float(x[0]),float(x[1]),*map(int,x[2:])) for x in map(str.split,f) if len(x)==len(keys)]
    assert len(k)==len(keys) and len(a)>1
    cuts=[i for i in range(1,len(a)) if a[i][0]<=a[i-1][0] or a[i][0]-a[i-1][0]>.5]
    if cuts: print('excluded cross-clock boundaries',cuts[:12])
    for i,j in zip([0]+cuts,cuts+[len(a)]):
        if j-i>=2:summarize(a[i:j],k,file)
def summarize(a,k,file):
    print(file,clock(a[0][0]),clock(a[-1][0]),'interval_ms',round(1000*statistics.median(x[0]-z[0] for z,x in zip(a,a[1:])),2))
    ns=('15','7405568','7864320','11730944','28508160')
    def state(r):
        return tuple(r[k[q]] for q in ['nvaccel_swdiag_on','nvrmfb_ce_busy','nvrmfb_ce_fault','nvrmfb_ce_held','nvrmfb_ce_trial']+['nvrmfb_ce'+n+'_trial' for n in ns])
    for s,seq in groupby(a,key=state):
        rows=list(seq)
        q,r=rows[0],rows[-1]
        dt=r[0]-q[0]
        def d(name):return r[k[name]]-q[k[name]]
        print(clock(q[0]),round(dt,2),'s','diag busy fault held 30M 15M 74 78 117 285',*s)
        if dt<0.05:continue
        print('grants',d('nvrmfb_vram_grants'),'bytes',d('nvrmfb_vram_grant_bytes'),'large',d('nvrmfb_large_n'),'large_clear_ms',round(d('nvrmfb_large_clear_us')/1000,1),'h1',d('nvaccel_iop_ok_h1'),'timeouts',d('nvaccel_surface_gpu_timeouts'),'async_drop',d('nvaccel_iop_async_drop'),'latch_late',d('nvrmfb_flip_latch_late'))
        for n in ns:
            vals=[d('nvrmfb_ce'+n+'_'+v) for v in 'grants ok skip clear_us gate_us total_us api prefix late_hit'.split()]
            total,ok,skip,us,gate,t,api,prefix,late=vals
            if total:print(' ',n,'count hit skip',total,ok,skip,'sum/avg_clear,gate,all ms',round(us/1000,3),round(us/(1000*total),3),round(gate/1000,3),round(t/1000,3),'api prefix late',api,prefix,late)
        if s[0]:
            print('  async wait, TO, over16',d('nvaccel_swdiag_async_present_waits'),d('nvaccel_swdiag_async_present_timeouts'),d('nvaccel_swdiag_async_present_over_16ms'),'pageoff wait,TO',d('nvaccel_pageoff_unlocked_waits'),d('nvaccel_swdiag_pageoff_unlocked_timeouts'))
if __name__=='__main__':
    for path in sys.argv[1:]:run(path)
