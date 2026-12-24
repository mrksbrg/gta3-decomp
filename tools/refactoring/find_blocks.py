#!/usr/bin/env python
"""Which blocks of a file can become a function of their own, with the same compiled code?

    python tools/refactoring/find_blocks.py src/vehicles/Heli.cpp
    python tools/refactoring/find_blocks.py --function PreRender src/vehicles/Heli.cpp
                    # the blocks that raise Code Health, the best first; changes nothing
    python tools/refactoring/find_blocks.py --take 390-408 --name UpdateHeight src/vehicles/Heli.cpp
                    # moves one of them into the function UpdateHeight, in the working tree

It is an aid for Recipe E and no evidence: every step still goes through step.py. A person
or an agent picks a block that means something, gives it a name, and reads the diff. Most of
what is listed is not worth a function.

How it works: each run of whole statements of 4 to 70 lines is moved, in memory, into a
static function above its own. Variables from outside become parameters, at most four. A member
that a free function needs is found from the compiler's errors: `this` is passed for it, and a
private one ends the attempt. The text is compiled like identical.py does it, and compared.
Blocks with `return`, with a `break` out of them, with a preprocessor line, inside an #if or
switched off in this build are left out, and those that change more than one local variable.
The reading of C++ here is rough. It only has to be right often: a wrong guess does not
compile, or compiles to other code.

Needs Windows and a finished build, like identical.py. It takes about a minute per file.
Exit code 0 = done, 1 = the block cannot be taken, 2 = setup error.
"""

import argparse
import concurrent.futures
import itertools
import os
import re
import sys
import threading
import time

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import cppscan  # noqa: E402
import guard  # noqa: E402
import identical  # noqa: E402
import machine  # noqa: E402

WORK = os.path.join(machine.REPO, "build", "find_blocks")
LEAST, MOST, PARAMETERS = 4, 70, 4
WORD = r"(?<![\w.])(?<!->)(?<!::)%s\b"  # a name that is not a member of something else
ASSIGN = r"(?:\+\+|--|(?:[-+*/%|&^]|<<|>>)?=(?!=))"
COMPOUND = r"(if|for|while|do|switch)\b"
CLASS = r"(const\s+)?(C[A-Z]|Rw(V|M|RGBA)|t[A-Z])\w*$"
NOT_TYPES = ("return", "delete", "else", "goto", "case", "new", "break", "continue")


# ---------------------------------------------------------------------------
# a rough reading of C++

def mask(text):
    """The text with comments, strings and preprocessor lines blanked; every position stays."""
    def repl(m):
        return re.sub(r"[^\n]", " " if m.group(0)[0] in "/#" else "_", m.group(0))
    text = re.sub(r"//[^\n]*|/\*.*?\*/|\"(?:\\.|[^\"\\\n])*\"|'(?:\\.|[^'\\\n])*'", repl, text, flags=re.S)
    return re.sub(r"(?m)^[ \t]*#[^\n]*", lambda m: " " * len(m.group(0)), text)


class Statements:
    """The statements of one masked { block }: `lists` = [(start, [(start, end, is label)],
    in a loop)], `compound` = [(start, end, keyword, in a loop)]."""

    def __init__(self, text, start=0):
        self.text, self.lists, self.compound = text, [], []
        self.end = self.block(start, False)

    def space(self, i):
        while self.text[i].isspace():
            i += 1
        return i

    def bracket(self, i):
        """The position after the bracket that closes the one at i."""
        depth = 0
        while True:
            depth += (self.text[i] in "([{") - (self.text[i] in ")]}")
            i += 1
            if not depth:
                return i

    def block(self, i, loop):
        found, start, i = [], i, i + 1
        self.lists.append((start, found, loop))
        while True:
            i = self.space(i)
            if self.text[i] == "}":
                return i + 1
            end = self.statement(i, loop)
            found.append((i, end, bool(re.match(r"(case|default)\b", self.text[i:i + 8]))))
            i = end

    def statement(self, i, loop):
        start = i = self.space(i)
        text = self.text
        if text[i] == "{":
            return self.block(i, loop)
        word = re.match(r"\w*", text[i:i + 40]).group(0)
        if word in ("case", "default"):
            return re.compile(r"(?<!:):(?!:)").search(text, i).end()
        if word in ("if", "for", "while", "switch"):
            end = self.statement(self.bracket(text.index("(", i)), loop or word in ("for", "while"))
            if word == "if":
                other = self.space(end)
                if re.match(r"else\b", text[other:other + 5]):
                    end = self.statement(other + 4, loop)
        elif word == "do":
            end = self.statement(i + 2, True)
            end = text.index(";", self.bracket(text.index("(", end))) + 1
        else:
            while text[i] != ";":
                if text[i] in ")]}":
                    raise ValueError("unbalanced bracket")
                i = self.bracket(i) if text[i] in "([{" else i + 1
            return i + 1
        self.compound.append((start, end, word, loop))
        return end


def declared(statement):
    """[(name, type, * or &, [array])] of a declaration, else []."""
    m = re.match(r"\s*((?:(?:const|static|unsigned|struct)\s+)*[A-Za-z_][\w:]*(?:<[^;=]*?>)?)\s*([\s*&]+)"
                 r"[A-Za-z_]\w*\s*(?=[\[=;,(){:]|$)", statement)
    if not m or m.group(1).split()[0] in NOT_TYPES:
        return []
    parts, depth, part = [], 0, ""
    for c in statement[m.start(2):]:
        depth += (c in "([{<") - (c in ")]}>")
        if c in ",;" and depth <= 0:
            parts.append(part)
            part = ""
        else:
            part += c
    names = [re.match(r"\s*([*&\s]*)([A-Za-z_]\w*)\s*((?:\[[^\]]*\])*)", p) for p in parts + [part]]
    return [(n.group(2), m.group(1), re.sub(r"\s", "", n.group(1)), n.group(3)) for n in names if n]


def variables(text, body, statements):
    """{name: [(position, type, * or &, [array])]} of a masked function; parameters at -1."""
    out = {}

    def add(at, found):
        for name, *rest in found:
            out.setdefault(name, []).append((at,) + tuple(rest))
    header = text[text.index("(") + 1:text.rindex(")", 0, body)]
    for p in header.split(","):
        add(-1, declared(re.sub(r"=.*", "", p, flags=re.S) + ";"))
    for _, found, _ in statements.lists:
        for a, b, label in found:
            if not label:
                add(a, declared(text[a:b]))
    for m in re.finditer(r"\bfor\s*\(", text):
        add(m.start(), declared(text[m.end():text.index(";", m.end()) + 1]))
    return out


# ---------------------------------------------------------------------------
# blocks and what they need from outside

class Variable:
    """A variable from outside a block. changed: the block changes it; after: its value is used
    after the block; own: the block sets it before every use, so it needs one of its own."""

    def __init__(self, name, declaration, text, before, after, loop):
        self.name = name
        _, self.type, self.pointer, self.array = declaration
        use = re.compile(WORD % name)
        self.changed = bool(re.search(r"(?:\+\+|--)\s*%s\b(?!\s*[.\[-])|(?<![\w.>:])%s\s*(?:\.\w+\s*|\[[^\]]*\]\s*)*%s"
                                      r"|(?<!&)&\s*%s\b(?!\s*[.\[-])" % (name, name, ASSIGN, name), text))
        self.after = bool(use.search(after) or (loop and use.search(before)))
        if self.after and not loop:  # set again before the next use?
            m = use.search(after)
            self.after = not (re.match(r"\s*=(?!=)[^;]*;", after[m.end():])
                              and not use.search(after[m.end():after.index(";", m.end())])  # n = n + 1 reads it
                              and not re.search(r"\b(if|else|while|case|switch|do)\b|\?", after[:m.start()]))
        self.is_class = not self.pointer and not self.array and bool(re.match(CLASS, self.type)) \
            and not self.type.endswith("Type")
        self.own = self.changed and not self.after and not self.is_class and not self.array \
            and "&" not in self.pointer and self.set_first(text)

    def set_first(self, text):
        uses = [m.start() for m in re.finditer(r"(?<![\w.>:])%s\b" % self.name, text)]
        first = text[:uses[0]]
        if re.match(r"%s\s*=(?!=)" % self.name, text[uses[0]:]) and re.search(r"(^|[;(])\s*$", first) \
                and not re.search(r"[{?]|\b(if|else|while|case|do)\b", first):
            return True
        loops = [(a - 1, b - 1) for a, b, word, _ in Statements("{" + text + "}").compound if word == "for"]
        loops = [(a, b) for a, b in loops if re.match(r"for\s*\(\s*%s\s*=(?!=)" % self.name, text[a:b])]
        return bool(loops) and all(any(a <= u < b for a, b in loops) for u in uses)

    def parameter(self, plain, fixed=False):
        """plain: names of class type that the compiler does not take as const.
        fixed: a copy of a value that is used after the block is const, so that the compiler
        finds a change of it that would get lost, also one by a function that takes a reference."""
        if self.array:
            return "%s *%s" % (self.type, self.name)
        if self.is_class:
            const = "" if self.changed or self.name in plain or self.type.startswith("const") else "const "
            return "%s%s &%s" % (const, self.type, self.name)
        by_reference = "&" if self.changed and self.after and "&" not in self.pointer else ""
        const = "const " if fixed and self.after and not by_reference and "&" not in self.pointer else ""
        return "%s %s%s%s%s" % (self.type, self.pointer, const, by_reference, self.name)


class Block:
    def __init__(self, function, start, end, first, last, outside, moved):
        self.function, self.start, self.end = function, start, end  # positions in the file's text
        self.first, self.last = first, last  # its lines
        self.outside, self.moved = outside, moved  # moved: declarations that only the block uses
        self.this, self.members, self.statics, self.plain = False, set(), set(), set()


def spans(text, raw, statements, body):
    """{(start, end, in a loop)}: runs of whole statements that may belong together."""
    out = {(a, b, loop) for a, b, _, loop in statements.compound}
    for start, found, loop in statements.lists:
        n = len(found)
        gaps = [raw[found[i - 1][1]:found[i][0]] for i in range(1, n)]
        cuts = [0] + [i for i, g in enumerate(gaps, 1) if g.count("\n") > 1 or "//" in g] + [n]
        big = [i for i in range(n) if re.match(COMPOUND, text[found[i][0]:])]
        runs = {(i, j) for i in cuts for j in cuts} | {(i, n) for i in big}
        runs |= {(max(0, i - k), i + 1) for i in big for k in (1, 2, 3)} | {(i, i + k) for i in big for k in (2, 3)}
        for i, j in runs:
            if i < j <= n and not any(label for _, _, label in found[i:j]) and (start != body or j - i < n):
                out.add((found[i][0], found[j - 1][1], loop))
    return out


def leaves(text):
    """Does the masked block jump out of itself?"""
    if re.search(r"\b(return|goto|static)\b", text):
        return True
    inner = [(a - 1, b - 1, word) for a, b, word, _ in Statements("{" + text + "}").compound if word != "if"]
    return any(not any(a < m.start() < b and (word != "switch" or m.group(1) == "break") for a, b, word in inner)
               for m in re.finditer(r"\b(break|continue)\b", text))


def needs(text, a, b, body, loop, names, unseen):
    """(variables from outside, declarations only the block uses), or None if it cannot move."""
    outside, moved = [], []
    block, before, after = text[a:b], text[body:a], text[b:]
    for name, found in names.items():
        if not re.search(WORD % name, block):
            continue
        outer = [d for d in found if d[0] < a]
        if any(a <= d[0] < b for d in found):
            if outer or re.search(WORD % name, after):
                return None
            continue
        if not outer or len({d[1:] for d in outer}) > 1 or outer[-1][1].startswith("static"):
            return None
        at = outer[-1][0]
        line = re.match(r"[\w:]+[\s*]+%s\s*(\[[^\]]*\])?\s*;" % name, text[at:]) if at >= 0 else None
        elsewhere = text[body:at] + text[at + line.end():a] + after + unseen if line else ""
        if line and not re.search(r"\b%s\b" % name, elsewhere):
            moved.append((name, at, line.group(0)))
        else:
            outside.append(Variable(name, outer[-1], block, before, after, loop))
    if sum(v.changed and v.after and not v.pointer.endswith("&") for v in outside) > 1:
        return None
    if any(v.array.count("[") > 1 for v in outside):
        return None
    return outside, moved


def blocks(text, function, dark=()):
    """The blocks of a function that can be tried. dark: line numbers switched off in this build."""
    lines = text.split("\n")
    offset = sum(len(l) + 1 for l in lines[:function.start - 1])
    raw = "\n".join(lines[function.start - 1:function.end])
    whole = mask(raw).split("\n")
    code = "\n".join(" " * len(l) if function.start + i in dark else l for i, l in enumerate(whole))
    unseen = "\n".join(l for i, l in enumerate(whole) if function.start + i in dark)
    body = code.index("{", code.index(")"))
    statements = Statements(code, body)
    names = variables(code, body, statements)
    out = []
    for a, b, loop in sorted(spans(code, raw, statements, body)):
        start, end = raw.rfind("\n", 0, a) + 1, raw.find("\n", b)
        first = function.start + raw.count("\n", 0, start)
        last = function.start + raw.count("\n", 0, end)
        count = sum(bool(l.strip()) for l in code[start:end].split("\n"))
        if code[start:a].strip() or code[b:end].strip():
            continue  # shares a line with other code
        if not LEAST <= count <= MOST or count > 0.85 * raw.count("\n"):
            continue
        if any(n in dark for n in range(first, last + 1)) or re.search(r"(?m)^[ \t]*#", raw[start:end]):
            continue
        if len(re.findall(r"(?m)^[ \t]*#[ \t]*if", raw[:start])) > len(re.findall(r"(?m)^[ \t]*#[ \t]*endif", raw[:start])):
            continue
        if leaves(code[a:b]):
            continue
        need = needs(code, a, b, body, loop, names, unseen)
        if need and sum(not v.own for v in need[0]) <= PARAMETERS:
            out.append(Block(function, offset + start, offset + end + 1, first, last, need[0],
                             [(n, offset + at, line) for n, at, line in need[1]]))
    return out


# ---------------------------------------------------------------------------
# moving one

def constants(names, headers):
    """The names that are values of an enum. They need Class::NAME: MSVC also takes object->NAME
    as a case label or an array size, but clang does not."""
    values = " ".join(re.findall(r"\benum\b[^{};()]*\{([^{}]*)\}", mask(headers)))
    return names & set(re.findall(r"\w+", values))


def rename(text, names, new):
    """The names, where they are no members of something else, outside comments and strings."""
    if not names:
        return text
    out, at = [], 0
    for m in re.finditer(WORD % ("(%s)" % "|".join(sorted(names))), mask(text)):
        out += [text[at:m.start()], new(m.group(1))]
        at = m.end()
    return "".join(out) + text[at:]


def extract(text, block, name, fixed=False):
    """The file's text with the block as the function `name`; None if it needs too many arguments.
    fixed: see Variable.parameter; only for a check, not to be written."""
    body = text[block.start:block.end]
    depth = min(len(l) - len(l.lstrip("\t")) for l in body.split("\n") if l.strip())
    body = re.sub(r"(?m)^\t{%d}" % depth, "", body)
    owner = block.function.name.rpartition("::")[0]
    me = re.sub(r"^c?(?=[A-Z])", "", re.sub(r"^C(?=[A-Z])", "", owner))
    me = me[:1].lower() + me[1:]
    parameters, arguments = [], []
    if block.members or re.search(r"\bthis\b", mask(body)):
        parameters.append("%s *%s" % (owner, me))
        arguments.append("this")
    body = rename(body, {"this"}, lambda n: me)
    body = rename(body, block.members, lambda n: me + "->" + n)
    body = rename(body, block.statics, lambda n: owner + "::" + n)
    for v in block.outside:
        if not v.own:
            parameters.append(v.parameter(block.plain, fixed))
            arguments.append(v.name)
    if len(parameters) > PARAMETERS:
        return None
    own = [line for _, _, line in block.moved]
    own += ["%s %s%s;" % (v.type, v.pointer, v.name) for v in block.outside if v.own]
    body = "".join("\t%s\n" % l for l in own) + ("\n" if own else "") + re.sub(r"(?m)^(?=[^\n])", "\t", body)
    helper = "static void\n%s(%s)\n{\n%s}\n\n" % (name, ", ".join(parameters), body)

    head = text[:block.start]
    for _, at, line in sorted(block.moved, key=lambda m: -m[1]):
        a, b = head.rfind("\n", 0, at) + 1, head.find("\n", at)
        if head[a:at].strip() or head[at + len(line):b].strip():
            return None  # shares its line
        head = head[:a] + head[b + 1:]
    lines = head.split("\n")
    at = block.function.start - 1
    while at and lines[at - 1].startswith("//"):  # above the function's own comment
        at -= 1
    lines[at:at] = helper.split("\n")[:-1]
    return "\n".join(lines) + "\t" * depth + "%s(%s);\n" % (name, ", ".join(arguments)) + text[block.end:]


# ---------------------------------------------------------------------------
# trying them

class File:
    """A file of the last build, its headers, and what its code compiles to."""

    counter = itertools.count()

    def __init__(self, rel):
        self.rel = rel.replace("\\", "/")
        with open(os.path.join(machine.REPO, self.rel), encoding="latin-1", newline="") as f:
            self.text = f.read()
        self.newline = "\r\n" if "\r\n" in self.text else "\n"
        self.text = self.text.replace("\r\n", "\n")
        self.every = None
        self.compiler = identical.Compiler()
        if not self.compiler.compiles(self.rel):
            raise RuntimeError("%s is not compiled in this build" % self.rel)
        os.makedirs(WORK, exist_ok=True)
        self.parts = self.compile(self.text)
        seen = identical.visible(identical.preprocess(self.compiler, machine.REPO, self.rel), machine.REPO)
        self.dark = {n for n, _ in identical.unseen(self.text, seen[self.rel.upper()])}
        wanted = set(re.findall(r'#include "([^"/]+)"', self.text))
        self.headers = "".join(guard.before_after(f)[1] for f in guard.git("ls-files", "src").split()
                               if os.path.basename(f) in wanted)

    def compile(self, text):
        path = os.path.join(WORK, "%d_%d_%s" % (os.getpid(), next(self.counter), os.path.basename(self.rel)))
        with open(path, "w", encoding="latin-1", newline="\n") as f:
            f.write(text)
        try:
            code = identical.preprocess(self.compiler, machine.REPO, self.rel, path)
            return identical.compile_text(self.compiler, self.rel, identical.neutral(code))
        finally:
            os.remove(path)

    def attempt(self, block):
        """The new text if the block can move with the same compiled code, else None.
        What the compiler misses is added to the block, until it has all or it is no use."""
        while True:
            text = extract(self.text, block, "ExtractedBlock")
            if text is None:
                return None
            try:
                parts = self.compile(text)
            except (identical.Refused, RuntimeError) as e:
                if not self.learn(block, str(e)):
                    return None
                continue
            return None if identical.differences(self.parts, parts) or self.loses_a_change(block) else text

    def loses_a_change(self, block):
        """Does the function change its own copy of a value that is used after the block?"""
        text = extract(self.text, block, "ExtractedBlock", fixed=True)
        if text == extract(self.text, block, "ExtractedBlock"):
            return False
        try:
            self.compile(text)
        except (identical.Refused, RuntimeError):
            return True
        return False

    def all_headers(self):
        """Every header of the game: an enum may come from a base class."""
        if self.every is None:
            texts = []
            for rel in guard.git("ls-files", "src/*.h").splitlines():
                with open(os.path.join(machine.REPO, rel), encoding="latin-1") as f:
                    texts.append(f.read())
            self.every = "\n".join(texts)
        return self.every

    def learn(self, block, errors):
        """Did the compiler's errors tell something new?"""
        missing = set(re.findall(r"error C(?:2065|3861): '(\w+)'", errors)) - block.members - block.statics
        if missing and "::" in block.function.name:
            statics = {n for n in missing if re.search(r"\bstatic\b[^;()]*\b%s\b" % n, self.headers)}
            statics |= constants(missing, self.all_headers())
            block.statics |= statics
            block.members |= missing - statics
            return True
        plain = {v.name for v in block.outside if v.is_class}
        if not missing and plain - block.plain and re.search(r"error C(2440|2662|2664|2678|2679|3490|3892)\b", errors):
            block.plain |= plain
            return True
        return False

    def blocks(self, only=None):
        out = []
        for f in cppscan.functions(self.text):
            if only and only not in (f.name, f.name.split("::")[-1]):
                continue
            try:
                out += blocks(self.text, f, self.dark)
            except (ValueError, IndexError, AttributeError):
                print("  could not read %s" % f.name)
        return out


def find(rel, only, jobs):
    """Prints the blocks of a file that raise its Code Health."""
    from score import Scorer
    started = time.time()
    file = File(rel)
    scorers, all_scorers = threading.local(), []

    def score(text):
        if not hasattr(scorers, "one"):
            scorers.one = Scorer()
            all_scorers.append(scorers.one)
        return scorers.one.score_text(file.rel, text)
    todo = file.blocks(only)
    try:
        with concurrent.futures.ThreadPoolExecutor(jobs) as pool:
            same = [(b, t) for b, t in zip(todo, pool.map(file.attempt, todo)) if t]
        with concurrent.futures.ThreadPoolExecutor(min(jobs, 4)) as pool:
            before, *after = pool.map(score, [file.text] + [t for _, t in same])
    finally:
        for s in all_scorers:
            s.close()
    better = sorted(((s - before, b) for s, (b, _) in zip(after, same) if s > before), key=lambda x: -x[0])
    print("%s %.2f: %d blocks, %d with the same code, %d better  [%ds]"
          % (file.rel, before, len(todo), len(same), len(better), time.time() - started))
    for gain, b in better:
        print("  +%.2f  %d-%d  %s" % (gain, b.first, b.last, b.function.name), flush=True)


def take(rel, lines, name):
    file = File(rel)
    first, last = (int(n) for n in lines.split("-"))
    found = [b for b in file.blocks() if (b.first, b.last) == (first, last)]
    if not found or not file.attempt(found[0]):
        print("lines %s are no block that can move with the same compiled code" % lines)
        return 1
    if re.search(r"\b%s\b" % name, file.text):
        print("%s already uses the name %s" % (file.rel, name))
        return 1
    with open(os.path.join(machine.REPO, file.rel), "w", encoding="latin-1", newline=file.newline) as f:
        f.write(extract(file.text, found[0], name))
    print("written. Next: python tools/refactoring/step.py --recipe E --function %s" % found[0].function.name)
    return 0


def main():
    p = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    p.add_argument("files", nargs="+")
    p.add_argument("--function", help="only this function")
    p.add_argument("--jobs", type=int, default=machine.JOBS)
    p.add_argument("--take", metavar="FIRST-LAST", help="move this block, in the working tree")
    p.add_argument("--name", help="the new function's name, with --take")
    a = p.parse_args()
    if bool(a.take) != bool(a.name) or (a.take and len(a.files) != 1):
        p.error("--take and --name go together, with one file")
    if a.take:
        return take(a.files[0], a.take, a.name)
    for rel in a.files:
        find(rel, a.function, a.jobs)
    return 0


if __name__ == "__main__":
    try:
        sys.exit(main())
    except RuntimeError as e:
        print(e, file=sys.stderr)
        sys.exit(2)
