#!/usr/bin/env python
"""Is a table with one function per command the same as the old switch?

    python tools/refactoring/commandtable.py [COMMIT]      # the working tree, or a commit

The check of Recipe J (playbook.md). step.py and every round ask it through own.py.

The old form: a member function whose body is one switch over its parameter, `return -1;` after it. The new form: a static
function for each case, a table { command, function }, a function that looks a command up and runs it, and the old member
function, which only calls that one. This tool never looks at how the step was made. It reads the new file, puts the cases
together again and compares them with the old switch, token by token:

  - for each way to choose the #if lines of the file, also ways that no build has;
  - the same commands, none of them twice, and for each command the same statements. `script->m_x` is the old `m_x` only if
    m_x is a member of the class and no variable of the old function; a member may not stand without `script->`;
  - a `break` that ends the case is the `return` behind the switch. A case that runs on into the next one is refused;
  - variables declared in front of the switch may be declared again in each function that uses them, if they get no value there;
  - what happens to an unknown command, the search through the table and every other function of the file are the same;
  - with two such functions in one file, each has a table of its own, with exactly the commands of its old switch, and hands it to
    one search for both: `return RunCommand(Handlers2, this, command);`, or has a search of its own. An
    #if that began in one switch and ended in the next may stand between the tables: where it is off, both are one again;
  - the names of the new functions are new to the file.

Whatever this tool cannot read, it refuses.
"""
import collections
import itertools
import os
import re
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import cppscan  # noqa: E402
import guard  # noqa: E402
import names  # noqa: E402
import trial  # noqa: E402

RECIPE = "J"
MOST = 12  # different #if conditions in one file: 2 to the power of it are looked at
FIRST = "script"
Table = collections.namedtuple("Table", "commands after default")  # command -> (tokens, number of its body); the tokens behind the switch


class Refused(Exception):
    pass


def split(code):
    """The tokens; -> and :: and == are one token each"""
    return re.findall(r"::|->|==|!=|<=|>=|&&|\|\||\+\+|--|<<|>>|[-+*/%&|^]=|\d[\w.]*|\w+|\"(?:\\.|[^\"\\])*\"|'(?:\\.|[^'\\])*'|[^\w\s]", code)


# ---------------------------------------------------------------------------
# the #if lines

def conditions(text):
    out = []
    for l in text.split("\n"):
        m = re.match(r"\s*#\s*(if|ifdef|ifndef|elif)\b\s*(.*)", l)
        if m:
            name = condition(m.group(1), m.group(2))[0]
            if name not in out:
                out.append(name)
    return out


def condition(kind, rest):
    rest = " ".join(split(re.sub(r"//.*|/\*.*?\*/", " ", rest)))
    if kind in ("ifdef", "ifndef"):
        return "defined " + rest, kind == "ifndef"
    m = re.match(r"(\w+) (<|<=) (\w+)$", rest)  # the contrary of the one with > or >=, so not a condition of its own
    return ("%s %s %s" % (m.group(1), ">=" if m.group(2) == "<" else ">", m.group(3)), True) if m else (rest, False)


def chosen(text, truth):
    """The text with only the lines that are left when the conditions have these values"""
    out, stack = [], []  # of each open #if: is this branch on, was one on before
    for l in text.split("\n"):
        m = re.match(r"\s*#\s*(ifdef|ifndef|if|elif|else|endif)\b\s*(.*)", l)
        if not m:
            if all(on for on, _ in stack):
                out.append(l)
            continue
        kind = m.group(1)
        if kind == "endif":
            stack.pop()
        elif kind == "else":
            stack[-1] = (not stack[-1][1], True)
        else:
            name, turned = condition(kind, m.group(2))
            on = truth[name] != turned
            if kind == "elif":
                stack[-1] = (on and not stack[-1][1], stack[-1][1] or on)
            else:
                stack.append((on, on))
    if stack:
        raise Refused("an #if without its end")
    return "\n".join(out)


# ---------------------------------------------------------------------------
# reading

def closing(t, at):
    """Where the bracket at `at` closes"""
    depth = 0
    for i in range(at, len(t)):
        depth += (t[i] in "({[") - (t[i] in ")}]")
        if not depth:
            return i
    raise Refused("a bracket without its end")


def parts(text, overloads=False):
    """({name of a function: its tokens}, [the tokens of everything else]). `overloads`: functions of one name are "F", "F #2", "F #3", in
    the order in which they stand; the caller compares their heads, and refuses other names than before"""
    text = cppscan.blank(text, True)
    lines, functions, rest, seen = text.split("\n"), {}, [], 0
    for f in cppscan.functions(text):
        name, n = f.name, 1
        while name in functions:
            if not overloads:
                raise Refused("%s is there twice" % f.name)
            n += 1
            name = "%s #%d" % (f.name, n)
        functions[name] = split("\n".join(lines[f.start - 1:f.end]))
        rest += split("\n".join(lines[seen:f.start - 1]))
        seen = f.end
    return functions, rest + split("\n".join(lines[seen:]))


def tied(text, name):
    """This function and those that an #if joins to it: one that begins in one function and ends in the next. They are one function on
    some build, so they can only change together."""
    text = text.replace("\r\n", "\n")
    blank, open_, links = cppscan.blank(text, True), [], []
    where = [(f.start, f.end, f.name) for f in cppscan.functions(text)]
    within = lambda n: next((f for a, b, f in where if a <= n <= b), None)  # noqa: E731
    for n, l in enumerate(blank.split("\n"), 1):
        if re.match(r"\s*#\s*if", l):
            open_.append(n)
        elif re.match(r"\s*#\s*endif", l) and open_:
            links.append({within(open_.pop()), within(n)})
    out = {name}
    for _ in links:
        out |= {f for pair in links if None not in pair and pair & out for f in pair}
    return out


def body_of(t):
    at = t.index("{")
    if closing(t, at) != len(t) - 1:
        raise Refused("something behind a function")
    return t[at + 1:-1]


def own_breaks(t):
    """The places of each `break` that leaves the switch, not a loop or a switch inside the case"""
    out, inside, i = [], [], 0
    while i < len(t):
        inside = [e for e in inside if e >= i]
        if t[i] in ("for", "while", "switch", "do"):
            at = i + 1 if t[i] == "do" else closing(t, i + 1) + 1
            if at < len(t) and t[at] == "{":
                inside.append(closing(t, at))
            elif t[i] != "while" or t[at] != ";":
                end = t.index(";", at)
                if "break" in t[at:end]:
                    raise Refused("a loop without brackets around a break")
        elif t[i] == "break" and not inside:
            out.append(i)
        i += 1
    return out


def leaves(t):
    """Does this block surely not run on? Its last statement is a return, a break or a block that ends so"""
    if not t:
        return False
    if t[-1] == "}":
        at = next(i for i in range(len(t)) if t[i] == "{" and closing(t, i) == len(t) - 1)
        return (at == 0 or t[at - 1] in (";", "}")) and leaves(t[at + 1:-1])
    if t[-1] != ";":
        return False
    before = max([i for i in range(len(t) - 1) if t[i] in (";", "{", "}")] + [-1]) + 1
    return t[before] in ("return", "break")


def without_block(t):
    return t[1:-1] if t and t[0] == "{" and closing(t, 0) == len(t) - 1 else t


def read_switch(t, parameter):
    """The old form of a function: (its Table, {variable in front of the switch: its declaration})"""
    body, before = body_of(t), {}
    while body[:1] and body[0] != "switch":
        end = body.index(";")
        d = body[:end + 1]
        if not (len(d) >= 3 and re.match(r"[A-Za-z_]\w*$", d[0]) and "=" not in d and "(" not in d and "," not in d) or d[0] in ("return", "static"):
            raise Refused("something else than a plain variable in front of the switch: " + " ".join(d[:12]))
        before[next(w for w in d[1:] if re.match(r"[A-Za-z_]", w))] = d
        body = body[end + 1:]
    if body[:5] != ["switch", "(", parameter, ")", "{"]:
        raise Refused("no switch over " + parameter)
    end = closing(body, 4)
    after, inside = body[end + 1:], body[5:end]
    if len(after) < 2 or after[0] != "return" or after.index(";") != len(after) - 1 or len(after) > 4:
        raise Refused("not only a return behind the switch")
    groups, i, depth = [], 0, 0
    while i < len(inside):
        if depth == 0 and inside[i] in ("case", "default"):
            to = inside.index(":", i)
            if not groups or groups[-1][1]:
                groups.append(([], []))
            groups[-1][0].append(" ".join(inside[i + 1:to]) if inside[i] == "case" else None)
            i = to + 1
            continue
        if not groups:
            raise Refused("something in front of the first case")
        depth += (inside[i] in "({[") - (inside[i] in ")}]")
        if inside[i] == "case" and "switch" not in groups[-1][1]:
            raise Refused("a case inside a block")
        groups[-1][1].append(inside[i])
        i += 1
    commands, default = {}, after
    for n, (labels, b) in enumerate(groups):
        last = n == len(groups) - 1
        if not leaves(b) and not last:
            raise Refused("case %s runs on into the next one" % labels[-1])
        ends = own_breaks(b)
        b = [w for i, w in enumerate(b) for w in (after[:-1] if i in ends else [w])]
        if not leaves(b):
            b = b + after
        b = without_block(b)
        for l in labels:
            if l in commands:
                raise Refused("case %s twice" % l)
            if l is None:
                default = b
            else:
                commands[l] = (b, n)
    return Table(commands, after, default), before


def read_table(functions, rest, name, cls):
    """The new form of the function: ({command: name of its function}, the tokens for an unknown command, the names that belong to it,
    the rest without the table, the declaration of the kind of its rows, the name of the table)"""
    head = functions[name][:functions[name].index("{")]
    parameter = head[-2]
    body = body_of(functions[name])
    handed = body[3] if len(body) == 10 and body[4] == "," and re.match(r"[A-Za-z_]\w*$", body[3]) else None
    if body[:1] != ["return"] or body[2:] != ["("] + ([handed, ","] if handed else []) + ["this", ",", parameter, ")", ";"]:
        raise Refused("%s does more than to call one function with `this` and its parameter" % name)
    run = body[1]
    t = functions.get(run)
    kind = head[:next(i for i, w in enumerate(head) if w == cls)]
    own = [cls, "*", FIRST, ",", "int32", "command", ")"]
    head = t[:t.index("{")] if t else []
    if handed:  # a search for every table: template<size_t N> static int8 RunCommand(const CommandHandler (&handlers)[N], ...
        lead = ["template", "<", "size_t", "N", ">", "static"] + kind + [run, "(", "const"]
        given = head[len(lead):len(lead) + 1]
        good = head == lead + given + ["(", "&", "handlers", ")", "[", "N", "]", ","] + own
    else:
        good = head == ["static"] + kind + [run, "("] + own
    if not good:
        raise Refused("%s is not declared as expected" % run)
    m = re.match(r"for \( const (\w+) & (\w+) : (\w+) \) \{ if \( \2 \. command == command \) return \2 \. run \( %s , command \) ; \} (.*)$" % FIRST, " ".join(body_of(t)))
    if not m:
        raise Refused("%s does not go through a table in the expected way" % run)
    kind_of_row, table, unknown = m.group(1), m.group(3), m.group(4).split(" ")
    if handed:
        if table != "handlers" or given != [kind_of_row] or handed in ("handlers", "this", "command"):
            raise Refused("%s does not go through the table that it gets" % run)
        table = handed
    text = " ".join(rest)
    row = "struct %s { int32 command ; %s ( * run ) ( %s * %s , int32 command ) ; } ;" % (kind_of_row, " ".join(kind), cls, FIRST)
    start = "static const %s %s [ ] = {" % (kind_of_row, table)
    if text.count(row) != 1 or text.count(start) != 1:
        raise Refused("the table or the kind of its rows is not declared as expected")
    at = text.index(start) + len(start)
    end = text.index("} ;", at)
    rows, inside = [], text[at:end].strip()
    while inside:
        m = re.match(r"\{ ([\w :]+?) , (\w+) \} ,? ?", inside)
        if not m:
            raise Refused("a row of the table can't be read: " + inside[:60])
        rows.append((m.group(1), m.group(2)))
        inside = inside[m.end():]
    twice = [c for c, n in collections.Counter(c for c, _ in rows).items() if n > 1]
    if twice:
        raise Refused("%s is in the table twice" % ", ".join(twice[:3]))
    left = (text[:text.index(start)] + text[end + 3:]).split()
    return dict(rows), unknown, {run, table, kind_of_row} | {f for _, f in rows}, left, row, table


# ---------------------------------------------------------------------------
# comparing

def as_member(t, cls, known, old, before, needs):
    """The tokens of a new function as they stood in the member function. `needs`: the names of the old function's variables"""
    line = known.above(cls)
    if not line:
        raise Refused("the class %s can't be read" % cls)
    member = trial.members(known.read(c)[1] for c in line)
    own = trial.declared("{ " + " ".join(t), sure=True)
    out, i = [], 0
    while i < len(t):
        w, last = t[i], t[i - 1] if i else ""
        free = last not in (".", "->", "::")
        if free and w == FIRST and t[i + 1:i + 2] == ["->"]:
            if t[i + 2] not in member or t[i + 2] in needs:
                raise Refused("%s->%s: no member, or a variable of the old function has that name" % (FIRST, t[i + 2]))
            out.append(t[i + 2])
            i += 3
            continue
        if free and w == cls and t[i + 1:i + 2] == ["::"] and t[i + 2] in member and t[i + 2] not in needs and " ".join(t[i:i + 3]) not in old:
            out.append(t[i + 2])
            i += 3
            continue
        if free and w in member and w not in own and w not in before and w != "command":
            raise Refused("%s stands without %s-> in a new function" % (w, FIRST))
        out.append("this" if free and w == FIRST else w)
        i += 1
    return out


def compare(old, new, cls_name, known):
    """Raises Refused if the two texts, without any #if, are not the same. The number of commands otherwise"""
    was, rest_was = parts(old)
    now, rest_now = parts(new)
    turned = [n for n in was if n in now and was[n] != now[n]]
    gone = [n for n in was if n not in now]
    if gone or not turned:
        raise Refused("%s is gone" % gone[0] if gone else "no function changed")
    used, count, uses, tables, kinds_of_row, left = set(), 0, [], {}, set(), rest_now
    for name in turned:
        cls = name.split("::")[-2] if "::" in name else ""
        if cls != cls_name:
            raise Refused("%s changed, which is no member of %s" % (name, cls_name))
        head = was[name][:was[name].index("{")]
        if head != now[name][:now[name].index("{")] or head[-4:] != ["(", "int32", "command", ")"]:
            raise Refused("%s has another head" % name)
        table, before = read_switch(was[name], "command")
        rows, unknown, mine, without, row, its = read_table(now, rest_now, name, cls)
        used |= mine
        kinds_of_row.add(row)
        tables.setdefault(its, []).append(name)
        if len(tables[its]) == 1:
            left = read_table(now, left, name, cls)[3]
        uses.append((name, table, before, unknown, rows, head[:head.index(cls)]))
    for its, names_ in tables.items():
        if len(names_) > 1:
            raise Refused("%d switches became one table: a command of one would then also be known to the other. Give each its own" % len(names_))
    left = " ".join(left)
    for row in kinds_of_row:
        left = left.replace(row, "", 1)
    left = left.split()
    if left != rest_was:
        raise Refused("something outside the functions changed")
    want = [c for _, t, *_ in uses for c in t.commands]
    twice = [c for c, n in collections.Counter(want).items() if n > 1]
    if twice:
        raise Refused("%s stood in two switches" % twice[0])
    for name, table, _, _, rows, _ in uses:
        if set(table.commands) != set(rows):
            raise Refused("other commands in the table of %s: %s" % (name, ", ".join(sorted(set(table.commands) ^ set(rows))[:4])))
    bodies = {}
    for name, table, before, unknown, rows, kind in uses:
        if unknown != table.default:
            raise Refused("an unknown command does something else")
        for c, (b, n) in table.commands.items():
            f = rows[c]
            if f not in now or f in was:
                raise Refused("%s is no new function" % f)
            t = now[f]
            h, body = t[:t.index("{")], body_of(t)
            base = ["static"] + kind + [f, "(", cls_name, "*", FIRST, ",", "int32"]
            if h not in (base + [")"], base + ["command", ")"]):
                raise Refused("%s is not declared as expected" % f)
            if FIRST in b or ("command" in body and h[-2] != "command"):
                raise Refused("%s: the old case uses the name %s, or the new one a `command` that is another" % (c, FIRST))
            bodies.setdefault(f, set()).add((name, n))
            if len(bodies[f]) > 1 and "static" in body:
                raise Refused("%s keeps a static variable for cases that had one each" % f)
            mine = {}
            while True:
                d = next((v for v, d in before.items() if v not in mine and body[:len(d)] == d), None)
                if d is None:
                    break
                mine[d], body = 1, body[len(before[d]):]
            missing = [v for v in before if v in b and v not in mine]
            if missing:
                raise Refused("%s: %s is not declared" % (f, missing[0]))
            needs = set(before) | trial.declared("{ " + " ".join(b))
            if as_member(body, cls_name, known, " ".join(b), before, needs) != b:
                raise Refused("%s does not do what the case %s did" % (f, c))
            count += 1
    for f in now:
        if f not in was and f not in used:
            raise Refused("%s is new and not in the table" % f)
    turned = {name for name, *_ in uses}
    runs = {body_of(now[name])[1] for name in turned}
    for f, t in list(now.items()) + [("", left)]:  # a new name must not mean anything where the file used it before
        t = t[t.index("{"):] if f in used else [] if f in turned else t
        clash = [w for i, w in enumerate(t) if w in used and (not i or t[i - 1] not in (".", "->", "::"))]
        if clash and not (f and " ".join(t) == " ".join(now[f][now[f].index("{"):]) and f in runs):
            raise Refused("the name %s was used in the file before" % clash[0])
    return count


def check(old, new, cls, known):
    """(why the new text is not the same or "", number of ways to choose the #if lines, most commands in one of them)"""
    if re.search(r"(?m)^\s*#\s*(pragma|define|undef)\b", old) or re.search(r"(?m)^\s*#\s*(pragma|define|undef)\b", new):
        pragma = [l for t in (old, new) for l in re.findall(r"(?m)^\s*#\s*(?:pragma|define|undef)\b.*", t)]
        if len(pragma) % 2 or pragma[:len(pragma) // 2] != pragma[len(pragma) // 2:] or any("pragma" in l and "once" not in l for l in pragma):
            return "a #pragma, or another #define than before", 0, 0
    found = conditions(old)
    found += [c for c in conditions(new) if c not in found]
    if len(found) > MOST:
        return "more than %d different #if conditions" % MOST, 0, 0
    most = 0
    for values in itertools.product((False, True), repeat=len(found)):
        truth = dict(zip(found, values))
        try:
            most = max(most, compare(chosen(old, truth), chosen(new, truth), cls, known))
        except (Refused, ValueError, IndexError, StopIteration, KeyError) as e:
            return "%s%s" % (e if isinstance(e, Refused) else "can't be read: %r" % e, " (with %s)" % (", ".join(k for k in found if truth[k]) or "every condition off") if found else ""), 0, 0
    return "", 2 ** len(found), most


def of_step(both, base):
    """[(file, why it is not the same or "", what was compared)] of {file: (before, after)}"""
    known, out = names.classes(guard.git("rev-parse", base).strip()), []
    for f, (old, new) in sorted(both.items()):
        why, ways, commands = check(old, new, cls="CRunningScript", known=known) if f.endswith(".cpp") and old and new else ("only .cpp files that were there may change", 0, 0)
        out.append((f, why, "%d commands, the same words with each of %d ways to choose the #if lines" % (commands, ways)))
    return out


def main():
    tip = sys.argv[1] if len(sys.argv) > 1 else None
    base = tip + "^" if tip else "HEAD"
    found = of_step({f: trial.texts(f, base, tip) for f in trial.files_of(base, tip) if f.startswith("src/")}, base)
    for f, why, said in found:
        print("%s: %s" % (f, "REFUSED, " + why if why else said))
    return 1 if not found or any(why for _, why, _ in found) else 0


if __name__ == "__main__":
    sys.exit(main())
