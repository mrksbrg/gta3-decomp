# plants faults in the new half of a comparing program, one at a time: python3 mut.py PROGRAM.cpp [n] [flags...]; says which ones it finds
import re,subprocess,sys,random,os
from concurrent.futures import ThreadPoolExecutor
f=sys.argv[1]; n=int(sys.argv[2]) if len(sys.argv)>2 else 60; fl=sys.argv[3:]
s=open(f).read(); m=re.search(r'namespace (New|B)\s*\{',s); a=m.end(); z=s.find('// END OF NEW',a); z=z if z>0 else s.rindex('int main(')
k=s.find("// NEW CODE",a); a=k if k>0 else a; t=s[a:z]; code=re.sub(r'//[^\n]*|/\*.*?\*/|"(?:\\.|[^"\\\n])*"|(?m:^#[^\n]*$)',lambda k:' '*len(k[0]),t,flags=re.S)
R=[(r'(?<![-+<>=!*/&|])<(?![<=\w])','<='),(r'<=','<'),(r'(?<![->])>(?![>=])','>='),(r'(?<!>)>=','>'),(r'==','!='),(r'!=','=='),(r'&&','||'),(r'\|\|','&&'),(r'(?<![\w+)\]] )(?<!\+)\+(?![+=])','-'),(r' \+ ',' - '),(r' - ',' + '),(r' \* ',' + '),(r' / ',' * '),(r'\+\+','--'),(r'\+=','-='),(r'-=','+='),(r'\btrue\b','false'),(r'\bfalse\b','true'),(r'\bTRUE\b','FALSE'),(r'\bFALSE\b','TRUE'),(r'\bcontinue;',';'),(r'\bbreak;',';'),(r'(?<![\w.])(\d+\.\d*)f',lambda k:str(float(k[1])+0.5)+'f'),(r'(?<![\w.\[x])(\d+)(?![\w.\]])',lambda k:str(int(k[1])+1)),(r'(?m)^\t+[\w>.\[\]-]+ [-+*]?= [^;{}\n]+;$',';'),(r'(?m)^\t+(?!return|else|delete)[\w.:>-]+\([^;{}\n]*\);$',';'),(r'!(?=[\w(])','')]
M=[]
for p,w in R:
    for k in re.finditer(p,code):
        r=w(k) if callable(w) else w
        M.append((a+k.start(),a+k.end(),r))
pp=subprocess.run(['clang++','-std=c++14','-E','-w',*fl,f],capture_output=True,text=True).stdout; on=set(); ln=0; me=False
for l in pp.split('\n'):
    k=re.match(r'# (\d+) "([^"]*)"',l)
    if k: ln=int(k[1]); me=k[2].endswith(f); continue
    if me and l.strip(): on.add(ln)
    ln+=1
M=[q for q in M if s.count('\n',0,q[0])+1 in on] # only lines that this setting compiles
random.Random(1).shuffle(M); tot=len(M); M=M[:n]
# a fault may loop for ever: such a program ends itself after 20 seconds, or when it asks for a block of more than 128 MB
GUARD='''#include <cstdlib>
#include <new>
#include <unistd.h>
static unsigned guard_ = alarm(20);
void *operator new(std::size_t n) { if (n > (std::size_t(128) << 20)) std::abort(); return std::malloc(n); }
void operator delete(void *p) noexcept { std::free(p); }
void operator delete(void *p, std::size_t) noexcept { std::free(p); }
'''
def one(i):
    b,e,r=M[i]; q='mut_%s_%d'%(os.path.basename(f)[:-4],i); open(q+'.cpp','w').write(GUARD+s[:b]+r+s[e:])
    c=subprocess.run(['clang++','-std=c++14','-O1','-w',*fl,q+'.cpp','-o',q],capture_output=True,text=True)
    if c.returncode: res='nocompile'
    else:
        try: o=subprocess.run(['bash','-c','./%s | head -c 3000; r=${PIPESTATUS[0]}; echo; echo RC=$r'%q],capture_output=True,text=True,errors='replace',timeout=40); res='missed' if 'RC=0' in o.stdout and 'same' in o.stdout else 'found'
        except subprocess.TimeoutExpired: res='found'
    for x in (q,q+'.cpp'):
        if os.path.exists(x): os.remove(x)
    l=s.count('\n',0,b)+1; return res,'%s:%d `%s` -> `%s`   %s'%(f,l,s[b:e].strip()[:60],r.strip() if r!=';' else 'nothing',s.split('\n')[l-1].strip()[:110])
with ThreadPoolExecutor(5) as ex: R_=list(ex.map(one,range(len(M))))
c=lambda w: sum(r==w for r,_ in R_)
print('%s %s: %d faults planted of %d possible, %d found, %d missed, %d do not compile'%(f,' '.join(fl),len(M)-c('nocompile'),tot,c('found'),c('missed'),c('nocompile')))
for r,x in R_:
    if r=='missed': print('  missed',x)
