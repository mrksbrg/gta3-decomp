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

static void
PlayBridgeSounds(cAudioManager *audio, float dist)
{
	bool8 distCalculated = FALSE;

	audio->CalculateDistance(distCalculated, dist);
	switch (CBridge::State) {
	case STATE_BRIDGE_LOCKED:
	case STATE_LIFT_PART_IS_UP:
	case STATE_LIFT_PART_ABOUT_TO_MOVE_UP:
		audio->ProcessBridgeWarning();
		break;
	case STATE_LIFT_PART_MOVING_DOWN:
	case STATE_LIFT_PART_MOVING_UP:
		audio->ProcessBridgeWarning();
		audio->ProcessBridgeMotor();
		break;
	default:
		break;
	}
	audio->ProcessBridgeOneShots();
}

void
cAudioManager::ProcessBridge()
{
	float dist;

	if (CBridge::pLiftRoad) {
		m_sQueueSample.m_vecPos = CBridge::pLiftRoad->GetPosition();
		dist = GetDistanceSquared(m_sQueueSample.m_vecPos);
		if (dist < SQR(BRIDGE_MAX_DIST)) {
			PlayBridgeSounds(this, dist);
		}
	}
}

void
cAudioManager::ProcessBridgeWarning()
{
	if (!CStats::CommercialPassed)
		return;

	if (m_sQueueSample.m_fDistance < BRIDGE_MAX_DIST) {
		m_sQueueSample.m_nVolume = ComputeVolume(BRIDGE_WARNING_VOLUME, BRIDGE_MAX_DIST, m_sQueueSample.m_fDistance);
		if (m_sQueueSample.m_nVolume > 0) {
			m_sQueueSample.m_nCounter = 0;
			m_sQueueSample.m_nSampleIndex = SFX_BRIDGE_OPEN_WARNING;
			m_sQueueSample.m_nBankIndex = SFX_BANK_GENERIC_EXTRA;
			m_sQueueSample.m_bIs2D = FALSE;
			m_sQueueSample.m_nPriority = 1;
			m_sQueueSample.m_nFrequency = SampleManager.GetSampleBaseFrequency(SFX_BRIDGE_OPEN_WARNING);
			m_sQueueSample.m_nLoopCount = 0;
			SET_EMITTING_VOLUME(BRIDGE_WARNING_VOLUME);
			SET_LOOP_OFFSETS(m_sQueueSample.m_nSampleIndex)
			m_sQueueSample.m_fSpeedMultiplier = 2.0f;
			m_sQueueSample.m_MaxDistance = BRIDGE_MAX_DIST;
			m_sQueueSample.m_bStatic = FALSE;
			m_sQueueSample.m_nFramesToPlay = 8;
			m_sQueueSample.m_bReverb = FALSE;
			SET_SOUND_REFLECTION(FALSE);
			AddSampleToRequestedQueue();
		}
	}
}

void
cAudioManager::ProcessBridgeMotor()
{
	if (m_sQueueSample.m_fDistance < BRIDGE_MOTOR_MAX_DIST) {
		m_sQueueSample.m_nVolume = ComputeVolume(BRIDGE_MOTOR_VOLUME, BRIDGE_MOTOR_MAX_DIST, m_sQueueSample.m_fDistance);
		if (m_sQueueSample.m_nVolume > 0) {
			m_sQueueSample.m_nCounter = 1;
			m_sQueueSample.m_nSampleIndex = SFX_FISHING_BOAT_IDLE; // todo check sfx name
			m_sQueueSample.m_nBankIndex = SFX_BANK_0;
			m_sQueueSample.m_bIs2D = FALSE;
			m_sQueueSample.m_nPriority = 1;
			m_sQueueSample.m_nFrequency = 5500;
			m_sQueueSample.m_nLoopCount = 0;
			SET_EMITTING_VOLUME(BRIDGE_MOTOR_VOLUME);
			SET_LOOP_OFFSETS(m_sQueueSample.m_nSampleIndex)
			m_sQueueSample.m_fSpeedMultiplier = 2.0f;
			m_sQueueSample.m_MaxDistance = BRIDGE_MOTOR_MAX_DIST;
			m_sQueueSample.m_bStatic = FALSE;
			m_sQueueSample.m_nFramesToPlay = 3;
			m_sQueueSample.m_bReverb = FALSE;
			AddSampleToRequestedQueue();
		}
	}
}

static bool
HasBridgeGoneFromTo(int oldState, int state)
{
	return CBridge::State == state && CBridge::OldState == oldState;
}

void
cAudioManager::ProcessBridgeOneShots()
{
	float maxDist;

	if (HasBridgeGoneFromTo(STATE_LIFT_PART_MOVING_UP, STATE_LIFT_PART_IS_UP)) {
		maxDist = BRIDGE_MOTOR_MAX_DIST;
		m_sQueueSample.m_nSampleIndex = SFX_COL_CONTAINER_1;
	} else if (HasBridgeGoneFromTo(STATE_LIFT_PART_MOVING_DOWN, STATE_LIFT_PART_IS_DOWN)) {
		maxDist = BRIDGE_MOTOR_MAX_DIST;
		m_sQueueSample.m_nSampleIndex = SFX_COL_CONTAINER_1;
	} else if (HasBridgeGoneFromTo(STATE_LIFT_PART_ABOUT_TO_MOVE_UP, STATE_LIFT_PART_MOVING_UP)) {
		maxDist = BRIDGE_MOTOR_MAX_DIST;
		m_sQueueSample.m_nSampleIndex = SFX_COL_CONTAINER_1;
	} else if (HasBridgeGoneFromTo(STATE_LIFT_PART_IS_UP, STATE_LIFT_PART_MOVING_DOWN)) {
		maxDist = BRIDGE_MOTOR_MAX_DIST;
		m_sQueueSample.m_nSampleIndex = SFX_COL_CONTAINER_1;
	} else return;

	if (m_sQueueSample.m_fDistance < maxDist) {
		PlayBridgeOneShot(maxDist);
	}
}
