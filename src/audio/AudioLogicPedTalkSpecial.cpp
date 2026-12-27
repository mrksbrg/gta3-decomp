#include "common.h"

#include "AudioManager.h"
#include "DMAudio.h"
#include "General.h"
#include "Ped.h"

struct tPedPhrase
{
	uint16 sound;
	uint32 sample;
	uint32 numSamples;	// 0: always this sample
};

static const tPedPhrase*
FindPhrase(const tPedPhrase *phrases, uint32 numPhrases, uint16 sound)
{
	for (uint32 i = 0; i < numPhrases; i++)
		if (phrases[i].sound == sound)
			return &phrases[i];
	return nil;
}

static uint32
PickSample(cAudioManager *manager, const tPedPhrase &phrase, uint32 &lastSfx)
{
	if (phrase.numSamples == 0)
		return phrase.sample;
	uint32 sfx;
	manager->GetPhrase(sfx, lastSfx, phrase.sample, phrase.numSamples);
	return sfx;
}

static uint32
GetOtherCharacterTalkSfx(cAudioManager *audio, char *modelName, uint16 sound)
{
	if (!CGeneral::faststricmp(modelName, "cat"))
		return audio->GetCatalinaTalkSfx(sound);
	if (!CGeneral::faststricmp(modelName, "bomber"))
		return audio->GetBomberTalkSfx(sound);
	if (!CGeneral::faststricmp(modelName, "s_guard"))
		return audio->GetSecurityGuardTalkSfx(sound);
	if (!CGeneral::faststricmp(modelName, "chunky"))
		return audio->GetChunkyTalkSfx(sound);
	if (!CGeneral::faststricmp(modelName, "asuka"))
		return audio->GetGenericFemaleTalkSfx(sound);
	if (!CGeneral::faststricmp(modelName, "maria"))
		return audio->GetGenericFemaleTalkSfx(sound);
	return audio->GetGenericMaleTalkSfx(sound);
}

uint32
cAudioManager::GetSpecialCharacterTalkSfx(uint32 modelIndex, uint16 sound)
{
	char *modelName = CModelInfo::GetModelInfo(modelIndex)->GetModelName();
	if (!CGeneral::faststricmp(modelName, "eight") || !CGeneral::faststricmp(modelName, "eight2")) 
		return GetEightBallTalkSfx(sound);
	if (!CGeneral::faststricmp(modelName, "frankie"))
		return GetSalvatoreTalkSfx(sound);
	if (!CGeneral::faststricmp(modelName, "misty"))
		return GetMistyTalkSfx(sound);
	if (!CGeneral::faststricmp(modelName, "ojg") || !CGeneral::faststricmp(modelName, "ojg_p"))
		return GetOldJapTalkSfx(sound);
	return GetOtherCharacterTalkSfx(this, modelName, sound);
}

static const tPedPhrase aEightBallPhrases[] = {
	{ SOUND_PED_HANDS_UP, SFX_8BALL_GUN_COOL_1, 2 },
	{ SOUND_PED_ROBBED, SFX_8BALL_MUGGED_1, 2 },
	{ SOUND_PED_ATTACK, SFX_8BALL_FIGHT_1, 6 },
	{ SOUND_PED_EVADE, SFX_8BALL_DODGE_1, 7 },
};

uint32
cAudioManager::GetEightBallTalkSfx(uint16 sound)
{
	static uint32 lastSfx = NO_SAMPLE;

	const tPedPhrase *phrase = FindPhrase(aEightBallPhrases, ARRAY_SIZE(aEightBallPhrases), sound);
	if (phrase == nil)
		return GetGenericMaleTalkSfx(sound);
	return PickSample(this, *phrase, lastSfx);
}

static const tPedPhrase aSalvatorePhrases[] = {
	{ SOUND_PED_HANDS_UP, SFX_SALVATORE_GUN_COOL_1, 4 },
	{ SOUND_PED_ROBBED, SFX_SALVATORE_MUGGED_1, 2 },
	{ SOUND_PED_ATTACK, SFX_SALVATORE_FIGHT_1, 6 },
	{ SOUND_PED_EVADE, SFX_SALVATORE_DODGE_1, 3 },
};

uint32
cAudioManager::GetSalvatoreTalkSfx(uint16 sound)
{
	static uint32 lastSfx = NO_SAMPLE;

	const tPedPhrase *phrase = FindPhrase(aSalvatorePhrases, ARRAY_SIZE(aSalvatorePhrases), sound);
	if (phrase == nil)
		return GetGenericMaleTalkSfx(sound);
	return PickSample(this, *phrase, lastSfx);
}

uint32
cAudioManager::GetMistyTalkSfx(uint16 sound)
{
	uint32 sfx;
	static uint32 lastSfx = NO_SAMPLE;

	switch (sound) {
	case SOUND_PED_HANDS_UP:
		GetPhrase(sfx, lastSfx, SFX_MISTY_GUN_COOL_1, 5);
		break;
	case SOUND_PED_ROBBED:
		GetPhrase(sfx, lastSfx, SFX_MISTY_MUGGED_1, 2);
		break;
	case SOUND_PED_ATTACK:
		GetPhrase(sfx, lastSfx, SFX_MISTY_FIGHT_1, 4);
		break;
	case SOUND_PED_EVADE:
		GetPhrase(sfx, lastSfx, SFX_MISTY_DODGE_1, 5);
		break;
	case SOUND_PED_TAXI_CALL:
		GetPhrase(sfx, lastSfx, SFX_MISTY_HERE_1, 4);
		break;
	default:
		return GetGenericFemaleTalkSfx(sound);
		break;
	}
	return sfx;
}

uint32
cAudioManager::GetOldJapTalkSfx(uint16 sound)
{
	return GetGenericMaleTalkSfx(sound);
}

uint32
cAudioManager::GetCatalinaTalkSfx(uint16 sound)
{
	return GetGenericFemaleTalkSfx(sound);
}

static const tPedPhrase aBomberPhrases[] = {
	{ SOUND_PED_BOMBER, SFX_BOMBERMAN_1, 7 },
};

uint32
cAudioManager::GetBomberTalkSfx(uint16 sound)
{
	static uint32 lastSfx = NO_SAMPLE;

	const tPedPhrase *phrase = FindPhrase(aBomberPhrases, ARRAY_SIZE(aBomberPhrases), sound);
	if (phrase == nil)
		return GetGenericMaleTalkSfx(sound);
	return PickSample(this, *phrase, lastSfx);
}

uint32
cAudioManager::GetSecurityGuardTalkSfx(uint16 sound)
{
	uint32 sfx;
	static uint32 lastSfx = NO_SAMPLE;

	switch (sound) {
	case SOUND_PED_HANDS_UP:
		GetPhrase(sfx, lastSfx, SFX_SECURITY_GUARD_VOICE_1_GUN_COOL_1, 2);
		break;
	case SOUND_PED_HANDS_COWER:
		sfx = SFX_SECURITY_GUARD_VOICE_1_GUN_PANIC_1;
		break;
	case SOUND_PED_CAR_JACKED:
	case SOUND_PED_ANNOYED_DRIVER:
		GetPhrase(sfx, lastSfx, SFX_SECURITY_GUARD_VOICE_1_DRIVER_ABUSE_1, 6);
		break;
	case SOUND_PED_ATTACK:
		GetPhrase(sfx, lastSfx, SFX_SECURITY_GUARD_VOICE_1_FIGHT_1, 2);
		break;
	case SOUND_PED_FLEE_RUN:
#ifdef FIX_BUGS
		sfx = SFX_SECURITY_GUARD_VOICE_1_RUN_FROM_FIGHT_1;
#else
		GetPhrase(sfx, lastSfx, SFX_SECURITY_GUARD_VOICE_1_DRIVER_ABUSE_1, 12);
#endif
		break;
	default:
		return GetGenericMaleTalkSfx(sound);
	}
	return sfx;
}

uint32
cAudioManager::GetChunkyTalkSfx(uint16 sound)
{
	uint32 sfx;
	static uint32 lastSfx = NO_SAMPLE;

	switch (sound)
	{
	case SOUND_PED_DEATH:
		return SFX_CHUNKY_DEATH;
	case SOUND_PED_FLEE_RUN:
		GetPhrase(sfx, lastSfx, SFX_CHUNKY_RUN_1, 5);
		break;
	default:
		return GetGenericMaleTalkSfx(sound);
	}

	return sfx;
}
