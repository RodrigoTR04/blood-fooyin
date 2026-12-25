"""Compares autoplaylists with the C++ version. Usage: compare_auto.py REPO BUILD [SEED]"""
import os,random,re,subprocess,sys
R,O=sys.argv[1:3]; rnd=random.Random(int(sys.argv[3]) if len(sys.argv)>3 else 1)
ENV={'TZ':'UTC','LC_ALL':'en_US.UTF-8','LANG':'en_US.UTF-8','XDG_CONFIG_HOME':O+'/noconfig','HOME':os.environ['HOME']}
genres=['Rock','Jazz','Hip-Hop','Art Pop','日本','Chanson']; artists=['The Beatles','Björk','Uffie','A','Zé','坂本 龍一']
tracks=[]
for i in range(60):
    t=['path=/m/%s/%02d.%s'%(rnd.choice('abc'),i,rnd.choice(['flac','mp3','opus'])),'title=%s %d'%(rnd.choice(['Song','Été','moon (Live)','x']),rnd.randint(1,9)),'artist='+rnd.choice(artists),'album='+rnd.choice(['One','Two','']),'genre='+rnd.choice(genres),'genre='+rnd.choice(genres),'date='+rnd.choice(['1999','2010-06-14','2024-02-29','']),'track=%d'%rnd.randint(1,20),'duration=%d'%rnd.randint(1000,900000),'bitrate=%d'%rnd.choice([128,320,900]),'samplerate=%d'%rnd.choice([44100,48000]),'channels=2']
    if rnd.random()<.4: t.append('extra:MOOD='+rnd.choice(['Happy','Calm']))
    tracks.append('\n'.join(t))
T=O+'/auto.tracks'; open(T,'w').write('\n\n'.join(tracks)+'\n')
def rule():
    k=rnd.random()
    if k<.35: return '%s %s "%s"'%(rnd.choice(['artist','genre','title','mood','extension']),rnd.choice(['IS','HAS','NOT HAS','STARTS WITH','ENDS WITH','HAS WORD','NOT IS']),rnd.choice(genres+artists+['o','song','flac','(live)','happy']))
    if k<.5: return '%s %s %d'%(rnd.choice(['bitrate','duration_s','year','track']),rnd.choice(['>','<','>=','<=','IS']),rnd.choice([128,320,300,2010,5]))
    if k<.6: return '%s %s'%(rnd.choice(['mood','date','album','lyrics']),rnd.choice(['PRESENT','MISSING']))
    if k<.7: return 'genre %sIN ("Rock", "Jazz")'%rnd.choice(['','NOT '])
    if k<.8: return 'date %s "%s"'%(rnd.choice(['BEFORE','AFTER','SINCE','DURING']),rnd.choice(['2000-01-01','2010','2024-02-29']))
    if k<.85: return rnd.choice(['ALL','song','"Song 3"','','title IS','artist HAS','(','genre IN ()','title =','x AND','date DURING LAST','rating >= 4','playcount IS 0'])
    return '(%s %s %s)'%(rule(),rnd.choice(['AND','OR','XOR']),rule())
def query():
    q=rule()
    for _ in range(rnd.choice([0,0,1,2])): q+=rnd.choice([' AND ',' OR ',' '])+rule()
    if rnd.random()<.25: q+=' LIMIT %s'%rnd.choice([1,5,10,1000,0,-1,'x'])
    return q
def sort(): return rnd.choice(['','','SORT BY %title%','SORT+ artist','SORT- playcount','SORT- bitrate','SORT DESCENDING BY %genre% - %title%','SORT BY $num(%track%,3)','SORT','SORT BY','SORT BY $if(','SORT- %date%'])
def before(): return ' '.join(map(str,rnd.sample(range(60),rnd.choice([0,5,30,60]))))
def layout():
    # Longer ones, with everything that has brackets or an AND of its own.
    def one(): return rnd.choice([rule(),rule(),'year BETWEEN 1990 AND 2000','date BETWEEN "2001" AND "2010"','$if(%a%,(b AND c),d) IS x','%"a AND b"% IS 1','[%title% OR x] IS y','title IS "a (b) OR \\" c"','NOT artist IS A','(ALL)','((genre IS Jazz))'])
    q=one()
    for _ in range(rnd.randint(0,4)):
        q+=rnd.choice([' ','  ','\n','\t ',''])+rnd.choice(['AND','OR','XOR','AND','# note\nAND'])+rnd.choice([' ','\n  ',' ',' # why\n'])+one()
        if rnd.random()<.3: q='('+q+rnd.choice([')',' )','\n)'])
        if rnd.random()<.1: q='NOT '+q
    if rnd.random()<.2: q+=' '+sort()
    if rnd.random()<.2: q+=' LIMIT 5'
    if rnd.random()<.05: q=q[:rnd.randrange(len(q))]
    return q
sets={'auto':['\x1f'.join([query(),sort(),rnd.choice('01'),before()]) for _ in range(2500)],
      'layout':[layout()+'\x1f' for _ in range(6000)],
      'problem':['\x1f'.join([query(),sort()]) for _ in range(8000)]}
bad=0
def run(cmd):
    r=subprocess.run(cmd,capture_output=True,timeout=60,env=ENV,cwd='/')
    if r.returncode: print(cmd,'exit',r.returncode,r.stderr[-500:]); sys.exit(1)
    return r.stdout.decode().split('\x1e')
def report(what,recs,a,b,extra=''):
    global bad; assert min(len(a),len(b))>=len(recs),(what,len(recs),len(a),len(b))
    d=[x for x in zip(recs,a,b) if x[1]!=x[2] and x[1]!='throws']; bad+=len(d)
    print(what,'records',len(recs),extra,'differences',len(d))
    for x in sorted(d,key=lambda t:len(t[0]))[:5]: print('   ',*map(repr,x),sep='\n    ')
for what,recs in sets.items():
    f=f'{O}/{what}.in'; open(f,'wb').write('\x1e'.join(recs).encode()); more=[T] if what=='auto' else []
    a=run([O+'/eval_oracle',what,f]+more); b=run([O+'/parity','laid-out' if what=='layout' else what,f]+more)
    report(what,recs,a,b,'not empty %d'%sum(bool(x) for x in a)+', throws in C++ %d'%a.count('throws'))
    for r in sorted((r for r,x in zip(recs,a) if x=='throws'),key=len)[:3]: print('  throws:',repr(r))
# Each rule the port writes has to be one that the C++ rule editor reads and writes the same way.
values=['Rock','say "hi"','C:\\Music','a; b;c','5','3.5','4:30','2024-01-31','2 weeks','1 day','x y','é','0','9999-99-99','-1',';','']
recs=['%d\x1f%d\x1f%s\x1f'%(f,c,v) for f in range(26) for c in range(11) for v in values]
f=O+'/rule.in'; open(f,'wb').write('\x1e'.join(recs).encode()); written=run([O+'/parity','rule',f])
keep=[(r,w) for r,w in zip(recs,written) if w!='-']
g=O+'/rule2.in'; open(g,'wb').write('\x1e'.join(w for _,w in keep).encode()); back=run([O+'/eval_oracle','rule',g])
report('rule',[r for r,_ in keep],back,['(%s)'%w for _,w in keep],'refused %d'%(len(recs)-len(keep)))
sys.exit(bad>0)
