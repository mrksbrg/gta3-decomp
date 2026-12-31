"""Which reference parameters of a function are certainly a variable of their own, `brake` in `Move(CAutomobile *car, float &brake)`?

A write through a pointer, or in a function that is called, could change what such a parameter refers to, if it were a field or a global
variable. If every call in src/ gives it a plain local number of the caller, whose address nobody keeps, it could not; the caller may
itself have got it so. The same holds for `const RowsOfPage &page` if every call writes the struct there and then, `{ i, n }`: nobody else
knows that one, and nobody writes through a const (written_there). The caller may hand on such a parameter of its own. early.py asks this before it says that a value is read too early.
"""
import functools
import os
import re
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import cppscan  # noqa: E402
import fields  # noqa: E402
import splits  # noqa: E402
import starts  # noqa: E402

NUMBERS = r"(?:float|bool|bool8|u?int(?:8|16|32)|int|uint)"


def texts(name, tip):
    """[text] of the files in src/ that say this name"""
    import guard
    files = (guard.git("grep", "-l", "-w", name, *([tip] if tip else []), "--", "src") or "").split("\n")
    for f in [x.split(":", 1)[-1] for x in files if x]:
        t = guard.git("show", "%s:%s" % (tip, f)) if tip else open(os.path.join(guard.REPO, f), encoding="utf-8", errors="surrogateescape", newline="").read()
        yield (t or "").replace("\r\n", "\n")


@functools.lru_cache(None)
def bodies(find, name, tip):
    """starts.bodies(), asked once for each function: a step with hundreds of calls asks again at each of them"""
    return find(name, tip)


def handed_on(caller, name, var, tip):
    """Is it a reference that this function got itself, always to such a variable, and does nobody keep its address here?"""
    code = cppscan.blank(caller)
    head, body = code[:code.index("{")], starts.body(code)
    if len(re.findall(r"\b%s\b" % var, head)) != 1 or not re.search(r"[(,]\s*%s\s*&\s*%s\s*[,)]" % (NUMBERS, var), head) or re.search(r"\[[&=\w\s,]*\]\s*(?:\([^)]*\))?\s*\{", body):
        return False
    if re.search(r"\b\w+[ \t]+[&*]*%s[ \t]*[=;,(\[{]" % var, re.sub(r"\breturn\b", "", body)) or re.search(r"&\s*%s\b" % var, re.sub(r"&&", "  ", body)):
        return False  # another variable of this name, or its address
    if starts.keeps_address(body, var, {}, lambda f, i: False, find=lambda f: bodies(starts.bodies, f, tip)):
        return False
    if name in asked:
        return False  # they call each other
    asked.append(name)
    try:
        return var in private(name, tip)
    finally:
        asked.pop()


FIELD = r"(?:const\s+)?(?:%s|(?:struct\s+)?\w+(?:\s*\*)+(?:\s*const)?)\s*\w+(?:\s*,\s*\w+)*" % NUMBERS


@functools.lru_cache(None)
def only_values(struct, tip):
    """Is this struct defined once in src/, of numbers and pointers alone, and does nobody get around a const of it: no pointer to one, no cast, no
    other name for it, and no address of a reference to one?"""
    whole = [cppscan.blank(t) for t in texts(struct, tip)]
    made = [m for t in whole for m in re.findall(r"\bstruct\s+%s\s*(:?[^{;]*)\{([^{}]*)\}([^;]*);" % struct, t)]
    if len(made) != 1 or made[0][0].strip() or made[0][2].strip() or sum(len(re.findall(r"\b(?:struct|class|union|enum)\s+%s\s*[:{]" % struct, t)) for t in whole) != 1:
        return False
    parts = [x.strip() for x in re.sub(r"(?m)^[ \t]*#.*$", "", made[0][1]).split(";")]
    if parts.pop() or not parts or not all(re.fullmatch(FIELD, x) for x in parts):
        return False
    for t in whole:
        if re.search(r"\b%s\s*(?:const\s*)?\*|\(\s*(?:struct\s+)?%s\s*&\s*\)|<[^<>;]*\b%s\b[^<>;]*>|(?m:^[ \t]*#.*\b%s\b)|\b(?:typedef|using)\b[^;{}]*\b%s\b" % ((struct,) * 5), t):
            return False
        for x in set(re.findall(r"\b%s\s*(?:const\s*)?&\s*(\w+)" % struct, t)):
            if re.search(r"(?<!&)&\s*\(*\s*%s\b" % x, re.sub(r"\b%s\s*(?:const\s*)?&\s*%s\b" % (struct, x), "", t)):
                return False
    return True


def written_there(kind, given, tip):
    """Does this call write the struct of a parameter `const S &` as it stands, `{ i, n }`?"""
    m = re.fullmatch(r"(?:const\s+(?:struct\s+)?(\w+)|(\w+)\s+const)\s*&\s*\w*", kind)
    return bool(m) and given[:1] == "{" and given[-1:] == "}" and fields.closing(given, 0) == len(given) - 1 and only_values(m.group(1) or m.group(2), tip)


def struct_handed_on(caller, name, kind, given, tip):
    """Does this function hand on a parameter `const S &` of its own, always written at the call, for this parameter of the same type?"""
    m = re.fullmatch(r"(?:const\s+(?:struct\s+)?(\w+)|(\w+)\s+const)\s*&\s*\w*", kind)
    if not m or not re.fullmatch(r"[A-Za-z_]\w*", given) or name in asked:
        return False
    code = cppscan.blank(caller)
    head, body = code[:code.index("{")], starts.body(code)
    own = r"(?:const\s+(?:struct\s+)?{0}|{0}\s+const)\s*&\s*{1}\b".format(m.group(1) or m.group(2), given)
    if len(re.findall(own, head)) != 1 or len(re.findall(r"\b%s\b" % given, head)) != 1 or re.search(r"[\w>][ \t]+[&*]*%s[ \t]*[=;,(\[{]" % given, re.sub(r"\breturn\b", "", body)):
        return False  # or another variable of this name
    asked.append(name)
    try:
        return given in private(name, tip)
    finally:
        asked.pop()


asked = []  # the functions whose callers are being looked at


def own_local(caller, var, tip):
    """Is it a plain number, declared once in this function, neither static nor a reference, whose address nobody keeps?"""
    code = cppscan.blank(caller)
    head, body = code[:code.index("{")], starts.body(code)
    if re.search(r"\b%s\b" % var, head) or re.search(r"\[[&=\w\s,]*\]\s*(?:\([^)]*\))?\s*\{", body):
        return False
    made = re.findall(r"(?:^|[;{}])[ \t\n]*((?:\w+[ \t]+)*?)(%s)[ \t]+(?:\w+(?:[ \t]*=[^,;(){}]*)?[ \t]*,[ \t]*)*%s[ \t]*[=;,]" % (NUMBERS, var), body)
    if len(made) != 1 or made[0][0].strip() or len(re.findall(r"\b\w+[ \t]+[&*]*%s[ \t]*[=;,(\[{]" % var, body)) > 1 or re.search(r"&\s*%s\b" % var, re.sub(r"&&", "  ", body)):
        return False
    return not starts.keeps_address(body, var, {}, lambda f, i: False, find=lambda f: bodies(starts.bodies, f, tip))


@functools.lru_cache(None)
def private(name, tip=None):
    """The names of the parameters of the one function of this name that are such a reference"""
    short, found, heads, count, named, calls = name.split("::")[-1], None, 0, None, [], 0
    structs, written = None, []  # the parameters that are a struct, as every head has them; the arguments of each call
    for text in texts(short, tip):
        seen = cppscan.blank(text)
        if re.search(r"(?m)^[ \t]*#.*\b%s\b" % short, seen):
            return frozenset()  # in a macro
        try:
            gs = splits.functions(text)
        except (ValueError, IndexError):
            return frozenset()
        starts_ = [0] + [m.end() for m in re.finditer("\n", text)]
        where = [(g, starts_[g.start - 1], starts_[g.start - 1] + len(g.text)) for g in gs]
        for m in re.finditer(r"\b%s\b" % short, seen):
            p = re.match(r"\s*\(", seen[m.end():])
            if not p:
                return frozenset()  # its address is taken
            a = m.end() + p.end()
            given = [seen[x:y].strip() for x, y in fields.arguments(seen, a, fields.closing(seen, a - 1))]
            g = next((w for w in where if w[1] <= m.start() < w[2]), None)
            inside = g and m.start() > g[1] + cppscan.blank(g[0].text).index("{")
            if not inside:  # its head, or a declaration
                heads += bool(g)
                named = [(re.findall(r"\w+", x) or [""])[-1] for x in given] if g else named
                refs = {i for i, x in enumerate(given) if re.fullmatch(r"%s\s*&\s*\w*" % NUMBERS, x)}
                kinds = {i: x for i, x in enumerate(given) if re.fullmatch(r"(?:const\s+(?:struct\s+)?\w+|\w+\s+const)\s*&\s*\w*", x)}
                structs = kinds if structs is None else {i: x for i, x in structs.items() if i in kinds}
                if count not in (None, len(given)) or heads > 1:
                    return frozenset()  # there are two
                count = len(given)
            else:
                calls += 1
                written.append((given, g[0]))
                refs = {i for i, x in enumerate(given) if re.fullmatch(r"[A-Za-z_]\w*", x) and given.count(x) == 1 and (own_local(g[0].text, x, tip) or handed_on(g[0].text, g[0].name, x, tip))}
            found = refs if found is None else found & refs
    there = {i for i, x in (structs or {}).items() if all(len(a) > i and (written_there(x, a[i], tip) or struct_handed_on(g.text, g.name, x, a[i], tip)) for a, g in written)}
    return frozenset(named[i] for i in (found or set()) | there) if heads == 1 and calls else frozenset()
