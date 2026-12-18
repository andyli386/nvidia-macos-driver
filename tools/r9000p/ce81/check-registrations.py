"""Check caller references in the linked binary and compare with the live kernel."""
import re,sys,json,subprocess,collections
from pathlib import Path
base=Path(__file__).resolve().parent
names=set(json.loads((base/'ce-nodes.json').read_text()))
assert len(names)==173
old={n for n in names if n.startswith(('nvrmfb_ce_','nvrmfb_ce15_'))}
def compare(path,expected):
    out=subprocess.check_output(['/usr/bin/otool','-tvV',str(path)],text=True)
    seen=[]
    code=out.splitlines()
    for i,l in enumerate(code):
        if not re.search(r'\b(?:callq|jmpq)\s+_sysctl_register_oid\b',l):continue
        for x in reversed(code[max(0,i-8):i]):
            if re.search(r'\b(?:callq|jmpq)\b',x):break
            if '%rdi' in x or '%edi' in x:
                m=re.search(r'_sysctl__debug_(nvrmfb_ce\w+)\(%rip\), %rdi',x)
                if m:seen.append(m.group(1))
                break
    print('linked',path,len(seen),'missing',sorted(expected-set(seen))[:5],'extra',sorted(set(seen)-expected)[:5])
    assert collections.Counter(seen)==collections.Counter(list(expected))
def source():
    fb = base.parents[2]/'kexts/NVRMFB/fb/nvrm-fb.cpp'
    text = fb.read_text()
    declared = re.findall(r'SYSCTL_(?:PROC|INT|QUAD|LONG|UINT|UQUAD|ULONG)\s*\(\s*_debug,\s*OID_AUTO,\s*(nvrmfb_ce\w+),',text)
    registered = re.findall(r'sysctl_register_oid\s*\(\s*&sysctl__debug_(nvrmfb_ce\w+)\s*\)', text)
    for label,seen in [('declared',declared),('registered',registered)]:
        if collections.Counter(seen)!=collections.Counter(list(names)):
            sys.exit(f'{label}: {len(seen)}, missing {sorted(names-set(seen))[:4]}, extra {sorted(set(seen)-names)[:4]}')
    print('PASS',len(names),'CE nodes declared and registered once')

if not __debug__:
    sys.exit('Assertions required')
source()
if sys.argv[1:]==['--source']:
    sys.exit(0)
if len(sys.argv)==3 and sys.argv[1]=='--binary':
    compare(Path(sys.argv[2]),names)
    sys.exit(0)
if sys.argv[1:]!=['--live']:
    sys.exit('choose --source, --binary PATH or --live')
mode='ce81'
expected=names
compare(Path('/Library/Extensions/NVRMFB.kext/Contents/MacOS/NVRMFB'),expected)
actual=subprocess.check_output(['/usr/sbin/sysctl','-aN'],text=True).splitlines()
nodes={n[6:] for n in actual if n.startswith('debug.nvrmfb_ce')}
assert nodes==expected,(sorted(expected-nodes)[:5],sorted(nodes-expected)[:5])
readable=subprocess.check_output(['/usr/sbin/sysctl','-n']+['debug.'+n for n in sorted(expected)],text=True).splitlines()
assert len(readable)==len(expected) and all(v.strip().lstrip('-').isdigit() for v in readable)
print('NODES_PASS',mode,'expected, registered and readable',len(readable),'missing vs CE8.1',len(names-nodes))
