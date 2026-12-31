"""The #if lines that a new struct of Recipe V or R brings when some of its fields are there only with a switch.

    struct RowsOfPage                         DrawRow(i, { lineHeight,
    {                                         #ifdef SCROLLABLE_PAGES
        int lineHeight;                           firstOption,
    #ifdef SCROLLABLE_PAGES                   #endif
        int firstOption;                          nextYToUse });
    #endif
        float nextYToUse;
    };

own.py has compared such a step already, with every field as a variable of its own and in every way to choose the #if lines. The questions
that unproven.py asks after it look at the text as it stands, and there the struct and these lines are new. without() takes them out, and
only them:

  * in the struct: #if, #ifdef or #ifndef and its #endif, no #else and none in another, around one or more whole fields;
  * between the braces that make the struct: the same, around whole values, and the same field numbers have the same conditions as in the struct.

Whatever does not look like this stays in the text, and is refused as a new line there. So does an #if around a use of a field that the old
code did not have: a step moves those lines, it does not write new ones.
"""
import os
import re
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import cppscan  # noqa: E402
import fields  # noqa: E402

LINE = re.compile(r"[ \t]*#[ \t]*(\w+)[ \t]*(.*?)[ \t]*$")


def parts(body):
    """[(text, condition or "")] of what stands between two brackets, line by line together, or None where an #if is not of the plain kind"""
    out, condition, lines = [], "", []
    for l in body.split("\n"):
        m = LINE.match(l)
        if not m:
            lines.append(l)
            continue
        word, rest = m.groups()
        out.append(("\n".join(lines), condition))
        lines = []
        if word in ("if", "ifdef", "ifndef") and not condition and rest:
            condition = word + " " + " ".join(rest.split())
        elif word == "endif" and condition:
            condition = ""
        else:
            return None
    return None if condition else out + [("\n".join(lines), "")]


def of_struct(body):
    """[the condition of each field, or ""] of a struct's body without comments, or None"""
    found, out = parts(body), []
    for text, condition in found or ():
        own = text.split(";")
        if own.pop().strip() or condition and not own or not all(re.fullmatch(r"\s*[\w:][\w:\s]*[\s*]+\w+\s*", x) for x in own):
            return None
        out += [condition] * len(own)
    return out if found else None


def of_values(body):
    """The same of the values between braces, or None. A value under an #if has its comma there too, behind it or in front of it"""
    found, out = parts(body), []
    if not found:
        return None
    clean, text = [(t.strip(), c) for t, c in found if t.strip() or c], ""
    for k, (t, condition) in enumerate(clean):
        if not t:
            return None
        if t.startswith(",") and text.endswith(",") or condition and not (t.endswith(",") and not t.startswith(",") and (not text or text.endswith(",")) or t.startswith(",") and not text.endswith(",") and text and not t.endswith(",")):
            return None
        if not condition and text and clean[k - 1][1] and not (text.endswith(",") or t.startswith(",")):
            return None
        text += t
        own = [t[a:b].strip() for a, b in fields.arguments(t, 0, len(t))] if t.strip(",") else []
        if t.startswith(","):
            own = own[1:]
        if t.endswith(",") and own and not own[-1]:
            own = own[:-1]
        if not own or not all(own):
            return None
        out += [condition] * len(own)
    return None if text.startswith(",") or text.endswith(",") else out


def blanked(text, first, last):
    """The text without the #-lines between these two places; every line keeps its number"""
    return text[:first] + "\n".join("" if LINE.match(l) else l for l in text[first:last].split("\n")) + text[last:]


def without(text, names, base=""):
    """The text of a file after a step without the #if lines that the new structs `names` bring; `base`: the file before it"""
    seen = cppscan.blank(text)
    if len(seen) != len(text):
        return text
    known, cut = [], []
    for name in sorted(names):
        for m in re.finditer(r"(?m)^struct\s+%s\s*\{" % re.escape(name), seen):
            end = fields.closing(seen, m.end() - 1)
            own = of_struct(seen[m.end():end])
            if own is None or not any(own) or re.search(r"\b%s\b" % re.escape(name), base):
                continue
            known.append(own)
            cut.append((m.end(), end))
    for m in re.finditer(r"[(,=]\s*\{", seen) if known else ():
        end = fields.closing(seen, m.end() - 1)
        inside = seen[m.end():end]
        if "#" in inside and of_values(inside) in known:
            cut.append((m.end(), end))
    for a, b in sorted(cut, reverse=True):
        text = blanked(text, a, b)
    return text
