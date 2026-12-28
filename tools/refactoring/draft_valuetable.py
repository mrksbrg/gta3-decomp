"""Drafts a step of Recipe W (playbook.md): a switch whose cases only give a constant becomes a table of values.

    python tools/refactoring/draft_valuetable.py src/control/PickupGoods.cpp CPickups::ModelForWeapon eWeaponType int32 ModelsForWeapons
                                                 FILE                        FUNCTION                 type of the input, of the value, name of the table

Only a help for typing. Read what it writes: nobody trusts it, constants.py compares its result with the old code.
"""
import re,sys,os
sys.path.insert(0,os.path.dirname(os.path.abspath(__file__)))
from constants import HELPER_TEXT as H
def convert(path,fn,key,val,name):
    raw=open(path,"rb").read().decode("latin-1"); crlf="\r\n" in raw; L=raw.replace("\r\n","\n").split("\n")
    a=next(i for i,l in enumerate(L) if re.search(r"^(?!\s).*\b%s\(.*\)\s*\{?$"%re.escape(fn),l) and (L[i+1].startswith("{") or l.endswith("{"))); e=next(i for i in range(a,len(L)) if L[i].startswith("}"))
    s=next(i for i in range(a,e) if re.match(r"\s*switch\s*\(",L[i])); sel=re.match(r"\s*switch\s*\(\s*(.*?)\s*\)\s*\{?$",L[s])[1]; end=next(i for i in range(s,e) if re.match(r"\t\}\s*$",L[i]))
    before=[l for l in L[a:s]]; after=L[end+1:e]; rows=[]; keys=[]; target=None; other=None; note=""
    text="\n".join(L[s+(1 if L[s].rstrip().endswith("{") else 2):end])
    for m in re.finditer(r"case\s+([\w:]+)\s*:|(default)\s*:|return\s+([^;]+);|([\w>.\-\[\]]+)\s*=\s*([^;=]+);|(break;)|(//[^\n]*)|(#[^\n]*)|(\S)",text):
        if m[1] or m[2]: keys.append(m[1] or "default"); rows.append(None)  # its row, in its place among the #if lines
        elif m[3] or m[4]:
            v=(m[3] or m[5]).strip(); target=m[4] or target
            for k in keys:
                if k=="default": other=v
                rows[rows.index(None)]="" if k=="default" else "\t{ %s, %s },"%(k,v)
            keys=[]
        elif m[6] and keys==["default"]: rows[rows.index(None)]=""; keys=[]
        elif m[7]: rows.append("\t"+m[7])
        elif m[8]: rows.append(m[8])
        elif m[9]: raise SystemExit("not a table: %r"%m[9])
    if None in rows: raise SystemExit("not a table: a label without a value")
    rows=[r for r in rows if r]; j=a
    while j and L[j-1].strip() and not L[j-1].startswith(("}","#","//")): j-=1
    while after and not after[0].strip(): after=after[1:]
    if other is None: other=target if target else (re.match(r"\s*return\s+(.*);",after[0]) or [0,None])[1]; after=after if target else after[1:]
    use="FindValue<%s, %s>(%s, %s, %s)"%(key,val,name,sel,other); body=["\t%s = %s;"%(target,use)] if target else ["\treturn %s;"%use]
    new=L[:j]+["static const ValueRow<%s, %s> %s[] = {"%(key,val,name)]+rows+["};",""]+L[j:a]+before+body+after+L[e:]
    k=max(i for i,l in enumerate(new[:j]) if l.startswith('#include "'))
    if '#include "ValueTable.h"' not in new: new.insert(k+1,'#include "ValueTable.h"')
    t="\n".join(new); open(path,"wb").write((t.replace("\n","\r\n") if crlf else t).encode("latin-1"))
    if not os.path.exists("src/core/ValueTable.h"): open("src/core/ValueTable.h","wb").write(H.replace("\n","\r\n").encode())
    print(path,fn,len(rows),"rows")
if __name__=="__main__": convert(*sys.argv[1:])
