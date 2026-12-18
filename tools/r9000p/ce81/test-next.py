"""State-machine fixtures. Never touches live controls."""
import runpy,copy,contextlib,io
b=runpy.run_path('sequence.py')
sizes={'-small':(15794176,16777216),'-7405568':(7405568,8388608),'-7864320':(7864320,8388608),'-11730944':(11730944,12582912),'-28508160':(28508160,29360128)}
m=dict(SIZES=sizes)
order=b['ORDER']
def test(kind='',step=-1):
    state={k:{f:0 for f in b['FIELDS']} for k in sizes}
    err=[0]*9;actions=[]
    def enable(k):
        state[k].update(trial=2,verified=1,checked=sizes[k][0],reason=24,inspected=0,desc=sizes[k][1],attempts=2,probe_us=650)
    for k in b['FIRST']:enable(k)
    if kind=='unproven':state['-small']['verified']=0
    if kind=='not fresh':state[order[-1]]['attempts']=1
    def execute(arg):
        idx=len(actions)
        k=order[idx//2]
        assert arg==('--probe' if idx%2==0 else '--enable')+k
        actions.append(arg)
        if idx%2==0:state[k].update(inspected=1,attempts=1,reason=21,desc=sizes[k][1])
        else:enable(k)
        if step==idx:
            if kind=='clock':err[3]+=1
            if kind=='partial':state[k]['checked']=6
            if kind=='fail':raise RuntimeError('failed')
            if kind=='drift':state[k]['desc']=sizes[k][0]+4
            if kind=='double':state[k]['attempts']+=1
            if kind=='power':state['-7405568']['trial']=0
    failed=False
    try:
        with contextlib.redirect_stdout(io.StringIO()):
            b['sequence'](m,lambda:(tuple(err),copy.deepcopy(state)),execute,kind=='dry')
    except RuntimeError:failed=True
    assert failed==(kind not in ('','dry')),kind
    assert len(actions)==(6 if not kind else step+1)
for kind in ('','dry','unproven','not fresh'):test(kind)
for kind in ('clock','partial','fail','drift','double','power'):
    for step in range(6):test(kind,step)
print('PASS 40 normal, preflight and stop cases')
