#!/usr/bin/env python
"""Does a new struct, enum, table or static function stand under the same #if as all that use it?

    python tools/refactoring/sameif.py [COMMIT]      # the working tree, or a commit

A step puts a function's values in a struct. The function stands under `#ifdef GTA_PC_CONTROLS`, the struct above that line. With the switch on,
all is well. With it off, the struct is still there, but a type in it is not, and the file no longer compiles (56137ebc0 in ControllerSettingOrder.cpp).
The played build does not show it, and a computer that can't compile the game does not either. So: what is new in a .cpp file at the outermost level, and
used only under an #if, has to stand under that #if as well. The texts only, in a moment, on every computer. What stands in a namespace is not looked at;
the game has none.

The same for a new `static` function: 84b0650ab took three statements out of the #else of `#ifdef PS2_MENU` in glfw.cpp, and the function for them stood
under no #if. With PS2_MENU on nobody calls it, but it is still compiled there, and names in it don't exist.
"""
import os
import re
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import cppscan  # noqa: E402
import guard  # noqa: E402

NEW = re.compile(r"(?:typedef\s+)?(?:struct|class|union|enum)\s+(\w+)(?!\s*;)|(?:static\s+)?(?:const\s+)?[\w:<>, *]+?\b(\w+)\s*\[[^\]]*\]\s*=")


STATIC = re.compile(r"static\s+(?!const\b[^(]*=)(?:[\w:<>*&]+[\s*&]+)*?(\w+)\s*\(|static\s+[\w:<>*& ]+$")
NAME = re.compile(r"[*&\s]*(\w+)\s*\(")


def plain(line):
    """An #if line written one way: `#ifdef X` as `#if defined X`"""
    l = " ".join(re.sub(r"^\s*#\s*", "#", line).split())
    l = re.sub(r"^#ifdef (\w+).*", r"X \1", l)
    l = re.sub(r"^#ifndef (\w+).*", r"not X \1", l)
    return re.sub(r"^#if (!?) ?defined ?\(? ?(\w+) ?\)?$", lambda m: ("not X " if m.group(1) else "X ") + m.group(2), l)


def otherwise(condition):
    return condition[4:] if condition.startswith("not X ") else "not " + condition


def conditions(lines):
    """For each line the #if lines that are open there"""
    open_, out = [], []
    for l in lines:
        m = re.match(r"\s*#\s*(ifdef|ifndef|if|elif|else|endif)\b", l)
        if m and m.group(1) == "endif":
            open_ = open_[:-1]
        elif m and m.group(1) in ("else", "elif"):
            before = open_[-1] if open_ else ""
            simple = m.group(1) == "else" and re.match(r"(not )?X \w+$", before)
            open_ = open_[:-1] + [otherwise(before) if simple else before + " / " + " ".join(l.split())]
        elif m:
            open_ = open_ + [plain(l)]
        out.append(open_)
    return out


def said(condition):
    """The condition as an #if line again"""
    return re.sub(r"^X ", "#ifdef ", re.sub(r"^not X ", "#ifndef ", condition))


def shared(lists):
    """What all these lists begin with"""
    out = lists[0]
    for l in lists[1:]:
        n = 0
        while n < min(len(out), len(l)) and out[n] == l[n]:
            n += 1
        out = out[:n]
    return out


def function_at(lines, n):
    """The name of the static function whose body begins with this line, its name on this line or the next"""
    m = STATIC.match(lines[n])
    if not m:
        return None
    rest = NAME.match(lines[n + 1]) if not m.group(1) and n + 1 < len(lines) else None
    name, text = m.group(1) or rest and rest.group(1), " ".join(l for l in lines[n:n + 12] if not l.lstrip().startswith("#"))
    return name if name and re.search(r"\b%s\s*\([^;{]*\)\s*\{" % name, text) else None


def problems(old, new):
    old, new = (t.replace("\r\n", "\n") for t in (old, new))
    lines, depth, declared = cppscan.blank(new, True).split("\n"), 0, {}
    for n, l in enumerate(lines):
        m = NEW.match(l) if not depth and not l.lstrip().startswith("#") else None
        if m and not re.search(r"\b%s\b" % (m.group(1) or m.group(2)), old):
            declared[m.group(1) or m.group(2)] = n
        f = function_at(lines, n) if not depth else None
        if f and not re.search(r"\b%s\b" % f, old):
            declared[f] = n
        depth = depth if l.lstrip().startswith("#") else max(0, depth + l.count("{") - l.count("}"))
    if not declared:
        return []
    under, out, inside = conditions(lines), [], {}
    for name, n in declared.items():  # its own lines, up to the `;` behind the last brace, do not count as a use
        end, level = n, 0
        while end < len(lines):
            level += lines[end].count("{") - lines[end].count("}")
            if level <= 0 and (";" in lines[end] or "}" in lines[end]):
                break
            end += 1
        inside[name] = range(n, end + 1)
    for name, n in sorted(declared.items(), key=lambda x: x[1]):
        used = [k for k, l in enumerate(lines) if k not in inside[name] and re.search(r"\b%s\b" % name, l)]
        need = shared([under[k] for k in used]) if used else []
        if used and need[:len(under[n])] == under[n] and len(need) > len(under[n]):
            out.append("line %d: `%s` stands outside the `%s` that all its uses are under; put it there" % (n + 1, name, said(need[len(under[n])])))
    return out


def check(files, base="HEAD"):
    return ["%s %s" % (f, p) for f in files if f.endswith((".cpp", ".c")) for p in problems(*guard.before_after(f, base))]


def of_commit(commit):
    files = (guard.git("diff", "--name-only", "--no-renames", commit + "^", commit, "--", "src") or "").split()
    return ["%s %s" % (f, p) for f in files if f.endswith((".cpp", ".c")) for p in problems(guard.git("show", commit + "^:" + f) or "", guard.git("show", commit + ":" + f) or "")]


def main():
    found = of_commit(sys.argv[1]) if len(sys.argv) > 1 else check(guard.changed_files())
    print("\n".join(found) or "ok")
    return bool(found)


if __name__ == "__main__":
    sys.exit(main())
