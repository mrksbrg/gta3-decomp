"""Two functions of one name in the two halves of an `#if`: may a step add the second one?

    #ifdef IMPROVED_CAMERA
    static void LimitAlpha(CCam *cam) { ... }        was there
    void CCam::Process_Debug(...) { ... }
    #else
    static void LimitAlpha(CCam *cam) { ... }        new: no build sees both
    void CCam::Process_Debug(...) { ... LimitAlpha(this); }
    #endif

The scope check of step.py counts by names, so it took the new one for a change of the old one. second() names those that are new:

  * the old text has one function of that name, and it stays as it was, word for word and under the same #if conditions;
  * the new text has one more, both are `static`, and they stand in the two branches of one `#if ... #else ... #endif` without an #elif;
  * the old text names it nowhere in the branch that gets the new one, so nothing there meant another function of that name;
  * all that names it stands in one of these two branches, in the old text and in the new one: behind the #endif nobody would see which one he gets.

It only says what is a function of its own. Whether the step keeps the meaning is asked as ever: logic.py compares once for every combination
of the conditions, and in each of them there is one function of that name. The owner's decision of 1 January 2027.
"""
import collections
import re

import cppscan

SWITCH = True
LINE = re.compile(r"\s*#\s*(ifdef|ifndef|if|elif|else|endif)\b")


def branches(text):
    """[((line of the #if, 0 or 1 for the branch), ...)] for each line, and {line of an #if: has it exactly one #else and no #elif?}"""
    rows, stack, out, fine, words = cppscan.blank(text, True).split("\n"), [], [], {}, {}
    for n, l in enumerate(rows, 1):
        m = LINE.match(l)
        word = m.group(1) if m else ""
        if word.startswith("if"):
            stack.append((n, 0))
            words[n] = []
        elif word in ("else", "elif") and stack:
            first, k = stack.pop()
            stack.append((first, k + 1))
            words[first].append(word)
        out.append(tuple(stack))
        if word == "endif" and stack:
            stack.pop()
    for n, w in words.items():
        fine[n] = w == ["else"]
    return out, fine


def conditions(text, line):
    import enums
    return enums.around(text, line)


def static(f):
    return bool(re.match(r"\s*(?:inline\s+)?static\b", cppscan.blank(f.text)))


def second(before, after):
    """The names of functions that the new text has in both halves of an #if, where the old one has it in one"""
    if not SWITCH or not before or "#" not in after:
        return set()
    before, after = before.replace("\r\n", "\n"), after.replace("\r\n", "\n")
    old, new = cppscan.functions(before), cppscan.functions(after)
    count = [collections.Counter(f.name for f in x) for x in (old, new)]
    out = set()
    for name in [n for n in count[1] if count[0][n] == 1 and count[1][n] == 2 and "::" not in n]:
        was, both = next(f for f in old if f.name == name), [f for f in new if f.name == name]
        kept = [f for f in both if f.text == was.text and conditions(after, f.start) == conditions(before, was.start)]
        if len(kept) != 1 or not all(map(static, both)):
            continue
        kept, added = kept[0], next(f for f in both if f is not kept[0])
        place, fine = branches(after)
        a, b = place[kept.start - 1], place[added.start - 1]
        shared = [x[0] for x in a for y in b if x[0] == y[0] and x[1] != y[1]]
        if len(shared) != 1 or not fine[shared[0]]:
            continue
        group = shared[0]
        named = re.compile(r"\b%s\b" % re.escape(name))
        rows = cppscan.blank(after, True).split("\n")
        if any(named.search(l) and (group not in [x[0] for x in place[n]] or n + 1 == group) for n, l in enumerate(rows)):
            continue
        half = dict(a)[group]  # the branch of the old one
        there, _ = branches(before)
        mine = there[was.start - 1]  # the same #if in the old text: as deep as in the new one
        depth = [x[0] for x in a].index(group)
        if len(mine) <= depth or mine[depth][1] != half:
            continue
        if any(named.search(l) and mine[depth] not in there[n] for n, l in enumerate(cppscan.blank(before, True).split("\n"))):
            continue
        out.add(name)
    return out
