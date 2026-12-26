import random,re,subprocess,sys
R,O=sys.argv[1:3]
rnd=random.Random(int(sys.argv[3]) if len(sys.argv)>3 else 1)
src=open(R+'/tests/plugins/lyrics/lyricsparsertest.cpp').read()
recs=[re.sub(r'"\s*"','',m).replace('\\n','\n').replace('\\r','\r') for m in re.findall(r'u("(?:[^"\\]|\\.)*"(?:\s*"(?:[^"\\]|\\.)*")*)_s',src)]
recs=[r.strip('"').replace('%1','[offset:600]') for r in recs]
def time():
    m=rnd.choice(['00','0','01','1','99','','x','-1','+1',' 2','4294967296'])if rnd.random()<.15 else '%02d'%rnd.randint(0,1)
    s=rnd.choice(['5','','75','a','1.2'])if rnd.random()<.1 else '%02d'%rnd.randint(0,59)
    f=rnd.choice(['','5','1234','x','é','０','05 '])if rnd.random()<.15 else rnd.choice(['%02d','%03d'])%rnd.randint(0,99)
    return m+rnd.choice([':']*20+['::',''])+s+rnd.choice(['.']*20+[':','..',''])+f
tags=['ti','ar','al','au','length','by','re','tool','ve','offset','TI','x','']
words=['Hello','world','two words',' ','  ','é','日本','🎵','&apos;s','[Chorus]','(x)','<b>','[',']','<','>','a:b','\t','\u00a0','\r','\u3000','[x:y]','[ti:','-',"don't"]
def piece():
    k=rnd.random()
    if k<.3: return '['+time()+']'
    if k<.5: return '<'+time()+'>'
    if k<.55: return '['+time()+'>'
    if k<.65: return '['+rnd.choice(tags)+':'+rnd.choice(['x','+200','-600','600','9'*20,'+','a [b]','','1 ',' 5'])+']'
    return rnd.choice(words)
def neat():
    kind=rnd.random()
    if kind<.4: return '['+time()+']'+' '.join(rnd.choice(words[:9]) for _ in range(rnd.randint(0,6)))
    if kind<.7: return '['+time()+']'+''.join('<'+time()+'>'+rnd.choice(['',' '])+rnd.choice(words[:9]) for _ in range(rnd.randint(0,5)))
    return ''.join('['+time()+']'+rnd.choice(words[:9]) for _ in range(rnd.randint(1,5)))+'['+time()+']'
for _ in range(30000):
    f=rnd.choice([neat,lambda:''.join(piece() for _ in range(rnd.randint(0,7)))])
    recs.append(rnd.choice(['','','[offset:%d]\n'%rnd.randint(-3000,3000)])+rnd.choice(['\n','\r\n']).join(f() for _ in range(rnd.randint(0,6)))+rnd.choice(['','\n','\n\n']))
# Without İ, which the C++ version cuts names short for.
names=['Hello','hello world','Héllo','HELLO','日本語','🎵 x','','a','The Beatles','Beatles, The','ß','Straße (Live)','STRASSE','straße']
def scramble(s):
    s=list(s)
    for _ in range(rnd.randint(0,4)):
        if s and rnd.random()<.5: s.pop(rnd.randrange(len(s)))
        else: s.insert(rnd.randint(0,len(s)),rnd.choice('abé日🎵 X'))
    return ''.join(s)
pairs=[rnd.choice(names)+'\x1f'+rnd.choice(names) for _ in range(500)]+[n+'\x1f'+scramble(n) for n in names for _ in range(300)]
bad=0
for what,sets in (('lyrics',recs),('similar',pairs)):
    f=f'{O}/{what}.in'; open(f,'wb').write('\x1e'.join(sets).encode())
    a=subprocess.run([O+'/lyrics_oracle',f]+(['x'] if what=='similar' else []),capture_output=True,timeout=60)
    b=subprocess.run([O+'/parity',what,f],capture_output=True,timeout=60)
    if a.returncode or b.returncode: print(what,'exit',a.returncode,b.returncode,b.stderr[-600:]); sys.exit(1)
    a,b=[x.stdout.decode().split('\x1e')[:-1] for x in (a,b)]
    d=[(r,x,y) for r,x,y in zip(sets,a,b) if x!=y]
    n=len(d)+abs(len(a)-len(b)); bad+=n
    print(what,'records',len(sets),'differences',n)
    for x in sorted(d,key=lambda t:len(t[0]))[:6]: print('   ',*map(repr,x),sep='\n    ')
sys.exit(bad>0)
