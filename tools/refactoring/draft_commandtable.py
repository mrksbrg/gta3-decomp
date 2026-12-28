"""Drafts a step of Recipe J (playbook.md): writes a file with one switch over script commands as a command table.

    python tools/refactoring/draft_commandtable.py src/control/Script....cpp      # in the working tree

Only a help for typing. Read what it writes: nobody trusts it, commandtable.py compares its result with the old text.
"""
import re,sys,subprocess
def members():
    h=open("src/control/Script.h",encoding="latin-1").read().replace("\r\n","\n"); h=h[h.index("class CRunningScript\n{"):]; h=h[:h.index("\n};")]
    out=set(re.findall(r"\b([A-Za-z_]\w*)\s*\([^;{]*\)\s*(?:const)?\s*[;{]",h))|set(re.findall(r"\b(m_\w+)\b",h))|{"next","prev"}
    return out
def camel(c): return "".join(w[:1]+w[1:].lower() for w in c[len("COMMAND_"):].split("_"))
def spans(L):
    st,out=[],[]
    for i,l in enumerate(L):
        if re.match(r"#\s*if",l): st.append([i])
        elif re.match(r"#\s*el",l) and st: st[-1].append(i)
        elif re.match(r"#\s*endif",l) and st: out.append(st.pop()+[i])
    return out
def convert(path):
    raw=open(path,"rb").read().decode("latin-1"); crlf="\r\n" in raw; L=raw.replace("\r\n","\n").split("\n"); M=members(); plain=re.sub(r"\b(%s)\b"%"|".join(M),"",re.sub(r"//.*","","\n".join(L)))
    fn=[i for i,l in enumerate(L) if re.match(r"int8 CRunningScript::ProcessCommands\d+To\d+\(int32 command\)",l)]
    structural=set()
    for s in spans(L):
        if s[0]>fn[0] and any(re.match(r"\t(case|default)\b",L[j]) for j in range(s[0],s[-1])): structural.update(s)
    out,rows,names,funcs,i,under=[],[],{},[],0,{}
    while i<len(L):
        m=re.match(r"int8 CRunningScript::(ProcessCommands\d+To\d+)\(int32 command\)",L[i])
        if not m: out.append(L[i]); i+=1; continue
        funcs.append(m[1]); i+=2; local=[]; between=None
        if len(funcs)>1:   # a table of its own; an #if that began in the last switch and ends in this one stands between the two
            if rows[-1].startswith("#if"):
                between=under[len(funcs)-1]=rows[-1]
                while not out[-1].strip(): out.pop()
                if out[-1]==between: out.pop()   # nothing else stood between the switches
                else: between=None; rows+=["};","","static const CommandHandler %s[] = {"%table(len(funcs)-1)]
            if not (rows[-1].endswith("[] = {")): rows+=["};","","static const CommandHandler %s[] = {"%table(len(funcs)-1)]
        while not re.match(r"\tswitch \(command\)\s*\{",L[i]):
            if L[i].startswith("#if"):
                j=next(k for k in range(i,len(L)) if L[k].startswith("#endif")); local.append("\n".join(L[i:j+1])); i=j
            elif L[i].strip(): local.append(L[i])
            i+=1
        i+=1
        while True:   # the cases
            l=L[i]
            if re.match(r"\}$",l): i+=1; break
            if i in structural and not only_labels(L,i):
                if between and l.startswith("#endif"): rows.append(l); i+=1; between=None; continue
                rows.append(l); out.append(l); i+=1
                if out[-1].startswith("#endif"): out.append("")
                continue
            if re.match(r"\t(default):",l):
                while not re.match(r"\t\}$",L[i]): i+=1
                i+=1; assert L[i].strip()=="return -1;",(path,i,L[i]); i+=1; continue
            if l.startswith("\t/*"):
                while True:
                    rows.append(L[i]); i+=1
                    if "*/" in L[i-1]: break
                continue
            if re.match(r"\t//",l) or not l.strip(): 
                rows.append("\t"+l.strip()) if l.strip() else None; i+=1; continue
            labels=[]; note=""; choice=None
            if l.startswith("#"):   # labels that an #if chooses, with one body
                j=next(k for k in range(i,len(L)) if L[k].startswith("#endif")); choice=L[i:j+1]; labels=[re.match(r"\tcase (\w+):",x)[1] for x in choice if x.startswith("\tcase")][:1]; i=j+1
            while re.match(r"\tcase COMMAND_\w+:",L[i]):
                q=re.match(r"\tcase (COMMAND_\w+):\s*(//.*)?$",L[i]); assert q,(path,i,L[i]); labels.append(q[1]); note=q[2] or note; i+=1
            assert labels,(path,i,l)
            body=[]
            while not (re.match(r"\t(case|default)\b",L[i]) or re.match(r"\t(//case|/\*)",L[i]) or i in structural or re.match(r"\t\}$",L[i]) and re.match(r"\treturn -1;|\t*$",L[i+1]) and body and not opened(body)): body.append(L[i]); i+=1
            if re.match(r"\t\}$",L[i]) : i+=1; assert L[i].strip()=="return -1;"; i+=1
            while body and not body[-1].strip(): body.pop()
            if body[0]=="\t{": assert body[-1]=="\t}",(path,labels,body[-1]); body=body[1:-1]
            body=[b[1:] if b.startswith("\t") else b for b in body]
            if body[-1].strip()=="break;": body[-1]="\treturn -1;"
            text="\n".join(body)
            for d in local:
                q=re.search(r"(?m)^\t(\w+)\s*(\*?)(\w+)(\[\w+\])?;$",d)
                if q and re.search(r"\b%s\b"%q[3],text): text=d+"\n"+text
                elif not q and not d.startswith("#"): raise SystemExit("odd local %s: %s"%(path,d))
            text=re.sub(r"(?<![\w.:>])(~?)\b(%s)\b(?!::)"%"|".join(sorted(M,key=len,reverse=True)),r"\1script->\2",text); text=re.sub(r"\bthis\b","script",text)
            text=re.sub(r"(?<![\w.:>])g_aFfs","g_aFfs",text)
            name=camel(labels[0]); base=name
            if name in names or re.search(r"(?<!\.)(?<!->)(?<!::)\b%s\b"%name,plain): name+="Command"
            names[name]=1
            if note: out.append(note)
            out+=["static int8",name+"(CRunningScript *script, int32%s)"%(" command" if re.search(r"\bcommand\b",text) else ""),"{"]+text.split("\n")+["}",""]
            rows+=["\t{ %s, %s },"%(c,name) for c in labels] if not choice else [re.sub(r"^\tcase (\w+):.*",r"\t{ \1, %s },"%name,x) for x in choice]
    while out and not out[-1].strip(): out.pop()
    out+=["","struct CommandHandler","{","\tint32 command;","\tint8 (*run)(CRunningScript *script, int32 command);","};","","static const CommandHandler Handlers[] = {"]+rows+["};",""]
    many=len(funcs)>1   # one search for all tables: two equal ones would be a repeated block
    out+=(["template<size_t N>"] if many else [])+["static int8","RunCommand(%sCRunningScript *script, int32 command)"%("const CommandHandler (&handlers)[N], " if many else ""),"{","\tfor (const CommandHandler &handler : %s) {"%("handlers" if many else "Handlers"),"\t\tif (handler.command == command)","\t\t\treturn handler.run(script, command);","\t}","\tscript_assert(0);","\treturn -1;","}"]
    for k,f in enumerate(funcs):
        out+=[""]+([under[k]] if k in under else [])+["int8 CRunningScript::%s(int32 command)"%f,"{","\treturn RunCommand(%sthis, command);"%(table(k)+", " if many else ""),"}"]+(["#endif"] if k in under else [])
    t="\n".join(out)+"\n"; open(path,"wb").write((t.replace("\n","\r\n") if crlf else t).encode("latin-1")); print(path,len(names),"functions",len(t.split("\n")),"lines")
def table(k): return "Handlers"+(str(k+1) if k else "")
def only_labels(L,i):
    if not re.match(r"#\s*if",L[i]): return False
    j=i+1
    while re.match(r"\tcase \w+:\s*$|#\s*else",L[j]): j+=1
    return bool(re.match(r"#\s*endif",L[j]) and L[j+1].startswith("\t\t"))
def opened(b):
    import itertools; s="\n".join(b); return s.count("{")>s.count("}")
if __name__=="__main__":
    for f in sys.argv[1:]: convert(f)
