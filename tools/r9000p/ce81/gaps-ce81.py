"""Head 1 progress intervals with conservative bounds, not measured frame loss."""
import sys,datetime,collections,statistics
from pathlib import Path
def clock(t):return datetime.datetime.fromtimestamp(t).strftime('%H:%M:%S.%f')[:-3]
def analyze(path):
    with open(path) as f:
        h=f.readline().split()
        rows=[(float(r[0]),float(r[1]),*map(int,r[2:])) for r in map(str.split,f) if len(r)==len(h)]
    k={s:i for i,s in enumerate(h)}
    sizes=('15','7405568','7864320','11730944','28508160')
    cols=[k['nvrmfb_ce'+s+'_grants'] for s in sizes]
    modes=[k['nvrmfb_ce'+s+'_trial'] for s in sizes]
    if len(rows)<100:return
    assert h[8]=='nvaccel_iop_ok_h1' and h[2]=='nvrmfb_vram_grants'
    stop=next((i for i,r in enumerate(rows) if any(r[t]!=rows[0][t] for t in [10,11,12,13,14,24,25,26,27,36,37]+modes)),len(rows))
    if stop!=len(rows):print('truncated at counter change',clock(rows[stop][0]))
    rows=rows[:stop]
    if len(rows)<100:return
    t=[r[0] for r in rows]
    dt=[(y-x)*1000 for x,y in zip(t,t[1:])]
    head=[i for i in range(1,len(rows)) if rows[i][8]>rows[i-1][8]]
    spans=[]
    for i,j in zip(head,head[1:]):
        if min(dt[i-1:j])<=0 or max(dt[i-1:j])>7 or max(r[1] for r in rows[i-1:j+1])>.002 or rows[j][8]!=rows[j-1][8]+1:
            continue
        lower=(t[j-1]-t[i]-rows[i][1])*1000
        upper=(t[j]+rows[j][1]-t[i-1])*1000
        spans.append((i,j,lower,upper))
    def stats(valid,threshold):
        c=collections.Counter();details=[]
        for i,j,lo,hi in valid:
            if lo<threshold:continue
            core=lambda col:rows[j-1][col]-rows[i][col]
            anyv=lambda col:rows[j][col]-rows[i-1][col]
            multi=anyv(2)
            target=[sizes[n] for n,v in enumerate(cols) if core(v)]
            label='target' if target else 'target_edge' if any(anyv(col) for col in cols) else 'other' if core(2) else 'edge' if multi else 'none'
            c[label]+=1
            if anyv(30):c['async16']+=1
            details.append((round(lo,1),clock(t[i]),label,','.join(target) or '-',multi,anyv(3),anyv(30),round(anyv(29)/1000,1)))
        print('min',threshold,'n',len(details),'of',len(valid),dict(c))
        return sorted(details,reverse=True)
    print(Path(path).name,round(t[-1]-t[0],1),'seconds',len(spans),'valid','omitted',len(head)-1-len(spans))
    d=stats(spans,50)
    active=[]
    for n in range(2,len(spans)-2):
        near=spans[n-2:n+3]
        if all(a[1]==b[0] for a,b in zip(near,near[1:])) and all(v[3]<=25 for v in near[:2]+near[3:]):
            active.append(spans[n])
    print('bracketed',end=' ');stats(active,50)
    if 'desk' in str(path):
        print('min_ms begin label target count bytes over16 async_ms')
        for item in d[:12]:print(*item)
if __name__=='__main__':
    for p in sys.argv[1:]:analyze(p)
