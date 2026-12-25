"""Do `f` and `CPed::f` mean the same function inside a member function of CPlayerPed?

logic.py leaves out the name of the function's own class, and that of a base class where this is certain:

  - the class written there declares the function itself, and the own class inherits from it;
  - no class on the way has the word in its body: not the own one, nor any other of its base classes. So a
    nearer declaration, of whatever kind, does not hide it, and two base classes do not both have it;
  - the word means nothing else anywhere in src/: outside class bodies it only stands behind the name of a class
    or inside member functions of the class or of classes that inherit from it. So a helper that is no member,
    a macro or a function of a file cannot mean another one;
  - no class declares it virtual. `CPed::f()` calls that very function, `f()` the one that overrides it. This also
    holds for the own class, if it or a class that it inherits from says virtual.

A local variable of that name is not looked for here: logic.py gives those names of their own (`f#3`).
Whatever cannot be read makes the two names different.
"""

import functools
import io
import os
import re
import subprocess
import tarfile

import cppscan
import guard

CLASS = r"\b(?:class|struct)\s+%s\b\s*(?:final\s*)?(?::([^{};()]*))?\{"


def body_of(code, at):
    """The end of the block that opens at `at`."""
    depth = 0
    for i in range(at, len(code)):
        depth += (code[i] == "{") - (code[i] == "}")
        if not depth:
            return i
    raise ValueError("no end of the class")


class Classes:
    """What the classes of one version say. `find`: word -> {file: text}, of all files that have it."""

    def __init__(self, find):
        clean = functools.lru_cache(None)(lambda t: cppscan.blank(t.replace("\r\n", "\n"), True))
        self.find = functools.lru_cache(None)(lambda word: {f: clean(t) for f, t in find(word).items()})
        self.known = {}

    def read(self, name):
        """([its direct bases], its body) or None, if it is not defined exactly once."""
        if name not in self.known:
            found = [(m.group(1) or "", t[m.end():body_of(t, m.end() - 1)]) for t in self.find(name).values() for m in re.finditer(CLASS % re.escape(name), t)]
            self.known[name] = None
            if len(found) == 1 and "#" not in found[0][0] and "<" not in found[0][0]:
                bases = [re.sub(r"\b(?:public|protected|private|virtual)\b", "", b).strip() for b in found[0][0].split(",") if b.strip()]
                if all(re.fullmatch(r"\w+", b) for b in bases):
                    self.known[name] = bases, found[0][1]
        return self.known[name]

    def above(self, name):
        """The class and all that it inherits from, or None."""
        out, todo = [], [name]
        while todo:
            c = todo.pop()
            if c in out:
                return None  # twice
            it = self.read(c)
            if it is None:
                return None
            out.append(c)
            todo += it[0]
        return out

    def virtual(self, word):
        """Does any class declare a virtual function of this name? A declaration may go over two lines."""
        w = re.escape(word)
        return any(re.search(r"\bvirtual\b[^;{}]*\b%s\s*\(" % w, t) or re.search(r"\b%s\s*\([^;{}]*\)[\s\w]*\boverride\b" % w, t) for t in self.find(word).values())

    def dispatched(self, owner, word):
        """Does `word()` inside this class call the function that a class derived from it has? So if the class or one that
        it inherits from declares it virtual, or if that cannot be read and any class does."""
        line = self.above(owner)
        return self.virtual(word) and (not line or any(re.search(r"\bvirtual\b[^;{}]*\b%s\s*\(" % re.escape(word), self.read(c)[1]) for c in line))

    def one_function(self, owner, base, word):
        line = self.above(owner)
        if not line or base not in line or self.virtual(word):
            return False
        w = r"\b%s\b" % re.escape(word)
        inside = self.read(base)[1]
        if not re.search(r"(?m)^[^\n#(]*[\w&*]\s+[*&]*%s\s*\([^;{}]*\)\s*(?:const\s*)?[;{]" % re.escape(word), inside) or re.search(r"\busing\b[^;]*%s" % w, inside):
            return False
        if any(re.search(w, self.read(c)[1]) for c in line if c != base):
            return False
        return self.nothing_else(base, word)

    def nothing_else(self, base, word):
        heir = functools.lru_cache(None)(lambda c: base in (self.above(c) or ()))
        for text in self.find(word).values():
            lines = text.split("\n")
            own = [(text.index("{", m.start()), body_of(text, m.end() - 1)) for m in re.finditer(CLASS % re.escape(base), text)]
            functions = cppscan.functions(text)
            for m in re.finditer(r"\b%s\b" % re.escape(word), text):
                n = text.count("\n", 0, m.start())
                k = n
                while k and lines[k - 1].rstrip().endswith("\\"):
                    k -= 1
                if lines[k].lstrip().startswith("#"):
                    return False
                if any(a < m.start() < b for a, b in own) or re.search(r"\b\w+\s*::\s*$", text[:m.start()]) or re.search(r"(->|\.)\s*$", text[:m.start()]):
                    continue
                if not any(f.start <= n + 1 <= f.end and "::" in f.name and heir(f.name.split("::")[-2]) for f in functions):
                    return False
        return True


def sources(tip):
    """{file: text} of src/ in a commit, or in the working tree: read at once, as git takes long for file after file."""
    ends = (".cpp", ".c", ".h")
    if tip:
        p = subprocess.run(["git", "archive", "--format=tar", tip, "src"], cwd=guard.REPO, stdout=subprocess.PIPE, check=True)
        with tarfile.open(fileobj=io.BytesIO(p.stdout)) as tar:
            return {m.name: tar.extractfile(m).read().decode("utf-8", "replace") for m in tar if m.isfile() and m.name.endswith(ends)}
    out = {}
    for folder, _, files in os.walk(os.path.join(guard.REPO, "src")):
        for f in files:
            if f.endswith(ends):
                with open(os.path.join(folder, f), encoding="utf-8", errors="replace", newline="") as fh:
                    out[os.path.join(folder, f)] = fh.read()
    return out


def fresh(tip):
    there = functools.lru_cache(None)(lambda: sources(tip))  # read when the first name is asked for
    return Classes(lambda word: {f: t for f, t in there().items() if word in t})


@functools.lru_cache(8)
def classes(commit):
    return fresh(commit)


class Owners(frozenset):
    """The names of the own class, for tidy(), and the versions in which a name has to mean the same."""
    versions = ()

    def leaves_out(self, qualifier, rest):
        """May `qualifier::` go, in front of the tokens `rest`?"""
        word = str(rest[0]) if rest else ""
        called = rest[1:2] == ["("]
        if not re.match(r"[A-Za-z_]\w*$", word):
            return qualifier in self
        try:
            if qualifier in self:
                return not (called and any(c.dispatched(str(qualifier), word) for c in self.versions))
            return bool(self.versions) and len(self) == 1 and all(c.one_function(next(iter(self)), str(qualifier), word) for c in self.versions)
        except (ValueError, IndexError):
            return False


def owners(names, *tips):
    out = Owners(str(n) for n in names)
    out.versions = tuple(classes((guard.git("rev-parse", t + "^{commit}") or t).strip()) if t else fresh(None) for t in tips)
    return out
