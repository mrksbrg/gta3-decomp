"""May a step put its new helper into a class?

    python tools/refactoring/members.py [COMMIT]     # the working tree, or a commit

Recipe E, point 2: a helper that needs a private member, or a macro that calls a member, may be a
new member function. The class's header then changes by one line, its declaration. That line cannot
change what any other file compiles to if

  - it is one plain declaration inside the class: not virtual, no default argument, no macro or #if
    in it. So size, layout and the table of virtual functions stay;
  - it needs the class (a private or protected member, also a protected one of a base class), or it is a whole case of a big switch (Recipe C, cases.py);
  - the name occurs nowhere else under src/, in any case and under any #if, nor in vendor/. So no
    call can mean another function than before, and it hides or overrides nothing in the class, its
    base classes and the classes derived from it;
  - it is defined in a .cpp file of the same step, under the #if conditions of the function it
    came from, and only called there. Code that stands under an #if inside that function may move
    with it: then the declaration, the definition and every call stand under exactly the same #if,
    and the header changes by three lines, `#if...`, the declaration and `#endif`.

The other checks then look at the .cpp files alone, where it is a new helper like any other.

With Recipe V the helper takes a small struct that stands in the .cpp file, and the header needs its name: one line more,
`struct Name;`, in front of the class (the owner, 30 December 2026). That line only says that there is such a struct, if

  - it stands outside of all brackets and under no #if but the header's own guard;
  - the step brings the struct: the name was nowhere in src/ or vendor/, and it is defined once, in the .cpp file of the helper;
  - the header says the name once more only, as `const Name &` among the parameters of the new function.
"""
import collections
import difflib
import os
import re
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import cppscan  # noqa: E402
import guard  # noqa: E402
import splits  # noqa: E402

Member = collections.namedtuple("Member", "header line cls name")
DECLARATION = re.compile(r"[ \t]*((?:static[ \t]+)?(?:const[ \t]+)?(?:(?:struct|class|enum|unsigned)[ \t]+)?[A-Za-z_][\w:]*[ \t*&]+)(\w+)[ \t]*(\([^(){};=]*\))[ \t]*(const)?[ \t]*;[ \t]*$")
NO_TYPE = r"[ \t]*(virtual|friend|explicit|inline|operator|typedef|using|return|extern|template|delete|new|else|goto)\b"
CLASS = re.compile(r"(?:^|[;{}>:])\s*(class|struct|union)\s+(\w+)[^;{}()=]*$")


class Refused(Exception):
    pass


def enclosing_class(text, line):
    """((kind, name), the line of its `{`) of the class whose body this line is directly in, or None."""
    code, stack, seen = cppscan.blank(text, True), [], 0
    at = sum(len(l) + 1 for l in code.split("\n")[:line - 1])
    flat = re.sub(r"(?m)^[ \t]*#.*$", lambda m: " " * len(m.group(0)), code)
    for m in re.finditer(r"[{}]", flat[:at]):
        if m.group(0) == "{":
            head = CLASS.search(flat[seen:m.start()]) or CLASS.search(";" + flat[max(seen, 0):m.start()])
            stack.append(((head.group(1), head.group(2)) if head else None, flat.count("\n", 0, m.start()) + 1))
        elif stack:
            stack.pop()
        seen = m.start() + 1
    return stack[-1] if stack and stack[-1][0] else None


def sections(text, cls, opened):
    """[(line, text, "public" / "private" / "protected")] of the lines directly in the class's body"""
    lines, out, depth = cppscan.blank(text, True).split("\n"), [], 0
    access = "private" if cls[0] == "class" else "public"
    for n in range(opened, len(lines) + 1):
        l = lines[n - 1]
        if n == opened:
            l = l[l.index("{"):]
        m = re.match(r"\s*(public|private|protected)\s*:", l)
        if m and depth == 1:
            access, l = m.group(1), l[m.end():]
        if depth == 1 and n > opened:
            out.append((n, l, access))
        depth += l.count("{") - l.count("}")
        if n >= opened and depth <= 0:
            break
    return out


def added_lines(before, after):
    """([line numbers] that `after` has more, whether that is all that changed)"""
    a, b = before.split("\n"), after.split("\n")
    more, only = [], True
    for tag, i1, i2, j1, j2 in difflib.SequenceMatcher(None, a, b, autojunk=False).get_opcodes():
        if tag != "equal":
            more += range(j1 + 1, j2 + 1)
            only = only and tag == "insert"
    return more, only


def declared(before, after):
    """[(line, name)] of the member functions that a header declares anew"""
    code, had = cppscan.blank(after).split("\n"), set(re.findall(r"\w+", cppscan.blank(before)))
    out = []
    for n in added_lines(before, after)[0]:
        m = DECLARATION.match(code[n - 1])
        if m and not re.match(NO_TYPE, code[n - 1]) and m.group(2) not in had and enclosing_class(after, n):
            out.append((n, m.group(2)))
        elif re.search(r"\bvirtual\b", code[n - 1]):
            out.append((n, "virtual"))
    return out


def named_in(l):
    """The names that a line of a class declares, and those of the functions it calls there."""
    return re.findall(r"([A-Za-z_]\w*)\s*(?=[;,\[(=:])", l)


def hidden_values(text, inside):
    """The names of the enums that stand in a private or protected section of the class, and of their values: `case CFG_FLAGS:` needs
    the class as much as a private variable does. The values of an `enum class` are only seen through its name."""
    code, access, out = cppscan.blank(text, True), {n: a for n, _, a in inside}, set()
    for m in re.finditer(r"\benum\b\s*(class\b|struct\b)?\s*(\w+)?\s*(?::[^{};]*)?\{([^{}]*)\}", code):
        if access.get(code.count("\n", 0, m.start()) + 1, "public") != "public":
            out |= {m.group(2)} - {None}
            if not m.group(1):
                out |= set(re.findall(r"(?:^|,)\s*([A-Za-z_]\w*)", re.sub(r"(?m)^[ \t]*#.*$", "", m.group(3))))
    return out


def protected_above(text, name, find, tip=None, depth=0):
    """The names of the protected members of all base classes of the class `name`, which this text defines: a member function
    may use them, any other function not. Private ones of a base class count for nobody."""
    code, out = cppscan.blank(text, True), set()
    head = re.search(r"(?m)^[ \t]*(?:class|struct)[ \t]+%s\b[^;{}]*?:([^;{}]*)\{" % re.escape(name), code)
    for base in re.findall(r"[\w:]+(?=\s*(?:,|$))", head.group(1).strip()) if head and depth < 9 else []:
        there = []
        for f, t in find(base, tip).items():
            t = t.replace("\r\n", "\n")
            there += [(t, m) for m in re.finditer(r"(?m)^[ \t]*(class|struct)[ \t]+%s\b[^;{}()]*\{" % re.escape(base), cppscan.blank(t, True)) if f.endswith(".h")]
        if len(there) != 1:
            continue  # none, or it is not clear which one it is
        t, m = there[0]
        opened = t.count("\n", 0, m.end() - 1) + 1
        out |= {w for _, l, access in sections(t, (m.group(1), base), opened) if access == "protected" for w in named_in(l)}
        out |= protected_above(t, base, find, tip, depth + 1)
    return out


def needs_the_class(body, cls, inside, macros, above=()):
    """Does the helper use a private or protected member, or a macro that names a member? `above`: protected_above()"""
    words = set(re.findall(r"[A-Za-z_]\w*", cppscan.blank(body)))
    names = {True: set(), False: set()}
    for _, l, access in inside:
        for w in named_in(l):
            names[access != "public"].add(w)
    names[True] |= set(above)
    if words & names[True]:
        return True
    members = names[True] | names[False]
    done, todo = set(), {w for w in words if w in macros}
    while todo:  # a macro may use another one
        w = todo.pop()
        done.add(w)
        if macros[w] & members:
            return True
        todo |= {x for x in macros[w] if x in macros} - done
    return False


def all_macros(texts):
    """{name: the words in any of its definitions}"""
    out = collections.defaultdict(set)
    for t in texts:
        for m in re.finditer(r"(?m)^[ \t]*#[ \t]*define[ \t]+(\w+)((?:\([^)\n]*\))?(?:[^\n]*\\\n)*[^\n]*)", cppscan.blank(t.replace("\r\n", "\n"))):
            out[m.group(1)] |= set(re.findall(r"[A-Za-z_]\w*", m.group(2)))
    return out


def added_here(lines, original):
    """line number -> is this line a function's declaration that `original`, the header before the campaign, has not?
    Without that text nothing is known to be added."""
    if not original:
        return lambda n: False
    there = {l.strip() for l in original.replace("\r\n", "\n").split("\n")}
    return lambda n: 0 < n <= len(lines) and lines[n - 1].strip() not in there and bool(DECLARATION.match(cppscan.blank(lines[n - 1])))


IF, ENDIF = re.compile(r"[ \t]*#[ \t]*if(def|ndef)?\b.*[^\\]$"), re.compile(r"[ \t]*#[ \t]*endif\b")


def alone_in_if(lines, line):
    """Does this line stand alone between an #if and its #endif?"""
    return 1 < line < len(lines) and bool(IF.match(lines[line - 2]) and ENDIF.match(lines[line]))


def with_their_ifs(lines, added):
    """line number -> is this line one for which `added` holds, or the #if or #endif around nothing but such lines?"""
    around = set()
    for n in range(1, len(lines) + 1):
        if IF.match(lines[n - 1]):
            end = n + 1
            while added(end):
                end += 1
            if end > n + 1 and end <= len(lines) and ENDIF.match(lines[end - 1]):
                around |= {n, end}
    return lambda n: n in around or added(n)


FORWARD = re.compile(r"struct[ \t]+([A-Za-z_]\w*)[ \t]*;[ \t]*$")


def beside_its_class(text, code, line, struct):
    """Does the class whose new function takes the struct begin below this line, under exactly the same #ifs and in the same half of each? As in
    Frontend.h, where CMenuManager stands in the #else of `#ifdef PS2_MENU`: who sees the class sees the line, too."""
    import enums
    uses = [n for n, l in enumerate(code, 1) if n != line and re.search(r"\b%s\b" % struct, l)]
    heads = [n for n, l in enumerate(code, 1) if re.match(r"(?:class|struct)\s+\w+\s*(?::[^;{]*)?\{?\s*$", l)]
    begins = max([n for n in heads if uses and n < uses[0]], default=0)
    if len(uses) != 1 or begins <= line:
        return False
    flat = ["" if l.lstrip().startswith("#") else l for l in code]
    inside = "\n".join(flat[begins - 1:uses[0] - 1])
    if inside.count("{") - inside.count("}") != 1:
        return False
    here = enums.around(text, line)
    return here == enums.around(text, begins) and not any("elif" in c for c in here)


def without_forward(h, before, after, texts, find, vendor, tip):
    """(`after` without its new line `struct Name;`, the number of that line, how many lines have gone) or (after, 0, 0). Raises Refused."""
    name, lines, code = os.path.basename(h), after.split("\n"), cppscan.blank(after, True).split("\n")
    had = before.split("\n")
    new = [n for n in added_lines(before, after)[0] if FORWARD.match(code[n - 1]) and lines[n - 1] not in had]
    if not new:
        return after, 0, 0
    if len(new) > 1:
        raise Refused("%s may declare one new struct, not %d" % (name, len(new)))
    line = new[0]
    struct = FORWARD.match(code[line - 1]).group(1)
    where = "%s:%d: `struct %s;`" % (name, line, struct)
    if FORWARD.match(lines[line - 1]) is None or line > 1 and lines[line - 2].rstrip().endswith("\\"):
        raise Refused(where + " has to stand alone in its line, and in no macro")
    open_ = []  # the #if lines around it
    for l in code[:line - 1]:
        m = re.match(r"\s*#\s*(if|ifdef|ifndef|endif)\b", l)
        if m:
            open_ = open_[:-1] if m.group(1) == "endif" else open_ + [l]
    guards = [l for l in code if re.match(r"\s*#\s*(if|ifdef|ifndef)\b", l)][:1]
    guard_of = re.match(r"\s*#\s*ifndef\s+(\w+)\s*$", guards[0]) if guards else None
    if open_ and not (len(open_) == 1 and open_[0] is guards[0] and guard_of and re.search(r"(?m)^\s*#\s*define\s+%s\s*$" % guard_of.group(1), "\n".join(code))) \
            and not beside_its_class(after, code, line, struct):
        raise Refused(where + " stands under an #if")
    flat = "\n".join("" if l.lstrip().startswith("#") else l for l in code[:line - 1])
    if flat.count("{") != flat.count("}") or flat.rstrip()[-1:] not in ("", ";", "}"):
        raise Refused(where + " has to stand outside of all brackets")
    if any(re.search(r"\b%s\b" % struct, b) for b, _ in texts.values()) or any(f not in texts and re.search(r"\b%s\b" % struct, t) for f, t in find(struct, tip).items()):
        raise Refused("%s: the name is in use already, take another one" % where)
    if struct in vendor((struct,)):
        raise Refused("%s: the name occurs in %s, take another one" % (where, vendor((struct,))[struct]))
    homes = [f for f, (_, a) in texts.items() for _ in re.finditer(r"\b(?:struct|class|union|enum)\s+%s\b(?=\s*[:{])" % struct, cppscan.blank(a))]
    if len(homes) != 1 or not homes[0].endswith(".cpp") or not re.search(r"\bstruct\s+%s\s*\{" % struct, cppscan.blank(texts[homes[0]][1])):
        raise Refused("%s: the struct has to be defined once, in the .cpp file of the step" % where)
    declared_ = [DECLARATION.match(l) for n, l in enumerate(code, 1) if n != line and re.search(r"\b%s\b" % struct, l)]
    given = declared_[0].group(3) if len(declared_) == 1 and declared_[0] else ""
    taken_as = re.findall(r"(?<=[(,])\s*const\s+%s\s*&\s*\w+\s*(?=[,)])" % struct, given)
    if not taken_as or len(re.findall(r"\b%s\b" % struct, given)) != len(taken_as):
        raise Refused("%s: the header may use it only as `const %s &` among the parameters of the new function" % (where, struct))
    if not re.search(r"\b%s::%s\b" % (r"\w+", declared_[0].group(2)), cppscan.blank(texts[homes[0]][1])):
        raise Refused("%s: the struct and the function have to stand in one .cpp file" % where)
    end = line + 1 if line < len(lines) and not lines[line].strip() else line  # with the empty line behind it, if the step brings that, too
    left = lines[:line - 1] + lines[end:]
    if sum(not l.strip() for l in left) < sum(not l.strip() for l in had):  # the empty line was there before
        end, left = line, lines[:line - 1] + lines[line:]
    return "\n".join(left), line, end - line + 1


def look(texts, find=splits.grep, vendor=splits.vendor_words, tip=None, source=None):
    """[Member] of a step. `texts`: {file: (before, after)}, `source`: header -> its text before the campaign.
    Raises Refused."""
    texts = {f: tuple((t or "").replace("\r\n", "\n") for t in pair) for f, pair in texts.items()}
    out = []
    for h, (before, after) in sorted(texts.items()):
        name = os.path.basename(h)
        if not h.endswith(".h") or not before or not after:
            continue
        after, forward, shorter = without_forward(h, before, after, texts, find, vendor, tip)
        new = declared(before, after)
        if not new:
            if forward:
                raise Refused("%s:%d: a struct is declared, but no new member function" % (name, forward))
            continue
        if any(n == "virtual" for _, n in new):
            raise Refused("%s:%d: a new member function may not be virtual" % (name, new[0][0]))
        more, only = added_lines(before, after)
        line, fn = new[0]
        lines = after.split("\n")
        own_if = alone_in_if(lines, line) and lines[:line - 2] + lines[line + 1:] == before.split("\n")
        if len(new) != 1 or not own_if and (len(more) != 1 or not only):
            raise Refused("%s may change by the declaration of the one new member function and nothing else" % name)
        if line > 1 and lines[line - 2].rstrip().endswith("\\") or lines[line - 1].rstrip().endswith("\\"):
            raise Refused("%s:%d stands in a macro" % (name, line))
        cls, opened = enclosing_class(after, line)
        for f, t in sorted(find(fn, tip).items()):
            if f == h:
                count = len(re.findall(r"\b%s\b" % fn, t))
                if count != 1:
                    raise Refused("%s: the name %s occurs there already" % (name, fn))
            elif f not in texts and re.search(r"\b%s\b" % fn, t):
                raise Refused("the name %s occurs in %s, too: a call could mean another function than before, take another name" % (fn, f))
        if any(re.search(r"\b%s\b" % fn, b) for b, _ in texts.values()):
            raise Refused("the name %s was there before the step: take another name" % fn)
        if fn in vendor((fn,)):
            raise Refused("the name %s occurs in %s: take another name" % (fn, vendor((fn,))[fn]))
        full, homes = "%s::%s" % (cls[1], fn), []
        for f, (b, a) in texts.items():
            if f.endswith((".cpp", ".c")):
                homes += [(f, x, c) for x, c in splits.conditions(a) if x.name == full]
        if len(homes) != 1:
            raise Refused("%s has to be defined once, in a changed .cpp file" % full)
        home, mine, cond = homes[0]
        users, calls = [], []
        for f, (b, a) in texts.items():
            if f == h:
                continue
            code, at = cppscan.blank(a), splits.around(a)
            for x, c in splits.conditions(a):
                if x is mine or x.name == full:
                    continue
                if re.search(r"\b%s\s*\(" % fn, cppscan.blank(x.text)):
                    users.append((f, x, c))
            for m in re.finditer(r"\b%s\b" % fn, code):
                if not re.match(r"\s*\(", code[m.end():]):
                    raise Refused("%s: %s may only be called, its address is not to be taken" % (os.path.basename(f), fn))
                n = code.count("\n", 0, m.start()) + 1
                if f != home or not mine.start <= n <= mine.end:
                    calls.append(at[n])
        users = [u for u in users if any(u[1].name == x.name for x in splits.functions(texts[u[0]][0]))]
        if not users or any(f != home for f, _, _ in users):
            raise Refused("%s has to be called by a function of %s that was there before" % (full, os.path.basename(home)))
        if len({c for _, _, c in users}) != 1:
            raise Refused("%s has to stand under the same #if conditions as the function it came from, and these are not the same" % full)
        whole = users[0][2]
        inner = cond[len(whole):] if cond[:len(whole)] == whole else None  # the #ifs inside that function which the code stood under
        if inner is None or inner and any(c != cond for c in calls):
            raise Refused("%s has to stand under the same #if conditions as the function it came from, or under exactly those of all its calls" % full)
        inside, around = sections(after, cls, opened), splits.around(after)
        access = {n: a for n, _, a in inside}
        if line not in access:
            raise Refused("%s:%d is not directly in the class %s" % (name, line, cls[1]))
        functions = [(n, l, a) for n, l, a in inside if "(" in l and n != line]
        origins = [(n, a) for n, l, a in functions for _, u, _ in users if u.name.startswith(cls[1] + "::")
                   and re.search(r"~?\b%s\s*\(" % re.escape(u.name.split("::")[-1].lstrip("~")), l)]
        if not origins:
            raise Refused("%s is not called by a member function of %s: pass a pointer to a static function" % (full, cls[1]))
        if around[line] not in [around[n] + inner for n, _ in origins]:
            raise Refused("%s:%d is under other #if conditions than %s" % (name, line, "%s and its calls: give it exactly the same" % full if inner else "the function it came from"))
        if any(a == "private" for _, _, a in functions):
            if access[line] != "private":
                raise Refused("%s:%d: the class has private functions, so the helper is private" % (name, line))
        earlier = added_here(lines, source(h) or "") if source else lambda n: False  # helpers that stand there already
        earlier = with_their_ifs(lines, lambda n, was=earlier: n == line or was(n))
        if access[line] != "private" and not any(all(not lines[k - 1].strip() or earlier(k) for k in range(min(n, line) + 1, max(n, line))) for n, _ in origins):
            raise Refused("%s:%d: declare it next to the function it came from" % (name, line))
        if not needs_the_class(mine.text, cls, inside, all_macros([a for _, a in texts.values()]), protected_above(after, cls[1], find, tip) | hidden_values(after, inside)):
            import cases
            try:  # Recipe C: another file will have to see it
                if re.search(r"\b(static|const)\s*;|^\s*static\b|\)\s*const\b", lines[line - 1]):
                    raise cases.Refused("it is static or const")
                cases.look(*(texts[home] + (full,)))
            except cases.Refused as e:
                raise Refused("%s uses no private member and no macro that calls a member: make it a static function with a pointer parameter "
                              "(and it is no whole case of a switch, Recipe C: %s)" % (full, e))
        out.append(Member(h, line + (shorter if 0 < forward <= line else 0), cls[1], fn))
    if len(out) > 1:
        raise Refused("one new member function a step, not %d" % len(out))
    return out


SEEN = {}


def whole_family(texts, tip=None, **how):
    """Does the step give all functions of a family one struct (Recipe FF)? Then its heads in a header are no new member functions:
    familystruct.py has read every file with the struct written out, word for word, and has looked for other classes of the family."""
    import familystruct
    return familystruct.ON and not any(why for _, why, _ in familystruct.check(texts, tip, **how))


def of(files, base="HEAD", tip=None):
    """The new member functions of a step, [Member]. Raises Refused. A commit made before this rule, or a split, has none."""
    if not any(f.endswith(".h") for f in files) or tip and guard.git("cat-file", "-t", tip + ":tools/refactoring/members.py") is None:
        return []
    key = tuple(files), base, tip
    if tip is None or key not in SEEN:
        texts = {f: (guard.git("show", base + ":" + f) or "", splits.text_of(f, tip) or "") for f in files}
        try:
            import tested
            SEEN[key] = look(texts, tip=tip, source=lambda h: guard.git("show", tested.SOURCE + ":" + h))
        except Refused as e:
            SEEN[key] = [] if whole_family(texts, tip) else e
    if isinstance(SEEN[key], Refused):
        raise SEEN[key]
    return SEEN[key]


def misplaced(member, before, after, original, function):
    """Why the line may not go into the header of another lane, or None. `original`: the header before the campaign.
    The line stands directly after the declaration of the function it was taken from, or after the last one that the
    campaign has added there: then two lanes seldom change the same place."""
    name, lines = os.path.basename(member.header), after.replace("\r\n", "\n").split("\n")
    if "/*" in lines[member.line - 1] or "//" in lines[member.line - 1]:
        return "%s:%d: no comment in the header of another lane" % (name, member.line)
    if not function.startswith(member.cls + "::"):
        return "%s is no function of %s" % (function, member.cls)
    cls, opened = enclosing_class(after, member.line)
    inside = [(n, l, a) for n, l, a in sections(after, cls, opened) if n != member.line]
    if any(a == "private" and "(" in l for _, l, a in inside):
        return None  # then it is private, wherever the function stands that it was taken from
    added = with_their_ifs(lines, added_here(lines, original))
    after_it = member.line + (2 if ENDIF.match(lines[member.line]) else 1)
    ends = []
    for n, l, _ in inside:
        if re.search(r"~?\b%s\s*\(" % re.escape(function.split("::")[-1].lstrip("~")), l):
            while n + 1 != member.line and added(n + 1):
                n += 1
            ends.append(n + 1)
    if member.line not in ends or added(after_it):
        return "%s:%d: declare it directly after %s, or after the last function that was added there" % (name, member.line, function)
    return None


def foreign(header, files, function, original):
    """Why a step may not change this header of another lane, or None: only by the declaration of its one new member function."""
    try:
        found = [m for m in of(files) if m.header == header]
    except Refused as e:
        return str(e)
    if not found:
        return "%s changes by something else than the declaration of one new member function" % os.path.basename(header)
    return misplaced(found[0], *(guard.before_after(header) + (original, function)))


def without(files, base="HEAD", tip=None):
    """The files that are left to check: those whose only change is such a declaration are not. Raises Refused."""
    headers = {m.header for m in of(files, base, tip)}
    return [f for f in files if f not in headers]


def main():
    c = sys.argv[1] if len(sys.argv) > 1 else None
    files = (guard.git("diff", "--name-only", "--no-renames", c + "^", c, "--", "src") or "").split() if c else guard.changed_files()
    try:
        found = of(files, c + "^" if c else "HEAD", c)
    except Refused as e:
        print("REFUSED %s" % e)
        return 1
    print("\n".join("ok, %s::%s, %s:%d" % (m.cls, m.name, m.header, m.line) for m in found) or "no new member function")
    return 0


if __name__ == "__main__":
    sys.exit(main())
