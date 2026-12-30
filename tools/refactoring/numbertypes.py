"""Does a number keep its value when it is handed to a parameter of another number type?

`static void Help(int32 x)` cuts the fraction off a float, and the build says nothing: src/core/common.h switches those warnings off.
logic.py asks here about every argument of a function that it fills in. The type of a member, of `at.x` and of a sum is found as far as
the classes in src/ tell it for certain. Where they don't, logic.py says nothing: narrowed.py asks the compiler before a round."""
import os
import re
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import classes  # noqa: E402

SIZES = {"bool": (0, 1), "int8": (1, 7), "uint8": (0, 8), "int16": (1, 15), "uint16": (0, 16), "int32": (1, 31), "uint32": (0, 32)}  # (signed?, bits)
SAME = {"int": "int32", "short": "int16", "unsigned": "uint32", "unsigned int": "uint32", "bool8": "uint8", "RwReal": "float", "RwInt32": "int32", "RwUInt32": "uint32",
        "RwUInt8": "uint8", "RwInt16": "int16", "RwUInt16": "uint16", "RwBool": "int32"}
VECTORS = {"CVector", "CVector2D", "RwV3d", "RwV2d"}
NUMBER = re.compile(r"-?(?:\d+|0[xX][0-9a-fA-F]+)$")
FLOAT = re.compile(r"-?(?:\d+\.\d*|\.\d+|\d+(?=e))(?:e[+-]?\d+)?f$", re.I)


def plain(kind):
    """`const int &` as `int32`"""
    kind = " ".join(re.sub(r"\bconst\b|\bstatic\b|&", " ", kind or "").split())
    return SAME.get(kind, kind)


def keeps(source, target):
    """Is each value of this type the same in the other one, and does it calculate and compare as before?"""
    if source == target:
        return True
    if source not in SIZES or target not in SIZES or target == "bool":
        return False
    (s, bits), (t, room) = SIZES[source], SIZES[target]
    if source == "bool":
        return target != "uint32"
    # everything smaller than an int calculates as an int, so it may not become unsigned
    return target != "uint32" and bits <= room and (t or not s)


def of_word(word, types, owners):
    if word in types:
        return plain(types[word])
    if "#" in word:
        return None
    if word in ("true", "false"):
        return "bool"
    found = {plain(k) for k in (classes.field(o, word) for o in owners) if k}
    return found.pop() if len(found) == 1 else None


def of_chain(t, types, owners):
    """The type of `at.x`, `this->m_pos.y` or a single name"""
    if t[:2] == ["this", "->"]:
        t = t[2:]
    if len(t) % 2 == 0 or any(x not in (".", "->") for x in t[1::2]) or not all(re.match(r"[A-Za-z_]", x) for x in t[::2]):
        return None
    kind = of_word(t[0], types, owners)
    for how, name in zip(t[1::2], t[2::2]):
        if not kind or (how == "->") != kind.endswith("*"):
            return None
        kind = plain(classes.field(kind.rstrip(" *"), name.split("#")[0]))
    return kind or None


def value(t, target):
    """A whole number as the argument: its own value decides"""
    n = int(t, 0)
    if target in ("float", "double"):
        return abs(n) <= 1 << 24
    if target not in SIZES or target == "bool":
        return target != "bool" or n in (0, 1)
    signed, bits = SIZES[target]
    return (-(1 << bits) if signed else 0) <= n < 1 << bits


def of_sum(t, types, owners):
    """float for a sum or product with a float in it, int32 for one of small whole numbers, or None"""
    t = [x for x in t if x not in "()"]
    kinds, part = [], []
    for x in t + ["+"]:
        if x in ("+", "-", "*", "/"):
            if part:
                word = "".join(part)
                kinds.append("float" if FLOAT.match(word) else "int32" if NUMBER.match(word) else of_chain(part, types, owners))
            part = []
        else:
            part.append(x)
    if "float" in kinds and all(k is None or k == "float" or k in SIZES for k in kinds):
        return "float"
    return "int32" if kinds and all(k in SIZES and k != "uint32" for k in kinds) else None


def asks_truth(t, i, test):
    """Does t[i], a name in these tokens, only say yes or no there? `test`: they are the whole condition of an if or a loop"""
    before, after = t[i - 1] if i else None, t[i + 1] if i + 1 < len(t) else None
    if before == "!":
        return after in (None, ")", "&&", "||", "?", ",", ";", ":", "==", "!=")
    if after not in (None, ")", "&&", "||", "?") or before not in (None, "(", "&&", "||", ",", "="):
        return False
    if before == "&&" or before == "||" or after == "&&" or after == "||" or after == "?":
        return after != ")" or before != "(" or i < 2 or not re.match(r"\w", t[i - 2])
    return test and len(t) == 1


def only_truth(body, name):
    """Does a function only ask whether this parameter is zero? Then a bool tells it as much as the number."""
    def right(t, test=False):
        return all(asks_truth(t, i, test) for i, x in enumerate(t) if x == name)

    def walk(s):
        if isinstance(s, str) or s is None:
            return s != name
        if isinstance(s, list) and all(isinstance(x, str) for x in s):
            return right(s)
        if isinstance(s, tuple) and s and s[0] in ("if", "loop"):
            at = 1 if s[0] == "if" else 2
            return right(s[at] or [], True) and all(walk(x) for i, x in enumerate(s) if i not in (0, at))
        return all(walk(x) for x in s)
    return walk(body)


def changed(kind, given, types, owners, truth=lambda: False):
    """`float as int32` if a parameter of this type gives another value than its argument, a list of tokens; or None if it doesn't, or nobody knows.
    `truth`: does the function only ask whether it is zero?"""
    target, t = plain(kind), [str(x) for x in given]
    if "*" in target or target not in SIZES and target not in VECTORS and target not in ("float", "double"):
        return None
    while len(t) > 2 and t[0] == "(" and t[-1] == ")" and "(" not in t[1:-1] and ")" not in t[1:-1]:
        t = t[1:-1]
    word = "".join(t)
    if NUMBER.match(word):
        return None if target in VECTORS or value(word, target) else "%s as %s" % (word, target)
    if set(t) & {"==", "!=", "<", ">", "<=", ">=", "&&", "||", "!", "?", "[", ","} or any(a == "(" and re.match(r"[A-Za-z_]", b) for b, a in zip(t, t[1:])):
        return None
    source = "float" if FLOAT.match(word) else of_chain(t, types, owners) or of_sum(t, types, owners)
    if source is None or source not in SIZES and source not in VECTORS and source not in ("float", "double") or keeps(source, target):
        return None
    if source == "int32" and target in SIZES and target != "bool" and len(t) > 1 and of_chain(t, types, owners) is None:
        return None  # `a + 1` of two uint8, as a uint8: whether it still fits only the values tell. narrowed.py lists it
    if target == "bool" and source not in VECTORS and truth():
        return None
    return "%s as %s" % (source, target)
