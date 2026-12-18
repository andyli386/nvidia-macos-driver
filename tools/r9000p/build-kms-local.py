# Recompile to a separate output directory. Darwin has no Linux external return thunk.
# Keep compiler control flow protection and every other argument from this toolchain.
import concurrent.futures as futures,os,pathlib,subprocess,shlex,sys
P=pathlib.Path
src=P(os.environ["OGKM"])/"src/nvidia-modeset"
old="_out/Darwin_x86_64"
out=P.cwd()/"kms-local"
out.mkdir(exist_ok=True)
cmds=(src/old/'compile_cmds.sh').read_text().splitlines()
def run(line):
 args=shlex.split(line.split(" && ")[0])
 assert args[0] in ('clang','clang++') and args.count('-mfunction-return=thunk-extern')==1
 args.remove('-mfunction-return=thunk-extern')
 for flag in ['-o','-MF','-MT']:
  i=args.index(flag)+1
  assert P(args[i]).parent==P(old)
  args[i]=str(out/P(args[i]).name)
 obj=P(args[args.index('-o')+1])
 with open(str(obj)+'.err','wb') as e:subprocess.run(args,cwd=src,check=True,stderr=e)
 return obj
with futures.ThreadPoolExecutor(3) as pool:objects=list(pool.map(run,cmds))
assert len(objects)==len(set(objects))==225
order=(P(__file__).resolve().parent/'kms-order.txt').read_text().splitlines()
ordered=[out/name for name in order]
if len(ordered)!=225 or set(ordered)!=set(objects):
    sys.exit('Unexpected KMS object set')
lst=out/'objs-darwin'
lst.write_text(''.join(str(f)+'\n' for f in ordered))
subprocess.run(['xcrun','libtool','-static','-o',str(out/'libnvkms-darwin.a'),'-filelist',str(lst)],check=True)
print('ok',len(objects))
