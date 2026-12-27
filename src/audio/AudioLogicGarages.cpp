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

static uint32
FindCrushedCarSample(cAudioManager *audio)
{
	uint32 sampleIndex;

	if (audio->m_anRandomTable[1] & 1)
		sampleIndex = audio->m_anRandomTable[2] % 5 + SFX_COL_CAR_1;
	else
		sampleIndex = audio->m_anRandomTable[2] % 6 + SFX_COL_CAR_PANEL_1;

	return sampleIndex;
}

static void
SetCrushedCarSample(cAudioManager *audio, uint8 &iSound)
{
	uint32 sampleIndex;

	sampleIndex = FindCrushedCarSample(audio);
	audio->m_sQueueSample.m_nSampleIndex = sampleIndex;
	audio->m_sQueueSample.m_nFrequency = SampleManager.GetSampleBaseFrequency(audio->m_sQueueSample.m_nSampleIndex) >> 1;
	audio->m_sQueueSample.m_nFrequency += audio->RandomDisplacement(audio->m_sQueueSample.m_nFrequency >> 4);
	audio->m_sQueueSample.m_nLoopCount = 1;
	audio->m_sQueueSample.m_bStatic = TRUE;
	audio->m_sQueueSample.m_nCounter = iSound++;
	if (iSound < 32)
		iSound = 32;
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

void
cAudioManager::QueueMovingGarageSound(uint32 i, uint8 &iSound)
{
	if (m_sQueueSample.m_nVolume > 0) {
		if (CGarages::aGarages[i].m_eGarageType == GARAGE_CRUSHER) {
			if (CGarages::aGarages[i].m_eGarageState == GS_AFTERDROPOFF) {
				if (m_FrameCounter & 1) {
					SetCrushedCarSample(this, iSound);
				} else
					return; // premature exit to go straight to the for loop
			} else {
				m_sQueueSample.m_nSampleIndex = SFX_FISHING_BOAT_IDLE;
				m_sQueueSample.m_nFrequency = 6543;

				m_sQueueSample.m_nCounter = i;
				m_sQueueSample.m_nLoopCount = 0;
				m_sQueueSample.m_nFramesToPlay = 3;
				m_sQueueSample.m_bStatic = FALSE;
			}
		} else {
			m_sQueueSample.m_nSampleIndex = SFX_GARAGE_DOOR_LOOP;
			m_sQueueSample.m_nFrequency = 13961;

			m_sQueueSample.m_nCounter = i;
			m_sQueueSample.m_nLoopCount = 0;
			m_sQueueSample.m_nFramesToPlay = 3;
			m_sQueueSample.m_bStatic = FALSE;
		}

		m_sQueueSample.m_nBankIndex = SFX_BANK_0;
		m_sQueueSample.m_bIs2D = FALSE;
		m_sQueueSample.m_nPriority = 3;
		SET_EMITTING_VOLUME(GARAGES_VOLUME);
		SET_LOOP_OFFSETS(m_sQueueSample.m_nSampleIndex)
		m_sQueueSample.m_fSpeedMultiplier = 2.0f;
		m_sQueueSample.m_MaxDistance = GARAGES_MAX_DIST;
		m_sQueueSample.m_bReverb = TRUE;
		SET_SOUND_REFLECTION(FALSE);
		AddSampleToRequestedQueue();
	}
}

void
cAudioManager::ProcessGarages()
{
	CEntity *entity;
	uint8 state;
	uint8 j;
	float distSquared;
	bool8 distCalculated;

	static uint8 iSound = 32;

#ifdef FIX_BUGS
	for (uint32 i = 0; i < CGarages::NumGarages; i++) {
#else
	for (uint8 i = 0; i < CGarages::NumGarages; i++) {
#endif
		if (CGarages::aGarages[i].m_eGarageType == GARAGE_NONE)
			continue;
		entity = CGarages::aGarages[i].m_pDoor1;
		if (entity == nil)
			continue;
		m_sQueueSample.m_vecPos = entity->GetPosition();
		distCalculated = FALSE;
		distSquared = GetDistanceSquared(m_sQueueSample.m_vecPos);
		if (distSquared < SQR(GARAGES_MAX_DIST)) {
			state = CGarages::aGarages[i].m_eGarageState;
			if (IsGarageMoving(state)) {
				CalculateDistance(distCalculated, distSquared);
				m_sQueueSample.m_nVolume = ComputeVolume(GARAGES_VOLUME, GARAGES_MAX_DIST, m_sQueueSample.m_fDistance);
				QueueMovingGarageSound(i, iSound);
			}
		}
		for (j = 0; j < m_asAudioEntities[m_sQueueSample.m_nEntityIndex].m_AudioEvents; j++) {
			switch (m_asAudioEntities[m_sQueueSample.m_nEntityIndex].m_awAudioEvent[j]) {
			case SOUND_GARAGE_DOOR_CLOSED:
			case SOUND_GARAGE_DOOR_OPENED:
				if (distSquared < SQR(GARAGES_MAX_DIST)) {
					CalculateDistance(distCalculated, distSquared);
					m_sQueueSample.m_nVolume = ComputeVolume(GARAGES_DOOR_VOLUME, GARAGES_MAX_DIST, m_sQueueSample.m_fDistance);
					QueueGarageDoorSound(i, j, iSound);
				}
				break;
			default:
				break;
			}
		}
	}
}
