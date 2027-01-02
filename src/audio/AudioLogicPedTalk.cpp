#include "common.h"

#include "AudioManager.h"
#include "audio_enums.h"

#include "DMAudio.h"
#include "General.h"
#include "ModelIndices.h"
#include "Ped.h"
#include "PlayerPed.h"
#include "World.h"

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

static void
AvoidLastPhrase(uint32 &phrase, uint32 prevPhrase, uint32 sample, uint32 maxOffset)
{
	// check if the same sfx like last time, if yes, then try use next one,
	// if exceeded range, then choose first available sample
	if (phrase == prevPhrase && ++phrase >= sample + maxOffset)
		phrase = sample;
}

static uint32
FindRandomOffset(cAudioManager *audio, uint32 maxOffset)
{
	return audio->m_anRandomTable[audio->m_sQueueSample.m_nEntityIndex & 3] % maxOffset;
}

void
cAudioManager::GetPhrase(uint32 &phrase, uint32 &prevPhrase, uint32 sample, uint32 maxOffset)
{
	phrase = sample + FindRandomOffset(this, maxOffset);

	AvoidLastPhrase(phrase, prevPhrase, sample, maxOffset);
	prevPhrase = phrase;
}

uint32
cAudioManager::GetPlayerTalkSfx(uint16 sound)
{
	uint32 sfx;
	static uint32 lastSfx = NO_SAMPLE;

	switch (sound) {
	case SOUND_PED_DAMAGE:
		GetPhrase(sfx, lastSfx, SFX_CLAUDE_HIGH_DAMAGE_GRUNT_1, 11);
		break;
	case SOUND_PED_HIT:
		GetPhrase(sfx, lastSfx, SFX_CLAUDE_LOW_DAMAGE_GRUNT_1, 10);
		break;
	case SOUND_PED_LAND:
		GetPhrase(sfx, lastSfx, SFX_CLAUDE_HIT_GROUND_GRUNT_1, 6);
		break;
	default:
		sfx = NO_SAMPLE;
		break;
	}
	return sfx;
}

static bool
IsArrestedOrDead(PedState pedState)
{
	return pedState == PED_ARRESTED || pedState == PED_DEAD || pedState == PED_DIE;
}

static bool
IsPlayerArrestedOrDead(void)
{
	return IsArrestedOrDead(FindPlayerPed()->m_nPedState);
}

struct tPoliceSamples
{
	uint32 sample;
	uint32 numSamples;
};

// What the police of one kind say
struct tPoliceVoices
{
	uint16 arrestSound;
	tPoliceSamples arrest;
	uint16 pursuitSound;
	tPoliceSamples pursuit;
	int32 samplesPerVoice;
	int32 numVoices;
};

static uint32
GetPoliceTalkSfx(cAudioManager *audio, uint16 sound, const tPoliceVoices &voices, uint32 &lastSfx)
{
	uint32 sfx;

	if (sound == voices.arrestSound) {
		audio->GetPhrase(sfx, lastSfx, voices.arrest.sample, voices.arrest.numSamples);
	} else if (sound == voices.pursuitSound) {
		if (IsPlayerArrestedOrDead())
			return NO_SAMPLE;
		audio->GetPhrase(sfx, lastSfx, voices.pursuit.sample, voices.pursuit.numSamples);
	} else {
		return audio->GetGenericMaleTalkSfx(sound);
	}

	return voices.samplesPerVoice * (audio->m_sQueueSample.m_nEntityIndex % voices.numVoices) + sfx;
}

uint32
cAudioManager::GetCopTalkSfx(uint16 sound)
{
	static const tPoliceVoices voices = { SOUND_PED_ARREST_COP, { SFX_COP_VOICE_1_ARREST_1, 6 }, SOUND_PED_PURSUIT_COP, { SFX_COP_VOICE_1_CHASE_1, 7 }, SFX_COP_VOICE_2_ARREST_1 - SFX_COP_VOICE_1_ARREST_1, 5 };
	static uint32 lastSfx = NO_SAMPLE;

	return GetPoliceTalkSfx(this, sound, voices, lastSfx);
}

uint32
cAudioManager::GetSwatTalkSfx(uint16 sound)
{
	static const tPoliceVoices voices = { SOUND_PED_ARREST_SWAT, { SFX_SWAT_VOICE_1_CHASE_1, 6 }, SOUND_PED_PURSUIT_SWAT, { SFX_SWAT_VOICE_1_CHASE_1, 6 }, SFX_SWAT_VOICE_2_CHASE_1 - SFX_SWAT_VOICE_1_CHASE_1, 4 };
	static uint32 lastSfx = NO_SAMPLE;

	return GetPoliceTalkSfx(this, sound, voices, lastSfx);
}

uint32
cAudioManager::GetFBITalkSfx(uint16 sound)
{
	static const tPoliceVoices voices = { SOUND_PED_ARREST_FBI, { SFX_FBI_VOICE_1_CHASE_1, 6 }, SOUND_PED_PURSUIT_FBI, { SFX_FBI_VOICE_1_CHASE_1, 6 }, SFX_FBI_VOICE_2_CHASE_1 - SFX_FBI_VOICE_1_CHASE_1, 3 };
	static uint32 lastSfx = NO_SAMPLE;

	return GetPoliceTalkSfx(this, sound, voices, lastSfx);
}

uint32
cAudioManager::GetArmyTalkSfx(uint16 sound)
{
	uint32 sfx;
	static uint32 lastSfx = NO_SAMPLE;

	switch(sound) {
	case SOUND_PED_PURSUIT_ARMY:
		if (IsPlayerArrestedOrDead()) return NO_SAMPLE;
		GetPhrase(sfx, lastSfx, SFX_ARMY_VOICE_1_CHASE_1, 15);
		break;
	default: return GetGenericMaleTalkSfx(sound);
	}

	return (SFX_ARMY_VOICE_2_CHASE_1 - SFX_ARMY_VOICE_1_CHASE_1) * (m_sQueueSample.m_nEntityIndex % 2) + sfx;
}

uint32
cAudioManager::GetMedicTalkSfx(uint16 sound)
{
	uint32 sfx;
	static uint32 lastSfx = NO_SAMPLE;

	switch (sound) {
	case SOUND_PED_HANDS_COWER:
		GetPhrase(sfx, lastSfx, SFX_MEDIC_VOICE_1_GUN_PANIC_1, 5);
		break;
	case SOUND_PED_CAR_JACKED:
		GetPhrase(sfx, lastSfx, SFX_MEDIC_VOICE_1_CARJACKED_1, 5);
		break;
	case SOUND_PED_HEALING:
		GetPhrase(sfx, lastSfx, SFX_MEDIC_VOICE_1_AT_VICTIM_1, 12);
		break;
	case SOUND_PED_LEAVE_VEHICLE:
		GetPhrase(sfx, lastSfx, SFX_MEDIC_VOICE_1_GET_OUT_VAN_CHAT_1, 9);
		break;
	case SOUND_PED_FLEE_RUN:
		GetPhrase(sfx, lastSfx, SFX_MEDIC_VOICE_1_RUN_FROM_FIGHT_1, 6);
		break;
	default:
		return GetGenericMaleTalkSfx(sound);
	}
	return (SFX_MEDIC_VOICE_2_GUN_PANIC_1 - SFX_MEDIC_VOICE_1_GUN_PANIC_1) * (m_sQueueSample.m_nEntityIndex % 2) + sfx;
}

uint32
cAudioManager::GetFiremanTalkSfx(uint16 sound)
{
	return GetGenericMaleTalkSfx(sound);
}

uint32
cAudioManager::GetAsianTaxiDriverTalkSfx(uint16 sound)
{
	uint32 sfx;
	static uint32 lastSfx = NO_SAMPLE;

	switch (sound) {
	case SOUND_PED_CAR_JACKED:
		GetPhrase(sfx, lastSfx, SFX_ASIAN_TAXI_DRIVER_VOICE_1_CARJACKED_1, 7);
		break;
	case SOUND_PED_ANNOYED_DRIVER:
		GetPhrase(sfx, lastSfx, SFX_ASIAN_TAXI_DRIVER_VOICE_1_DRIVER_ABUSE_1, 6);
		break;
	default:
		return GetGenericMaleTalkSfx(sound);
	}

	return (SFX_ASIAN_TAXI_DRIVER_VOICE_2_DRIVER_ABUSE_1 - SFX_ASIAN_TAXI_DRIVER_VOICE_1_DRIVER_ABUSE_1) * (m_sQueueSample.m_nEntityIndex % 2) + sfx;
}

static const tPedPhrase aPimpPhrases[] = {
	{ SOUND_PED_HANDS_UP, SFX_PIMP_GUN_COOL_1, 7 },
	{ SOUND_PED_CAR_JACKED, SFX_PIMP_CARJACKED_1, 4 },
	{ SOUND_PED_DEFEND, SFX_PIMP_FIGHT_1, 9 },
	{ SOUND_PED_EVADE, SFX_PIMP_DODGE_1, 6 },
	{ SOUND_PED_ANNOYED_DRIVER, SFX_PIMP_DRIVER_ABUSE_1, 5 },
	{ SOUND_PED_CHAT_EVENT, SFX_PIMP_SHOCKED_1, 2 },
	{ SOUND_PED_CHAT, SFX_PIMP_CHAT_1, 17 },
};

uint32
cAudioManager::GetPimpTalkSfx(uint16 sound)
{
	static uint32 lastSfx = NO_SAMPLE;

	const tPedPhrase *phrase = FindPhrase(aPimpPhrases, ARRAY_SIZE(aPimpPhrases), sound);
	if (phrase == nil)
		return GetGenericMaleTalkSfx(sound);
	return PickSample(this, *phrase, lastSfx);
}
