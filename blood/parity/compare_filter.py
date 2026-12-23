"""Compares filter columns with the C++ version. Usage: compare_filter.py BUILD [SEED]"""
import os,random,subprocess,sys
O=sys.argv[1]; rnd=random.Random(int(sys.argv[2]) if len(sys.argv)>2 else 1)
artists=['The Beatles','beatles','Björk','bjork','Uffie','A','Zé','10cc','2Pac','坂本 龍一','Ünal',' spaced ','a & b']
T=O+'/filter.tracks'; blocks=[]
for i in range(400):
    b=['path=/m/%s/%s/%d.flac'%(rnd.choice('aBc'),rnd.choice(['x','Y z','10','9']),i),'title=%s %d'%(rnd.choice(['Song','song','Été','2nd','x||y']),rnd.randint(1,30))]
    b+=['artist='+a for a in rnd.sample(artists,rnd.choice([0,1,1,2]))]
    if rnd.random()<.3: b.append('albumartist='+rnd.choice(artists))
    if rnd.random()<.9: b.append('album='+rnd.choice(['One','one','Two','10','9','Ünd','Und']))
    b+=['genre='+g for g in rnd.sample(['Rock','rock','Jazz','Pop'],rnd.choice([0,1,2]))]
    b+=['date='+rnd.choice(['1999','2010-06-14','']),'track=%s'%rnd.choice(['1','02','10','','A1']),'disc=%s'%rnd.choice(['1','2','']),'duration=1000']
    blocks.append('\n'.join(b))
open(T,'w').write('\n\n'.join(blocks)+'\n')
parts=['%albumartist%','%artist%','%<artist>%','%<genre>%','[%album%][ (%year%)]','%title%','[%disc%.][$num(%track%,2). ]%title%','$left(%album%,1)','x','','%year%',' %album% ']
S=['%<genre>%','%<albumartist>%','%<artist>%','%album%','%date%','%year%','$left(%title%,1)','%<artist>% - %album%','[%<genre>%]']
S+=[' '.join(rnd.choice(parts) for _ in range(rnd.randint(1,2))) for _ in range(150)]
def column(): return '\x1d'.join([rnd.choice(parts[:9]),rnd.choice(['','','%year%','%title%','[%album%]','%<genre>%','x']),rnd.choice(['','','%album%','%<genre>%','$left(%title%,1)'])])
S+=['\x1c'.join(column() for _ in range(rnd.choice([1,1,2,2,3]))) for _ in range(400)]
# With what's about all the tracks of a row.
totals=['%trackcount%','%playtime%','%genres%','[%album% ](%trackcount%)','%<genre>% %trackcount%','$num(%trackcount%,3)','$if(%trackcount%,y,n)']
S+=['\x1c'.join(rnd.choice([column(),rnd.choice(totals),rnd.choice(totals)+'\x1d'+rnd.choice(['','%album%','%trackcount%'])+'\x1d'+rnd.choice(['%album%','%<genre>%','']),'%artist%\x1d'+rnd.choice(totals)]) for _ in range(rnd.choice([1,2,2,3]))) for _ in range(400)]
f=O+'/filter.in'; open(f,'w').write('\x1e'.join(S))
env=dict(os.environ,TZ='UTC',LC_ALL='en_US.UTF-8',XDG_CONFIG_HOME=O+'/noconfig')
a,b=[subprocess.run([O+'/'+x,'filter',f,T],capture_output=True,timeout=60,env=env,cwd='/') for x in ('filter_oracle','parity')]
if a.returncode or b.returncode: print('exit',a.returncode,b.returncode,a.stderr[-400:],b.stderr[-400:]); sys.exit(1)
a,b=[x.stdout.decode().split('\x1e') for x in (a,b)]
d=[x for x in zip(S,a,b) if x[1]!=x[2]]
print('filters',len(S),'nodes',sum(x.count('\n') for x in a),'differences',len(d)+abs(len(a)-len(b)))
for s,x,y in d[:4]:
    p=[(i,m,n) for i,(m,n) in enumerate(zip(x.split('\n'),y.split('\n'))) if m!=n][:3]; print('  ',repr(s),*p,sep='\n     ')
sys.exit(bool(d))
