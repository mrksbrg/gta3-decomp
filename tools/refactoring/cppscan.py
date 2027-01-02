"""Small lexical helpers for re3's C++: no parsing, no compiler, Python 3.7+.

They look at the text of a file, so they also see the code that the harness build
compiles out (the inactive #if branches), which a compiler-based tool would not.
"""

import collections
import re

NOISE_RE = re.compile(r"""
      (?P<str>"(?:[^"\\\n]|\\.)*"|'(?:[^'\\\n]|\\.)*')
    | (?P<com>/\*.*?\*/|//[^\n]*)
    """, re.VERBOSE | re.DOTALL)

TOKEN_RE = re.compile(r"""
      (?P<str>"(?:[^"\\\n]|\\.)*")
    | (?P<chr>'(?:[^'\\\n]|\\.)*')
    | (?P<id>[A-Za-z_]\w*)
    | (?P<num>0[xX][0-9a-fA-F]+[uUlL]*
        |(?:\d+\.\d*|\.\d+|\d+)(?:[eE][+-]?\d+)?[fFuUlL]*)
    | (?P<op><<=|>>=|->\*?|\+\+|--|<<|>>|<=|>=|==|!=|&&|\|\||[-+*/%&|^]=|::|[-+*/%&|^~!<>=?:;,.(){}\[\]\#\\])
    """, re.VERBOSE)

# Operators no founding recipe may remove. '*', '&' and '-' are left out: they are also
# pointer syntax or signs, and '>>' also closes templates.
ARITHMETIC = {"+", "/", "%", "<<", "|", "^", "~", "+=", "-=", "*=", "/=", "%=", "&=", "|=", "^=", "<<=", ">>=",
              "++", "--"}

NOT_FUNCTIONS = {"if", "for", "while", "switch", "return", "do", "else", "sizeof", "catch", "defined"}


def blank(text, keep_strings=False):
    """The text with comments (and strings) replaced by spaces; offsets and lines stay."""
    def repl(m):
        if m.group("str") and keep_strings:
            return m.group(0)
        return re.sub(r"[^\n]", " ", m.group(0))
    return NOISE_RE.sub(repl, text)


CONST_FIRST = True  # may the checks read `T const &` as `const T &`? The owner allowed it on 30 December 2026
EAST = re.compile(r"(?P<before>(?:^|[(,;{}<>:]|\b(?:static|inline|virtual|extern|friend)\b)[ \t\r]*)(?P<type>(?:unsigned[ \t]+)?[A-Za-z_]\w*(?:::[A-Za-z_]\w*)*)(?P<gap>[ \t]+)const(?P<ref>[ \t]*&)(?!&)", re.M)
NO_TYPE = {"const", "operator", "return", "else", "case", "new", "delete", "sizeof", "throw", "goto", "volatile", "typename", "struct", "class", "enum", "static", "inline", "virtual", "extern", "friend"}


def const_first(text):
    """The text with `const T &` for every `T const &`, the same type in C++. The length and all lines stay. Only where the type begins
    right behind a bracket, a comma, a new line or a word such as `static`: `T *const &` and `const T const &` stay as they are."""
    if not CONST_FIRST or not re.search(r"\w[ \t]+const[ \t]*&(?!&)", text):
        return text
    seen, out, last = blank(text), [], 0
    for m in EAST.finditer(seen):
        if m.group("type").split()[-1] in NO_TYPE or text[m.start():m.end()] != m.group():
            continue
        if m.group("before").strip() == "" and re.search(r"[\w*&]\s*$", seen[:m.start("type")]):
            continue  # the line before is not done
        out += [text[last:m.start("type")], "const", m.group("gap"), m.group("type"), m.group("ref")]
        last = m.end()
    return "".join(out) + text[last:]


Function = collections.namedtuple("Function", "name start end text")


def alternatives(lines, endif):
    """The first line of an #if block that ends at `endif` and gives a function two headers."""
    depth = 0
    for n in range(endif, -1, -1):
        word = re.match(r"#\s*(endif|if)|", lines[n]).group(1)
        depth += {"endif": 1, "if": -1}.get(word, 0)
        if not depth:
            return n
    return endif + 1


def macros_aside(lines):
    """The lines, those that go on from a # line with a backslash one tab further in"""
    out, goes_on = [], False
    for line in lines:
        out.append("\t" + line if goes_on and line[:1] in "{}" and line.strip() else line)
        goes_on = (goes_on or line.lstrip().startswith("#")) and line.rstrip().endswith("\\")
    return out


def functions(text):
    """The function definitions in a file, by re3's layout: the closing brace of a
    function is in column 0, or it stands behind that of its last block (a line with a tab and `}}`). Lines are 1-based, start is the line of the header.
    Functions with a body of several lines inside a class or a namespace count as well, as CGeneral::LimitAngle: there the
    closing brace is one tab further in for each of them. Their text is that of the file, tabs included. A line of a macro
    that goes on, as `} while(0)`, begins and ends nothing."""
    lines, raw = macros_aside(blank(text).split("\n")), text.split("\n")
    inner = [l for l in lines if l.strip() and not l.startswith("#")]
    if inner and all(l.startswith("\t") for l in inner):  # the text of such a function by itself
        tabs = min(len(l) - len(l.lstrip("\t")) for l in inner)
        return functions_in([l if l.startswith("#") else l[tabs:] for l in lines], raw)
    return functions_in(lines, raw)


SCOPE = re.compile(r"(?:template\s*<[^<>{}()]*>\s*)?(?:(?:inline\s+)?namespace\b\s*(\w*)|(?:class|struct)\s+(?:alignas\s*\([^()]*\)\s*)?(\w+)(?:\s+final)?(?:\s*:(?!:)[^{}();]*)?|extern\s+\"[^\"]*\")\s*\{?\s*$")
ACCESS = re.compile(r"(?:public|private|protected)\s*:$")


BARE_HEAD = re.compile(r"(?:\w+\s*::\s*)*\w+\s*\(")
ONLY_TYPE = re.compile(r"(?!(?:else|do|public|private|protected)\b)[A-Za-z_][\w:<>, \t]*[\w>][ \t*&]*$")


def header_above(lines, i):
    """The number, from 1, of the line in column 0 where a header over several lines begins whose last line, further in, ends with its `{`; or 0"""
    line = lines[i].rstrip()
    if line[:1] not in (" ", "\t") or not re.search(r"\)(?:\s*const)?\s*\{$", line):
        return 0
    first = i - 1
    while first >= 0 and lines[first][:1] in (" ", "\t") and lines[first].strip():
        first -= 1
    if first < 0 or not re.match(r"[A-Za-z_]", lines[first]) or any(re.search(r"[;{}]", l) for l in lines[first:i]):
        return 0
    above, whole = "".join(lines[first:i]), "".join(lines[first:i + 1])
    return first + 1 if above.count("(") > above.count(")") and whole.count("(") == whole.count(")") else 0


def functions_in(lines, raw):
    out = []
    i = 0
    while i < len(lines):
        line = lines[i].rstrip()
        opens = line == "{" or (line.endswith("{") and line[:1] not in (" ", "\t", "}", "#", "") and "(" in line)
        begun = 0 if opens else header_above(lines, i)
        if not opens and not begun:
            i += 1
            continue
        first = i
        if begun:
            first = begun - 1
        elif line == "{":
            while first > 0:
                prev = lines[first - 1].rstrip()
                if first == i and prev.startswith("#endif"):
                    first = alternatives(lines, first - 1)
                    break
                if not prev or prev[0] in "#}" or prev.endswith((";", "}")) or ACCESS.match(prev):
                    break
                first -= 1
        elif first and BARE_HEAD.match(line) and ONLY_TYPE.match(lines[first - 1].rstrip()):
            first -= 1  # `CVector` and then `LocalPosForWalkAround(const WayAroundObject &way) {`
        header = " ".join(l.strip() for l in lines[first:i + 1] if not l.startswith("#"))
        end = i
        while end < len(lines) - 1 and not (end > i and (lines[end].startswith("}") or lines[end].rstrip() == "\t}}")):
            end += 1
        m = re.search(r"((?:\w+\s*::\s*)*(?:~?\w+|operator\s*[^\s\w(]+|operator\s*\(\s*\)))\s*\(", header)
        if lines[first].startswith("#") and re.match(r"(class|struct)\b", header):
            m = None  # a class with two alternative headers
        if m and not re.match(r"(typedef|struct|class|enum|union|namespace)\b(?!.*\))", header) \
                and re.split(r"\s*::\s*", m.group(1))[-1] not in NOT_FUNCTIONS and "=" not in header[:m.start()]:
            name = re.sub(r"\s+", "", m.group(1))
            out.append(Function(name, first + 1, end + 1, "\n".join(raw[first:end + 1])))
        else:
            out += inside(header, lines, raw, i + 1, end)
        i = end + 1
    return out


def inside(header, lines, raw, first, end):
    """The functions between the braces of a class, a struct or a namespace that `header` begins: lines first..end - 1"""
    m = SCOPE.match(header.strip())
    if not m or not all(l.startswith(("\t", "#")) or not l.strip() or ACCESS.match(l.strip()) for l in lines[first:end]):
        return []  # another layout
    found = functions_in([l if l.startswith("#") else l[1:] if l.startswith("\t") else l.lstrip() for l in lines[first:end]], raw[first:end])
    name = m.group(1) or m.group(2)
    return [f._replace(name="%s::%s" % (name, f.name) if name else f.name, start=f.start + first, end=f.end + first) for f in found]


def turned(condition):
    """The X of `if !(X)`, if the brackets hold all of it, or \"\""""
    m = re.match(r"if ! ?\((.+)\)$", condition)
    depth = 0
    for c in m.group(1) if m else "":
        depth += (c == "(") - (c == ")")
        if depth < 0:
            return ""
    return m.group(1).strip() if m and not depth else ""


def second_half(condition):
    """`elif Y after ifdef X` for the #elif of `#ifdef X` / `#elif Y`, and for `#if !defined X && Y`, which says the same; so with `#if A` for any A
    and `#if !(A) && Y`, all of A in the brackets. A and Y stay word for word; with an `||` or `?` outside of its brackets the second one says
    something else. \"\" for any other condition, as one behind two #elif."""
    m = re.match(r"elif (?P<rest>(?:(?! after ).)+) after (?P<first>(?:ifdef|if) .+)$", condition)
    if m:
        first = plainly(m.group("first"))
        return "elif %s after %s" % (m.group("rest"), first) if re.match(r"(?:ifdef \w+|if (?!.* after ).+)$", first) else ""
    m = re.match(r"if ! ?defined(?: (?P<a>[A-Za-z_]\w*)| ?\( ?(?P<b>[A-Za-z_]\w*) ?\)) ?&& ?(?P<rest>.+)$", condition)
    first, rest = ("ifdef " + (m.group("a") or m.group("b")), m.group("rest")) if m else in_brackets(condition)
    depth = 0
    for c in rest:
        depth += (c == "(") - (c == ")")
        if depth < 0 or not depth and c in "|?,":
            return ""
    return "elif %s after %s" % (rest, first) if rest.strip() and not depth else ""


def in_brackets(condition):
    """(`if A` in its plain way of writing, Y) of `if !(A) && Y`, else two empty texts"""
    m = re.match(r"if ! ?\(", condition)
    depth = 1
    for n in range(m.end(), len(condition)) if m else ():
        depth += (condition[n] == "(") - (condition[n] == ")")
        if not depth:
            behind = re.match(r" ?&& ?(.+)$", condition[n + 1:])
            first = plainly("if " + condition[m.end():n].strip())
            return (first, behind.group(1)) if behind and re.match(r"(?:ifdef \w+|if (?!.* after ).+)$", first) else ("", "")
    return "", ""


def plainly(condition):
    """One switch that is or is not defined, in one way of writing: the #else of `#ifdef X` is `#ifndef X`, and
    `#if defined(X)` is `#ifdef X`. `#if !(X)`, with all of it in the brackets, is the #else of `#if X`. Any other condition as it is."""
    elses, rest = 0, condition
    while rest.startswith("else of "):
        elses, rest = elses + 1, rest[len("else of "):]
    if not elses and second_half(rest):
        return second_half(rest)
    inner = turned(rest)
    if inner:
        return plainly("else of " * (1 - elses % 2) + "if " + inner)
    m = re.match(r"(ifdef|ifndef|if (?P<no>! ?)?defined)(?P<open> ?\( ?| )(?P<name>[A-Za-z_]\w*)(?P<close> ?\))?$", rest)
    if not m or (m.group(1) in ("ifdef", "ifndef") or "(" not in m.group("open")) != (m.group("close") is None) \
            or m.group(1) in ("ifdef", "ifndef") and "(" in m.group("open"):
        return condition
    off = (m.group(1) == "ifndef" or bool(m.group("no"))) != bool(elses % 2)
    return ("ifndef " if off else "ifdef ") + m.group("name")


def branch(conditions):
    """The same for a branch: the directives from its #if to the one that begins it, without the #."""
    one = plainly("else of " + conditions[0]) if conditions[1:] == ["else"] else plainly(conditions[0])
    if len(conditions) == 2 and conditions[1].startswith("elif"):
        one = second_half("elif %s after %s" % (conditions[1][len("elif"):].strip(), conditions[0]))
    if one.startswith("elif "):
        rest, _, first = one[len("elif "):].partition(" after ")
        return "%s / elif %s" % (first, rest)
    if conditions[1:] in ([], ["else"]):
        return one[len("else of "):] + " / else" if one.startswith("else of ") else one
    return " / ".join(conditions)


def tokens_by_condition(text):
    """Yields (context, kind, token). context is the tuple of enclosing #if conditions
    (an #else is recorded as 'else of <condition>')."""
    stack = []
    text = blank(text.replace("\r\n", "\n"), keep_strings=True)
    text = re.sub(r"\\\n", "  ", text)
    for line in text.split("\n"):
        m = re.match(r"\s*#\s*(\w+)\s*(.*?)\s*$", line)
        if m:
            word, rest = m.group(1), re.sub(r"\s+", " ", m.group(2))
            if word in ("if", "ifdef", "ifndef"):
                stack.append("%s %s" % (word, rest))
            elif word == "elif" and stack:
                stack[-1] = "elif %s after %s" % (rest, stack[-1])
            elif word == "else" and stack:
                stack[-1] = "else of " + stack[-1]
            elif word == "endif" and stack:
                stack.pop()
            yield tuple(stack), "directive", ("#%s %s" % (word, rest)).strip()
            if word != "define":
                continue
            line = rest
        for t in TOKEN_RE.finditer(line):
            yield tuple(stack), t.lastgroup, t.group(0)


def number(tok):
    """A number's value and kind: 1.0f and 1.0 differ (float and double), 0x10 and 16 do not."""
    low = tok.lower()
    if low.startswith("0x"):
        return "%d%s" % (int(low.rstrip("ul"), 16), "u" if "u" in low else "")
    if "." in low or "e" in low:
        body = low.rstrip("fl")
        return "%r%s" % (float(body), "f" if low.endswith("f") else "")
    body = low.rstrip("ul")
    value = int(body, 8) if len(body) > 1 and body[0] == "0" and body.isdigit() and not re.search("[89]", body) else body
    return "%s%s" % (value, "u" if "u" in low else "")


def changed_functions(before, after):
    """Names of functions that differ between two versions of a file, and whether
    anything outside the functions differs."""
    def group(fs):
        g = collections.defaultdict(list)
        for f in fs:
            g[f.name].append(re.sub(r"\s+", " ", blank(f.text, True)).strip())
        return g

    def outside(text, fs):
        lines = blank(text, True).split("\n")
        for f in fs:
            lines[f.start - 1:f.end] = [""] * (f.end - f.start + 1)
        return re.sub(r"\s+", " ", " ".join(lines)).strip()

    before, after = before.replace("\r\n", "\n"), after.replace("\r\n", "\n")
    fb, fa = functions(before), functions(after)
    gb, ga = group(fb), group(fa)
    names = [n for n in list(gb) + [n for n in ga if n not in gb] if gb.get(n) != ga.get(n)]
    return names, outside(before, fb) != outside(after, fa)
