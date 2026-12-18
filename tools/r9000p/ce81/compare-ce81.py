"""Read-only: compare matched CE8.1 offscreen sessions. No workload launched."""
from pathlib import Path
import statistics as st, csv,sys,json
sizes={'7405568':7405568,'7864320':7864320,'11730944':11730944,'15':15794176,'28508160':28508160}
def read(p):
    x=json.loads((p/'before.json').read_text())
    assert x==json.loads((p/'after.json').read_text()) and x['nvaccel_swdiag_on']==1
    assert not any(x['nvrmfb_ce_'+q] for q in ('trial','fault','held','busy'))
    assert x['nvrmfb_flip_latch']==2 and x['nvaccel_pageoff_unlocked_wait']==1
    rows=list(csv.DictReader((p/'times.tsv').read_text().splitlines(),delimiter=' '))
    assert len(rows)==90 and all(t['bad']=='0' for t in rows)
    assert len(set((t['kind'],t['bytesWanted'],t['n']) for t in rows))==90
    data={}
    for tag,n in sizes.items():
        val=lambda name:x['nvrmfb_ce'+tag+'_'+name]
        mode=val('trial')
        assert mode in (0,2) and (mode==0 or val('verified')==1 and val('checked')==n)
        fresh=[t for t in rows if int(t['bytesWanted'])==n and t['kind']=='fresh' and int(t['n'])>0]
        assert len(fresh)==5
        clean=[t for t in fresh if t['grant']==t['stable']==t['sizeN']=='1' and int(t['exact'])==n and 0<int(t['sizeClear'])<=int(t['sizeTotal']) and int(t['sizeHit'])+int(t['sizeSkip'])==int(mode==2)]
        data[n]=mode,fresh,clean
    return data
def mid(rows,k='total',s=1):
    return round(st.median(float(r[k])/s for r in rows),3) if rows else None
def main(args):
    folders=[Path(a).resolve() for a in args]
    assert len(set(folders))==len(folders)
    first,*runs=[read(p) for p in folders]
    assert not any(v[0] for v in first.values())
    for n,(cpu,r,c) in first.items():
        for m in {run[n][0] for run in runs}:
            f=[t for run in runs if run[n][0]==m for t in run[n][1]]
            g=[t for run in runs if run[n][0]==m for t in run[n][2]]
            print(n,'mode',m,'n',len(f),'median',mid(r),mid(f),'delta_pct',round((mid(f)/mid(r)-1)*100,1),'ge33',sum(float(t['total'])>=33 for t in r),sum(float(t['total'])>=33 for t in f),'clean_n',len(c),len(g),'clear',mid(c,'sizeClear',1000),mid(g,'sizeClear',1000),'hit_skip_late',*[sum(int(t[k]) for t in g) for k in ['sizeHit','sizeSkip','sizeLate']])
if __name__=='__main__':main(sys.argv[1:])
