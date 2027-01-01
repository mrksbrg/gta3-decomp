#!/usr/bin/env python
"""Does a table of constants give the same values as the old switch, for every possible input?

    python tools/refactoring/constants.py [COMMIT]          # the working tree, or a commit
    python tools/refactoring/constants.py --text [COMMIT]   # only the texts, no compiler: any computer

The check of Recipe W (playbook.md). step.py and every round ask it through own.py. A function that the played build leaves
out has only the first of the two checks below, as the owner allows for such code (unproven.py); the answer says so.

The old code is a switch whose cases only return a constant, or give one variable a constant, always the same variable with
the same operator. The new code goes through a table, with FindValue() of src/core/ValueTable.h or with a loop of its own.

Two checks, and neither knows of the other:
  - the texts, for each way to choose the #if lines: the labels and constants of the old switch and the rows of the new
    table are the same, word for word, no label twice. In front of the switch and behind it nothing has changed, nor
    anything else in the file but the table, the struct of its rows and the #include;
  - a program, compiled as the played build is. It holds the old and the new lines, calls both with every value that the
    type of the input has (up to 2^32), and compares. Then again with every constant of the table wrong and with every
    label wrong: each row must show each time, or the program proves nothing. The program runs no code before its start,
    so a table that would have to be filled in at the start of the game fails.

What the new code reads and the old one didn't is refused: a variable that may be unset, or a field behind a pointer that the
function uses nowhere else. Whatever this tool cannot read, it refuses.
"""
import collections
import itertools
import os
import re
import shutil
import subprocess
import sys
import tempfile

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import commandtable  # noqa: E402
import cppscan  # noqa: E402
import guard  # noqa: E402
import machine  # noqa: E402
import trial  # noqa: E402
from commandtable import Refused, closing, split  # noqa: E402

RECIPE = "W"
HELPER = "src/core/ValueTable.h"
HELPER_TEXT = """#pragma once

// A list of keys and their values, for what would be a switch that only gives constants.
template<typename Key, typename Value>
struct ValueRow
{
	Key key;
	Value value;
};

template<typename Key, typename Value, size_t count>
inline Value
FindValue(const ValueRow<Key, Value> (&rows)[count], Key key, Value otherwise)
{
	for (const ValueRow<Key, Value> &row : rows) {
		if (row.key == key)
			return row.value;
	}
	return otherwise;
}
"""
INCLUDE = re.compile(r'(?m)^[ \t]*#[ \t]*include[ \t]*"ValueTable.h"[ \t]*\n')
OPERATORS = ("=", "|=", "&=", "+=", "-=", "^=")


TEXT = "const char *"  # such values are compared letter by letter: each compiler may keep equal texts once or twice


class NotBuilt(Refused):
    """The program cannot call it: the played build does not have this function"""


# before, after: the tokens around the switch. values: {label: constant}, otherwise: the constant of `default` or None
Switch = collections.namedtuple("Switch", "before after selector target operator values otherwise")
Pair = collections.namedtuple("Pair", "name selector target old new table rows result")


# ---------------------------------------------------------------------------
# the texts

def constant(t):
    """These tokens as the text of a constant: a name, a number, the address of something, with a sign or a cast"""
    if not t or any(w in ("(", "->", ".", "++", "--", "=", "?", "[") for w in t) and not re.match(r"& \w+ \[ \w+ \]$", " ".join(t)):
        raise Refused("no plain constant: " + " ".join(t[:12]))
    return " ".join(t)


def read_switch(body):
    """The one switch at the top level of a function's body"""
    at, depth = [], 0
    for i, w in enumerate(body):
        if w == "switch" and not depth:
            at.append(i)
        depth += (w in "({[") - (w in ")}]")
    if len(at) != 1:
        raise Refused("%d switches at the top level of the function" % len(at))
    at = at[0]
    close = closing(body, at + 1)
    selector, end = body[at + 2:close], closing(body, close + 1)
    inside, after = body[close + 2:end], body[end + 1:]
    values, otherwise, labels, target, operator, i, seen = collections.OrderedDict(), None, [], None, None, 0, False
    while i < len(inside):
        if inside[i] in ("case", "default"):
            to = inside.index(":", i)
            labels.append(" ".join(inside[i + 1:to]) if inside[i] == "case" else None)
            i = to + 1
            continue
        end = inside.index(";", i)
        part = inside[i:end]
        i = end + 1
        if not labels:
            raise Refused("a statement without a label, or one that runs on into the next case")
        value = None
        if part[0] == "return":
            what, value = ("return", None), constant(part[1:])
            if inside[i:i + 2] == ["break", ";"]:
                i += 2  # nothing reaches it
        elif part == ["break"]:
            what = None
        else:
            op = next((k for k, w in enumerate(part) if w in OPERATORS), None)
            if op is None:
                raise Refused("a case does something else: " + " ".join(part[:12]))
            what, value = (" ".join(part[:op]), part[op]), constant(part[op + 1:])
            if inside[i:i + 2] != ["break", ";"] and i < len(inside):
                raise Refused("a case runs on into the next one")
            i += 2
        if what and (target, operator) not in ((None, None), what):
            raise Refused("the cases do different things")
        if what:
            target, operator = what
        for l in labels:
            if l in values or l is None and seen:
                raise Refused("a label twice: %s" % l)
            if l is None:
                otherwise, seen = value, True
            elif value is None:
                raise Refused("the case %s does nothing" % l)
            else:
                values[l] = value
        labels = []
    if labels:
        raise Refused("a label without a statement")
    if not values:
        raise Refused("no case")
    if target == "return" and otherwise is None:
        if after[:1] != ["return"]:
            raise Refused("behind the switch there is no return")
        end = after.index(";")
        otherwise, after = constant(after[1:end]), after[end + 1:]
    if target == "return" and after:
        raise Refused("something behind the switch that every case leaves")
    return Switch(body[:at], after, selector, None if target == "return" else target, operator, values, otherwise)


def rows_of(t, at):
    """The rows of the table whose { is at `at`, each a list of texts"""
    def parts(t):
        out, depth = [[]], 0
        for w in t:
            depth += (w in "({[") - (w in ")}]")
            if w == "," and not depth:
                out.append([])
            else:
                out[-1].append(w)
        return [p for p in out if p]
    rows = parts(t[at + 1:closing(t, at)])
    return [[" ".join(p) for p in parts(commandtable.without_block(r))] for r in rows]


def take_table(old_rest, new_rest, used):
    """(name of the new table, its rows, new_rest without the table and the struct of its rows)"""
    text = list(new_rest)
    found = []
    i = 0
    while i < len(text):
        head = text[i:i + 24]
        head = head[:next((k for k, w in enumerate(head) if w in (";", "{", "(")), len(head))]
        if head[:2] == ["static", "const"] and "=" in head and "[" in head:
            eq = text.index("=", i)
            name = text[text.index("[", i) - 1]
            if name in used and name not in old_rest and text[eq - 2:eq] == ["[", "]"] and text[eq + 1] == "{":
                end = closing(text, eq + 1)
                found.append((name, rows_of(text, eq + 1), " ".join(text[i + 2:eq - 3])))
                if text[end + 1] != ";":
                    raise Refused("something behind the table")
                del text[i:end + 2]
                continue
        i += 1
    if len(found) != 1:
        raise Refused("%d new tables in use, not one" % len(found))
    name, rows, kind = found[0]
    if re.match(r"\w+$", kind) and kind not in old_rest:
        for i in range(len(text) - 2):
            if text[i:i + 3] == ["struct", kind, "{"]:
                end = closing(text, i + 2)
                if "(" in text[i:end] or "=" in text[i:end] or text[end + 1] != ";":
                    raise Refused("the struct of the rows is more than fields")
                del text[i:end + 2]
                break
    return name, rows, text


def read_new(was, body):
    """The tokens of the new code that stand where the switch stood"""
    if body[:len(was.before)] != was.before or was.after and body[-len(was.after):] != was.after:
        raise Refused("something else in the function has changed")
    return body[len(was.before):len(body) - len(was.after)]


def same_values(was, name, rows, part):
    """Raises Refused if the table does not hold the labels and constants of the switch"""
    left = [w for w in part if re.match(r"\w", w)]
    if any(len(r) not in (1, 2) for r in rows) or len({len(r) for r in rows}) != 1:
        raise Refused("rows of the table can't be read")
    twice = [l for l, n in collections.Counter(r[0] for r in rows).items() if n > 1]
    if twice:
        raise Refused("%s is in the table twice" % twice[0])
    if len(rows[0]) == 2:
        now = {r[0]: r[1] for r in rows}
    else:
        only = set(was.values.values())
        if len(only) != 1:
            raise Refused("a table of labels only, but the cases give different constants")
        value = only.pop()
        if " " + value + " " not in " " + " ".join(part) + " ":
            raise Refused("the constant %s is gone" % value)
        now = {r[0]: value for r in rows}
    wrong = [l for l in list(was.values) + list(now) if was.values.get(l) != now.get(l)]
    if wrong:
        raise Refused("another constant for %s" % wrong[0])
    if was.otherwise is not None and " " + was.otherwise + " " not in " " + " ".join(part) + " ":
        raise Refused("the constant for everything else is gone")
    depth = 0
    for i, w in enumerate(part):
        depth += (w in "({[") - (w in ")}]")
        if w == "return" and not depth and (not i or part[i - 1] in (";", "}")) and part.index(";", i) != len(part) - 1:
            raise Refused("something behind a return, which nothing reaches")  # there the constant for everything else could hide
    if left.count(name) != 1:
        raise Refused("the table is not used once")


def new_reads(was, part, whole):
    """Raises Refused if the new code could read what the old one didn't"""
    plain = re.match(r"\w+$", " ".join(was.selector))
    where = " ".join(part)
    if not plain and (" " + where + " ").count(" " + " ".join(was.selector) + " ") != 1:
        raise Refused("the input is no plain name and is not read exactly once")
    if any(w in ("(", "++", "--", "=") for w in was.selector) and was.target:
        raise Refused("the input is a call or a change, and the variable could change with it")
    if was.target is None:
        return
    t = split(was.target)
    if any(w in ("(", "[", "++", "--") for w in t):
        raise Refused("the variable %s is not a plain one" % was.target)
    reads = [i for i in range(len(part)) if part[i:i + len(t)] == t and part[i + len(t):i + len(t) + 1] != ["="]]
    if was.otherwise is not None or was.operator != "=" or not reads:
        return
    around = " ".join(was.before + ["|"] + was.after)
    if "->" in t and " ".join(t[:len(t) - t[::-1].index("->")]) not in around:
        raise Refused("%s is now read for every input, and nothing else in the function uses that pointer" % was.target)
    if len(t) == 1 and re.search(r"(?:^|[;{}] )(?!return )(?:\w+ )+(?:\* )*%s ;" % re.escape(was.target), " ".join(whole)):
        raise Refused("%s may be unset, and the new code reads it" % was.target)


def pairs(old, new):
    """[Pair] of the changed functions of two texts without any #if; Refused if they are not the same"""
    functions, rest = commandtable.parts(old, True)
    now, rest_now = commandtable.parts(new, True)
    if list(functions) != list(now):
        raise Refused("other functions than before")
    out = []
    for name in functions:
        a, b = functions[name], now[name]
        if a == b:
            continue
        start = a.index("{")
        if a[:start] != b[:b.index("{")]:
            raise Refused("%s has another head" % name)
        whole = None
        body, new_body = commandtable.body_of(a), commandtable.body_of(b)
        was = read_switch(body)
        try:
            part = read_new(was, new_body)
        except Refused:
            x = was.target or ""
            if was.operator != "=" or was.otherwise is None or was.after != ["return", x, ";"] or was.before[-2:] != [x, ";"] or not re.match(r"\w+$", x) or "=" in was.before[-4:]:
                raise
            # type x; switch(...) { ... x = A; ... } return x;   and now   return A;
            own = max([i for i, w in enumerate(was.before[:-1]) if w in (";", "}", "{")] + [-1]) + 1
            if len(was.before) - own != 3:
                raise
            whole = body[own:]
            was = was._replace(before=was.before[:own], after=[], target=None, operator=None)
            part = read_new(was, new_body)
        table, rows, rest_now = take_table(rest + [w for f in functions.values() for w in f], rest_now, set(part))
        same_values(was, table, rows, part)
        new_reads(was, part, body)
        lines = whole or body[len(was.before):len(body) - len(was.after)]
        result = a[:start]
        out.append(Pair(name, " ".join(was.selector), was.target, lines, part, table, (list(was.values.items()), rows), result))
    if not out:
        raise Refused("no function has changed")
    if rest_now != rest:
        raise Refused("something else in the file has changed")
    return out


def check_texts(old, new):
    """The names of the changed functions; Refused if the texts are not the same for each way to choose the #if lines"""
    if INCLUDE.search(new) and not INCLUDE.search(old):
        new = INCLUDE.sub("", new, 1)
    found = commandtable.conditions(old)
    if set(found) != set(commandtable.conditions(new)):
        raise Refused("other #if conditions than before")
    if len(found) > commandtable.MOST:
        raise Refused("more than %d different #if conditions" % commandtable.MOST)
    lines = [[re.sub(r"\s+", " ", l.strip()) for l in t.split("\n") if re.match(r"\s*#\s*(define|undef|pragma|include)\b", l)] for t in (old, new)]
    if lines[0] != lines[1]:
        raise Refused("another #include, #define or #pragma")
    names, ways = [], 0
    for values in itertools.product((False, True), repeat=len(found)):
        truth = dict(zip(found, values))
        a, b = commandtable.chosen(old, truth), commandtable.chosen(new, truth)
        if split(cppscan.blank(a, True)) == split(cppscan.blank(b, True)):
            continue  # the function is not there with this choice
        ways += 1
        names += [p.name for p in pairs(a, b) if p.name not in names]
    if not ways:
        raise Refused("nothing has changed")
    return names


# ---------------------------------------------------------------------------
# the program

# in a file of its own: the changed file may include windows.h, which declares these in its own words
WINDOWS = """
extern "C" __declspec(dllimport) void *__stdcall GetStdHandle(unsigned long);
extern "C" __declspec(dllimport) int __stdcall WriteFile(void *, const void *, unsigned long, unsigned long *, void *);
extern "C" __declspec(dllimport) void *__stdcall CreateThread(void *, unsigned long long, unsigned long (__stdcall *)(void *), void *, unsigned long, unsigned long *);
extern "C" __declspec(dllimport) unsigned long __stdcall WaitForSingleObject(void *, unsigned long);
extern "C" __declspec(dllimport) __declspec(noreturn) void __stdcall ExitProcess(unsigned int);
extern "C" void ProofWrite(const char *text, unsigned long n) { WriteFile(GetStdHandle((unsigned long)-11), text, n, &n, nullptr); }
extern "C" void *ProofBegin(unsigned long (__stdcall *run)(void *), void *with) { return CreateThread(nullptr, 0, run, with, 0, nullptr); }
extern "C" void ProofWait(void *thread) { WaitForSingleObject(thread, 0xffffffff); }
extern "C" void ProofEnd(void) { ExitProcess(0); }
"""
DECLARED = """
extern "C" void ProofWrite(const char *text, unsigned long n);
extern "C" void *ProofBegin(unsigned long (__stdcall *run)(void *), void *with);
extern "C" void ProofWait(void *thread);
extern "C" void ProofEnd(void);
"""
PROGRAM = r"""
template<typename T> static T ProofValue(unsigned long long x) { T t; char *to = (char*)&t; for(unsigned i = 0; i < sizeof(T); i++) to[i] = (char)(x >> i * 8); return t; }
template<> bool ProofValue<bool>(unsigned long long x) { return (x & 1) != 0; }
template<typename T> static bool ProofSame(const T &a, const T &b) { const volatile char *x = (const volatile char*)&a, *y = (const volatile char*)&b; for(unsigned i = 0; i < sizeof(T); i++) if(x[i] != y[i]) return false; return true; }
template<> const char *ProofValue<const char *>(unsigned long long x) { return x ? "\\1first" : "\\1other"; }
template<> bool ProofSame<const char *>(const char *const &a, const char *const &b) { const char *x = a, *y = b; if(!x || !y) return x == y; while(*x && *x == *y) x++, y++; return *x == *y; }
static void ProofSay(const char *text) { unsigned long n = 0; while(text[n]) n++; ProofWrite(text, n); }
static void ProofNumber(unsigned long long x) { char s[22]; int i = 21; s[i] = 0; do s[--i] = (char)('0' + x % 10); while(x /= 10); ProofSay(s + i); ProofSay(" "); }
enum { PROOF_THREADS = 12 };
struct ProofWork { int which; unsigned long long from, to, wrong, first; };
"""


def compiled_type(cc, root, rel, text, folder, at, what):
    """The type of an expression at a place of the text, told by the compiler"""
    path = os.path.join(folder, "type.cpp")
    probe = "ProofShow<decltype((%s))> proofShow;" % what
    with open(path, "w", encoding="utf-8", newline="\n") as f:
        f.write(text[:at] + " " + probe + " " + text[at:])
    p = subprocess.run('"%s" /nologo /c /w %s /I"%s" /Fo"%s.obj" /FI"%s" /Tp"%s"' % (cc.exe, cc.options(rel, True), os.path.join(root, *rel.split("/")[:-1]), path, os.path.join(folder, "show.h"), path),
                       cwd=os.path.join(root, "build"), env=cc.env, stdout=subprocess.PIPE, stderr=subprocess.STDOUT, creationflags=0x4000)
    m = re.search(r"ProofShow<(.*?)>'", p.stdout.decode("mbcs", "replace"))
    if not m:
        raise Refused("the type of %s is not known: %s" % (what, p.stdout.decode("mbcs", "replace")[-300:].strip()))
    return re.sub(r"\b(?:const|volatile|enum) ?|&+$| +$", "", m.group(1)).strip()


def place(text, name):
    """Where the body of a function begins in a text with its #if lines"""
    blank = cppscan.blank(text)
    name, _, number = name.partition(" #")  # commandtable.parts() with overloads
    fs = [f for f in cppscan.functions(blank) if f.name == name]
    if len(fs) < int(number or 1):
        raise Refused("%s is there %d times" % (name, len(fs)))
    start = sum(len(l) + 1 for l in text.split("\n")[:fs[int(number or 1) - 1].start - 1])
    return start, blank


def switch_place(text, name):
    start, blank = place(text, name)
    m = re.compile(r"\bswitch\b").search(blank, start)
    return m.start()


def replaced(t, what, by):
    what, out, i = split(what), [], 0
    while i < len(t):
        if t[i:i + len(what)] == what and (i == 0 or t[i - 1] not in (".", "->", "::")):
            out.append(by)
            i += len(what)
        else:
            out.append(t[i])
            i += 1
    return out


def program(new, found, types):
    """The text of the program: the new file, and for each Pair the old and the new lines as functions of their own"""
    out, starts, ones = [DECLARED, new, PROGRAM], [], []
    for n, p in enumerate(found):
        key, value = types[n]
        for what, t in (("Old", p.old), ("New", p.new)):
            t = replaced(t, p.selector, "proofKey")
            if p.target:
                t = replaced(t, p.target, "proofTarget") + ["return proofTarget ;"]
            # not inlined: the compiler must not notice that both are the same and leave the comparison out
            out.append("static __declspec(noinline) %s\nProof%s%d(%s proofKey, %s proofTarget)\n{\n\t%s\n}\n" % (value, what, n, key, value, " ".join(t)))
        # a variable in the table would be read once at the start, and not each time as in the switch
        out += ["static constexpr %s proofConstant%d_%d = (%s)(%s);\n" % (value, n, i, value, c) for i, (_, c) in enumerate(p.rows[0])]
        labels = ", ".join("(unsigned)(%s)" % l for l, _ in p.rows[0])
        out.append("""static const unsigned proofLabels%(n)d[] = { %(labels)s };
static unsigned long long
ProofRun%(n)d(unsigned long long from, unsigned long long to, unsigned long long &first)
{
	unsigned long long wrong = 0;
	for(unsigned long long i = from; i < to; i++)
		for(int again = 0; again < 2; again++){
			%(value)s target = ProofValue<%(value)s>(again ? 0 : (i + 1) * 11400714819323198485ull);
			if(!ProofSame<%(value)s>(ProofOld%(n)d((%(key)s)i, target), ProofNew%(n)d((%(key)s)i, target))){
				if(wrong++ == 0)
					first = i;
			}
		}
	return wrong;
}
static void
ProofLabels%(n)d(void)
{
	unsigned long long none = 0;
	for(bool again = true; again; none++){	// a value without a case
		again = false;
		for(unsigned l : proofLabels%(n)d)
			again |= (%(key)s)l == (%(key)s)none;
		if(!again) break;
	}
	for(unsigned l : proofLabels%(n)d){
		// 0: a wrong row is not noticed, 1: it is, 2: the row says the same as the default
		bool noticed = false, matters = false;
		for(int again = 0; again < 2; again++){
			%(value)s target = ProofValue<%(value)s>(again ? 0 : 0x5a5a5a5a5a5a5a5aull);
			%(value)s old = ProofOld%(n)d((%(key)s)l, target);
			noticed |= !ProofSame<%(value)s>(old, ProofNew%(n)d((%(key)s)l, target));
			matters |= !ProofSame<%(value)s>(old, ProofOld%(n)d((%(key)s)none, target));
		}
		ProofNumber(noticed ? 1 : matters ? 0 : 2);
	}
}
""" % {"n": n, "key": key, "value": value, "labels": labels})
        starts.append("\t{ ProofRun%d, ProofLabels%d, sizeof(%s) >= 4 ? 4294967296ull : 1ull << sizeof(%s) * 8 },\n" % (n, n, key, key))
        out.append("static_assert(sizeof(%s) <= 4, \"the input has more than 32 bits\");\n" % key)
    out.append("""
struct ProofEntry { unsigned long long (*run)(unsigned long long, unsigned long long, unsigned long long &); void (*labels)(void); unsigned long long values; };
static const ProofEntry proofEntries[] = {
%s};
static unsigned long __stdcall
ProofThread(void *p)
{
	ProofWork *w = (ProofWork*)p;
	w->wrong = proofEntries[w->which].run(w->from, w->to, w->first);
	return 0;
}
extern "C" void
ProofStart(void)
{
	for(int e = 0; e < (int)(sizeof(proofEntries) / sizeof(proofEntries[0])); e++){
		static ProofWork work[PROOF_THREADS];
		void *threads[PROOF_THREADS];
		unsigned long long wrong = 0, first = 0, tried = 0;
#ifndef PROOF_LABELS
		for(int i = 0; i < PROOF_THREADS; i++){
			work[i].which = e;
			work[i].from = proofEntries[e].values * i / PROOF_THREADS;
			work[i].to = proofEntries[e].values * (i + 1) / PROOF_THREADS;
			threads[i] = ProofBegin(ProofThread, &work[i]);
		}
		for(int i = PROOF_THREADS - 1; i >= 0; i--){
			ProofWait(threads[i]);
			tried += work[i].to - work[i].from;
			wrong += work[i].wrong;
			if(work[i].wrong) first = work[i].first;
		}
#endif
		ProofNumber(tried); ProofNumber(wrong); ProofNumber(first);
		ProofSay(": ");
		proofEntries[e].labels();
		ProofSay("\\n");
	}
	ProofEnd();
}
""" % "".join(starts))
    return "\n".join(out)


def planted(new, found, types, what):
    """The new text with every constant, or every label, of the tables wrong"""
    for p, (key, value) in zip(found, types):
        blank = cppscan.blank(new)
        m = re.search(r"static\s+const\s[^;{}=]*\b%s\s*\[\s*\]\s*=\s*\{" % p.table, blank)
        end = blank.index("};", m.end())
        rows = []
        for r in p.rows[1]:
            label, more = r[0], r[1:]
            if what == "label":
                label = "(%s)((%s) + 100)" % (key, label)
            elif more:
                more = ["!(%s)" % more[0] if value == "bool" else '"\\1wrong"' if value == TEXT else "(%s)((%s) + 1)" % (value, more[0])]
            rows.append("{ %s }" % ", ".join([label] + more) if more else label)
        new = new[:m.end()] + "\n" + ",\n".join(rows) + "\n" + new[end:]
    return new


def build(cc, root, rel, text, folder, name, more=""):
    """What the program prints"""
    path = os.path.join(folder, name)
    with open(path + ".cpp", "w", encoding="utf-8", newline="\n") as f:
        f.write(text)
    cc.run('/c /w /GS- %s %s /I"%s" /Fo"%s.obj" /Tp"%s.cpp"' % (cc.options(rel, True), more, os.path.join(root, *rel.split("/")[:-1]), path, path), os.path.join(root, "build"), 0x4000)
    with open(path + "_system.cpp", "w", encoding="utf-8", newline="\n") as f:
        f.write(WINDOWS)
    cc.run('/c /w /GS- /nologo /Fo"%s_system.obj" /Tp"%s_system.cpp"' % (path, path), os.path.join(root, "build"), 0x4000)
    tools = os.path.dirname(cc.exe)
    lib = os.path.join(os.path.dirname(os.path.dirname(os.path.dirname(tools))), "lib", "x64")
    kits = {re.sub(r"(?i)\\include\\([\d.]+)\\ucrt$", r"\\lib\\\1", d) for d in cc.env["INCLUDE"].split(";") if d.lower().endswith("ucrt")}
    env = dict(cc.env, LIB=";".join([lib] + [os.path.join(k, d, "x64") for k in kits for d in ("ucrt", "um")]))
    # the rest of the file calls much that is not there; none of it runs
    p = subprocess.run([os.path.join(tools, "link.exe"), "/nologo", "/SUBSYSTEM:CONSOLE", "/ENTRY:ProofStart", "/FORCE:UNRESOLVED", "/NODEFAULTLIB", "/OUT:" + path + ".exe", path + ".obj", path + "_system.obj",
                        "kernel32.lib", "libcmt.lib", "libvcruntime.lib", "libucrt.lib"], env=env, stdout=subprocess.PIPE, stderr=subprocess.STDOUT)
    if not os.path.exists(path + ".exe"):
        raise RuntimeError("the linker failed: " + p.stdout.decode("mbcs", "replace")[-600:])
    p = subprocess.run([path + ".exe"], stdout=subprocess.PIPE, stderr=subprocess.STDOUT, timeout=900, creationflags=0x4000)
    if p.returncode:
        raise RuntimeError("the program %s ended with %x" % (name, p.returncode & 0xffffffff))
    return p.stdout.decode()


def results(said, found):
    """[(values tried, wrong ones, the first of them, [0, 1 or 2 for each label])]"""
    out = []
    lines = said.splitlines()
    if len(lines) != len(found):
        raise RuntimeError("the program said %d lines, not %d" % (len(lines), len(found)))
    for l, p in zip(lines, found):
        a, b = l.split(":")
        labels = [int(x) for x in b.split()]
        if len(labels) != len(p.rows[0]):
            raise RuntimeError("the program looked at %d labels, not %d" % (len(labels), len(p.rows[0])))
        out.append(tuple(int(x) for x in a.split()) + (labels,))
    return out


def asked_lines(text):
    """The lines that decide which #if holds: each #include under its own #if lines, as a header of another machine is not there, and
    up to the last #include the plain #defines, as `#define WITHDINPUT` in front of common.h asks for a header"""
    lines = text.split("\n")
    last = max([i for i, l in enumerate(lines) if re.match(r"\s*#\s*include\b", l)] + [-1])
    return [l for i, l in enumerate(lines) if re.match(r"\s*#\s*(include|if|ifdef|ifndef|elif|else|endif)\b", l) or
            i < last and re.match(r"\s*#\s*(define\s+\w+(\s.*)?|undef\s+\w+\s*)$", l) and not l.rstrip().endswith("\\")]


def defined(text, cc, root, rel, folder):
    """{condition: is it true in the played build}, told by the compiler"""
    found = commandtable.conditions(text)
    if not found:
        return {}
    lines = asked_lines(text)
    probe = "\n".join(lines) + "".join("\n#%s\nPROOF_%d_YES\n#endif" % ("ifdef " + c[8:] if c.startswith("defined ") and re.match(r"\w+$", c[8:]) else "if " + c, i) for i, c in enumerate(found))
    path = os.path.join(folder, "defined.cpp")
    with open(path, "w", encoding="utf-8", newline="\n") as f:
        f.write(probe)
    p = subprocess.run('"%s" /nologo /EP %s /I"%s" /Tp"%s"' % (cc.exe, cc.options(rel, True), os.path.join(root, *rel.split("/")[:-1]), path),
                       cwd=os.path.join(root, "build"), env=cc.env, stdout=subprocess.PIPE, stderr=subprocess.PIPE, creationflags=0x4000)
    if p.returncode:
        raise RuntimeError("the compiler failed: " + p.stderr.decode("mbcs", "replace")[-400:])
    said = p.stdout.decode("mbcs", "replace")
    return {c: "PROOF_%d_YES" % i in said for i, c in enumerate(found)}


def played(rel, old, new, root, cc=None):
    """([problems], what was proven) of one file. `root`: a source tree with the new files"""
    import identical
    cc = cc or identical.Compiler()
    os.makedirs(os.path.join(root, "build"), exist_ok=True)
    folder = tempfile.mkdtemp(prefix="constants-")
    try:
        with open(os.path.join(folder, "show.h"), "w") as f:
            f.write("template<typename T> struct ProofShow;\n")
        with open(os.path.join(folder, "ValueTable.h"), "w") as f:
            f.write(HELPER_TEXT)
        truth = defined(old, cc, root, rel, folder)
        # the lines that this build leaves out are away, so that the same ones are compared and compiled
        a, b = commandtable.chosen(old, truth), commandtable.chosen(new, truth)
        bare = INCLUDE.sub("", b, 1) if not INCLUDE.search(a) else b
        if split(cppscan.blank(a, True)) == split(cppscan.blank(bare, True)):
            raise NotBuilt("the played build does not have this function: only the texts are compared")
        found = pairs(a, bare)
        types = []
        for p in found:
            at = switch_place(a, p.name)
            key = compiled_type(cc, root, rel, a, folder, at, p.selector)
            if p.target:
                value = compiled_type(cc, root, rel, a, folder, at, p.target)
            else:
                head = p.result[:next(i for i, w in enumerate(p.result) if w == p.name.split("::")[0])]
                value = " ".join(w for w in head if w not in ("static", "inline", "const"))
            if value in ("char *", "char*"):
                value = TEXT
            types.append((key, value))
        problems = []
        said = results(build(cc, root, rel, program(b, found, types), folder, "proof"), found)
        for p, (tried, wrong, first, _), (key, _) in zip(found, said, types):
            if wrong:
                problems.append("%s: another result for %d inputs, the first is %d" % (p.name, wrong, first))
            if tried not in (1 << 8, 1 << 16, 1 << 32):
                problems.append("%s: only %d values were tried" % (p.name, tried))
        useless = 0
        for what in ("value", "label"):
            seen = results(build(cc, root, rel, program(planted(b, found, types, what), found, types), folder, what, "/D PROOF_LABELS"), found)
            for p, r in zip(found, seen):
                if what == "value" and len(p.rows[1][0]) == 1:
                    continue  # a table of labels only
                blind = [l for (l, _), x in zip(p.rows[0], r[3]) if not x]
                useless += r[3].count(2) if what == "label" else 0
                if what == "value":
                    blind += [l for (l, _), x in zip(p.rows[0], r[3]) if x == 2]
                if blind:
                    problems.append("%s: the program does not notice a wrong %s of %s" % (p.name, what, ", ".join(blind[:5])))
        return problems, "%s give the same for every input (%s); a wrong constant and a wrong label show in each of the %d rows%s" % (
            ", ".join(p.name for p in found), ", ".join("%d of %s" % (r[0], t[0]) for r, t in zip(said, types)), sum(len(p.rows[0]) for p in found),
            ", but for the label in %d rows that say the same as the default" % useless if useless else "")
    finally:
        shutil.rmtree(folder, ignore_errors=True)


def check(both, root=None, cc=None):
    """[(file, problem or "", what was proven)] of a step, {file: (before, after)}. Without `root` only the texts."""
    out = []
    for f, (a, b) in sorted(both.items()):
        a, b = (a or "").replace("\r\n", "\n"), (b or "").replace("\r\n", "\n")
        if a == b:
            continue
        if f == HELPER:
            out.append((f, "" if b == HELPER_TEXT else "not the text that constants.py knows", "the helper is as expected"))
            continue
        try:
            if not a or not b or not f.endswith(".cpp"):
                raise Refused("only .cpp files that were there may change")
            names = check_texts(a, b)
            problems, said = [], "%s: the same labels and constants (only the texts were compared)" % ", ".join(names)
            try:
                problems, said = played(f, a, b, root, cc) if root else (problems, said)
            except NotBuilt:
                said = said.replace("only the texts were compared", "only the texts were compared, as the played build leaves it out")
            out.append((f, "; ".join(problems), said))
        except (Refused, ValueError, IndexError, StopIteration, KeyError, AttributeError, RuntimeError) as e:
            out.append((f, str(e) if isinstance(e, (Refused, RuntimeError)) else "can't be read: %r" % e, ""))
    return out


def main():
    args = [a for a in sys.argv[1:] if a != "--text"]
    tip = args[0] if args else None
    base = tip + "^" if tip else "HEAD"
    root = None
    if "--text" not in sys.argv:
        import identical
        root = identical.snapshot(tip) if tip else machine.REPO
    found = check({f: trial.texts(f, base, tip) for f in trial.files_of(base, tip) if f.startswith("src/")}, root)
    for f, why, said in found:
        print("%s: %s" % (f, "REFUSED, " + why if why else said))
    return 1 if not found or any(w for _, w, _ in found) else 0


if __name__ == "__main__":
    sys.exit(main())
