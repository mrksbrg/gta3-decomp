#include "common.h"

#include "AudioManager.h"
#include "audio_enums.h"
#include "Boat.h"
#include "DMAudio.h"
#include "Pad.h"
#include "Replay.h"
#include "AudioLogicVehicleShared.h"

static uint8
SetReeferEngineFreqFromGas(CBoat *boat, cAudioManager *audio)
{
	float gasPedal;
	uint8 Vol;
	gasPedal = Abs(boat->m_fGasPedal);
	if (gasPedal > 0.0f) {
		Vol = (BOAT_ENGINE_REEFER_ACCEL_VOLUME_MULT * gasPedal) + BOAT_ENGINE_REEFER_ACCEL_MIN_VOLUME;
		audio->m_sQueueSample.m_nFrequency = (3000 * gasPedal) + 6000;
		if (!boat->bPropellerInWater)
			audio->m_sQueueSample.m_nFrequency = 11 * audio->m_sQueueSample.m_nFrequency / 10;
	} else {
		audio->m_sQueueSample.m_nFrequency = 6000;
		Vol = BOAT_ENGINE_REEFER_ACCEL_MIN_VOLUME;
	}
	return Vol;
}

static uint8
SetReeferEngineFreq(cAudioManager *audio, cVehicleParams &params, CBoat *boat)
{
	float padRelativeAccerate;
	float padAccelerate;
	uint8 Vol;

	if (FindPlayerVehicle() == params.m_pVehicle) {
		padAccelerate = Max(Pads[0].GetAccelerate(), Pads[0].GetBrake());
		padRelativeAccerate = padAccelerate / 255.0f;
		Vol = (BOAT_ENGINE_REEFER_ACCEL_VOLUME_MULT * padRelativeAccerate) + BOAT_ENGINE_REEFER_ACCEL_MIN_VOLUME;
		audio->m_sQueueSample.m_nFrequency = (3000 * padRelativeAccerate) + 6000;
		if (!boat->bPropellerInWater)
			audio->m_sQueueSample.m_nFrequency = 11 * audio->m_sQueueSample.m_nFrequency / 10;
	} else {
		Vol = SetReeferEngineFreqFromGas(boat, audio);
	}

	return Vol;
}

static void
SetBoatAccelSample(CBoat *boat, cAudioManager *audio)
{
	if (!boat->m_bIsAnchored)
		audio->m_sQueueSample.m_nFrequency = 11 * audio->m_sQueueSample.m_nFrequency / 10;
	audio->m_sQueueSample.m_nCounter = 40;
	audio->m_sQueueSample.m_nSampleIndex = SFX_POLICE_BOAT_ACCEL;
}

static uint8
SetOtherBoatEngineSample(cAudioManager *audio, CBoat *boat)
{
	float gasPedal;
	uint8 Vol;

	gasPedal = Abs(boat->m_fGasPedal);
	if (gasPedal > 0.0f) {
		Vol = (BOAT_ENGINE_HIGH_ACCEL_VOLUME_MULT * gasPedal) + BOAT_ENGINE_HIGH_ACCEL_MIN_VOLUME;
		audio->m_sQueueSample.m_nFrequency = (4000 * gasPedal) + 8000;
		SetBoatAccelSample(boat, audio);
	} else {
		audio->m_sQueueSample.m_nFrequency = 11025;
		Vol = BOAT_ENGINE_LOW_ACCEL_VOLUME;
		audio->m_sQueueSample.m_nCounter = 39;
		audio->m_sQueueSample.m_nSampleIndex = SFX_POLICE_BOAT_IDLE;
	}

	return Vol;
}

static uint8
SetPlayersBoatEngineSample(cAudioManager *audio, CBoat *boat)
{
	float padAccelerate;
	uint8 Vol;
	float oneShotVol;

	static uint16 LastAccel = 0;
	static uint8 LastVol = 0;

	padAccelerate = Max(Pads[0].GetAccelerate(), Pads[0].GetBrake());
	if (padAccelerate <= 20) {
		Vol = BOAT_ENGINE_LOW_ACCEL_VOLUME - BOAT_ENGINE_LOW_ACCEL_VOLUME * padAccelerate / 40;
		audio->m_sQueueSample.m_nFrequency = 100 * padAccelerate + 11025;
		audio->m_sQueueSample.m_nCounter = 39;
		audio->m_sQueueSample.m_nSampleIndex = SFX_POLICE_BOAT_IDLE;
		if (LastAccel > 20) {
			oneShotVol = LastVol;
			audio->PlayOneShot(audio->m_sQueueSample.m_nEntityIndex, SOUND_BOAT_SLOWDOWN, oneShotVol);
		}
	} else {
		Vol = BOAT_ENGINE_HIGH_ACCEL_VOLUME_MULT * padAccelerate / 255 + BOAT_ENGINE_HIGH_ACCEL_MIN_VOLUME;
		audio->m_sQueueSample.m_nFrequency = 4000 * padAccelerate / 255 + 8000;
		SetBoatAccelSample(boat, audio);
	}
	LastVol = Vol;
	LastAccel = padAccelerate;

	return Vol;
}

static void
SetBoatEngineSample(cAudioManager *self, cVehicleParams &params, uint8 &Vol, CBoat *boat)
{
	if (FindPlayerVehicle() == params.m_pVehicle) {
		Vol = SetPlayersBoatEngineSample(self, boat);
	} else {
		Vol = SetOtherBoatEngineSample(self, boat);
	}
}

bool8
cAudioManager::ProcessBoatEngine(cVehicleParams& params)
{
	CBoat *boat;
	uint8 Vol;

	if (!(params.m_fDistance < SQR(BOAT_ENGINE_MAX_DIST)))
		return FALSE;

	boat = (CBoat *)params.m_pVehicle;
	if (params.m_nIndex == REEFER) {
		CalculateDistance(params.m_bDistanceCalculated, params.m_fDistance);
		m_sQueueSample.m_nVolume = ComputeVolume(BOAT_ENGINE_REEFER_IDLE_VOLUME, BOAT_ENGINE_MAX_DIST, m_sQueueSample.m_fDistance);
		if (m_sQueueSample.m_nVolume > 0) {
			m_sQueueSample.m_nCounter = 39;
			m_sQueueSample.m_nSampleIndex = SFX_FISHING_BOAT_IDLE;
			m_sQueueSample.m_nFrequency = 10386;
			m_sQueueSample.m_nFrequency += (m_sQueueSample.m_nEntityIndex << 16) % 1000;
			m_sQueueSample.m_nBankIndex = SFX_BANK_0;
			m_sQueueSample.m_bIs2D = FALSE;
			m_sQueueSample.m_nPriority = 3;
			m_sQueueSample.m_nLoopCount = 0;
			SET_EMITTING_VOLUME(BOAT_ENGINE_REEFER_IDLE_VOLUME);
			SET_LOOP_OFFSETS(m_sQueueSample.m_nSampleIndex)
			m_sQueueSample.m_fSpeedMultiplier = 2.0f;
			m_sQueueSample.m_MaxDistance = BOAT_ENGINE_MAX_DIST;
			m_sQueueSample.m_bStatic = FALSE;
			m_sQueueSample.m_nFramesToPlay = 7;
			m_sQueueSample.m_bReverb = TRUE;
			SET_SOUND_REFLECTION(FALSE);
			AddSampleToRequestedQueue();
		}
		Vol = SetReeferEngineFreq(this, params, boat);
		m_sQueueSample.m_nCounter = 40;
		m_sQueueSample.m_nSampleIndex = SFX_POLICE_BOAT_ACCEL;
	} else {
		SetBoatEngineSample(this, params, Vol, boat);
		CalculateDistance(params.m_bDistanceCalculated, params.m_fDistance);
	}
	m_sQueueSample.m_nVolume = ComputeVolume(Vol, BOAT_ENGINE_MAX_DIST, m_sQueueSample.m_fDistance);
	if (m_sQueueSample.m_nVolume > 0) {
		m_sQueueSample.m_nFrequency += (m_sQueueSample.m_nEntityIndex << 16) % 1000;
		m_sQueueSample.m_nBankIndex = SFX_BANK_0;
		m_sQueueSample.m_bIs2D = FALSE;
		m_sQueueSample.m_nPriority = 3;
		m_sQueueSample.m_nLoopCount = 0;
		SET_EMITTING_VOLUME(Vol);
		SET_LOOP_OFFSETS(m_sQueueSample.m_nSampleIndex)
		m_sQueueSample.m_fSpeedMultiplier = 2.0f;
		m_sQueueSample.m_MaxDistance = BOAT_ENGINE_MAX_DIST;
		m_sQueueSample.m_bStatic = FALSE;
		m_sQueueSample.m_nFramesToPlay = 7;
		m_sQueueSample.m_bReverb = TRUE;
		SET_SOUND_REFLECTION(FALSE);
		AddSampleToRequestedQueue();
	}
	return TRUE;
}

void
cAudioManager::ProcessPlane(cVehicleParams& params)
{
	switch (params.m_nIndex) {
	case AIRTRAIN:
		ProcessJumbo(params);
		break;
	case DEADDODO:
		ProcessCesna(params);
		break;
	default:
		debug("Plane Model Id is %d\n, ", params.m_pVehicle->GetModelIndex());
		break;
	}
}
