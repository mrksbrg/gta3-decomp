#include "common.h"

#include "AudioManager.h"
#include "Bridge.h"
#include "Camera.h"
#include "Cranes.h"
#include "DMAudio.h"
#include "Entity.h"
#include "Explosion.h"
#include "Garages.h"
#include "ParticleObject.h"
#include "Pools.h"
#include "Projectile.h"
#include "ProjectileInfo.h"
#include "Stats.h"
#include "WaterCannon.h"
#include "Weather.h"
#include "ZoneCull.h"
#include "sampman.h"
#include "AudioLogicWorldShared.h"

static bool
IsGarageMoving(uint8 state)
{
	return state == GS_OPENING || state == GS_CLOSING || state == GS_AFTERDROPOFF;
}

static void
SetGarageDoorSample(cAudioManager *audio, uint32 i, uint8 j)
{
	if (CGarages::aGarages[i].m_eGarageType == GARAGE_CRUSHER) {
		audio->m_sQueueSample.m_nSampleIndex = SFX_COL_CAR_PANEL_2;
		audio->m_sQueueSample.m_nFrequency = 6735;
	} else if (audio->m_asAudioEntities[audio->m_sQueueSample.m_nEntityIndex].m_awAudioEvent[j] == SOUND_GARAGE_DOOR_OPENED) {
		audio->m_sQueueSample.m_nSampleIndex = SFX_COL_CAR_PANEL_2;
		audio->m_sQueueSample.m_nFrequency = 22000;
	} else {
		audio->m_sQueueSample.m_nSampleIndex = SFX_COL_GARAGE_DOOR_1;
		audio->m_sQueueSample.m_nFrequency = 18000;
	}
}

void
cAudioManager::QueueGarageDoorSound(uint32 i, uint8 j, uint8 &iSound)
{
	if (m_sQueueSample.m_nVolume > 0) {
		SetGarageDoorSample(this, i, j);
		m_sQueueSample.m_nBankIndex = SFX_BANK_0;
		m_sQueueSample.m_nPriority = 4;
		SET_EMITTING_VOLUME(GARAGES_DOOR_VOLUME);
		m_sQueueSample.m_fSpeedMultiplier = 0.0f;
		m_sQueueSample.m_MaxDistance = GARAGES_MAX_DIST;
		m_sQueueSample.m_bReverb = TRUE; 
		m_sQueueSample.m_bIs2D = FALSE;
		m_sQueueSample.m_bStatic = TRUE;
		m_sQueueSample.m_nLoopCount = 1;
		RESET_LOOP_OFFSETS
		m_sQueueSample.m_nCounter = iSound++;
		if (iSound < 32)
			iSound = 32;
		SET_SOUND_REFLECTION(TRUE);
		AddSampleToRequestedQueue();
	}
}

static bool
IsMovingGarageHeard(uint32 i, float distSquared)
{
	return distSquared < SQR(GARAGES_MAX_DIST) && IsGarageMoving(CGarages::aGarages[i].m_eGarageState);
}

static bool
IsWithoutDoor(uint32 i)
{
	return CGarages::aGarages[i].m_eGarageType == GARAGE_NONE || CGarages::aGarages[i].m_pDoor1 == nil;
}

static void
ProcessGarage(cAudioManager *audio, uint32 i, uint8 &iSound)
{
	CEntity *entity;
	uint8 j;
	float distSquared;
	bool8 distCalculated;

	if (IsWithoutDoor(i))
		return;
	entity = CGarages::aGarages[i].m_pDoor1;
	audio->m_sQueueSample.m_vecPos = entity->GetPosition();
	distCalculated = FALSE;
	distSquared = audio->GetDistanceSquared(audio->m_sQueueSample.m_vecPos);
	if (IsMovingGarageHeard(i, distSquared)) {
		audio->CalculateDistance(distCalculated, distSquared);
		audio->m_sQueueSample.m_nVolume = audio->ComputeVolume(GARAGES_VOLUME, GARAGES_MAX_DIST, audio->m_sQueueSample.m_fDistance);
		audio->QueueMovingGarageSound(i, iSound);
	}
	for (j = 0; j < audio->m_asAudioEntities[audio->m_sQueueSample.m_nEntityIndex].m_AudioEvents; j++) {
		switch (audio->m_asAudioEntities[audio->m_sQueueSample.m_nEntityIndex].m_awAudioEvent[j]) {
		case SOUND_GARAGE_DOOR_CLOSED:
		case SOUND_GARAGE_DOOR_OPENED:
			if (distSquared < SQR(GARAGES_MAX_DIST)) {
				audio->CalculateDistance(distCalculated, distSquared);
				audio->m_sQueueSample.m_nVolume = audio->ComputeVolume(GARAGES_DOOR_VOLUME, GARAGES_MAX_DIST, audio->m_sQueueSample.m_fDistance);
				audio->QueueGarageDoorSound(i, j, iSound);
			}
			break;
		default:
			break;
		}
	}
}

void
cAudioManager::ProcessGarages()
{
	static uint8 iSound = 32;

#ifdef FIX_BUGS
	for (uint32 i = 0; i < CGarages::NumGarages; i++) {
#else
	for (uint8 i = 0; i < CGarages::NumGarages; i++) {
#endif
		ProcessGarage(this, i, iSound);
	}
}
