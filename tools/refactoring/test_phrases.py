"""Tests of phrases.py: python -m unittest test_phrases. No game. The last one needs the compiler."""

import os
import re
import sys
import unittest
from unittest import mock

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import cppscan  # noqa: E402
import guard  # noqa: E402
import identical  # noqa: E402
import machine  # noqa: E402
import phrases  # noqa: E402
import unproven  # noqa: E402

FILE = "src/audio/AudioLogicPedTalkFemale.cpp"
HEAD = "uint32\ncAudioManager::GetBlackCasualFemaleTalkSfx(uint16 sound)\n"
SWITCH = "\tswitch (sound) {\n\tcase SOUND_PED_HANDS_COWER:\n\t\tGetPhrase(sfx, lastSfx, SFX_FEMALE_1_VOICE_1_GUN_PANIC_1, 2);\n\t\tbreak;\n\tcase SOUND_PED_CAR_JACKED:\n\tcase SOUND_PED_ROBBED:\n" \
         "\t\tGetPhrase(sfx, lastSfx, SFX_FEMALE_1_VOICE_1_MUGGED_1, 3);\n\t\tbreak;\n\tcase SOUND_PED_EVADE:\n\t\tsfx = SFX_FEMALE_1_VOICE_1_DODGE_1;\n\t\tbreak;\n\tdefault:\n\t\treturn GetGenericFemaleTalkSfx(sound);\n\t}\n"
OLD = HEAD + "{\n\tuint32 sfx;\n\tstatic uint32 lastSfx = NO_SAMPLE;\n\n" + SWITCH + "\treturn sfx;\n}\n"
TWICE = OLD.replace("GetBlackCasualFemale", "GetFemaleNo3").replace("\treturn sfx;\n}", "\treturn (SFX_B - SFX_A) * (m_sQueueSample.m_nEntityIndex % 2) + sfx;\n}")
STRUCT = "struct tPedPhrase\n{\n\tuint16 sound;\n\tuint32 sample;\n\tuint32 numSamples;\t// 0: always this sample\n};\n\n"
FIND = "static const tPedPhrase *\nFindPhrase(const tPedPhrase *phrases, uint32 numPhrases, uint16 sound)\n{\n\tfor (uint32 i = 0; i < numPhrases; i++)\n\t\tif (phrases[i].sound == sound)\n\t\t\treturn &phrases[i];\n\treturn nil;\n}\n\n"
PICK = "static uint32\nPickSample(cAudioManager *audio, const tPedPhrase &phrase, uint32 &lastSfx)\n{\n\tif (phrase.numSamples == 0)\n\t\treturn phrase.sample;\n\tuint32 sfx;\n" \
       "\taudio->GetPhrase(sfx, lastSfx, phrase.sample, phrase.numSamples);\n\treturn sfx;\n}\n\n"
TABLE = "static const tPedPhrase aPhrases[] = {\n\t{ SOUND_PED_HANDS_COWER, SFX_FEMALE_1_VOICE_1_GUN_PANIC_1, 2 },\n\t{ SOUND_PED_CAR_JACKED, SFX_FEMALE_1_VOICE_1_MUGGED_1, 3 },\n" \
        "\t{ SOUND_PED_ROBBED, SFX_FEMALE_1_VOICE_1_MUGGED_1, 3 },\n\t{ SOUND_PED_EVADE, SFX_FEMALE_1_VOICE_1_DODGE_1, 0 },\n};\n\n"
BODY = "{\n\tstatic uint32 lastSfx = NO_SAMPLE;\n\tconst tPedPhrase *phrase = FindPhrase(aPhrases, ARRAY_SIZE(aPhrases), sound);\n\tif (phrase == nil)\n\t\treturn GetGenericFemaleTalkSfx(sound);\n" \
       "\treturn PickSample(this, *phrase, lastSfx);\n}\n"
TOP, END = '#include "common.h"\n\n', "\nuint32\ncAudioManager::GetOther(uint16 sound)\n{\n\treturn GetGenericFemaleTalkSfx(sound);\n}\n"
BEFORE = TOP + OLD + END
AFTER = TOP + STRUCT + FIND + PICK + TABLE + HEAD + BODY + END


class Texts(unittest.TestCase):
    def ask(self, after, before=BEFORE, file=FILE):
        return phrases.check({file: (before, after)})

    def test_right(self):
        self.assertEqual([], self.ask(AFTER))
        self.assertEqual([], self.ask(AFTER.replace("\n", "\r\n")))
        for a, b in (("phrase == nil", "!phrase"), ("aPhrases", "aBlackCasual"), ("PickSample", "ChoosePhrase"), ("tPedPhrase", "tRow"),
                     ("\t\tif (phrases[i].sound == sound)\n\t\t\treturn &phrases[i];\n", "\t\tif (phrases[i].sound == sound) {\n\t\t\treturn &phrases[i];\n\t\t}\n"),
                     ("\tif (phrase == nil)\n\t\treturn GetGenericFemaleTalkSfx(sound);\n", "\tif (phrase == nil) {\n\t\treturn GetGenericFemaleTalkSfx(sound);\n\t}\n"), ("DODGE_1, 0 },", "DODGE_1, 0 }")):
            self.assertIn(a, AFTER)
            self.assertEqual([], self.ask(AFTER.replace(a, b)), b)

    def test_every_fault_in_a_row(self):
        for a, b in (("GUN_PANIC_1, 2", "GUN_PANIC_1, 3"), ("GUN_PANIC_1, 2", "GUN_PANIC_2, 2"), ("DODGE_1, 0", "DODGE_1, 1"), ("{ SOUND_PED_EVADE,", "{ SOUND_PED_CHAT,"), ("SFX_FEMALE_1_VOICE_1_DODGE_1, 0", "SFX_FEMALE_1_VOICE_1_DODGE_1 + 1, 0"),
                     ("\t{ SOUND_PED_EVADE, SFX_FEMALE_1_VOICE_1_DODGE_1, 0 },\n", ""), ("\t{ SOUND_PED_ROBBED, SFX_FEMALE_1_VOICE_1_MUGGED_1, 3 },\n", ""),
                     ("0 },\n};", "0 },\n\t{ SOUND_PED_CHAT, SFX_FEMALE_1_VOICE_1_CHAT_1, 8 },\n};"), ("DODGE_1, 0 },", "DODGE_1 },")):
            self.assertEqual(1, AFTER.count(a), a)
            self.assertNotEqual([], self.ask(AFTER.replace(a, b)), b)
        rows = [l + "\n" for l in TABLE.split("\n") if l.startswith("\t{")]
        self.assertNotEqual([], self.ask(AFTER.replace(rows[0] + rows[1], rows[1] + rows[0])))

    def test_every_fault_beside_the_rows(self):
        for a, b in (("uint16 sound;\n\tuint32 sample;", "uint8 sound;\n\tuint32 sample;"), ("uint32 sample;\n\tuint32 numSamples;", "uint32 numSamples;\n\tuint32 sample;"), ("uint32 i = 0", "uint32 i = 1"), ("i < numPhrases", "i <= numPhrases"),
                     (".sound == sound", ".sound != sound"), ("return &phrases[i]", "return &phrases[0]"), ("numSamples == 0", "numSamples == 1"), ("\t\treturn phrase.sample;", "\t\treturn lastSfx = phrase.sample;"),
                     ("(sfx, lastSfx, phrase.sample, phrase.numSamples)", "(lastSfx, sfx, phrase.sample, phrase.numSamples)"), ("(sfx, lastSfx, phrase.sample, phrase.numSamples)", "(sfx, lastSfx, phrase.numSamples, phrase.sample)"),
                     ("uint32 &lastSfx", "uint32 lastSfx"), ("\tstatic uint32 lastSfx", "\tuint32 lastSfx"), ("ARRAY_SIZE(aPhrases)", "ARRAY_SIZE(aPhrases) - 1"), ("ARRAY_SIZE(aPhrases)", "ARRAY_SIZE(aOthers)"),
                     ("if (phrase == nil)\n\t\treturn GetGenericFemaleTalkSfx", "if (phrase == nil)\n\t\treturn GetGenericMaleTalkSfx"), ("if (phrase == nil)", "if (phrase != nil)"), ("return PickSample(this, *phrase, lastSfx);", "return PickSample(this, *phrase, lastSfx) + 1;"),
                     ("{\n\treturn GetGenericFemaleTalkSfx(sound);\n}", "{\n\treturn GetGenericMaleTalkSfx(sound);\n}"), ('"common.h"\n', '"common.h"\n#define nil 1\n'), (TABLE, TABLE + TABLE.replace("aPhrases", "aMore")), ("static const tPedPhrase aPhrases", "static tPedPhrase aPhrases")):
            self.assertEqual(1, AFTER.count(a), a)
            self.assertNotEqual([], self.ask(AFTER.replace(a, b)), b)

    def test_what_stays_a_switch(self):
        for a, b in (("\t\tsfx = SFX_FEMALE_1_VOICE_1_DODGE_1;\n\t\tbreak;\n", "\t\treturn SFX_FEMALE_1_VOICE_1_DODGE_1;\n"), ("GUN_PANIC_1, 2);\n\t\tbreak;\n", "GUN_PANIC_1, 2);\n"), ("\t\tsfx = SFX_FEM", "\t\tsound = 1;\n\t\tsfx = SFX_FEM"),
                     ("\t\tsfx = SFX_FEM", "\t\tif (sound)\n\t\t\tsfx = SFX_FEM"), ("\t\tsfx = SFX_FEMALE_1_VOICE_1_DODGE_1;\n", "#ifdef FIX_BUGS\n\t\tsfx = SFX_FEMALE_1_VOICE_1_DODGE_1;\n#endif\n"), ("GUN_PANIC_1, 2)", "GUN_PANIC_1, 0)"), ("(sound) {", "(sound + 1) {")):
            self.assertEqual(1, BEFORE.count(a), a)
            self.assertNotEqual([], self.ask(AFTER, BEFORE.replace(a, b)), b)

    def test_a_second_step_and_other_code_at_the_end(self):
        both = AFTER + TWICE
        new = both.replace(TWICE, TABLE.replace("aPhrases", "aNo3") + TWICE[:TWICE.index("{")] + BODY.replace("aPhrases", "aNo3").replace(
            "\treturn PickSample(this, *phrase, lastSfx);\n", "\tuint32 sfx = PickSample(this, *phrase, lastSfx);\n\treturn (SFX_B - SFX_A) * (m_sQueueSample.m_nEntityIndex % 2) + sfx;\n"))
        self.assertEqual([], self.ask(new, both))
        for a, b in (("(SFX_B - SFX_A)", "(SFX_A - SFX_B)"), ("% 2", "% 3"), ("+ sfx;", "+ lastSfx;"), ("uint32 sfx = PickSample(this, *phrase, lastSfx);\n\treturn", "PickSample(this, *phrase, lastSfx);\n\treturn"),
                     ("aNo3, ARRAY_SIZE(aNo3)", "aPhrases, ARRAY_SIZE(aPhrases)")):
            self.assertEqual(1, new.count(a), a)
            self.assertNotEqual([], self.ask(new.replace(a, b), both), b)
        self.assertNotEqual([], self.ask(new.replace("i < numPhrases", "i < 1"), both))  # it changes the first function, too

    def test_other_files(self):
        self.assertNotEqual([], self.ask(AFTER, file="src/audio/AudioLogic.cpp"))
        self.assertNotEqual([], self.ask(AFTER, before=""))
        self.assertNotEqual([], self.ask(BEFORE))


class TheRule(unittest.TestCase):
    def test_only_under_the_relaxed_rule(self):
        self.assertIn(phrases.RECIPE, unproven.RECIPES)
        with open(os.path.join(guard.REPO, "tools", "refactoring", "step.py"), encoding="utf-8") as f:
            self.assertIn("phrases.check(phrases.texts(files)) if may_be_unproven else", f.read())

    def test_judge(self):
        both = {FILE: (BEFORE, AFTER)}
        for said, no in ((([], "all the same"), False), ((["other results"], "x"), True)):
            with mock.patch.object(phrases, "texts", lambda *a: both), mock.patch.object(phrases, "played", lambda *a: said), mock.patch.object(identical, "other_home", lambda *a: None), mock.patch.object(machine, "WINDOWS", True):
                problems, why, read = unproven.judge([FILE], recipe="T")
            self.assertEqual((no, not no, []), (bool(problems), "all the same" in why, read))
        with mock.patch.object(phrases, "texts", lambda *a: {FILE: (BEFORE, AFTER.replace("PANIC_1, 2", "PANIC_1, 4"))}), mock.patch.object(phrases, "played", lambda *a: self.fail("not with other texts")), \
                mock.patch.object(identical, "other_home", lambda *a: None):
            self.assertIn("row 1", unproven.judge([FILE], recipe="T")[0][0])


@unittest.skipIf(os.name != "nt", "needs the compiler of the build")
class TheProgram(unittest.TestCase):
    def read(self, name):
        with open(os.path.join(machine.REPO, "src", "audio", name), encoding="utf-8", errors="replace", newline="") as f:
            return f.read().replace("\r\n", "\n")

    def test_it_notices_one_wrong_row(self):
        try:
            cc = identical.Compiler()
        except RuntimeError as e:
            self.skipTest(str(e))
        name, text = next((n, t) for n in sorted(os.listdir(os.path.join(machine.REPO, "src", "audio"))) if n.endswith(".cpp")
                          for t in [self.read(n)] if "::GetBlackCasualFemaleTalkSfx(uint16" in t)  # whole or split
        home = mock.patch.object(phrases, "HOME", "src/audio/" + name.split(".")[0][:len("AudioLogicPedTalk")])
        home.start()
        self.addCleanup(home.stop)
        file = "src/audio/" + name
        old = next(g.text for g in cppscan.functions(text) if g.name.endswith("::GetBlackCasualFemaleTalkSfx"))
        if not phrases.old_rows(old):
            self.skipTest("this function has its table already")
        rows = phrases.old_rows(old)[0]
        table = "static const tPedPhrase aPhrases[] = {\n%s};\n\n" % "".join("\t{ %s, %s, %s },\n" % r for r in rows)
        new = text.replace(old, STRUCT + FIND + PICK + table + HEAD + BODY)
        self.assertEqual([], phrases.check({file: (text, new)}))
        self.assertEqual([], phrases.played({file: (text, new)}, cc=cc)[0])
        wrong = new.replace("%s, %s }" % rows[3][1:], "%s, %d }" % (rows[3].sample, int(rows[3].count) + 1))
        self.assertNotEqual(new, wrong)
        said = " ".join(phrases.played({file: (text, wrong)}, cc=cc)[0])
        self.assertIsNotNone(re.search(r"GetBlackCasualFemaleTalkSfx: other results with the sounds \d+($| )", said), said)


if __name__ == "__main__":
    unittest.main(warnings="ignore")
