"""logic.py: a write whose value outlives the function, or that another variable reaches, has to stand in both texts."""
import os
import sys
import unittest
from unittest import mock

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import logic  # noqa: E402
import ownrefs  # noqa: E402
import starts  # noqa: E402

F = "src/peds/PedWork.cpp"
MOVE = "static void\nMove(CPed *ped, int now, float t)\n{\n\tped->Go(now, t);\n}\n\n"
TOP = "static int gLast;\nstatic int gOther;\nint aTable[8];\nint aOther[8];\n\n"
HEAD = "void\nCPed::Work(CPed *ped, int speed, int *out, CInfo *info, CInfo &place, float &nearest, float &farthest, int i, int k, float t)\n{\n"

# what is declared, the variable that is written, another one of the same type
KINDS = [
    ("", "m_nLast", "m_nOther"), ("", "ped->m_nLast", "ped->m_nOther"), ("", "gLast", "gOther"), ("", "CPed::ms_nLast", "CPed::ms_nOther"),
    ("", "aTable[i]", "aTable[k]"), ("", "aTable[i]", "aOther[i]"), ("", "*out", "*info->out"), ("", "out[i]", "out[k]"),
    ("", "info->last", "info->other"), ("", "place.last", "place.other"),
    ("\tstatic int table[8];\n", "table[i]", "table[k]"), ("\tstatic CInfo keep;\n", "keep.last", "keep.other"),
    ("\tstatic int last = 0;\n\tstatic int other = 0;\n", "last", "other"),
    ("\tint &spot = info->last;\n\tint &elsewhere = info->other;\n", "spot", "elsewhere"),
    ("\tint v = 0;\n\tint w = 0;\n\tped->Keep(&v, &w);\n", "v", "w"),
    ("\tint v = 0;\n\tint w = 0;\n\tint *p = &v;\n\tint *q = &w;\n\tped->Keep(p, q);\n", "v", "w"),
]


def verdict(old, new):
    with mock.patch.object(starts, "bodies", lambda name, tip=None, least=0: []), mock.patch.object(ownrefs, "texts", lambda name, tip: []):
        return logic.check([F], None, None, texts_of={F: (old, new)}, structs=False)


def work(top, loop, tail, helper):
    call = "\tMove(ped, now, t);\n" if helper else "\tped->Go(now, t);\n"
    return TOP + MOVE * helper + HEAD + top + "\tint now = speed*2;\n\twhile(ped->Next()){\n\t\tped->Stop();\n" + loop + "\t}\n" + call + tail + "}\n"


class Lasting(unittest.TestCase):
    def right(self, *a):
        self.assertEqual(verdict(work(*a, helper=False), work(*a, helper=True)), [], a)

    def wrong(self, top, old, new):
        self.assertTrue(verdict(work(top, *old, helper=False), work(top, *new, helper=True)), (top, old, new))

    def test_the_same_writes_pass(self):
        for top, x, _ in KINDS:
            for value in ("now", "now*3", "0"):
                w = "\t%s = %s;\n" % (x, value)
                self.right(top, "", w)
                self.right(top, "\t" + w, "")

    def test_a_write_that_is_gone_or_changed(self):
        for top, x, y in KINDS:
            for value, other in (("now", "speed"), ("now*3", "now*4"), ("0", "1")):
                w = "\t%s = %s;\n" % (x, value)
                for bad in ("", "\t%s = %s;\n" % (x, other), "\t%s = %s;\n" % (y, value)):
                    self.wrong(top, ("", w), ("", bad))
                    self.wrong(top, ("\t" + w, ""), ("\t" + bad if bad else "", ""))

    def test_a_write_at_another_place(self):
        for top, x, y in KINDS:
            w, z = "\t%s = now;\n" % x, "\t%s = speed;\n" % y
            self.wrong(top, ("", w), ("\t" + w, ""))
            self.wrong(top, ("\t" + w, ""), ("", w))
            self.wrong(top, ("", w + z), ("", w.replace(x, y, 1) + z.replace(y, x, 1)))

    def test_a_reference_parameter(self):
        w = "\tnearest = t;\n"
        self.right("", "", w)
        for bad in ("", "\tfarthest = t;\n", "\tnearest = farthest;\n"):
            self.wrong("", ("", w), ("", bad))

    def test_what_the_next_pass_reads(self):
        top, use = "\tint prev = 0;\n\tint before = 0;\n", "\t\tped->Use(prev, before);\n"
        for last in ("ped->Count()", "i"):
            rows = "\t\tbefore = prev;\n", "\t\tprev = %s;\n" % last
            self.right(top, use + rows[0] + rows[1], "")
            for bad in (rows[1], rows[0], rows[1] + rows[0], rows[0].replace("= prev", "= now") + rows[1], rows[0].replace("before", "now", 1) + rows[1]):
                self.wrong(top, (use + rows[0] + rows[1], ""), (use + bad, ""))

    def test_a_copy_that_nobody_reads_later_may_go(self):
        old, new = work("", "", "\tint z = now;\n\tped->Eat(z);\n", False), work("", "", "\tped->Eat(now);\n", True)
        self.assertEqual(verdict(old, new), [])


if __name__ == "__main__":
    unittest.main()
