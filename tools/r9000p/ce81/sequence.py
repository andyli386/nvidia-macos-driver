"""CE8.1 sequence with injected reads and actions for offline testing."""
ORDER=('-11730944','-28508160','-7864320')
FIRST=('-7405568','-small')
ERRORS='nvaccel_surface_gpu_timeouts nvaccel_iop_fail nvaccel_iop_async_drop nvaccel_iop_async_refused nvrmfb_flip_latch_timeouts nvrmfb_flip_latch_late nvrmfb_vram_refused_budget nvrmfb_vram_refused_frag nvrmfb_vram_refused_rm'.split()
FIELDS='trial verified checked reason inspected desc attempts probe_us'.split()
def need(ok,msg):
    if not ok:raise RuntimeError(msg)
def acquire(m):
    expect=dict(nvaccel_swdiag_on=1,nvaccel_pageoff_unlocked_wait=1,nvrmfb_flip_latch=2,nvrmfb_ce_busy=0,nvrmfb_ce_held=0,nvrmfb_ce_fault=0,nvrmfb_ce_trial=0)
    keys=list(expect)+ERRORS+[m['prefix'](s)+f for s in FIRST+ORDER for f in FIELDS]
    a=m['checked'](['/usr/sbin/sysctl','-n']+['debug.'+k for k in keys],10).splitlines()
    need(len(a)==len(keys),'incomplete snapshot')
    x=dict(zip(keys,map(int,a)))
    for k,v in expect.items():need(x[k]==v,'unexpected '+k)
    return tuple(x[k] for k in ERRORS),{s:{f:x[m['prefix'](s)+f] for f in FIELDS} for s in FIRST+ORDER}
def proved(m,s,v):
    n,cap=m['SIZES'][s]
    return (v['trial']==2 and v['verified']==1 and v['checked']==n and v['desc'] in (n,cap) and
        0<v['probe_us']<=8000 and v['inspected']==0 and v['reason']==24 and v['attempts']==2)
def sequence(m,read,invoke,dry):
    errors,a=read()
    def guard(complete,untouched):
        now,v=read()
        need(errors==now,'error counters changed')
        for k in complete:
            need(proved(m,k,v[k]) and v[k]==a[k],'proof or power changed '+k)
        for k in untouched:need(not any(v[k].values()),'already attempted '+k)
        return v
    done=list(FIRST)
    guard(done,ORDER)
    print('PAIR_VERIFIED no automatic retries',flush=True)
    if dry:return
    for i,s in enumerate(ORDER):
        guard(done,ORDER[i:])
        invoke('--probe'+s)
        v=guard(done,ORDER[i+1:])[s]
        need(v['attempts']==1 and v['inspected']==1 and v['reason']==21 and v['desc'] in m['SIZES'][s] and
             not any(v[k] for k in ('trial','verified','checked','probe_us')),'not ready '+s)
        invoke('--enable'+s)
        z=guard(done,ORDER[i+1:])[s]
        need(proved(m,s,z) and v['desc']==z['desc'],'proof incomplete '+s)
        a[s]=z
        done.append(s)
    guard(done,())
    print('CE81_FIVE_VERIFIED session only',flush=True)
