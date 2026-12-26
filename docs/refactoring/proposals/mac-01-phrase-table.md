# Proposal: Replace a Uniform Switch with a Table

Status: open. Lane mac, 2026-12-26. Not applied in any commit.

**The need.** The ped speech files are the lowest group of files where the catalogue has
nothing left: `AudioLogicPedTalkFemale.cpp` 5.97, `Male` 6.66, `Gang` 6.83, `District` 7.09,
`Worker` 7.87, `Special` 8.24. Nearly every function is a `switch (sound)` in which each case
does the same thing with other constants. CodeHealth reports *Code Duplication*, *Complex
Method* and *Overall Code Complexity*. Of 393 cases in these files and
`AudioLogicPedTalk.cpp`, 373 are one `GetPhrase` call and 12 set one fixed sample. D does not
fit, because two functions differ in every constant and not in one value.

**The probe.** Each case became one row of a `static const` table above its function:

    struct tPedPhrase
    {
    	uint16 sound;
    	uint32 sample;
    	uint32 numSamples;	// 0: always this sample
    };

    static const tPedPhrase aBlackCasualFemalePhrases[] = {
    	{ SOUND_PED_HANDS_COWER, SFX_FEMALE_1_VOICE_1_GUN_PANIC_1, 2 },
    	{ SOUND_PED_CAR_JACKED, SFX_FEMALE_1_VOICE_1_CARJACKED_1, 2 },
    	...
    };

    static uint32 lastSfx = NO_SAMPLE;
    const tPedPhrase *phrase = FindPhrase(aBlackCasualFemalePhrases, ARRAY_SIZE(aBlackCasualFemalePhrases), sound);
    if (phrase == nil)
    	return GetGenericFemaleTalkSfx(sound);
    return PickSample(this, *phrase, lastSfx);

`FindPhrase` returns the row with the sound, or `nil`. `PickSample` calls `GetPhrase`, or
returns the fixed sample. Both are `static` functions at the top of the file.

| File | Before | After | Functions changed | Left as they are |
|---|---|---|---|---|
| AudioLogicPedTalkFemale.cpp | 5.97 | 9.38 | 15 | 0 |
| AudioLogicPedTalkMale.cpp | 6.66 | 9.38 | 10 | 1 |
| AudioLogicPedTalkGang.cpp | 6.83 | 7.81 | 5 | 4 |
| AudioLogicPedTalkDistrict.cpp | 7.09 | 9.68 | 9 | 1 |
| AudioLogicPedTalkWorker.cpp | 7.87 | 10.0 | 10 | 0 |
| AudioLogicPedTalkSpecial.cpp | 8.24 | 8.5 | 2 | 4 |
| AudioLogicPedTalk.cpp | 9.09 | 9.09 | 3 | 5 |

What was checked, on a Mac: all seven files compile. A test program was linked once with the
old and once with the new object files. It called 68 functions, all the changed ones among
them, with the sound numbers 0 to 399 and 200 random tables, 16,080,000 calls in all, each
result depending on the last phrase the function chose. The output is the same byte for byte.

What was not checked: `step.py` was not run, so there is no guard result, and there is no
replay. The compiled code cannot be identical, so "identical code" is no evidence for this
change. The runs do not help much either: most of these functions are never executed, or only
in part.

**The recipe.** *Use when* every case of a switch on one value does the same single action and
only constants differ, and the default leaves the function. *How:* one row per case label, in
the order of the switch, constants copied word for word; labels that share a body get a row
each; the default stays in the function. *Not when* a case has a condition, falls through into
another action, sits in an `#if`, or changes something besides the result.

**What the integrator has to decide.** Which evidence counts. A comparison of old and new over
every input, like the one above, is possible because these functions depend only on the sound,
the model, a random table, the entity index and their own last phrase. It would need a tool of
its own in `tools/refactoring`, with a mutation check that a wrong row is found.
