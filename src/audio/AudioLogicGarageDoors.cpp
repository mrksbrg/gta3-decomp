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
