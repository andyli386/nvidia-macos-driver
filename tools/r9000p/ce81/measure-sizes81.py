"""Read-only CE8.1 offscreen timing companion. Never inspect or enable private grants."""
import csv,datetime,json,statistics,runpy,sys,subprocess
from pathlib import Path
p=Path(__file__).resolve().parent
# Reading recorded runs is portable. Live benchmarks require the original controller.
sizes={"":(30670848,31457280),"-small":(15794176,16777216),"-7405568":(7405568,8388608),"-7864320":(7864320,8388608),"-11730944":(11730944,12582912),"-28508160":(28508160,29360128)}
def prefix(key):
    return "nvrmfb_ce"+("15" if key=="-small" else key[1:])+"_"

def need(ok,msg):
    if not ok:raise RuntimeError(msg)
def snapshot():
    import hashlib
    ctrl=p/'Install-CE81.py'
    need(hashlib.sha256(ctrl.read_bytes()).hexdigest()=='2f5778ae1bda1fb42c96b51c879795e53bd5165fd3913a49cb5030d7450cedb2','unexpected controller')
    m=runpy.run_path(str(ctrl))
    need(m['verify_disk']()=='ce81','CE8.1 is not running')
    keys=['nvaccel_surface_gpu_timeouts','nvrmfb_flip_latch_late','nvrmfb_flip_latch_timeouts','nvaccel_iop_async_drop','nvaccel_iop_async_refused','nvaccel_iop_fail','nvrmfb_vram_refused_rm','nvrmfb_vram_refused_frag','nvrmfb_vram_refused_budget']
    guard=dict(nvaccel_swdiag_on=1,nvaccel_pageoff_unlocked_wait=1,nvrmfb_flip_latch=2,nvrmfb_ce_fault=0,nvrmfb_ce_busy=0,nvrmfb_ce_held=0,nvrmfb_ce_trial=0)
    keys+=list(guard)
    for s in m['SIZES']:keys.extend(m['prefix'](s)+k for k in ['trial','attempts','checked','verified','desc'])
    keys=list(dict.fromkeys(keys))
    vals=subprocess.check_output(['/usr/sbin/sysctl','-n']+['debug.'+k for k in keys],text=True).splitlines()
    need(len(vals)==len(keys),'unexpected counter count')
    x=dict(zip(keys,map(int,vals)))
    need(all(x[k]==v for k,v in guard.items()),'unexpected modes')
    subprocess.run([str(p/'measure-sizes81'),'--check'],check=True,timeout=5)
    return x
def run():
    x=snapshot()
    out=p/datetime.datetime.now().strftime('sizes-81-%Y%m%d-%H%M%S')
    out.mkdir(mode=0o700)
    print(out.name,flush=True)
    (out/'before.json').write_text(json.dumps(x))
    with (out/'times.tsv').open('w') as dst,(out/'err.log').open('w') as er:
        subprocess.run([str(p/'measure-sizes81')],stdout=dst,stderr=er,timeout=40,check=True)
    (out/'after.json').write_text(json.dumps(snapshot()))
    return out
def report(path):
    x=json.loads((path/'before.json').read_text())
    need(x==json.loads((path/'after.json').read_text()),'mode or error counter change')
    rows=list(csv.DictReader((path/'times.tsv').read_text().splitlines(),delimiter=' '))
    need(len(rows)==90 and all(r['bad']=='0' for r in rows),'pixel verification or sample count failure')
    def med(a,k,scale=1):
        return round(statistics.median(float(r[k])/scale for r in a),3) if a else '-'
    print('bytes trial fresh_ms texture_ms wait_ms reuse_ms clean_n clear_ms hits skips')
    for suffix,(n,cap) in sizes.items():
        if not suffix:continue
        fresh,wrap,reuse=([r for r in rows if int(r['bytesWanted'])==n and r['kind']==k and int(r['n'])>0] for k in ('fresh','wrap','reuse'))
        need(len(fresh)==len(wrap)==len(reuse)==5,'sample count')
        c=[r for r in fresh if int(r['grant'])==int(r['stable'])==int(r['sizeN'])==1 and int(r['exact'])==n and 0<int(r['sizeClear'])<=int(r['sizeTotal'])]
        print(n,x[prefix(suffix)+'trial'],med(fresh,'total'),med(c,'texture'),med(c,'wait'),med(reuse,'total'),len(c),med(c,'sizeClear',1000),sum(int(r['sizeHit']) for r in c),sum(int(r['sizeSkip']) for r in c))
if __name__=='__main__':
    try:
        need(len(sys.argv)==2,'one option required')
        if sys.argv[1]=='--check':snapshot()
        else:report(run() if sys.argv[1]=='--run' else Path(sys.argv[1]))
    except Exception as e:sys.exit('STOP '+str(e))
