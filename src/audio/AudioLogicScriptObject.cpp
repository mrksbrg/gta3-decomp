#include "common.h"

#include "AudioManager.h"
#include "audio_enums.h"

#include "DMAudio.h"
#include "Entity.h"
#include "Fire.h"
#include "PlayerPed.h"
#include "Replay.h"
#include "SurfaceTable.h"
#include "sampman.h"
#include "AudioLogicScriptObjectShared.h"

extern uint32 gPornNextTime;
extern uint32 gSawMillNextTime;
extern uint32 gShopNextTime;
extern uint32 gAirportNextTime;
extern uint32 gCinemaNextTime;
extern uint32 gDocksNextTime;
extern uint32 gHomeNextTime;
extern uint32 gCellNextTime;

static bool
IsFireAudible(uint8 i)
{
	return gFireManager.m_aFires[i].m_bIsOngoing && gFireManager.m_aFires[i].m_bAudioSet;
}

static uint8
SetFireSample(cAudioManager *audio, CEntity *entity, uint8 i)
{
	uint8 Vol;
	if (entity) {
		switch (entity->GetType()) {
		case ENTITY_TYPE_BUILDING:
			audio->m_sQueueSample.m_MaxDistance = FIRE_BUILDING_MAX_DIST;
			audio->m_sQueueSample.m_nSampleIndex = SFX_CAR_ON_FIRE;
			Vol = FIRE_BUILDING_VOLUME;
			audio->m_sQueueSample.m_nFrequency = 8 * SampleManager.GetSampleBaseFrequency(SFX_CAR_ON_FIRE) / 10;
			audio->m_sQueueSample.m_nFrequency += i * (audio->m_sQueueSample.m_nFrequency >> 6);
			audio->m_sQueueSample.m_nPriority = 6;
			break;
		case ENTITY_TYPE_PED:
			audio->m_sQueueSample.m_MaxDistance = FIRE_PED_MAX_DIST;
			audio->m_sQueueSample.m_nSampleIndex = SFX_PED_ON_FIRE;
			audio->m_sQueueSample.m_nFrequency = SampleManager.GetSampleBaseFrequency(SFX_PED_ON_FIRE);
			Vol = FIRE_PED_VOLUME;
			audio->m_sQueueSample.m_nFrequency += i * (audio->m_sQueueSample.m_nFrequency >> 6);
			audio->m_sQueueSample.m_nPriority = 10;
			break;
		default:
			audio->m_sQueueSample.m_MaxDistance = FIRE_DEFAULT_MAX_DIST;
			audio->m_sQueueSample.m_nSampleIndex = SFX_CAR_ON_FIRE;
			audio->m_sQueueSample.m_nFrequency = SampleManager.GetSampleBaseFrequency(SFX_CAR_ON_FIRE);
			audio->m_sQueueSample.m_nFrequency += i * (audio->m_sQueueSample.m_nFrequency >> 6);
			Vol = FIRE_DEFAULT_VOLUME;
			audio->m_sQueueSample.m_nPriority = 8;
		}
	} else {
		audio->m_sQueueSample.m_MaxDistance = FIRE_DEFAULT_MAX_DIST;
		audio->m_sQueueSample.m_nSampleIndex = SFX_CAR_ON_FIRE;
		audio->m_sQueueSample.m_nFrequency = SampleManager.GetSampleBaseFrequency(SFX_CAR_ON_FIRE);
		audio->m_sQueueSample.m_nFrequency += i * (audio->m_sQueueSample.m_nFrequency >> 6);
		Vol = FIRE_DEFAULT_VOLUME;
		audio->m_sQueueSample.m_nPriority = 8;
	}
	return Vol;
}

void
cAudioManager::ProcessFires(int32 id)
{
	CEntity *entity;
	uint8 Vol;
	float distSquared;

	for (uint8 i = 0; i < NUM_FIRES; i++) {
		if (!(IsFireAudible(i)))
			continue;

		entity = gFireManager.m_aFires[i].m_pEntity;
		Vol = SetFireSample(this, entity, i);
		m_sQueueSample.m_vecPos = gFireManager.m_aFires[i].m_vecPos;
		distSquared = GetDistanceSquared(m_sQueueSample.m_vecPos);
		if (!(distSquared < SQR(m_sQueueSample.m_MaxDistance)))
			continue;

		m_sQueueSample.m_fDistance = Sqrt(distSquared);
		m_sQueueSample.m_nVolume = ComputeVolume(Vol, m_sQueueSample.m_MaxDistance, m_sQueueSample.m_fDistance);
		if (!(m_sQueueSample.m_nVolume > 0))
			continue;

		m_sQueueSample.m_nCounter = i;
		m_sQueueSample.m_nBankIndex = SFX_BANK_0;
		m_sQueueSample.m_fSpeedMultiplier = 2.0f;
		m_sQueueSample.m_nFramesToPlay = 10;
		m_sQueueSample.m_bIs2D = FALSE;
		m_sQueueSample.m_nLoopCount = 0;
		m_sQueueSample.m_bStatic = FALSE;
		SET_EMITTING_VOLUME(Vol);
		SET_LOOP_OFFSETS(m_sQueueSample.m_nSampleIndex)
		m_sQueueSample.m_bReverb = TRUE;
		SET_SOUND_REFLECTION(FALSE);
		AddSampleToRequestedQueue();
	}
}

void
cAudioManager::ProcessScriptObject(int32 id)
{
	cAudioScriptObject *entity = (cAudioScriptObject *)m_asAudioEntities[id].m_pEntity;
	if (entity != nil) {
		m_sQueueSample.m_vecPos = entity->Posn;
		if (m_asAudioEntities[id].m_AudioEvents == 1)
			ProcessOneShotScriptObject(m_asAudioEntities[id].m_awAudioEvent[0]);
		else
			ProcessLoopingScriptObject(entity->AudioId);
	}
}

void
cAudioManager::RequestLoopingScriptObject(uint8 Vol, float maxDistSquared, bool8 bLoadBank)
{
	float distSquared;

	distSquared = GetDistanceSquared(m_sQueueSample.m_vecPos);
	if (distSquared < maxDistSquared) {
		m_sQueueSample.m_fDistance = Sqrt(distSquared);
		m_sQueueSample.m_nVolume = ComputeVolume(Vol, m_sQueueSample.m_MaxDistance, m_sQueueSample.m_fDistance);
		if (m_sQueueSample.m_nVolume > 0) {
#ifdef GTA_PS2
			if (bLoadBank && !LoadBankIfNecessary(m_sQueueSample.m_nBankIndex))
				return;
#endif
			m_sQueueSample.m_nCounter = 0;
			m_sQueueSample.m_bIs2D = FALSE;
			m_sQueueSample.m_nLoopCount = 0;
			m_sQueueSample.m_bStatic = FALSE;
			m_sQueueSample.m_bReverb = TRUE;
			SET_EMITTING_VOLUME(Vol);
			SET_LOOP_OFFSETS(m_sQueueSample.m_nSampleIndex)
			SET_SOUND_REFLECTION(FALSE);
			AddSampleToRequestedQueue();
		}
	}
}

typedef void (cAudioManager::*ProcessFunction)(uint8 sound);

struct tScriptSoundWithFunction
{
	uint8 sound;
	ProcessFunction process;
};

static const tScriptSoundWithFunction aScriptSoundsWithFunction[] = {
	{ SCRIPT_SOUND_PORN_CINEMA_1_S, &cAudioManager::ProcessPornCinema },
	{ SCRIPT_SOUND_PORN_CINEMA_1_L, &cAudioManager::ProcessPornCinema },
	{ SCRIPT_SOUND_PORN_CINEMA_2_S, &cAudioManager::ProcessPornCinema },
	{ SCRIPT_SOUND_PORN_CINEMA_2_L, &cAudioManager::ProcessPornCinema },
	{ SCRIPT_SOUND_PORN_CINEMA_3_S, &cAudioManager::ProcessPornCinema },
	{ SCRIPT_SOUND_PORN_CINEMA_3_L, &cAudioManager::ProcessPornCinema },
	{ SCRIPT_SOUND_MISTY_SEX_S, &cAudioManager::ProcessPornCinema },
	{ SCRIPT_SOUND_MISTY_SEX_L, &cAudioManager::ProcessPornCinema },
	{ SCRIPT_SOUND_WORK_SHOP_LOOP_S, &cAudioManager::ProcessWorkShopScriptObject },
	{ SCRIPT_SOUND_WORK_SHOP_LOOP_L, &cAudioManager::ProcessWorkShopScriptObject },
	{ SCRIPT_SOUND_SAWMILL_LOOP_S, &cAudioManager::ProcessSawMillScriptObject },
	{ SCRIPT_SOUND_SAWMILL_LOOP_L, &cAudioManager::ProcessSawMillScriptObject },
	{ SCRIPT_SOUND_LAUNDERETTE_LOOP_S, &cAudioManager::ProcessLaunderetteScriptObject },
	{ SCRIPT_SOUND_LAUNDERETTE_LOOP_L, &cAudioManager::ProcessLaunderetteScriptObject },
	{ SCRIPT_SOUND_SHOP_LOOP_S, &cAudioManager::ProcessShopScriptObject },
	{ SCRIPT_SOUND_SHOP_LOOP_L, &cAudioManager::ProcessShopScriptObject },
	{ SCRIPT_SOUND_AIRPORT_LOOP_S, &cAudioManager::ProcessAirportScriptObject },
	{ SCRIPT_SOUND_AIRPORT_LOOP_L, &cAudioManager::ProcessAirportScriptObject },
	{ SCRIPT_SOUND_CINEMA_LOOP_S, &cAudioManager::ProcessCinemaScriptObject },
	{ SCRIPT_SOUND_CINEMA_LOOP_L, &cAudioManager::ProcessCinemaScriptObject },
	{ SCRIPT_SOUND_DOCKS_LOOP_S, &cAudioManager::ProcessDocksScriptObject },
	{ SCRIPT_SOUND_DOCKS_LOOP_L, &cAudioManager::ProcessDocksScriptObject },
	{ SCRIPT_SOUND_HOME_LOOP_S, &cAudioManager::ProcessHomeScriptObject },
	{ SCRIPT_SOUND_HOME_LOOP_L, &cAudioManager::ProcessHomeScriptObject },
	{ SCRIPT_SOUND_POLICE_CELL_BEATING_LOOP_S, &cAudioManager::ProcessPoliceCellBeatingScriptObject },
	{ SCRIPT_SOUND_POLICE_CELL_BEATING_LOOP_L, &cAudioManager::ProcessPoliceCellBeatingScriptObject },
};

struct tLoopingScriptSound
{
	uint8 sound;
	int32 maxDistance;
	uint32 sampleIndex;
	uint8 bankIndex;
	uint8 volume;
	uint32 priority;
	uint32 framesToPlay;
};

static const tLoopingScriptSound aLoopingScriptSounds[] = {
	{ SCRIPT_SOUND_BANK_ALARM_LOOP_L, SCRIPT_OBJECT_LONG_MAX_DIST, SFX_BANK_ALARM_1, SFX_BANK_BUILDING_BANK_ALARM, SCRIPT_OBJECT_BANK_ALARM_VOLUME, 2, 3 },
	{ SCRIPT_SOUND_BANK_ALARM_LOOP_S, SCRIPT_OBJECT_SHORT_MAX_DIST, SFX_BANK_ALARM_1, SFX_BANK_BUILDING_BANK_ALARM, SCRIPT_OBJECT_BANK_ALARM_VOLUME, 2, 3 },
	{ SCRIPT_SOUND_POLICE_BALL_LOOP_L, SCRIPT_OBJECT_LONG_MAX_DIST, SFX_POLICE_BALL_1, SFX_BANK_BUILDING_POLICE_BALL, SCRIPT_OBJECT_DEFAULT_VOLUME, 2, 3 },
	{ SCRIPT_SOUND_POLICE_BALL_LOOP_S, SCRIPT_OBJECT_SHORT_MAX_DIST, SFX_POLICE_BALL_1, SFX_BANK_BUILDING_POLICE_BALL, SCRIPT_OBJECT_DEFAULT_VOLUME, 2, 3 },
	{ SCRIPT_SOUND_PARTY_1_LOOP_L, SCRIPT_OBJECT_LONG_MAX_DIST, SFX_CLUB_1, SFX_BANK_BUILDING_CLUB_1, SCRIPT_OBJECT_DEFAULT_VOLUME, 3, 3 },
	{ SCRIPT_SOUND_PARTY_1_LOOP_S, SCRIPT_OBJECT_SHORT_MAX_DIST, SFX_CLUB_1, SFX_BANK_BUILDING_CLUB_1, SCRIPT_OBJECT_DEFAULT_VOLUME, 3, 3 },
	{ SCRIPT_SOUND_PARTY_2_LOOP_L, SCRIPT_OBJECT_LONG_MAX_DIST, SFX_CLUB_2, SFX_BANK_BUILDING_CLUB_2, SCRIPT_OBJECT_DEFAULT_VOLUME, 3, 3 },
	{ SCRIPT_SOUND_PARTY_2_LOOP_S, SCRIPT_OBJECT_SHORT_MAX_DIST, SFX_CLUB_2, SFX_BANK_BUILDING_CLUB_2, SCRIPT_OBJECT_DEFAULT_VOLUME, 3, 3 },
	{ SCRIPT_SOUND_PARTY_3_LOOP_L, SCRIPT_OBJECT_LONG_MAX_DIST, SFX_CLUB_3, SFX_BANK_BUILDING_CLUB_3, SCRIPT_OBJECT_DEFAULT_VOLUME, 3, 3 },
	{ SCRIPT_SOUND_PARTY_3_LOOP_S, SCRIPT_OBJECT_SHORT_MAX_DIST, SFX_CLUB_3, SFX_BANK_BUILDING_CLUB_3, SCRIPT_OBJECT_DEFAULT_VOLUME, 3, 3 },
	{ SCRIPT_SOUND_PARTY_4_LOOP_L, SCRIPT_OBJECT_LONG_MAX_DIST, SFX_CLUB_4, SFX_BANK_BUILDING_CLUB_4, SCRIPT_OBJECT_DEFAULT_VOLUME, 3, 3 },
	{ SCRIPT_SOUND_PARTY_4_LOOP_S, SCRIPT_OBJECT_SHORT_MAX_DIST, SFX_CLUB_4, SFX_BANK_BUILDING_CLUB_4, SCRIPT_OBJECT_DEFAULT_VOLUME, 3, 3 },
	{ SCRIPT_SOUND_PARTY_5_LOOP_L, SCRIPT_OBJECT_LONG_MAX_DIST, SFX_CLUB_5, SFX_BANK_BUILDING_CLUB_5, SCRIPT_OBJECT_DEFAULT_VOLUME, 3, 3 },
	{ SCRIPT_SOUND_PARTY_5_LOOP_S, SCRIPT_OBJECT_SHORT_MAX_DIST, SFX_CLUB_5, SFX_BANK_BUILDING_CLUB_5, SCRIPT_OBJECT_DEFAULT_VOLUME, 3, 3 },
	{ SCRIPT_SOUND_PARTY_6_LOOP_L, SCRIPT_OBJECT_LONG_MAX_DIST, SFX_CLUB_6, SFX_BANK_BUILDING_CLUB_6, SCRIPT_OBJECT_DEFAULT_VOLUME, 3, 3 },
	{ SCRIPT_SOUND_PARTY_6_LOOP_S, SCRIPT_OBJECT_SHORT_MAX_DIST, SFX_CLUB_6, SFX_BANK_BUILDING_CLUB_6, SCRIPT_OBJECT_DEFAULT_VOLUME, 3, 3 },
	{ SCRIPT_SOUND_PARTY_7_LOOP_L, SCRIPT_OBJECT_LONG_MAX_DIST, SFX_CLUB_7, SFX_BANK_BUILDING_CLUB_7, SCRIPT_OBJECT_DEFAULT_VOLUME, 3, 3 },
	{ SCRIPT_SOUND_PARTY_7_LOOP_S, SCRIPT_OBJECT_SHORT_MAX_DIST, SFX_CLUB_7, SFX_BANK_BUILDING_CLUB_7, SCRIPT_OBJECT_DEFAULT_VOLUME, 3, 3 },
	{ SCRIPT_SOUND_PARTY_8_LOOP_L, SCRIPT_OBJECT_LONG_MAX_DIST, SFX_CLUB_8, SFX_BANK_BUILDING_CLUB_8, SCRIPT_OBJECT_DEFAULT_VOLUME, 3, 3 },
	{ SCRIPT_SOUND_PARTY_8_LOOP_S, SCRIPT_OBJECT_SHORT_MAX_DIST, SFX_CLUB_8, SFX_BANK_BUILDING_CLUB_8, SCRIPT_OBJECT_DEFAULT_VOLUME, 3, 3 },
	{ SCRIPT_SOUND_PARTY_9_LOOP_L, SCRIPT_OBJECT_LONG_MAX_DIST, SFX_CLUB_9, SFX_BANK_BUILDING_CLUB_9, SCRIPT_OBJECT_DEFAULT_VOLUME, 3, 3 },
	{ SCRIPT_SOUND_PARTY_9_LOOP_S, SCRIPT_OBJECT_SHORT_MAX_DIST, SFX_CLUB_9, SFX_BANK_BUILDING_CLUB_9, SCRIPT_OBJECT_DEFAULT_VOLUME, 3, 3 },
	{ SCRIPT_SOUND_PARTY_10_LOOP_L, SCRIPT_OBJECT_LONG_MAX_DIST, SFX_CLUB_10, SFX_BANK_BUILDING_CLUB_10, SCRIPT_OBJECT_DEFAULT_VOLUME, 3, 3 },
	{ SCRIPT_SOUND_PARTY_10_LOOP_S, SCRIPT_OBJECT_SHORT_MAX_DIST, SFX_CLUB_10, SFX_BANK_BUILDING_CLUB_10, SCRIPT_OBJECT_DEFAULT_VOLUME, 3, 3 },
	{ SCRIPT_SOUND_PARTY_11_LOOP_L, SCRIPT_OBJECT_LONG_MAX_DIST, SFX_CLUB_11, SFX_BANK_BUILDING_CLUB_11, SCRIPT_OBJECT_DEFAULT_VOLUME, 3, 3 },
	{ SCRIPT_SOUND_PARTY_11_LOOP_S, SCRIPT_OBJECT_SHORT_MAX_DIST, SFX_CLUB_11, SFX_BANK_BUILDING_CLUB_11, SCRIPT_OBJECT_DEFAULT_VOLUME, 3, 3 },
	{ SCRIPT_SOUND_PARTY_12_LOOP_L, SCRIPT_OBJECT_LONG_MAX_DIST, SFX_CLUB_12, SFX_BANK_BUILDING_CLUB_12, SCRIPT_OBJECT_DEFAULT_VOLUME, 3, 3 },
	{ SCRIPT_SOUND_PARTY_12_LOOP_S, SCRIPT_OBJECT_SHORT_MAX_DIST, SFX_CLUB_12, SFX_BANK_BUILDING_CLUB_12, SCRIPT_OBJECT_DEFAULT_VOLUME, 3, 3 },
	{ SCRIPT_SOUND_PARTY_13_LOOP_L, SCRIPT_OBJECT_LONG_MAX_DIST, SFX_CLUB_RAGGA, SFX_BANK_BUILDING_CLUB_RAGGA, SCRIPT_OBJECT_DEFAULT_VOLUME, 3, 3 },
	{ SCRIPT_SOUND_PARTY_13_LOOP_S, SCRIPT_OBJECT_SHORT_MAX_DIST, SFX_CLUB_RAGGA, SFX_BANK_BUILDING_CLUB_RAGGA, SCRIPT_OBJECT_DEFAULT_VOLUME, 3, 3 },
	{ SCRIPT_SOUND_STRIP_CLUB_LOOP_1_L, SCRIPT_OBJECT_LONG_MAX_DIST, SFX_STRIP_CLUB_1, SFX_BANK_BUILDING_STRIP_CLUB_1, SCRIPT_OBJECT_DEFAULT_VOLUME, 3, 3 },
	{ SCRIPT_SOUND_STRIP_CLUB_LOOP_1_S, SCRIPT_OBJECT_SHORT_MAX_DIST, SFX_STRIP_CLUB_1, SFX_BANK_BUILDING_STRIP_CLUB_1, SCRIPT_OBJECT_DEFAULT_VOLUME, 3, 3 },
	{ SCRIPT_SOUND_STRIP_CLUB_LOOP_2_L, SCRIPT_OBJECT_LONG_MAX_DIST, SFX_STRIP_CLUB_2, SFX_BANK_BUILDING_STRIP_CLUB_2, SCRIPT_OBJECT_DEFAULT_VOLUME, 3, 3 },
	{ SCRIPT_SOUND_STRIP_CLUB_LOOP_2_S, SCRIPT_OBJECT_SHORT_MAX_DIST, SFX_STRIP_CLUB_2, SFX_BANK_BUILDING_STRIP_CLUB_2, SCRIPT_OBJECT_DEFAULT_VOLUME, 3, 3 },
	{ SCRIPT_SOUND_PARTY_1_LOOP, SCRIPT_OBJECT_LONG_MAX_DIST, SFX_CLUB_1, SFX_BANK_BUILDING_CLUB_1, SCRIPT_OBJECT_DEFAULT_VOLUME, 3, 3 },	// BUG? Shouldn't this be Frankie piano?
	{ SCRIPT_SOUND_FRANKIE_PIANO, SCRIPT_OBJECT_SHORT_MAX_DIST, SFX_PIANO_BAR_1, SFX_BANK_BUILDING_PIANO_BAR, SCRIPT_OBJECT_DEFAULT_VOLUME, 3, 3 },
	{ SCRIPT_SOUND_DOG_FOOD_FACTORY_L, SCRIPT_OBJECT_LONG_MAX_DIST, SFX_DOG_FOOD_FACTORY, SFX_BANK_BUILDING_DOG_FOOD_FACTORY, SCRIPT_OBJECT_RESAURANT_VOLUME, 6, 3 },
	{ SCRIPT_SOUND_DOG_FOOD_FACTORY_S, SCRIPT_OBJECT_SHORT_MAX_DIST, SFX_DOG_FOOD_FACTORY, SFX_BANK_BUILDING_DOG_FOOD_FACTORY, SCRIPT_OBJECT_RESAURANT_VOLUME, 6, 3 },
	{ SCRIPT_SOUND_CHINATOWN_RESTAURANT_L, SCRIPT_OBJECT_LONG_MAX_DIST, SFX_RESTAURANT_CHINATOWN, SFX_BANK_BUILDING_RESTAURANT_CHINATOWN, SCRIPT_OBJECT_RESAURANT_VOLUME, 3, 3 },
	{ SCRIPT_SOUND_CHINATOWN_RESTAURANT_S, SCRIPT_OBJECT_SHORT_MAX_DIST, SFX_RESTAURANT_CHINATOWN, SFX_BANK_BUILDING_RESTAURANT_CHINATOWN, SCRIPT_OBJECT_RESAURANT_VOLUME, 3, 3 },
	{ SCRIPT_SOUND_CIPRIANI_RESAURANT_L, SCRIPT_OBJECT_LONG_MAX_DIST, SFX_RESTAURANT_ITALY, SFX_BANK_BUILDING_RESTAURANT_ITALY, SCRIPT_OBJECT_RESAURANT_VOLUME, 3, 3 },
	{ SCRIPT_SOUND_CIPRIANI_RESAURANT_S, SCRIPT_OBJECT_SHORT_MAX_DIST, SFX_RESTAURANT_ITALY, SFX_BANK_BUILDING_RESTAURANT_ITALY, SCRIPT_OBJECT_RESAURANT_VOLUME, 3, 3 },
	{ SCRIPT_SOUND_47_L, SCRIPT_OBJECT_LONG_MAX_DIST, SFX_RESTAURANT_GENERIC_1, SFX_BANK_BUILDING_RESTAURANT_GENERIC_1, SCRIPT_OBJECT_RESAURANT_VOLUME, 3, 3 },
	{ SCRIPT_SOUND_46_S, SCRIPT_OBJECT_SHORT_MAX_DIST, SFX_RESTAURANT_GENERIC_1, SFX_BANK_BUILDING_RESTAURANT_GENERIC_1, SCRIPT_OBJECT_RESAURANT_VOLUME, 3, 3 },
	{ SCRIPT_SOUND_MARCO_BISTRO_L, SCRIPT_OBJECT_LONG_MAX_DIST, SFX_RESTAURANT_GENERIC_2, SFX_BANK_BUILDING_RESTAURANT_GENERIC_2, SCRIPT_OBJECT_RESAURANT_VOLUME, 3, 3 },
	{ SCRIPT_SOUND_MARCO_BISTRO_S, SCRIPT_OBJECT_SHORT_MAX_DIST, SFX_RESTAURANT_GENERIC_2, SFX_BANK_BUILDING_RESTAURANT_GENERIC_2, SCRIPT_OBJECT_RESAURANT_VOLUME, 3, 3 },
	{ SCRIPT_SOUND_RAVE_LOOP_INDUSTRIAL_L, SCRIPT_OBJECT_LONG_MAX_DIST, SFX_RAVE_INDUSTRIAL, SFX_BANK_BUILDING_RAVE_INDUSTRIAL, SCRIPT_OBJECT_DEFAULT_VOLUME, 3, 3 },
	{ SCRIPT_SOUND_RAVE_LOOP_INDUSTRIAL_S, SCRIPT_OBJECT_SHORT_MAX_DIST, SFX_RAVE_INDUSTRIAL, SFX_BANK_BUILDING_RAVE_INDUSTRIAL, SCRIPT_OBJECT_DEFAULT_VOLUME, 3, 3 },
	{ SCRIPT_SOUND_RAVE_1_LOOP_L, SCRIPT_OBJECT_LONG_MAX_DIST, SFX_RAVE_COMMERCIAL, SFX_BANK_BUILDING_RAVE_COMMERCIAL, SCRIPT_OBJECT_DEFAULT_VOLUME, 3, 3 },
	{ SCRIPT_SOUND_RAVE_2_LOOP_L, SCRIPT_OBJECT_LONG_MAX_DIST, SFX_RAVE_COMMERCIAL, SFX_BANK_BUILDING_RAVE_COMMERCIAL, SCRIPT_OBJECT_DEFAULT_VOLUME, 3, 3 },
	{ SCRIPT_SOUND_RAVE_1_LOOP_S, SCRIPT_OBJECT_SHORT_MAX_DIST, SFX_RAVE_COMMERCIAL, SFX_BANK_BUILDING_RAVE_COMMERCIAL, SCRIPT_OBJECT_DEFAULT_VOLUME, 3, 3 },
	{ SCRIPT_SOUND_RAVE_2_LOOP_S, SCRIPT_OBJECT_SHORT_MAX_DIST, SFX_RAVE_COMMERCIAL, SFX_BANK_BUILDING_RAVE_COMMERCIAL, SCRIPT_OBJECT_DEFAULT_VOLUME, 3, 3 },
	{ SCRIPT_SOUND_RAVE_3_LOOP_L, SCRIPT_OBJECT_LONG_MAX_DIST, SFX_RAVE_SUBURBAN, SFX_BANK_BUILDING_RAVE_SUBURBAN, SCRIPT_OBJECT_DEFAULT_VOLUME, 3, 3 },
	{ SCRIPT_SOUND_RAVE_3_LOOP_S, SCRIPT_OBJECT_SHORT_MAX_DIST, SFX_RAVE_SUBURBAN, SFX_BANK_BUILDING_RAVE_SUBURBAN, SCRIPT_OBJECT_DEFAULT_VOLUME, 3, 3 },
};

static bool
ProcessScriptSoundWithFunction(cAudioManager *audio, uint8 sound)
{
	for (const tScriptSoundWithFunction &scriptSound : aScriptSoundsWithFunction) {
		if (scriptSound.sound == sound) {
			(audio->*scriptSound.process)(sound);
			return true;
		}
	}

	return false;
}

void
cAudioManager::ProcessLoopingScriptObject(uint8 sound)
{
	uint8 Vol;
	float maxDistSquared;
	bool8 bLoadBank = FALSE;

	if (ProcessScriptSoundWithFunction(this, sound))
		return;

	for (const tLoopingScriptSound &settings : aLoopingScriptSounds) {
		if (settings.sound == sound) {
			maxDistSquared = SQR(settings.maxDistance);
			m_sQueueSample.m_MaxDistance = settings.maxDistance;
			m_sQueueSample.m_nSampleIndex = settings.sampleIndex;
			m_sQueueSample.m_nBankIndex = settings.bankIndex;
			bLoadBank = TRUE;
			Vol = settings.volume;
			m_sQueueSample.m_nFrequency = SampleManager.GetSampleBaseFrequency(settings.sampleIndex);
			m_sQueueSample.m_nPriority = settings.priority;
			m_sQueueSample.m_nFramesToPlay = settings.framesToPlay;
			m_sQueueSample.m_fSpeedMultiplier = 2.0f;
			RequestLoopingScriptObject(Vol, maxDistSquared, bLoadBank);
			return;
		}
	}

	switch (sound) {
	case SCRIPT_SOUND_PRETEND_FIRE_LOOP:
		maxDistSquared = SQR(FIRE_DEFAULT_MAX_DIST);
		m_sQueueSample.m_MaxDistance = FIRE_DEFAULT_MAX_DIST;
		m_sQueueSample.m_nSampleIndex = SFX_CAR_ON_FIRE;
		m_sQueueSample.m_nBankIndex = SFX_BANK_0;
		Vol = FIRE_DEFAULT_VOLUME;
		m_sQueueSample.m_nFrequency = SampleManager.GetSampleBaseFrequency(SFX_CAR_ON_FIRE);
		m_sQueueSample.m_nPriority = 8;
		m_sQueueSample.m_nFramesToPlay = 10;
		m_sQueueSample.m_fSpeedMultiplier = 2.0f;
		break;
	default:
		return;
	}

	RequestLoopingScriptObject(Vol, maxDistSquared, bLoadBank);
}
