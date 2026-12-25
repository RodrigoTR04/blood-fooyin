# Seeks each file to several frames and finds how far the result is from the same place in a full decode.
import subprocess,sys,os,array
from concurrent.futures import ThreadPoolExecutor
parity,folder=sys.argv[1:3]
def dec(f,*a):
    x=array.array('f'); x.frombytes(subprocess.run([parity,'decode',f,*a],capture_output=True,check=True).stdout); return x[::2]
def one(n):
    f=os.path.join(folder,n); full=dec(f); out=[]
    for at in (1,500,30000,len(full)//3+11,len(full)*3//4+5):
        if at>=len(full): continue
        part=dec(f,str(at)); probe=part[3000:3800]
        # Silence fits anywhere, so the nearest place counts. Later than the start, where lossy decoders have settled after the seek.
        err=lambda o: sum((p-q)**2 for p,q in zip(probe,full[at+3000+o:at+3800+o])) if at+3000+o>=0 else 9e9
        best=min(range(-1300,1301),key=lambda o:(err(o),abs(o)))
        # AAC fills in noise that's random, so another place only counts if it fits clearly better.
        if err(0)<=err(best)*1.2: best=0
        out.append((at,best,round(err(best)/800,8),len(full)-at-len(part)))
    return n,out
bad=0
with ThreadPoolExecutor(8) as ex:
    for n,o in ex.map(one,sorted(os.listdir(folder))):
        bad+=any(b[1] or b[3] for b in o); print('%-10s'%n,' '.join(f'@{a}: off by {b}, length off by {l}' + (f' (err {e})' if e>1e-6 else '') for a,b,e,l in o))
sys.exit(bad>0)
