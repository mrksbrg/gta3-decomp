#!/usr/bin/env python
"""Does a step keep the order of two calls in one expression, where C++ leaves that order open?

    python tools/refactoring/callorder.py                # the working tree against HEAD
    python tools/refactoring/callorder.py COMMIT...      # commits against their parents
    python tools/refactoring/callorder.py --original TIP # all files of a commit against the game before the campaign

C++ does not say which of the two calls in `Use(TakeOne(), CountThem())` runs first. The compiler decides, and it may
decide otherwise once the code around the expression changes: also in the lines that stay behind in a function, and
also if putback.py says "identical", since that is another build, and even in a function that the step does not touch: a
split once swapped two random numbers in a function that stayed as it was. So this compares every function of the files
that a step changes, before and after it, also for a pure move. Only the same machine code needs no such look.

Random numbers: each expression with several of them has to keep its order (drawn.py knows how to see it).

Other calls: two beside each other matter if one may set something that the other reads or sets. What a function may read and
set is looked up by name in all of src/, through everything it calls. For such a pair the file is compiled as the
played build does it, and the listing of the compiler says in which order the calls of these lines stand:

  - the order changes: the step is refused,
  - it is the same, everywhere the expression was compiled to: fine,
  - it cannot be seen, because the compiler put one of the two into its caller, or the expression itself changed, or a
    variable stands beside a call that may set it: a note for a person to read, if the step changes that function.

This is a search by names, not a proof: a call of a function by its address counts as one that may set anything such a call sets. What a function sets through a pointer or a
reference counts only against another function that does so too, and against a variable that the call hands over so. If
a header changes, the files that include it are not looked at.
"""

import collections
import functools
import os
import re
import subprocess
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import cppscan  # noqa: E402
import drawn  # noqa: E402
import guard  # noqa: E402
import identical  # noqa: E402
import machine  # noqa: E402
import order  # noqa: E402
import owned  # noqa: E402
import randoms  # noqa: E402

CALL = re.compile(r"(?<![\w~])(?:([A-Za-z_]\w*)\s*::\s*)?([A-Za-z_]\w*)\s*\(")
NO_CALL = set("if for while switch return sizeof case else do new delete throw catch defined static_cast reinterpret_cast const_cast "
              "dynamic_cast operator float int bool void char short long unsigned signed double wchar uint8 uint16 uint32 int8 int16 "
              "int32 uintptr re3_assert assert re3_trace re3_debug debug static_assert __declspec".split())
QUIET = set("sqrt sqrtf sin sinf cos cosf tan tanf atan atan2 atan2f asin acos fabs fabsf abs pow powf floor ceil fmod exp log strlen "
            "strcmp strncmp strcasecmp strncasecmp memcmp strchr strrchr strstr tolower toupper isdigit isalpha wcslen sq Max Min Abs ABS "
            "SQR clamp clamp2 Sqrt Sin Cos Atan Atan2 RecipSqrt Pow DEGTORAD RADTODEG ARRAY_SIZE offsetof".split())
RANDOM = re.compile(randoms.CALL + r"$")
DRAWN = "a random number"
SOMETHING = "something"  # set through a pointer or a reference
ANY = "a function by its address"  # what such a call does is unknown
CHANGE = re.compile(r"(\+\+|--)|(?<![=!<>+\-*/%&|^])(=)(?!=)|((?:[-+*/%&|^]|<<|>>)=)(?!=)")
PATH = r"(?:this\s*->\s*)?[A-Za-z_][\w:]*(?:\s*(?:\.|->)\s*\w+|\s*\[[^\[\]]*\]|\s*\([^()]*\))*"
KEPT_VECTOR = re.compile(r"\bstatic\s+(?:const\s+)?CVector(?:2D)?\s+(\w+)\s*\([\d\s.,f+-]*\)\s*;")  # `static CVector v(0.0f, 0.0f, 0.0f);` calls nothing named v
TOO_FAR = 400  # letters before a `=` that are looked at

Body = collections.namedtuple("Body", "owner parameters text macro file home")  # file: only for a static function of a .cpp file; home: only for a macro
Pair = collections.namedtuple("Pair", "first second why")  # two called names; or a name and a variable (second starts with =)
Expression = collections.namedtuple("Expression", "function first last text pairs")


def bodies_in(text, rel=""):
    """{name: [Body]} of a file, with functions inside classes and macros that take arguments"""
    text, out = cppscan.blank(text.replace("\r\n", "\n")), collections.defaultdict(list)
    for m in re.finditer(r"#[ \t]*define[ \t]+(\w+)\(([^()\n]*)\)((?:[^\n]*\\\n)*[^\n]*)", text):
        out[m.group(1)].append(Body("", m.group(2), m.group(3), True, "", rel))
    text = re.sub(r"(?m)^[ \t]*#(?:[^\n]*\\\n)*[^\n]*", lambda m: re.sub(r"[^\n]", " ", m.group(0)), text)
    for m in re.finditer(r"(?:\b(\w+)\s*::\s*)?(~?\b\w+)\s*\(((?:[^(){};]|\([^(){};]*\))*)\)\s*(?:const\s*)?(?::(?!:)[^{};]*)?\{", text):
        if m.group(2) in NO_CALL:
            continue
        alone = rel.endswith(".cpp") and not m.group(1) and re.search(r"\bstatic\b[^;{}()]*$", text[max(0, m.start() - 200):m.start()])
        depth, k = 0, m.end() - 1
        for b in re.finditer(r"[{}]", text[k:]):
            depth += 1 if b.group(0) == "{" else -1
            if not depth:
                out[m.group(2)].append(Body(m.group(1) or "", m.group(3), text[k:k + b.end()], False, rel if alone else "", ""))
                break
    return out


def macro_facts(text):
    """(names of the headers that a file includes, or None if one is not to be seen; the macros that are not safe to look up by
    the file alone: used above the first `#define` of the file, or after an `#undef` with no new one, or another name for something)"""
    text = text.replace("\r\n", "\n")
    named = re.findall(r"(?m)^[ \t]*#[ \t]*include[ \t]*(.*)", text)
    files = [re.match(r'["<]([^">]+)[">]', x) for x in named]
    code = cppscan.blank(text)
    unsafe = set(re.findall(r"#[ \t]*define[ \t]+(\w+)(?![\w(])", code))
    marks = [(m.start(), m.group(1) == "define", m.group(2)) for m in re.finditer(r"#[ \t]*(define|undef)[ \t]+(\w+)", code)]
    for name in {n for _, _, n in marks}:
        there = sorted([(at, kind) for at, kind, n in marks if n == name] + [(m.start(), None) for m in re.finditer(r"(?<!define )(?<!define\t)\b%s\s*\(" % name, code)])
        known = False
        for _, kind in there:
            if kind is None and not known:
                unsafe.add(name)
            known = known if kind is None else kind
    return None if None in files else frozenset(os.path.basename(m.group(1)).lower() for m in files), frozenset(unsafe)


class Effects:
    """What each function of src/ may read and set, by name, with all that it calls."""
    def __init__(self, bodies, classes=(), texts=()):
        self.bodies, self.classes, self.known, self.own = bodies, set(classes), {}, {}
        self.texts, self.alone, self.headers = dict(texts), {}, False
        self.facts, self.reached = {}, {}

    def named(self, owner, name, rel=""):
        """The bodies that a call in this file may mean. No other file sees a static function; in its own it hides
        those of other files if owned.py finds nothing else of that name there. Otherwise all count."""
        found = [b for b in self.bodies.get(name, []) if b.file in ("", rel)]
        if any(b.macro for b in found):
            seen = self.macros_seen(name, rel, [b for b in found if b.macro])
            found = [b for b in found if not b.macro] + seen
        here = [b for b in found if b.file]
        return here if here and not owner and not any(b.owner or b.macro for b in found) and self.is_owned(name, rel) else found

    def facts_of(self, rel):
        """{macro_facts()} of a file: one for each version of it that was read"""
        if rel not in self.facts:
            self.facts[rel] = {macro_facts(self.texts[rel])} if rel in self.texts else set()
        return self.facts[rel]

    def macros_seen(self, name, rel, macros):
        """Those of these macros that a .cpp file can mean: its own and those of the headers that it includes. All of
        them if that is not to be seen, and in a header, since the file that includes it may define others above."""
        facts = self.facts_of(rel) if rel.endswith(".cpp") else set()
        if not facts or any(headers is None or name in unsafe for headers, unsafe in facts):
            return macros
        return [b for b in macros if b.home == rel or b.home in self.includes(rel)] or macros

    def includes(self, rel):
        """The headers of src/ that a file includes, also through others. A name stands for each file that has it."""
        if rel not in self.reached:
            byname, seen, todo = collections.defaultdict(set), set(), [rel]
            for f in self.texts:
                byname[os.path.basename(f).lower()].add(f)
            while todo:
                for headers, _ in self.facts_of(todo.pop()):
                    fresh = set().union(*(byname[h] for h in headers or ())) - seen
                    seen |= fresh
                    todo += fresh
            self.reached[rel] = seen
        return self.reached[rel]

    def is_owned(self, name, rel):
        if (name, rel) not in self.alone:
            if self.headers is False:
                self.headers = owned.header_words(self.texts)
            self.alone[name, rel] = bool(owned.body(name, self.texts.get(rel, ""), self.headers))
        return self.alone[name, rel]

    def direct(self, owner, name, rel=""):
        """(names it sets, names it reads, {(owner, name, file) it calls}) of the bodies with this name"""
        key = owner, name, rel
        if key not in self.own:
            sets, reads, calls = set(), set(), set()
            found = self.named(owner, name, rel)
            mine = [b for b in found if b.owner == owner] if owner else []
            for b in mine or found:
                a, r, c = self.one(name, b)
                sets |= a
                reads |= r
                calls |= {x + (rel if b.macro and b.home == rel else b.file,) for x in c}
            self.own[key] = sets, reads, calls
        return self.own[key]

    def one(self, name, b):
        text, local, given, sets, calls, pointers, new = b.text, set(), set(), set(), set(), set(), set()
        for p in b.parameters.split(","):
            m = re.search(r"(\w+)\s*(\[.*\])?\s*(?:=.*)?$", p.strip())
            if m:
                (given if "&" in p and "const" not in p or "*" in p or m.group(2) else local).add(m.group(1))
        if not b.macro:
            for m in re.finditer(r"[;{}(]\s*(static\s+)?(?:const\s+)?(?:unsigned\s+)?(?!(?:return|delete|else|new|goto|case|do|throw|sizeof)\b)[A-Za-z_][\w:]*"
                                 r"(\s*[*&]+\s*|\s+)(?=(\w+)\s*[=;(,\[)])([^;{}]*)", text):
                if not m.group(1):
                    new.add(m.start(3))  # `T *p = q` gives p a value and sets nothing through it
                    pointers.update(re.findall(r",\s*\*[*\s]*(\w+)\s*(?=[,=\[;]|$)", m.group(4)) + ([m.group(3)] if "*" in m.group(2) else []))
                    for w in [m.group(3)] + re.findall(r",\s*\**\s*(\w+)\s*(?=[,=\[;]|$)", m.group(4)):
                        (given if "&" in m.group(2) else local).add(w)
        maker = not b.macro and (b.owner == name or not b.owner and name in self.classes)  # it sets the members of a new object
        for m in CHANGE.finditer(text):
            left, right = text[max(0, m.start() - TOO_FAR):m.start()], text[m.end():m.end() + TOO_FAR]
            behind = m.group(1) and re.match(r"\s*[A-Za-z_(*]", right) and not re.search(r"[\w)\]]\s*$", left)
            at = re.match(r"\s*(\**)\(?(%s)" % PATH, right) if behind else re.search(r"((?:\*\s*)*)(%s)\s*$" % PATH, left)
            if not at:
                sets.add(SOMETHING)
                continue
            if not behind and max(0, m.start() - TOO_FAR) + at.start(2) in new and re.match(r"\w+$", at.group(2)):
                continue
            words = re.findall(r"\w+", re.sub(r"\[.*?\]|\(.*?\)", "", at.group(2)))
            words = words[1:] if words[0] == "this" and len(words) > 1 else words
            if words[0] in pointers and re.match(r"\w+\s*\[", at.group(2)):
                sets.add(SOMETHING if len(words) == 1 else words[-1])
                continue
            if words[0] in local and not at.group(1) and "->" not in at.group(2) or maker and not at.group(1) and at.group(2).count("->") <= at.group(2).count("this"):
                continue
            sets.add(SOMETHING if at.group(1) or words[0] in given and len(words) == 1 else words[-2] if len(words) > 1 and words[-1] in tuple("xyzrgba") else words[-1])
        if re.search(r"\b(?:new|delete)\b", text):
            sets.add("the memory")
        arguments = set() if b.macro else {x for p in b.parameters.split(",") for x in re.findall(r"(\w+)\s*(?:=.*)?$", p.strip())}
        if re.search(r"\(\s*\*+\s*[\w.>\[\]-]+\s*\)\s*\(", text) and not b.macro or any(not m.group(1) and m.group(2) in arguments for m in CALL.finditer(text)):
            sets.add(ANY)
        kept = {m.start(1) for m in KEPT_VECTOR.finditer(text)}
        for m in CALL.finditer(text):
            if m.group(2) not in NO_CALL and m.group(2) not in QUIET and m.group(2) not in local and m.start(2) not in kept:
                calls.add((m.group(1) or "", m.group(2)))
        reads = {w for w in re.findall(r"\b[A-Za-z_]\w*\b(?!\s*\()", text)} - local - given - {"this", "return", "if", "else", "const", "nil", "for", "while"}
        return sets, reads, calls

    def of(self, owner, name, rel=""):
        """(what it may set, what it may read), if it is called in this file"""
        rel = rel if any(b.file == rel or b.macro for b in self.bodies.get(name, [])) else ""
        if (owner, name, rel) not in self.known:
            sets, reads, seen, todo = set(), set(), set(), [(owner, name, rel)]
            while todo:
                key = todo.pop()
                if key in seen or key[1] in QUIET:
                    continue
                seen.add(key)
                if RANDOM.match(key[1]):
                    sets.add(DRAWN)
                    continue
                if not self.named(*key):
                    if key[1] not in self.classes and not re.match(r"(?:Rw|Rp|Rt|rw)\w*Get\w*$|[A-Z]\w*Type$", key[1]) and not self.type_like(key[1]):
                        sets.add("%s()" % key[1])
                    continue
                a, b, more = self.direct(*key)
                sets |= a
                reads |= b
                todo += more
            self.known[owner, name, rel] = frozenset(sets), frozenset(reads)
        return self.known[owner, name, rel]

    @staticmethod
    def type_like(name):
        return re.match(r"C[A-Z]\w*$|e[A-Z]\w*$|cAudio\w*$", name) is not None

    def handed(self, f, call, rel=""):
        """The variables that a call hands over by their address, or by a reference that is not const."""
        out = set(re.findall(r"&\s*(\w+)\b(?!\s*(?:->|\.|\())", call))
        given = [x.strip() for x in parts(call[call.index("(") + 1:-1])]
        for b in self.named(f[0], f[1], rel):
            for p, x in zip(parts(b.parameters), given):
                if "&" in p and "const" not in p and re.match(r"\w+$", x) and (not f[0] or b.owner in ("", f[0])):
                    out.add(x)
        return out

    def more(self, texts):
        """These effects, with the functions of {file: text} that src/ did not have when it was read."""
        for rel, t in texts:
            fact = macro_facts(t)
            if fact not in self.facts_of(rel):
                self.facts[rel].add(fact)
                self.known, self.own, self.reached = {}, {}, {}
            for n, found in bodies_in(t, rel).items():
                own = [b for b in found if b.macro and b not in self.bodies.get(n, [])]
                if own:  # another macro of that name does not stand for this one
                    self.bodies[n] = self.bodies.get(n, []) + own
                    self.known, self.own = {}, {}
                if not all(self.named(b.owner, n, rel) for b in found):
                    self.bodies[n] = self.bodies.get(n, []) + found
                    self.known, self.own = {}, {k: v for k, v in self.own.items() if k[1] != n}
        return self

    def clash(self, a, b, rel=""):
        """Why the order of the calls a and b = (owner, name) matters, or ""."""
        (sa, ra), (sb, rb) = self.of(*a, rel), self.of(*b, rel)
        if RANDOM.match(a[1]) and RANDOM.match(b[1]):
            return ""  # drawn.py
        both = (sa & sb) | (sa & rb) | (sb & ra)
        plain = sorted(x for x in both if x != SOMETHING)
        if plain:
            return "both use " + ", ".join(plain[:3])
        return "both set something" if sa and sb and (SOMETHING in sa and SOMETHING in sb) else ""


def parts(text):
    """What stands between the commas outside all brackets"""
    out, depth, at = [], 0, 0
    for i, c in enumerate(text + ","):
        depth += (c in "([{") - (c in ")]}")
        if c == "," and not depth:
            out.append(text[at:i])
            at = i + 1
    return out


def src_texts(tip):
    """{file: text} of src/, of a commit or of the working tree"""
    listed = guard.git("ls-tree", "-r", "--name-only", tip, "src") if tip else guard.git("ls-files", "--cached", "--others", "--exclude-standard", "src")
    names = [f for f in listed.split("\n") if f.endswith((".cpp", ".h")) and not machine.HARNESS.match(f)]
    if not tip:
        return {f: open(os.path.join(machine.REPO, f), encoding="latin-1").read() for f in names if os.path.exists(os.path.join(machine.REPO, f))}
    p = subprocess.run(["git", "cat-file", "--batch"], cwd=machine.REPO, input="".join("%s:%s\n" % (tip, f) for f in names).encode(), stdout=subprocess.PIPE, check=True).stdout
    out, at = {}, 0
    for f in names:
        end = p.index(b"\n", at)
        size = int(p[at:end].split()[2])
        out[f] = p[end + 1:end + 1 + size].decode("latin-1")
        at = end + 2 + size
    return out


def effects_of(texts):
    bodies, classes = collections.defaultdict(list), set()
    for f, t in texts.items():
        for name, found in bodies_in(t, f).items():
            bodies[name] += found
        classes.update(re.findall(r"(?m)^[ \t]*(?:class|struct)\s+(\w+)", t))
    return Effects(bodies, classes, texts)


@functools.lru_cache(2)
def effects(tip):
    return effects_of(src_texts(tip))


def beside(s, a, b, outer):
    """May the compiler choose which of these two places (start, end) of a statement comes first?"""
    if not (a[1] <= b[0] or b[1] <= a[0]):
        return False
    a, b = sorted((a, b))
    between = s[a[1]:b[0]]
    chain = re.match(r"\s*(?:\.|->)\s*(?:\w+\s*(?:\[\w+\]\s*)?(?:\.|->)\s*)*$", between)  # f()->g(): f comes first
    return not (order.fixed(between) or chain or any(a[1] <= i < b[0] for i in outer))


def pairs(s, known, rel=""):
    """[Pair] of a statement without comments"""
    depth, outer, out = 0, [], []
    for i, c in enumerate(s):
        depth += (c in "([{") - (c in ")]}")
        if c == "," and not depth and not s.rstrip().endswith("}"):
            outer.append(i)
    calls = [((m.start(2), randoms.closing(s, m.end())), (m.group(1) or "", m.group(2))) for m in CALL.finditer(s)
             if m.group(2) not in NO_CALL and not re.search(r"(?<!return)(?<!else)(?<!case)(?<!do)(?<=[\w>])\s+[*&]*$", s[max(0, m.start() - 40):m.start()])]
    for i, (a, f) in enumerate(calls):
        for b, g in calls[i + 1:]:
            why = beside(s, a, b, outer) and known.clash(f, g, rel)
            if why:
                out.append(Pair(f[1], g[1], why))
        sets = known.of(*f, rel)[0]
        if not sets:
            continue
        inside = s[a[0]:a[1]]
        by_place = known.handed(f, inside, rel) if SOMETHING in sets else set()
        first = re.match(r"\s*(?:else\b\s*)?((?:\*\s*)?[\w.\[\]>:\s-]*?)(?<![=!<>+\-*/%&|^])=(?!=)", s)  # `x = f()`: x is no operand
        for m in re.finditer(r"\b([A-Za-z_]\w*)\b(?!\s*(?:\(|::))", s):
            if a[0] <= m.start() < a[1] or m.group(1) not in sets | by_place or first and m.end() == len(s[:first.end(1)].rstrip()):
                continue
            if m.group(1) not in NO_CALL and beside(s, (m.start(), m.end()), a, outer) and not re.match(r"\s*(?:\[[^\[\]]*\]\s*)?(?:(?:\.|->)\s*\w+\s*(?:\[[^\[\]]*\]\s*)?)*(?:\.|->)\s*$", s[m.end():a[0]]) \
                    and not holds(s, m.start(), a[0]):
                out.append(Pair(f[1], "=" + m.group(1), "%s() may set %s" % (f[1], m.group(1))))
    return sorted(set(out))


def holds(s, at, call):
    """Is s[at] a part of the object whose member function is called, as in `cars[i].Go()`? That one is found first."""
    if at > call:
        return False
    before = s[:call].rstrip()
    if not before.endswith((".", "->")):
        return False
    k, depth = len(before) - 1, 0
    while k >= 0:
        depth += (before[k] in ")]") - (before[k] in "([")
        if depth < 0 or not depth and before[k] in ",=+*/%?;&|<" or not depth and before[k] == "-" and before[k + 1:k + 2] != ">":
            break
        k -= 1
    return at > k


def find(text, names, known, rel=""):
    """[Expression] in these functions of a file; names None: in all"""
    out = []
    for f in cppscan.functions(text.replace("\r\n", "\n")):
        if names is not None and f.name not in names or "{" not in f.text:
            continue
        start = f.start + f.text[:f.text.find("{")].count("\n") - 1
        for line, s in randoms.statements(randoms.body(f)):
            found = pairs(s, known, rel) if "(" in s else []
            if found:
                out.append(Expression(f.name, start + line, start + line + s.strip().count("\n"), re.sub(r"\s+", " ", s).strip(), found))
    return out


def listed(cc, root, rel):
    """{function in the machine code: [(line of rel, short name of what it calls)]} of the played build"""
    text = identical.preprocess(cc, root, rel, played=True)
    base = os.path.join(identical.WORK, "tmp", "calls_%s" % identical.worker())
    try:
        with open(base + ".ii", "wb") as f:
            f.write(text)
        cc.run('/c %s /FA /Fa"%s.asm" /Fo"%s.obj" %s"%s.ii"' % (cc.options(rel, True), base, base, identical.language(rel), base), identical.WORK)
        with open(base + ".asm", encoding="latin-1") as f:
            return in_listing(f.read(), rel)
    finally:
        for ext in (".ii", ".asm", ".obj"):
            if os.path.exists(base + ext):
                os.remove(base + ext)


def in_listing(text, rel):
    out, here, now, line = {}, False, None, 0
    end = "\\" + rel.replace("/", "\\").lower()
    for l in text.split("\n"):
        m = re.match(r"(\S+)\s+PROC\b", l)
        if m:
            now, line = out.setdefault(m.group(1), []), 0
            continue
        m = re.match(r"; File (.*?)\s*$", l)
        if m:
            here = m.group(1).lower().endswith(end)
            continue
        m = re.match(r"; Line (\d+)", l)
        if m:
            line = int(m.group(1))
            continue
        m = re.match(r"\s+(?:call|jmp|rex_jmp)\s+(?:QWORD PTR\s+)?(\S+)", l)
        if m and m.group(1) != "SHORT" and now is not None and here and re.match(r"[?_A-Za-z]", m.group(1)):
            name = re.match(r"(?:__imp_)?\?*([A-Za-z_]\w*)", m.group(1))
            now.append((line, name.group(1) if name else m.group(1)))
    return out


def orders(code, e, pair):
    """The orders in which the two calls of a pair stand on the lines of an expression: a set of (True, False), and
    None in it for a function that has only one of them."""
    out = set()
    for calls in code.values():
        there = [n for l, n in calls if e.first <= l <= e.last]
        if pair.first not in there and pair.second not in there:
            continue
        if pair.first == pair.second or pair.first not in there or pair.second not in there:
            out.add(None)
        else:
            out.add(there.index(pair.first) < there.index(pair.second))
    return out or {None}


def plain(text):
    """An expression without what a move to another file may change: spaces and the names of classes before `::`"""
    return re.sub(r"\bC\w+\s*::\s*|\s", "", text)


def partners(old, new):
    """[(an expression before, the same one after, or None)] and those that are only after. Both: [(file, x)] with
    x.text and x.function; the one in the function of the same name is taken first."""
    rest, out = collections.defaultdict(list), []
    for f, e in new:
        rest[plain(e.text)].append((f, e))
    left = []
    for f, e in old:
        there = rest[plain(e.text)]
        same = [x for x in there if x[1].function == e.function]
        if same:
            there.remove(same[0])
            out.append(((f, e), same[0]))
        else:
            left.append((f, e))
    for x in left:
        there = rest[plain(x[1].text)]
        out.append((x, there.pop(0) if there else None))
    return out, [x for xs in rest.values() for x in xs]


def compare(old, new, before, after, names):
    """([what is refused], [what a person has to read]) of the expressions [(file, Expression)] of a step. `before`,
    `after`: {file: listed()}. `names`: the functions that change."""
    bad, notes = [], []
    both, fresh = partners(old, new)
    for (f, e), there in both:
        g, same = there or (f, None)
        touched = e.function in names or not same or same.function in names
        for p in e.pairs:
            where = "%s %s, line %d: `%s`: %s" % (f, e.function, e.first, e.text[:110], p.why)
            if p.second.startswith("="):
                if not same or same.function != e.function:
                    notes.append(where)
                continue
            was, now = orders(before.get(f, {}), e, p), orders(after.get(g, {}), same, p) if same else {None}
            if None in was | now or len(was) > 1 and was == now:
                if touched:
                    notes.append("%s; the order of %s and %s is not to be seen%s" % (where, p.first, p.second, "" if same else ", since the expression changed"))
            elif was != now:
                bad.append("%s; the compiler calls %s and %s in another order after the step" % (where, p.first, p.second))
    for f, e in fresh:
        notes += ["new: %s %s, line %d: `%s`: %s" % (f, e.function, e.first, e.text[:110], p.why) for p in e.pairs]
    return bad, notes


def compare_drawn(old, new, names):
    """The same for expressions with several random calls: [(file, drawn.Expression)]"""
    bad, notes = [], []
    groups = collections.OrderedDict()
    both_sides, fresh = partners(old, new)
    for (f, e), g in [x for x in both_sides if not x[1]] + [(x, None) for x in fresh]:
        notes.append("%s %s, line %d: `%s`: several random numbers, and it does not stand so %s the step" % (
            f, e.function, e.first, e.text[:110], "before" if (f, e) in fresh else "after"))
    for a, b in both_sides:
        if b:
            both = groups.setdefault((a[0], a[1].function, plain(a[1].text)), (a[1], [], []))
            both[1].append(a[1])
            both[2].append(b[1])
    for (f, function, _), (e, *sides) in groups.items():
        where = "%s %s, line %d: `%s`" % (f, function, e.first, e.text[:110])
        was, now = [collections.Counter(o for x in side for o in (("?",) if x.why or not x.places else [o for os in x.places.values() for o in os])) for side in sides]
        if "?" in was or "?" in now:
            if function in names:
                notes.append(where + ": the order of the random numbers is not to be seen")
        elif set(was) != set(now):
            bad.append(where + ": the compiler draws the random numbers in another order after the step")
        elif len(was) > 1 and was != now:
            notes.append(where + ": several orders, the same ones, but not as often as before")
    return bad, notes


def one_file(job):
    """(listed() if there is a pair of calls, [drawn.Expression]) of a file; for a pool"""
    root, f, calls, random = job
    cc = identical.Compiler()
    if not cc.compiles(f):
        return {}, []
    return listed(cc, root, f) if calls else {}, drawn.look(cc, root, f, strict=False)[0] if random else []


def against_original(tip, jobs=6):
    """problems() between the last commit before the campaign and this one, for all files. No step may leave another
    order behind, whatever each single one said."""
    import switches
    from concurrent.futures import ProcessPoolExecutor
    sides, work, last = [], [], {}
    for c in (switches.START, tip):
        texts = {f: t.replace("\r\n", "\n") for f, t in src_texts(c).items()}
        known, root = effects_of(texts), identical.snapshot(guard.git("rev-parse", c).strip())
        found = [(f, e) for f, t in sorted(texts.items()) if f.endswith(".cpp") for e in find(t, None, known, f)]
        those = {f for f, e in found if any(not p.second.startswith("=") for p in e.pairs)}
        random = {f for f, t in texts.items() if f.endswith(".cpp") and order.expressions(t)}
        work += [(root, f, f in those, f in random) for f in sorted(those | random)]
        sides.append((root, [(f, e) for f, e in found if any(not p.second.startswith("=") for p in e.pairs)]))
    with ProcessPoolExecutor(jobs) as pool:
        for (root, f, _, _), result in zip(work, pool.map(one_file, work)):
            last[root, f] = result
    code, numbers = [[{f: r[k] for (at, f), r in last.items() if at == root} for root, _ in sides] for k in (0, 1)]
    a = compare(sides[0][1], sides[1][1], code[0], code[1], set())
    b = compare_drawn(*([(f, e) for f in sorted(n) for e in n[f]] for n in numbers), names=set())
    return a[0] + b[0], a[1] + b[1]


def problems(files, base="HEAD", tip=None, known=None):
    """([why a step is refused], [what a person has to read]) for the files that a step changes. On a computer
    without the compiler all is a note. `known`: effects() of a later commit, for many steps at once."""
    import replayed
    import splits
    names, old, new, random = set(), [], [], [set(), set()]
    texts = [(f, [(t or "").replace("\r\n", "\n") for t in (guard.git("show", "%s:%s" % (base, f)), splits.text_of(f, tip))]) for f in files]
    known = (known or effects(guard.git("rev-parse", tip).strip() if tip else None)).more([(f, t) for f, both in texts for t in both])
    for f, both in texts:
        names |= set(cppscan.changed_functions(*both)[0])
        old += [(f, e) for e in find(both[0], None, known, f)]
        new += [(f, e) for e in find(both[1], None, known, f)]
        for side, t in enumerate(both):
            if f.endswith(".cpp") and order.expressions(t):
                random[side].add(f)
    if not old + new and not (random[0] and random[1]):
        return [], []
    roots = replayed.folders(guard.git("rev-parse", base).strip(), tip)()
    if not roots:
        bad, notes = compare(old, new, {}, {}, names)
        return [], notes + (["only a Windows computer sees the order of the random numbers"] if random[0] and random[1] else [])
    code, numbers = [], []
    for side, root in enumerate(roots[1:]):
        those = {f for f, e in (old, new)[side] if f.endswith(".cpp") and any(not p.second.startswith("=") for p in e.pairs)}
        code.append({f: listed(roots[0], root, f) for f in sorted(those) if roots[0].compiles(f)})
        numbers.append([(f, e) for f in sorted(random[side]) if random[0] and random[1] and roots[0].compiles(f)
                        for e in drawn.look(roots[0], root, f, strict=False)[0]])
    a, b = compare(old, new, code[0], code[1], names), compare_drawn(numbers[0], numbers[1], names)
    return a[0] + b[0], a[1] + b[1]


def of_commit(c):
    files = guard.git("diff", "--name-only", "--no-renames", c + "^", c, "--", "src").split()
    return problems([f for f in files if f.endswith((".cpp", ".h"))], c + "^", c)


def of_commits(commits, jobs=5):
    """[(commit, problems())], several at the same time"""
    if len(commits) < 3:
        return [(c, of_commit(c)) for c in commits]
    from concurrent.futures import ProcessPoolExecutor
    with ProcessPoolExecutor(jobs) as pool:
        return list(zip(commits, pool.map(of_commit, commits)))


def main():
    worst = 0
    if sys.argv[1:2] == ["--original"]:
        bad, notes = against_original(sys.argv[2])
        print("".join("  %s\n" % p for p in bad + notes) + "%s: %d in another order than in the original game, %d to read" % (sys.argv[2], len(bad), len(notes)))
        return int(bool(bad))
    for c in sys.argv[1:] or [None]:
        bad, notes = of_commit(c) if c else problems([f for f in guard.changed_files() if f.endswith((".cpp", ".h"))])
        worst |= bool(bad)
        print("%s %s" % (c or "working tree", "ANOTHER ORDER" if bad else "%d to read" % len(notes) if notes else "fine"))
        print("".join("  %s\n" % p for p in bad + notes), end="")
        sys.stdout.flush()
    return worst


if __name__ == "__main__":
    sys.exit(main())
