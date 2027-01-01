# plants faults in what a draft changes, one at a time, and says which ones a comparing program does not see: python3 plant-faults.py ../compare/NAME.cpp [how many | all] [-DSETTING ...]
# without -D a fault counts as missed only if no way to choose the settings in the line "// settings:" shows it
# run it inside the repository; the program names the commits before and after the draft in its line "// drawn:"
import re,subprocess,sys,random,os
from concurrent.futures import ThreadPoolExecutor
f=sys.argv[1]; n=60 if len(sys.argv)<3 else 10**9 if sys.argv[2]=='all' else int(sys.argv[2]); fl=sys.argv[3:]
s=open(f).read(); m=re.search(r'namespace (New|B)\s*\{',s); a=m.end(); z=s.find('// END OF NEW',a); z=z if z>0 else s.rindex('int main(')
k=s.find("// NEW CODE",a); a=k if k>0 else a; t=s[a:z]; code=re.sub(r'//[^\n]*|/\*.*?\*/|"(?:\\.|[^"\\\n])*"|(?m:^#[^\n]*$)',lambda k:' '*len(k[0]),t,flags=re.S)
R=[(r'(?<![-+<>=!*/&|])<(?![<=\w])','<='),(r'<=','<'),(r'(?<![->])>(?![>=])','>='),(r'(?<!>)>=','>'),(r'==','!='),(r'!=','=='),(r'&&','||'),(r'\|\|','&&'),(r'(?<![\w+)\]] )(?<!\+)\+(?![+=])','-'),(r' \+ ',' - '),(r' - ',' + '),(r' \* ',' + '),(r' / ',' * '),(r'\+\+','--'),(r'\+=','-='),(r'-=','+='),(r'\btrue\b','false'),(r'\bfalse\b','true'),(r'\bTRUE\b','FALSE'),(r'\bFALSE\b','TRUE'),(r'\bcontinue;',';'),(r'\bbreak;',';'),(r'(?<![\w.])(\d+\.\d*)f',lambda k:str(float(k[1])+0.5)+'f'),(r'(?<![\w.\[x])(\d+)(?![\w.\]])',lambda k:str(int(k[1])+1)),(r'(?m)^\t+[\w>.\[\]-]+ [-+*]?= [^;{}\n]+;$',';'),(r'(?m)^\t+(?!return|else|delete)[\w.:>-]+\([^;{}\n]*\);$',';'),(r'!(?=[\w(])','')]
M=[]
for p,w in R:
    for k in re.finditer(p,code):
        r=w(k) if callable(w) else w
        M.append((a+k.start(),a+k.end(),r))
k=re.search(r'(?m)^// settings: (.*)$',s); names=re.findall(r'\w+',k[1]) if k and not fl else []
ways=[fl] if fl else [['-D'+x for b,x in enumerate(names) if w>>b&1] for w in range(1<<len(names))]
ways.sort(key=lambda w: (-len(w))) # all settings first
def lines(fl):
    pp=subprocess.run(['clang++','-std=c++14','-E','-w',*fl,f],capture_output=True,text=True).stdout; on=set(); ln=0; me=False
    for l in pp.split('\n'):
        k=re.match(r'# (\d+) "([^"]*)"',l)
        if k: ln=int(k[1]); me=k[2].endswith(f); continue
        if me and l.strip(): on.add(ln)
        ln+=1
    return on
on=[lines(w) for w in ways]
# only what the step changes: a function that stands in the old half word for word is left out
g=lambda r,p: subprocess.run(['git','show',r+':'+p],capture_output=True,text=True,errors='replace',check=True).stdout.replace('\r\n','\n')
def funcs(t):
    L=t.split('\n'); o={}; i=0
    while i<len(L):
        if L[i]=='{' or (re.match(r'[A-Za-z].*\)\s*(const)?\s*\{$',L[i])):
            h=i
            while h>0 and L[h-1].strip() and not re.match(r'[}#/]',L[h-1]) and not L[h-1].rstrip().endswith((';','*/')): h-=1
            j=i
            while j<len(L) and not re.match(r'\}',L[j]): j+=1
            head=' '.join(L[h:i+1])
            m=re.search(r'([\w:~]+|operator\s*\S+?)\s*\(',head)
            if m and not re.match(r'(struct|enum|class|union)\b',head):
                k=m[1]
                while k in o: k+="'"
                o[k]='\n'.join(L[h:j+1])
            i=j
        i+=1
    return o
n_=lambda s: re.sub(r'\s+',' ',re.sub(r'//[^\n]*|/\*.*?\*/','',s,flags=re.S)).strip()
same_=[]; k=re.search(r'(?m)^// drawn: (\S+) (\S+) (\S+)$',s)
if k:
    A_,B_=funcs(g(k[2],k[1])),funcs(g(k[3],k[1]))
    for k_,v_ in B_.items():
        if n_(A_.get(k_,''))==n_(v_):
            p_=s.find(v_,a)
            if p_>=0: same_.append((p_,p_+len(v_)))
M=[q for q in M if not any(x<=q[0]<y for x,y in same_)]
# nor a line outside the functions that stands in the old half, too
o_=re.search(r'namespace Old\s*\{',s); old_=set(l.strip() for l in s[o_.end():m.start()].split('\n')) if o_ else set(); in_=[]
for v_ in funcs(t).values():
    p_=s.find(v_,a)
    if p_>=0: in_.append((p_,p_+len(v_)))
M=[q for q in M if any(x<=q[0]<y for x,y in in_) or s[s.rfind('\n',0,q[0])+1:s.find('\n',q[0])].strip() not in old_]
M=[q for q in M if any(s.count('\n',0,q[0])+1 in o for o in on)] # only lines that a setting compiles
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
    b,e,r=M[i]; q='mut_%s_%d'%(os.path.basename(f)[:-4],i); open(q+'.cpp','w').write(GUARD+s[:b]+r+s[e:]); l=s.count('\n',0,b)+1; res='nocompile'
    for w,o in zip(ways,on):
        if l not in o: continue
        c=subprocess.run(['clang++','-std=c++14','-O1','-w',*w,q+'.cpp','-o',q],capture_output=True,text=True)
        if c.returncode: continue
        try: o=subprocess.run(['bash','-c','./%s | head -c 3000; r=${PIPESTATUS[0]}; echo; echo RC=$r'%q],capture_output=True,text=True,errors='replace',timeout=40); res='missed' if 'RC=0' in o.stdout and 'same' in o.stdout else 'found'
        except subprocess.TimeoutExpired: res='found'
        if res=='found': break
    for x in (q,q+'.cpp'):
        if os.path.exists(x): os.remove(x)
    return res,'%s:%d `%s` -> `%s`   %s'%(f,l,s[b:e].strip()[:60],r.strip() if r!=';' else 'nothing',s.split('\n')[l-1].strip()[:110])
with ThreadPoolExecutor(5) as ex: R_=list(ex.map(one,range(len(M))))
told=[re.sub(r'\s+',' ',x) for x in re.findall(r'(?m)^// missed: (.*)$',s)] # faults that change nothing; the program says why
R_=[('told' if r=='missed' and any(t.startswith(re.sub(r'\s+',' ',x).strip()+',') for t in told) else r,x) for r,x in R_]
c=lambda w: sum(r==w for r,_ in R_)
print('%s %s: %d faults planted of %d possible, %d found, %d change nothing, %d missed, %d do not compile'%(f,' '.join(fl),len(M)-c('nocompile'),tot,c('found'),c('told'),c('missed'),c('nocompile')))
for r,x in R_:
    if r=='missed': print('  missed',x)
