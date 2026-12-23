import random,re,subprocess,sys
R,O=sys.argv[1:3]
hdr=open(R+'/include/core/scripting/scriptscanner.h').read()
codes={int(n):k for k,n in re.findall(r'Tok(\w+)\s*=\s*(\d+)',hdr)}
rnd=random.Random(1)
src=open(R+'/tests/core/scriptparsertest.cpp').read()
recs=[m.replace('\\"','"').replace('\\n','\n') for m in re.findall(r'u"((?:[^"\\]|\\.)*)"',src)]+re.findall(r'uR"\((.*?)\)"',src)
n=len(recs)
kw="AFTER AND ANY ALL ASCENDING BEFORE BETWEEN BY DAY DAYS DESCENDING DURING ENDS EQUAL GREATER HAS HOUR HOURS IN IS LAST LESS LIMIT MINUTE MINUTES MISSING MONTH MONTHS NOT OR PRESENT SECOND SECONDS SINCE SORT STARTS WEEK WEEKS WITH WORD XOR YEAR YEARS S".split()
bits=kw+[k[:-1] for k in kw]+list('%<>$,"()[]/:=!*+-\\')+['//','\n','\r\n','\t',' ',' ','title','é','É','ǲ','ß','Ж','ж','日本','🎵','ÀB','Z','q','1','\n//']
for _ in range(20000): recs.append(''.join(rnd.choice(bits) for _ in range(rnd.randint(1,12))))
# Trailing whitespace makes the C++ scanner read past the end of its string, so its result isn't defined.
recs=[r.rstrip(' \t\r\n') for r in recs if '\0' not in r]
open(O+'/in.bin','wb').write('\x1e'.join(recs).encode())
bad=0
for i,m in enumerate(['preserve','layout','all']):
    a=subprocess.run([O+'/oracle',O+'/in.bin',str(i)],capture_output=True,check=True).stdout.decode()
    b=subprocess.run([O+'/parity','scan-'+m,O+'/in.bin'],capture_output=True,check=True).stdout.decode()
    a=[[(codes[int(t.split(':',1)[0])],t.split(':',1)[1]) for t in r.split('\x1f')[:-1]] for r in a.split('\x1e')[:-1]]
    b=[[(t.split(':',1)[0].replace('TokenKind.',''),t.split(':',1)[1]) for t in r.split('\x1f')[:-1]] for r in b.split('\x1e')[:-1]]
    d=[(r,x,y) for r,x,y in zip(recs,a,b) if x!=y]
    bad+=len(d); print(m,'records',len(a),len(b),'differences',len(d))
    for r,x,y in d[:4]: print('  in ',repr(r)); print('  c++',x); print('  bld',y)
print('from tests:',n); sys.exit(bad>0)
