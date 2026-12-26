# Compares `parity decode` with ffmpeg's own output for every file in a folder.
import subprocess,sys,os,array
from concurrent.futures import ThreadPoolExecutor
parity,folder=sys.argv[1:3]
def one(n):
    f=os.path.join(folder,n)
    ch=int(subprocess.run(['ffprobe','-v','error','-select_streams','a:0','-show_entries','stream=channels','-of','csv=p=0',f],capture_output=True,text=True).stdout.strip().split(',')[0])
    a=subprocess.run(['ffmpeg','-v','quiet','-i',f,'-map','0:a:0','-f','f32le','-c:a','pcm_f32le','-'],capture_output=True).stdout
    r=subprocess.run([parity,'decode',f],capture_output=True); b=r.stdout
    fa,fb=len(a)//4//ch,len(b)//4//ch
    if a==b: return n,fa,fb,'identical'
    x,y=array.array('f',a),array.array('f',b)
    m=min(len(x),len(y)); i=next((i for i in range(m) if x[i]!=y[i]),m)
    worst=max((abs(p-q) for p,q in zip(x,y)),default=0)
    return n,fa,fb,f'first difference at frame {i//ch}, largest {worst:.3g}'+(f' exit {r.returncode} {r.stderr[-200:]}' if r.returncode else '')
bad=0
with ThreadPoolExecutor(6) as ex:
    for r in ex.map(one,sorted(os.listdir(folder))): bad+=r[3]!='identical'; print('%-16s ffmpeg %7d  blood %7d  %s'%r)
sys.exit(bad>0)
