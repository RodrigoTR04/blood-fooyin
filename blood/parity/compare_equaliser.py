"""Compares the equaliser with the C++ version. Usage: compare_equaliser.py BUILD [SEED]"""
import random,subprocess,sys
from array import array
from concurrent.futures import ThreadPoolExecutor
O=sys.argv[1]; rnd=random.Random(int(sys.argv[2]) if len(sys.argv)>2 else 1)
def job(n):
    r=random.Random(rnd.random()+n); rate=r.choice([8000,22050,44100,48000,88200,96000,192000]); ch=r.choice([1,2,2,3,6]); frames=r.choice([1,500,5000,20000,60000])
    f=f'{O}/eq{n}.f32'; array('f',[r.uniform(-1,1) for _ in range(frames*ch)]).tofile(open(f,'wb'))
    c=[f,str(rate),str(ch),str(round(r.uniform(-12,6),2))]+[str(r.choice([0,0,round(r.uniform(-20,20),1)])) for _ in range(18)]
    a,b=[array('f',subprocess.run(x,capture_output=True,timeout=60,check=True).stdout) for x in ([O+'/equaliser_oracle']+c,[O+'/parity','equalise']+c)]
    top=max((abs(x) for x in a),default=0) or 1
    return rate,ch,frames,len(a)//ch,len(b)//ch,max((abs(x-y) for x,y in zip(a,b)),default=0)/top
with ThreadPoolExecutor(6) as ex: all=list(ex.map(job,range(60)))
print('runs',len(all),'largest difference next to the loudest sample %.2e'%max(x[5] for x in all),'other lengths',sum(x[3]!=x[4] for x in all),'missing frames, C++',sum(x[3]!=x[2] for x in all),'port',sum(x[4]!=x[2] for x in all))
for x in [x for x in all if x[3]!=x[4] or x[5]>1e-5][:8]: print('  rate %d channels %d frames %d: C++ %d port %d, difference %.2e'%x)
sys.exit(any(x[5]>1e-5 for x in all))
