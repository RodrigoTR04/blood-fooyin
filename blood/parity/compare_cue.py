import glob,os,random,re,subprocess,sys
R,O=sys.argv[1:3]
rnd=random.Random(int(sys.argv[3]) if len(sys.argv)>3 else 1)
sheets=[open(f,encoding='utf-8').read() for f in glob.glob(R+'/tests/data/playlists/*.cue')]
src=open(R+'/tests/core/playlist/cuedocumenttest.cpp').read()+open(R+'/tests/core/playlist/cueparsertest.cpp').read()
sheets+=re.findall(r'uR"\((.*?)\)"',src,re.S)
values=['"One"','"Two words"','plain','two plain  words','"é 日本"','""','"open','"a" "b"','"3"','5/12','"it\'s"','"tab\tin"','-7.5 dB','"-8.50 dB"','0.98','x','"½"']
fields=['GENRE','DATE','COMMENT','DISCNUMBER','DISCTOTAL','ALBUM','ALBUMARTIST','ARTIST','MOOD','PERFORMER','COMPOSER','TITLE','REPLAYGAIN_ALBUM_GAIN','REPLAYGAIN_TRACK_GAIN','REPLAYGAIN_TRACK_PEAK','REPLAYGAIN_ALBUM_PEAK','TRACK','TRACKTOTAL','DISC','genre','CUESHEET','YEAR','Rating']
files=['"a.flac" WAVE','"a.flac" WAVE','"b.flac" WAVE','c.wav WAVE','"/x/../y/d.flac" FLAC','"sub/./e.flac" WAVE','""','"a.flac"']
def value(): return rnd.choice(values)
def about(ind):
    k=rnd.random()
    if k<.3: return ind+rnd.choice(['TITLE','title','PERFORMER','SONGWRITER','COMPOSER','ISRC','CATALOG','FLAGS'])+' '+value()+'\n'
    return ind+rnd.choice(['REM','Rem'])+' '+rnd.choice(fields)+rnd.choice([' ','  '])+value()+'\n'
def time(last):
    if rnd.random()<.08: return rnd.choice(['00:60:00','00:00:75','1000:00:00','0:0:0','x','01:00:00 junk','12:00'])
    t=last[0]; last[0]+=rnd.choice([0,300,1777,4500,20000])
    return '%02d:%02d:%02d'%(t//4500,t//75%60,t%75)
def sheet():
    out=''; ind,ind2=rnd.choice([('  ','    '),('  ','    '),('',''),('\t','\t\t'),('','  ')])
    for _ in range(rnd.randint(0,4)): out+=about('')
    last=[rnd.choice([0,0,0,150])]
    if rnd.random()<.95: out+='FILE '+rnd.choice(files)+'\n'
    for n in range(rnd.randint(0,5)):
        if rnd.random()<.2:
            out+='FILE '+rnd.choice(files)+'\n'; last[0]=0
        out+=ind+'TRACK '+rnd.choice(['%02d'%(n+1)]*9+['1','x','"3"'])+' '+rnd.choice(['AUDIO']*12+['audio','MODE1/2352',''])+'\n'
        body=[about(ind2) for _ in range(rnd.randint(0,3))]
        if rnd.random()<.3: body.append(ind2+'INDEX 00 '+time(last)+'\n')
        if rnd.random()<.05: body.append('FILE '+rnd.choice(files)+'\n')
        if rnd.random()<.95: body.append(ind2+'INDEX 01 '+time(last)+'\n')
        if rnd.random()<.3: rnd.shuffle(body)
        out+=''.join(body)
    for _ in range(rnd.choice([0,0,0,2])): out+=about('')
    if rnd.random()<.2: out=out.replace('\n','\r\n')
    if rnd.random()<.2: out=out.rstrip('\r\n')
    return out
sheets+=[sheet() for _ in range(9000)]
plain=['One','Two words','','with "quotes"','new\nline','é']
def change():
    names=rnd.sample(['TITLE','ARTIST','ALBUM','ALBUMARTIST','GENRE','DATE','COMPOSER','PERFORMER','COMMENT','DISCNUMBER','MOOD','ISRC','REPLAYGAIN_TRACK_GAIN','REPLAYGAIN_ALBUM_GAIN','TRACKTOTAL'],rnd.randint(1,4))
    if rnd.random()<.05: names.append(rnd.choice(['TRACKNUMBER','A B','X\nY','']))
    return '\x1c'.join(n+'='+'\x1d'.join(rnd.choice(plain) for _ in range(rnd.choice([0,1,1,1,2]))) for n in names)
def scope(usual): return usual if rnd.random()<.4 else ';'.join(rnd.choice(['%s',' %s ']).replace('%s',rnd.choice([str.upper,str.lower])(n)) for n in rnd.sample(['TITLE','ARTIST','ALBUM','ALBUMARTIST','GENRE','DATE','COMPOSER','PERFORMER','COMMENT','DISCNUMBER','MOOD','ISRC','REPLAYGAIN_TRACK_GAIN','TRACKTOTAL'],rnd.randint(0,7)))
recs=[k+rnd.choice('00012')+s for s in sheets for k in 'PF']+['\x1f'.join(['E%d'%rnd.randint(0,4),change(),s,scope('ALBUM;ALBUMARTIST;DISCNUMBER;DISCTOTAL;REPLAYGAIN_ALBUM_GAIN;REPLAYGAIN_ALBUM_PEAK'),scope('DATE;GENRE;COMPOSER;PERFORMER;COMMENT')]) for s in sheets]
def joined():
    several=lambda: '\x1d'.join(rnd.choice(plain) or 'x' for _ in range(rnd.choice([0,1,1,2])))
    same=several(); at=0; out=[]; rate=rnd.choice([44100,48000,96000,37000,8000])
    gaps=rnd.random()<.3
    for _ in range(rnd.choice([1,2,3,5,12,99,100]) if rnd.random()<.2 else rnd.randint(1,4)):
        out.append('\x1c'.join([str(at),rnd.choice(plain),rnd.choice([same,several()]),rnd.choice(plain),several(),several(),rnd.choice(['','2001','1999-02-03']),rnd.choice(['','1','02']),several()]+([str(max(at-rnd.choice([1,588,88200,rnd.randint(0,10**6),-5]),0))] if gaps and out else [])))
        at+=rnd.choice([rnd.randint(1,2000),rnd.randint(1,10**7),rnd.randint(1,10**7),rnd.randint(1,10**7),rnd.randint(1,10**7),rate*59999 if rnd.random()<.1 else 12345])
    return '\x1f'.join([rnd.choice(['a.flac','a.MP3','b.aiff','c.d.aif','x','q\"x.flac','é.opus']),str(rate),rnd.choice('01')]+out)
recs+=['W'+joined() for _ in range(6000)]
f=O+'/cue.in'; open(f,'wb').write('\x1e'.join(recs).encode())
env=dict(os.environ,XDG_CONFIG_HOME=O+'/noconfig')
a=subprocess.run([O+'/cue_oracle',f],capture_output=True,timeout=60,env=env); b=subprocess.run([O+'/parity','cue',f],capture_output=True,timeout=60)
if a.returncode or b.returncode: print('exit',a.returncode,b.returncode,a.stderr[-300:],b.stderr[-600:]); sys.exit(1)
a,b=[x.stdout.decode().split('\x1e')[:-1] for x in (a,b)]
d=[(r,x,y) for r,x,y in zip(recs,a,b) if x!=y]
n=len(d)+abs(len(a)-len(b))
print('sheets',len(sheets),'records',len(recs),'with tracks',sum(bool(x) for x in a),'refused',sum(x=='refused' for x in a),'differences',n)
for x in sorted(d,key=lambda t:len(t[0]))[:6]: print('   ',*map(repr,x),sep='\n    ')
sys.exit(n>0)
