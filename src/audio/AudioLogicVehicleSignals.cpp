#include "common.h"

#include "AudioManager.h"
#include "Automobile.h"
#include "ModelIndices.h"
#include "Vehicle.h"
#include "sampman.h"
#include "AudioLogicVehicleShared.h"
#include "AudioLogicVehicleSettings.h"

Const static bool8 HornPattern[8][44] = {
    {FALSE, FALSE, TRUE, TRUE, TRUE, TRUE, TRUE, TRUE, TRUE, TRUE, TRUE, TRUE, TRUE, TRUE, TRUE, TRUE, TRUE, FALSE, FALSE, FALSE, FALSE, FALSE,
     FALSE, TRUE,  TRUE, TRUE, TRUE, TRUE, TRUE, TRUE, TRUE, TRUE, TRUE, TRUE, TRUE, TRUE, TRUE, TRUE, TRUE, TRUE,  FALSE, FALSE, FALSE, FALSE},
    {FALSE, FALSE, TRUE, TRUE, TRUE, TRUE, TRUE, TRUE, TRUE, TRUE, TRUE, TRUE, TRUE, TRUE, TRUE, TRUE, TRUE, TRUE, TRUE, TRUE, TRUE,  TRUE,
     TRUE,  TRUE,  TRUE, TRUE, TRUE, TRUE, TRUE, TRUE, TRUE, TRUE, TRUE, TRUE, TRUE, TRUE, TRUE, TRUE, TRUE, TRUE, TRUE, TRUE, FALSE, FALSE},
    {FALSE, FALSE, TRUE, TRUE, TRUE, TRUE, TRUE, TRUE, TRUE, TRUE, TRUE, TRUE, FALSE, FALSE, FALSE, FALSE, TRUE, TRUE, TRUE, TRUE, TRUE, FALSE,
     FALSE, FALSE, TRUE, TRUE, TRUE, TRUE, TRUE, TRUE, TRUE, TRUE, TRUE, TRUE, TRUE,  TRUE,  TRUE,  TRUE,  TRUE, TRUE, TRUE, TRUE, TRUE, FALSE},
    {FALSE, FALSE, TRUE, TRUE, TRUE, TRUE,  TRUE,  FALSE, FALSE, TRUE, TRUE, TRUE, TRUE, TRUE, FALSE, FALSE, FALSE, TRUE, TRUE, TRUE, TRUE, TRUE,
     TRUE,  TRUE,  TRUE, TRUE, TRUE, FALSE, FALSE, FALSE, TRUE,  TRUE, TRUE, TRUE, TRUE, TRUE, TRUE,  TRUE,  TRUE,  TRUE, TRUE, TRUE, TRUE, FALSE},
    {FALSE, FALSE, TRUE,  TRUE,  TRUE,  TRUE,  TRUE,  TRUE,  TRUE,  TRUE,  TRUE,  FALSE, FALSE, FALSE, FALSE, FALSE, FALSE, FALSE, FALSE, FALSE, FALSE, FALSE,
     FALSE, FALSE, FALSE, FALSE, FALSE, FALSE, FALSE, FALSE, FALSE, FALSE, FALSE, FALSE, FALSE, FALSE, FALSE, FALSE, FALSE, FALSE, FALSE, FALSE, FALSE, FALSE},
    {FALSE, FALSE, TRUE,  TRUE,  TRUE,  FALSE, FALSE, FALSE, TRUE,  TRUE,  TRUE,  FALSE, FALSE, FALSE, FALSE, FALSE, FALSE, FALSE, FALSE, FALSE, FALSE, FALSE,
     FALSE, FALSE, FALSE, FALSE, FALSE, FALSE, FALSE, FALSE, FALSE, FALSE, FALSE, FALSE, FALSE, FALSE, FALSE, FALSE, FALSE, FALSE, FALSE, FALSE, FALSE, FALSE},
    {FALSE, FALSE, TRUE, TRUE, TRUE,  TRUE,  FALSE, FALSE, FALSE, FALSE, TRUE, TRUE, TRUE, FALSE, FALSE, TRUE, TRUE, TRUE, FALSE, FALSE, TRUE,  TRUE,
     TRUE,  TRUE,  TRUE, TRUE, FALSE, FALSE, FALSE, FALSE, FALSE, TRUE,  TRUE, TRUE, TRUE, TRUE,  TRUE,  TRUE, TRUE, TRUE, TRUE,  TRUE,  FALSE, FALSE},
    {FALSE, FALSE, TRUE,  TRUE,  TRUE, TRUE, FALSE, FALSE, TRUE, TRUE, TRUE, TRUE, TRUE, FALSE, FALSE, FALSE, TRUE, TRUE,  TRUE,  TRUE,  TRUE,  TRUE,
     FALSE, FALSE, FALSE, FALSE, TRUE, TRUE, TRUE,  TRUE,  TRUE, TRUE, TRUE, TRUE, TRUE, TRUE,  TRUE,  TRUE,  TRUE, FALSE, FALSE, FALSE, FALSE, FALSE},
};

static bool8
AdvanceHornPattern(cAudioManager *audio, CVehicle *veh)
{
	veh->m_nCarHornTimer = Min(44, veh->m_nCarHornTimer);
	if (veh->m_nCarHornTimer == 44)
		veh->m_nCarHornPattern = (audio->m_FrameCounter + audio->m_sQueueSample.m_nEntityIndex) & 7;
	return HornPattern[veh->m_nCarHornPattern][44 - veh->m_nCarHornTimer];
}

static bool8
IsSirenUsedAsHorn(cAudioManager *audio, cVehicleParams &params)
{
	return params.m_pVehicle->m_bSirenOrAlarm && audio->UsesSirenSwitching(params.m_nIndex);
}

bool8
cAudioManager::ProcessVehicleHorn(cVehicleParams& params)
{
	if (!(params.m_fDistance < SQR(VEHICLE_HORN_MAX_DIST)))
		return FALSE;

	if (IsSirenUsedAsHorn(this, params) || params.m_pVehicle->GetModelIndex() == MI_MRWHOOP)
		return TRUE;

	if (params.m_pVehicle->m_nCarHornTimer > 0) {
		if (params.m_pVehicle->GetStatus() != STATUS_PLAYER) {
			if (!AdvanceHornPattern(this, params.m_pVehicle))
				return TRUE;
		}

		CalculateDistance(params.m_bDistanceCalculated, params.m_fDistance);
		m_sQueueSample.m_nVolume = ComputeVolume(VEHICLE_HORN_VOLUME, VEHICLE_HORN_MAX_DIST, m_sQueueSample.m_fDistance);
		if (m_sQueueSample.m_nVolume > 0) {
			m_sQueueSample.m_nCounter = 4;
			m_sQueueSample.m_nSampleIndex = aVehicleSettings[params.m_nIndex].m_nHornSample;
			m_sQueueSample.m_nBankIndex = SFX_BANK_0;
			m_sQueueSample.m_bIs2D = FALSE;
			m_sQueueSample.m_nPriority = 2;
			m_sQueueSample.m_nFrequency = aVehicleSettings[params.m_nIndex].m_nHornFrequency;
			m_sQueueSample.m_nLoopCount = 0;
			SET_EMITTING_VOLUME(VEHICLE_HORN_VOLUME);
			SET_LOOP_OFFSETS(m_sQueueSample.m_nSampleIndex)
			m_sQueueSample.m_fSpeedMultiplier = 5.0f;
			m_sQueueSample.m_MaxDistance = VEHICLE_HORN_MAX_DIST;
			m_sQueueSample.m_bStatic = FALSE;
			m_sQueueSample.m_nFramesToPlay = 3;
			m_sQueueSample.m_bReverb = TRUE;
			SET_SOUND_REFLECTION(FALSE);
			AddSampleToRequestedQueue();
		}
	}
	return TRUE;
}

bool8
cAudioManager::UsesSiren(uint32 model)
{
	switch (model) {
	case FIRETRUK:
	case AMBULAN:
	case FBICAR:
	case POLICE:
	case ENFORCER:
	case PREDATOR:
		return TRUE;
	default:
		return FALSE;
	}
}

bool8
cAudioManager::UsesSirenSwitching(uint32 model)
{
	switch (model) {
	case AMBULAN:
	case POLICE:
	case ENFORCER:
	case PREDATOR:
		return TRUE;
	default:
		return FALSE;
	}
}

static void
SetFastSirenSample(cAudioManager *audio, cVehicleParams &params)
{
	audio->m_sQueueSample.m_nSampleIndex = SFX_SIREN_FAST;
	if (params.m_nIndex == FBICAR)
		audio->m_sQueueSample.m_nFrequency = 16113;
	else
		audio->m_sQueueSample.m_nFrequency = SampleManager.GetSampleBaseFrequency(SFX_SIREN_FAST);
	audio->m_sQueueSample.m_nCounter = 60;
}

static bool8
IsSirenFast(cAudioManager *audio, cVehicleParams &params)
{
	return audio->UsesSiren(params.m_nIndex) && params.m_pVehicle->m_nCarHornTimer > 0 && params.m_nIndex != FIRETRUK;
}

bool8
cAudioManager::ProcessVehicleSirenOrAlarm(cVehicleParams& params)
{
	if (!(params.m_fDistance < SQR(VEHICLE_SIREN_MAX_DIST)))
		return FALSE;

	CVehicle *veh = params.m_pVehicle;
	if (!(veh->m_bSirenOrAlarm || veh->IsAlarmOn()))
		return TRUE;

	CalculateDistance(params.m_bDistanceCalculated, params.m_fDistance);
	m_sQueueSample.m_nVolume = ComputeVolume(VEHICLE_SIREN_VOLUME, VEHICLE_SIREN_MAX_DIST, m_sQueueSample.m_fDistance);
	if (!(m_sQueueSample.m_nVolume > 0))
		return TRUE;

	m_sQueueSample.m_nCounter = 5;
	if (UsesSiren(params.m_nIndex) && params.m_pVehicle->GetStatus() == STATUS_ABANDONED)
		return TRUE;

	if (IsSirenFast(this, params)) {
		SetFastSirenSample(this, params);
	} else {
		m_sQueueSample.m_nSampleIndex = aVehicleSettings[params.m_nIndex].m_nSirenOrAlarmSample;
		m_sQueueSample.m_nFrequency = aVehicleSettings[params.m_nIndex].m_nSirenOrAlarmFrequency;
	}
	m_sQueueSample.m_nBankIndex = SFX_BANK_0;
	m_sQueueSample.m_bIs2D = FALSE;
	m_sQueueSample.m_nPriority = 1;
	m_sQueueSample.m_nLoopCount = 0;
	SET_EMITTING_VOLUME(VEHICLE_SIREN_VOLUME);
	SET_LOOP_OFFSETS(m_sQueueSample.m_nSampleIndex)
	m_sQueueSample.m_fSpeedMultiplier = 7.0f;
	m_sQueueSample.m_MaxDistance = VEHICLE_SIREN_MAX_DIST;
	m_sQueueSample.m_bStatic = FALSE;
	m_sQueueSample.m_nFramesToPlay = 5;
	m_sQueueSample.m_bReverb = TRUE;
	SET_SOUND_REFLECTION(FALSE);
	AddSampleToRequestedQueue();
	return TRUE;
}

bool8
cAudioManager::UsesReverseWarning(uint32 model)
{
	return model == LINERUN || model == FIRETRUK || model == TRASH || model == BUS || model == COACH;
}

bool8
cAudioManager::HasAirBrakes(uint32 model)
{
	return model == LINERUN || model == FIRETRUK || model == TRASH || model == BUS || model == COACH;
}

bool8
cAudioManager::ProcessCarBombTick(cVehicleParams& params)
{
	CAutomobile *automobile;

	if (params.m_fDistance < SQR(CAR_BOMB_TICK_MAX_DIST)) {
		automobile = (CAutomobile *)params.m_pVehicle;
		if (automobile->bEngineOn && automobile->m_bombType == CARBOMB_TIMEDACTIVE) {
			CalculateDistance(params.m_bDistanceCalculated, params.m_fDistance);
			m_sQueueSample.m_nVolume = ComputeVolume(CAR_BOMB_TICK_VOLUME, CAR_BOMB_TICK_MAX_DIST, m_sQueueSample.m_fDistance);
			if (m_sQueueSample.m_nVolume > 0) {
				m_sQueueSample.m_nCounter = 35;
				m_sQueueSample.m_nSampleIndex = SFX_COUNTDOWN;
				m_sQueueSample.m_nBankIndex = SFX_BANK_0;
				m_sQueueSample.m_bIs2D = FALSE;
				m_sQueueSample.m_nPriority = 0;
				m_sQueueSample.m_nFrequency = SampleManager.GetSampleBaseFrequency(SFX_COUNTDOWN);
				m_sQueueSample.m_nLoopCount = 0;
				SET_EMITTING_VOLUME(CAR_BOMB_TICK_VOLUME);
				SET_LOOP_OFFSETS(m_sQueueSample.m_nSampleIndex)
				m_sQueueSample.m_fSpeedMultiplier = 2.0f;
				m_sQueueSample.m_MaxDistance = CAR_BOMB_TICK_MAX_DIST;
				m_sQueueSample.m_bStatic = FALSE;
				m_sQueueSample.m_nFramesToPlay = 3;
				m_sQueueSample.m_bReverb = TRUE;
				SET_SOUND_REFLECTION(FALSE);
				AddSampleToRequestedQueue();
			}
		}
		return TRUE;
	}
	return FALSE;
}
