"""gate.here(): which names are commits on this computer, with one question to git."""
import os
import sys
import unittest

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import gate  # noqa: E402
import guard  # noqa: E402


class Here(unittest.TestCase):
    def test_as_one_question_for_each(self):
        head, tree = [guard.git("rev-parse", n).strip() for n in ("HEAD", "HEAD^{tree}")]
        names = ["HEAD", head, head[:10], "0" * 40, "no-such-branch", tree, "HEAD"]
        self.assertEqual(gate.here(names), ["HEAD", head, head[:10], "HEAD"])
        self.assertEqual(gate.here(names), [n for n in names if guard.git("rev-parse", "--verify", "-q", n + "^{commit}")])

    def test_none(self):
        self.assertEqual(gate.here([]), [])


if __name__ == "__main__":
    unittest.main()
