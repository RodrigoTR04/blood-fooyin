import os,random,re,subprocess,sys
from concurrent.futures import ThreadPoolExecutor
R,O=sys.argv[1:3]
codes={}
body=re.search(r'enum Type : uint8_t\s*\{(.*?)\};',open(R+'/include/core/scripting/expression.h').read(),re.S).group(1)
for i,n in enumerate(re.findall(r'(\w+)(?:\s*=\s*0)?,',body)): codes[n]=i
src=open(R+'/tests/core/scriptparsertest.cpp').read()
recs=[m.replace('\\"','"').replace('\\n','\n') for m in re.findall(r'u"((?:[^"\\]|\\.)*)"',src)]+re.findall(r'uR"\((.*?)\)"',src)
rnd=random.Random(2)
dates=['"2024"','"2024-03"','"2024-03-31 02:30"','"2024-11-03 01:30:00"','"2023-10-29 02:15"','"1999-12-31 23:59:59"','"2024-02-30"','2024','"0001-01-01"','"9999"','"1969-07-20 20"','"0000"']
common=['%title%','%artist%','%<genre>%','title','Artist','"a b"','é','ß','日本','🎵',' ',' ','(',')',',','"','\\','%','<','>','[',']','$','-','+','/','5','LIMIT 3','x','ALL']
fmt=common+['$if(','$num(','$nope(','\\<','<b>','</b>','\n','\n// c\n','$add(1,2)','[%x%]']
qry=common+dates+[' IS ',' HAS ',' HAS ANY ',' HAS WORD ',' IN (',' NOT ','!',' AND ',' OR ',' XOR ',' MISSING ',' PRESENT ',' BEFORE ',' AFTER ',' SINCE ',' DURING ',' DURING LAST ',' DURING LAST 3 ',' LAST ',' WEEKS ',' MONTHS ',' YEAR ',' HOURS ',' BETWEEN ',' STARTS WITH ',' ENDS WITH ',' ENDS ',' > ',' >= ',' LESS ',' = ',' SORT BY ',' SORT- ',' SORT DESCENDING BY ',' SORT ']
def hangs(r):  # The C++ parser never returns for an open quote after `<` in a function's arguments.
    return '$' in r and any(c=='<' and r[i:].count('"')%2 for i,c in enumerate(r))
def gen(bits,n): return [''.join(rnd.choice(bits) for _ in range(rnd.randint(1,11))) for _ in range(n)]
sets={'script':recs+gen(fmt,12000),'query':recs+gen(qry,20000)}
# Variable names are uppercased and function names lowercased, so this covers every character's case.
sets['script']+=[t%chr(c) for c in range(0xa1,0x1ffff) if not 0xd800<=c<0xe000 and chr(c).isalpha() and not(0x3400<=c<0xa000 or 0xac00<=c<0xd7a4) for t in ('%%a%sb%%','$q%s(')]
for k in sets: sets[k]=[r.rstrip(' \t\r\n') for r in sets[k] if '\0' not in r and not hangs(r)]
def close(x,y):
    n=re.compile(r'-?\d{9,}')
    return n.sub('#',x)==n.sub('#',y) and all(abs(int(a)-int(b))<20000 for a,b in zip(n.findall(x),n.findall(y)))
def run(job):
    what,tz=job; f=f'{O}/{what}.in'; env=dict(os.environ,TZ=tz)
    a=subprocess.run([O+'/parse_oracle',f,what[0]],capture_output=True,env=env,timeout=80)
    b=subprocess.run([O+'/parity',what,f],capture_output=True,env=env,timeout=80)
    if a.returncode or b.returncode: return what,tz,-1,[('exit',a.returncode,b.returncode,a.stderr[-300:],b.stderr[-600:])]
    a=a.stdout.decode().split('\x1e')[:-1]
    b=re.sub(r'ExprKind\.(\w+)',lambda m:str(codes[m.group(1)]),b.stdout.decode()).split('\x1e')[:-1]
    d=[(r,x,y) for r,x,y in zip(sets[what],a,b) if x!=y and not ('LAST' in r and close(x,y))]
    return what,tz,len(d)+abs(len(a)-len(b)),d
for k,v in sets.items(): open(f'{O}/{k}.in','wb').write('\x1e'.join(v).encode())
bad=0
jobs=[('script','UTC')]+[('query',z) for z in ('UTC','Europe/Madrid','America/New_York','Australia/Lord_Howe')]
with ThreadPoolExecutor(5) as ex:
    for what,tz,n,d in ex.map(run,jobs):
        bad+=n!=0; print(what,tz,'records',len(sets[what]),'differences',n)
        for x in sorted({t[0]:t for t in d}.values(),key=lambda t:len(str(t[0])))[:5]: print('   ',*map(repr,x),sep='\n    ')
sys.exit(bad>0)
