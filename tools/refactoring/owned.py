"""Does a name that a file calls mean the static function of that file, and nothing else?

The tools find functions by name. Two .cpp files may each have a static function of the same name with other
parameters: `AddSparks(CColPoint *point, int32 count)` in one, `AddSparks(CColPoint &point)` in another. A call is then
judged by the function of its own file alone, if nothing else that the compiler looks at has the name.

The rule is stricter than C++. It says no if the file
  - has another function, declaration, variable or macro of that name, also in a branch that is not compiled,
  - calls it above its body,
  - uses the name in any other way than in a plain call: as a variable, a parameter, a pointer to a function, a member
    (`x.f()`, `C::f()`), or behind `*`, `&` or `>`, where it may be a declaration,
  - uses namespaces, or includes something that is no header,
or if any header of src/ or of vendor/librw has the word anywhere, whether the file includes it or not. So no class whose
member function calls it can have a member of that name, nor can a class that it is derived from.
"""

import collections
import functools
import glob
import os
import re

import cppscan
import machine

LIBRARY = os.path.join("vendor", "librw")  # a submodule, so it is read from this copy and not from a commit
BEFORE_A_CALL = {"return", "else", "do"}


@functools.lru_cache(1)
def library_words():
    """The names in the headers of librw, or None if they are not here."""
    files = glob.glob(os.path.join(machine.REPO, LIBRARY, "**", "*.h"), recursive=True)
    out = set()
    for path in files:
        with open(path, encoding="latin-1") as f:
            out |= words(f.read())
    return frozenset(out) if files else None


def words(text):
    return set(re.findall(r"[A-Za-z_]\w*", cppscan.blank(text)))


def header_words(texts):
    """The names in the headers among {file: text} and in librw's; None if they cannot be known."""
    headers, library = [t for f, t in texts.items() if not f.endswith(".cpp")], library_words()
    return None if library is None or not headers else frozenset(library.union(*map(words, headers)))


def body(name, text, headers):
    """The static function (cppscan.Function) that `name` means in every place of this .cpp file, or None.
    `headers`: see header_words()."""
    if headers is None or name in headers:
        return None
    text = text.replace("\r\n", "\n")
    lines = cppscan.blank(text, keep_strings=True).split("\n")
    if any(re.match(r'\s*#\s*include\b(?!\s*(?:<[\w/.+-]+>|"[^"]+\.(?:h|hpp)"))', l) for l in lines):
        return None
    lines = cppscan.blank(text).split("\n")
    if re.search(r"\b(?:namespace|using)\b", "\n".join(lines)):
        return None
    functions = cppscan.functions(text)
    mine = [g for g in functions if g.name == name]
    if len(mine) != 1 or not re.match(r"\s*static\b", cppscan.blank(mine[0].text)):
        return None
    mine, seen = mine[0], collections.Counter()
    inside = {n: g for g in functions for n in range(g.start, g.end + 1)}
    before = ""
    tokens = [(n, m.group(0)) for n, l in enumerate(lines, 1) for m in cppscan.TOKEN_RE.finditer(l)]
    for i, (n, t) in enumerate(tokens):
        if t == name:
            g = inside.get(n)
            seen[g is mine] += 1
            if g is mine and seen[True] == 1:
                pass  # its own header
            elif g is None or n < mine.start or tokens[i + 1:i + 2] == [] or tokens[i + 1][1] != "(" \
                    or before in (".", "->", "::", "*", "&", ">", "~") or re.match(r"[A-Za-z_]", before) and before not in BEFORE_A_CALL:
                return None
        before = t
    return mine
