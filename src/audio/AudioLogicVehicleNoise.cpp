#include "common.h"

#include "AudioManager.h"
#include "audio_enums.h"

#include "Automobile.h"
#include "Boat.h"
#include "SurfaceTable.h"
#include "Train.h"
#include "Transmission.h"
#include "Vehicle.h"
#include "Weather.h"
#include "ZoneCull.h"
#include "sampman.h"

enum
{
	RAIN_ON_VEHICLE_MAX_DIST = 22,
	RAIN_ON_VEHICLE_VOLUME = 30,

	REVERSE_GEAR_MAX_DIST = 30,
	REVERSE_GEAR_VOLUME = 24,

	MODEL_CAR_ENGINE_MAX_DIST = 30,
	MODEL_CAR_ENGINE_VOLUME = 90,

	VEHICLE_ROAD_NOISE_MAX_DIST = 95,
	VEHICLE_ROAD_NOISE_VOLUME = 30,

	WET_ROAD_NOISE_MAX_DIST = 30,
	WET_ROAD_NOISE_VOLUME = 23,

	VEHICLE_SKIDDING_MAX_DIST = 40,
	VEHICLE_SKIDDING_VOLUME = 50,

	VEHICLE_REVERSE_WARNING_MAX_DIST = 50,
	VEHICLE_REVERSE_WARNING_VOLUME = 60,

	VEHICLE_DOORS_MAX_DIST = 40,
	VEHICLE_DOORS_VOLUME = 100,

	AIR_BRAKES_MAX_DIST = 30,
	AIR_BRAKES_VOLUME = 70,

	ENGINE_DAMAGE_MAX_DIST = 40,
	ENGINE_DAMAGE_VOLUME = 6,
	ENGINE_DAMAGE_ON_FIRE_VOLUME = 60,

	TRAIN_NOISE_FAR_MAX_DIST = 300,
	TRAIN_NOISE_NEAR_MAX_DIST = 70,
	TRAIN_NOISE_VOLUME = 75,

	BOAT_MOVING_OVER_WATER_MAX_DIST = 50,
	BOAT_MOVING_OVER_WATER_VOLUME = 30,
};

static bool
IsRainOnVehicleAudible(cVehicleParams& params)
{
	return params.m_fDistance < SQR(RAIN_ON_VEHICLE_MAX_DIST) && CWeather::Rain > 0.01f && (!CCullZones::CamNoRain() || !CCullZones::PlayerNoRain());
}

void
cAudioManager::ProcessRainOnVehicle(cVehicleParams& params)
{
	if (!IsRainOnVehicleAudible(params))
		return;

	CVehicle *veh = params.m_pVehicle;
	veh->m_bRainAudioCounter++;
	if (!(veh->m_bRainAudioCounter >= 2))
		return;

	veh->m_bRainAudioCounter = 0;
	CalculateDistance(params.m_bDistanceCalculated, params.m_fDistance);
	uint8 Vol = RAIN_ON_VEHICLE_VOLUME * CWeather::Rain;
	m_sQueueSample.m_nVolume = ComputeVolume(Vol, RAIN_ON_VEHICLE_MAX_DIST, m_sQueueSample.m_fDistance);
	if (!(m_sQueueSample.m_nVolume > 0))
		return;

	m_sQueueSample.m_nCounter = veh->m_bRainSamplesCounter++;
	if (veh->m_bRainSamplesCounter > 4)
		veh->m_bRainSamplesCounter = 68;
	m_sQueueSample.m_nSampleIndex = (m_anRandomTable[1] & 3) + SFX_CAR_RAIN_1;
	m_sQueueSample.m_nBankIndex = SFX_BANK_0;
	m_sQueueSample.m_bIs2D = FALSE;
	m_sQueueSample.m_nPriority = 9;
	m_sQueueSample.m_nFrequency = m_anRandomTable[1] % 4000 + 28000;
	m_sQueueSample.m_nLoopCount = 1;
	SET_EMITTING_VOLUME(Vol);
	RESET_LOOP_OFFSETS
	m_sQueueSample.m_fSpeedMultiplier = 0.0f;
	m_sQueueSample.m_MaxDistance = RAIN_ON_VEHICLE_MAX_DIST;
	m_sQueueSample.m_bStatic = TRUE;
	m_sQueueSample.m_bReverb = FALSE;
	SET_SOUND_REFLECTION(FALSE);
	AddSampleToRequestedQueue();
}

static bool
IsReversing(CVehicle *veh)
{
	return veh->bEngineOn && (veh->m_fGasPedal < 0.0f || veh->m_nCurrentGear == 0);
}

static void
LowerGasPedalAudio(CAutomobile *automobile)
{
	if (automobile->m_nDriveWheelsOnGround > 0)
		automobile->m_fGasPedalAudio *= 0.4f;
}

static float
FindReverseModificator(cVehicleParams& params, CAutomobile *automobile)
{
	float modificator;

	if (automobile->m_nWheelsOnGround > 0)
		modificator = params.m_fVelocityChange / params.m_pTransmission->fMaxReverseVelocity;
	else {
		LowerGasPedalAudio(automobile);
		modificator = automobile->m_fGasPedalAudio;
	}

	return modificator;
}

bool8
cAudioManager::ProcessReverseGear(cVehicleParams& params)
{
	CVehicle *veh;
	CAutomobile *automobile;
	uint8 Vol;
	float modificator;

	if (!(params.m_fDistance < SQR(REVERSE_GEAR_MAX_DIST)))
		return FALSE;

	veh = params.m_pVehicle;
	if (IsReversing(veh)) {
		CalculateDistance(params.m_bDistanceCalculated, params.m_fDistance);
		automobile = (CAutomobile *)params.m_pVehicle;
		modificator = FindReverseModificator(params, automobile);
		modificator = ABS(modificator);
		Vol = (REVERSE_GEAR_VOLUME * modificator);
		m_sQueueSample.m_nVolume = ComputeVolume(Vol, REVERSE_GEAR_MAX_DIST, m_sQueueSample.m_fDistance);
		if (m_sQueueSample.m_nVolume > 0) {
			if (params.m_pVehicle->m_fGasPedal < 0.0f) {
				m_sQueueSample.m_nCounter = 61;
				m_sQueueSample.m_nSampleIndex = SFX_REVERSE_GEAR;
			} else {
				m_sQueueSample.m_nCounter = 62;
				m_sQueueSample.m_nSampleIndex = SFX_REVERSE_GEAR_2;
			}
			m_sQueueSample.m_nBankIndex = SFX_BANK_0;
			m_sQueueSample.m_bIs2D = FALSE;
			m_sQueueSample.m_nPriority = 3;
			m_sQueueSample.m_nFrequency = (6000 * modificator) + 7000;
			m_sQueueSample.m_nLoopCount = 0;
			SET_EMITTING_VOLUME(Vol);
			SET_LOOP_OFFSETS(m_sQueueSample.m_nSampleIndex)
			m_sQueueSample.m_fSpeedMultiplier = 3.0f;
			m_sQueueSample.m_MaxDistance = REVERSE_GEAR_MAX_DIST;
			m_sQueueSample.m_bStatic = FALSE;
			m_sQueueSample.m_nFramesToPlay = 5;
			m_sQueueSample.m_bReverb = TRUE;
			SET_SOUND_REFLECTION(FALSE);
			AddSampleToRequestedQueue();
		}
	}
	return TRUE;
}

static uint8
FindModelCarEngineVolume(cVehicleParams &params, float velocityChange)
{
	float allowedVelocity;
	uint8 Vol;
	allowedVelocity = 0.5f * params.m_pTransmission->fMaxVelocity;
	if (velocityChange < allowedVelocity)
		Vol = (MODEL_CAR_ENGINE_VOLUME * velocityChange / allowedVelocity);
	else
		Vol = MODEL_CAR_ENGINE_VOLUME;
	return Vol;
}

void
cAudioManager::ProcessModelCarEngine(cVehicleParams& params)
{
	CAutomobile *automobile;
	uint8 Vol;
	float velocityChange;

	if (!(params.m_fDistance < SQR(MODEL_CAR_ENGINE_MAX_DIST)))
		return;

	automobile = (CAutomobile *)params.m_pVehicle;
	if (!automobile->bEngineOn)
		return;

	if (automobile->m_nWheelsOnGround > 0)
		velocityChange = Abs(params.m_fVelocityChange);
	else {
		LowerGasPedalAudio(automobile);
		velocityChange = automobile->m_fGasPedalAudio * params.m_pTransmission->fMaxVelocity;
	}
	if (!(velocityChange > 0.001f))
		return;

	Vol = FindModelCarEngineVolume(params, velocityChange);
	if (!(Vol > 0))
		return;

	CalculateDistance(params.m_bDistanceCalculated, params.m_fDistance);
	m_sQueueSample.m_nVolume = ComputeVolume(Vol, MODEL_CAR_ENGINE_MAX_DIST, m_sQueueSample.m_fDistance);
	if (!(m_sQueueSample.m_nVolume > 0))
		return;

	m_sQueueSample.m_nCounter = 2;
	m_sQueueSample.m_nSampleIndex = SFX_REMOTE_CONTROLLED_CAR;
	m_sQueueSample.m_nBankIndex = SFX_BANK_0;
	m_sQueueSample.m_bIs2D = FALSE;
	m_sQueueSample.m_nPriority = 1;
	m_sQueueSample.m_nFrequency = (11025 * velocityChange / params.m_pTransmission->fMaxVelocity + 11025);
	m_sQueueSample.m_nLoopCount = 0;
	SET_EMITTING_VOLUME(Vol);
	SET_LOOP_OFFSETS(m_sQueueSample.m_nSampleIndex)
	m_sQueueSample.m_fSpeedMultiplier = 3.0f;
	m_sQueueSample.m_MaxDistance = MODEL_CAR_ENGINE_MAX_DIST;
	m_sQueueSample.m_bStatic = FALSE;
	m_sQueueSample.m_nFramesToPlay = 3;
	m_sQueueSample.m_bReverb = TRUE;
	SET_SOUND_REFLECTION(FALSE);
	AddSampleToRequestedQueue();
}

static bool
HasDriveWheelsOnGround(cVehicleParams& params)
{
	return (params.m_pTransmission != nil) && (((CAutomobile*)params.m_pVehicle)->m_nDriveWheelsOnGround > 0);
}

bool8
cAudioManager::ProcessVehicleRoadNoise(cVehicleParams& params)
{
	uint8 Vol;
	uint32 freq;
	float multiplier;
	int sampleFreq;
	float velocity;

	if (!(params.m_fDistance < SQR(VEHICLE_ROAD_NOISE_MAX_DIST)))
		return FALSE;

	if (!(HasDriveWheelsOnGround(params)))
		return TRUE;

	velocity = Abs(params.m_fVelocityChange);
	if (velocity > 0.0f) {
		CalculateDistance(params.m_bDistanceCalculated, params.m_fDistance);
		Vol = VEHICLE_ROAD_NOISE_VOLUME * Min(1.0f, velocity / (0.5f * params.m_pTransmission->fMaxVelocity));
		m_sQueueSample.m_nVolume = ComputeVolume(Vol, VEHICLE_ROAD_NOISE_MAX_DIST, m_sQueueSample.m_fDistance);
		if (m_sQueueSample.m_nVolume > 0) {
			m_sQueueSample.m_nCounter = 0;
			m_sQueueSample.m_nBankIndex = SFX_BANK_0;
			m_sQueueSample.m_bIs2D = FALSE;
			m_sQueueSample.m_nPriority = 3;
			if (params.m_pVehicle->m_nSurfaceTouched == SURFACE_WATER) {
				m_sQueueSample.m_nSampleIndex = SFX_BOAT_WATER_LOOP;
				freq = 6050 * Vol / VEHICLE_ROAD_NOISE_VOLUME + 16000;
			} else {
				m_sQueueSample.m_nSampleIndex = SFX_ROAD_NOISE;
				multiplier = (m_sQueueSample.m_fDistance / VEHICLE_ROAD_NOISE_MAX_DIST) * 0.5f;
				sampleFreq = SampleManager.GetSampleBaseFrequency(SFX_ROAD_NOISE);
				freq = (sampleFreq * multiplier) + ((3 * sampleFreq) >> 2);
			}
			m_sQueueSample.m_nFrequency = freq;
			m_sQueueSample.m_nLoopCount = 0;
			SET_EMITTING_VOLUME(Vol);
			SET_LOOP_OFFSETS(m_sQueueSample.m_nSampleIndex)
			m_sQueueSample.m_fSpeedMultiplier = 6.0f;
			m_sQueueSample.m_MaxDistance = VEHICLE_ROAD_NOISE_MAX_DIST;
			m_sQueueSample.m_bStatic = FALSE;
			m_sQueueSample.m_nFramesToPlay = 4;
			m_sQueueSample.m_bReverb = TRUE;
			SET_SOUND_REFLECTION(FALSE);
			AddSampleToRequestedQueue();
		}
	}
	return TRUE;
}

bool8
cAudioManager::ProcessWetRoadNoise(cVehicleParams& params)
{
	float relativeVelocity;
	uint8 Vol;
	float multiplier;
	int freq;
	float velChange;

	if (!(params.m_fDistance < SQR(WET_ROAD_NOISE_MAX_DIST)))
		return FALSE;

	if (HasDriveWheelsOnGround(params)) {
		velChange = Abs(params.m_fVelocityChange);
		if (velChange > 0.0f) {
			CalculateDistance(params.m_bDistanceCalculated, params.m_fDistance);
			relativeVelocity = Min(1.0f, velChange / (0.5f * params.m_pTransmission->fMaxVelocity));
			Vol = WET_ROAD_NOISE_VOLUME * relativeVelocity * CWeather::WetRoads;
			m_sQueueSample.m_nVolume = ComputeVolume(Vol, WET_ROAD_NOISE_MAX_DIST, m_sQueueSample.m_fDistance);
			if (m_sQueueSample.m_nVolume > 0) {
				m_sQueueSample.m_nCounter = 1;
				m_sQueueSample.m_nSampleIndex = SFX_ROAD_NOISE;
				m_sQueueSample.m_nBankIndex = SFX_BANK_0;
				m_sQueueSample.m_bIs2D = FALSE;
				m_sQueueSample.m_nPriority = 3;
				multiplier = (m_sQueueSample.m_fDistance / WET_ROAD_NOISE_MAX_DIST) * 0.5f;
				freq = SampleManager.GetSampleBaseFrequency(SFX_ROAD_NOISE);
				m_sQueueSample.m_nFrequency = freq + freq * multiplier;
				m_sQueueSample.m_nLoopCount = 0;
				SET_EMITTING_VOLUME(Vol);
				SET_LOOP_OFFSETS(m_sQueueSample.m_nSampleIndex)
				m_sQueueSample.m_fSpeedMultiplier = 6.0f;
				m_sQueueSample.m_MaxDistance = WET_ROAD_NOISE_MAX_DIST;
				m_sQueueSample.m_bStatic = FALSE;
				m_sQueueSample.m_nFramesToPlay = 4;
				m_sQueueSample.m_bReverb = TRUE;
				SET_SOUND_REFLECTION(FALSE);
				AddSampleToRequestedQueue();
			}
		}
	}
	return TRUE;
}

static bool
IsWheelSilent(CAutomobile *automobile, uint8 i)
{
	return automobile->m_aWheelState[i] == WHEEL_STATE_NORMAL || automobile->Damage.GetWheelStatus(i) == WHEEL_STATUS_MISSING;
}

static void
SetSkidSampleForSurface(cAudioManager *audio, uint8 surface, float skidVal, uint8 &Vol)
{
	switch (surface) {
	case SURFACE_GRASS:
	case SURFACE_HEDGE:
		audio->m_sQueueSample.m_nSampleIndex = SFX_RAIN;
		Vol >>= 2;
		audio->m_sQueueSample.m_nFrequency = 13000 * skidVal + 35000;
		audio->m_sQueueSample.m_nVolume >>= 2;
		break;
	case SURFACE_GRAVEL:
	case SURFACE_MUD_DRY:
	case SURFACE_SAND:
	case SURFACE_WATER:
		audio->m_sQueueSample.m_nSampleIndex = SFX_GRAVEL_SKID;
		audio->m_sQueueSample.m_nFrequency = 6000 * skidVal + 10000;
		break;

	default:
		audio->m_sQueueSample.m_nSampleIndex = SFX_SKID;
		audio->m_sQueueSample.m_nFrequency = 5000 * skidVal + 11000;
		break;
	}
}

static bool
IsFrontWheel(uint8 wheel)
{
	return wheel == CARWHEEL_FRONT_LEFT || wheel == CARWHEEL_FRONT_RIGHT;
}

static bool
IsRearWheel(uint8 wheel)
{
	return wheel == CARWHEEL_REAR_LEFT || wheel == CARWHEEL_REAR_RIGHT;
}

struct cWheelDrive
{
	cTransmission *transmission;
	float velocityChange;
};

static float
FindWheelSkidValue(cAudioManager *audio, uint8 wheel, CAutomobile *automobile, const cWheelDrive &drive)
{
	switch (drive.transmission->nDriveType) {
	case '4':
		return audio->GetVehicleDriveWheelSkidValue(wheel, automobile, drive.transmission, drive.velocityChange);
	case 'F':
		if (IsFrontWheel(wheel))
			return audio->GetVehicleDriveWheelSkidValue(wheel, automobile, drive.transmission, drive.velocityChange);
		return audio->GetVehicleNonDriveWheelSkidValue(wheel, automobile, drive.transmission, drive.velocityChange);
	case 'R':
		if (IsRearWheel(wheel))
			return audio->GetVehicleDriveWheelSkidValue(wheel, automobile, drive.transmission, drive.velocityChange);
		return audio->GetVehicleNonDriveWheelSkidValue(wheel, automobile, drive.transmission, drive.velocityChange);
	default:
		return 0.0f;
	}
}

static float
FindSkidValue(cAudioManager *audio, cVehicleParams &params, CAutomobile *automobile)
{
	cTransmission *transmission;
	float newSkidVal = 0.0f;
	float skidVal = 0.0f;

	for (uint8 i = 0; i < ARRAY_SIZE(automobile->m_aWheelState); i++) {
		if (IsWheelSilent(automobile, i))
			continue;
		transmission = params.m_pTransmission;
		newSkidVal = FindWheelSkidValue(audio, i, automobile, { transmission, params.m_fVelocityChange });
		skidVal = Max(skidVal, newSkidVal);
	}

	return skidVal;
}

bool8
cAudioManager::ProcessVehicleSkidding(cVehicleParams& params)
{
	CAutomobile *automobile;
	uint8 Vol;
	float skidVal;

	if (!(params.m_fDistance < SQR(VEHICLE_SKIDDING_MAX_DIST)))
		return FALSE;

	automobile = (CAutomobile *)params.m_pVehicle;
	if (!(automobile->m_nWheelsOnGround > 0))
		return TRUE;

	CalculateDistance(params.m_bDistanceCalculated, params.m_fDistance);
	skidVal = FindSkidValue(this, params, automobile);

	if (!(skidVal > 0.0f))
		return TRUE;

	Vol = VEHICLE_SKIDDING_VOLUME * skidVal;
	m_sQueueSample.m_nVolume = ComputeVolume(Vol, VEHICLE_SKIDDING_MAX_DIST, m_sQueueSample.m_fDistance);
	if (!(m_sQueueSample.m_nVolume > 0))
		return TRUE;

	m_sQueueSample.m_nCounter = 3;
	SetSkidSampleForSurface(this, params.m_pVehicle->m_nSurfaceTouched, skidVal, Vol);
	if (m_sQueueSample.m_nVolume == 0)
		return TRUE;

	m_sQueueSample.m_nBankIndex = SFX_BANK_0;
	m_sQueueSample.m_bIs2D = FALSE;
	m_sQueueSample.m_nPriority = 8;
	m_sQueueSample.m_nLoopCount = 0;
	SET_EMITTING_VOLUME(Vol);
	SET_LOOP_OFFSETS(m_sQueueSample.m_nSampleIndex)
	m_sQueueSample.m_fSpeedMultiplier = 3.0f;
	m_sQueueSample.m_MaxDistance = VEHICLE_SKIDDING_MAX_DIST;
	m_sQueueSample.m_bStatic = FALSE;
	m_sQueueSample.m_nFramesToPlay = 3;
	m_sQueueSample.m_bReverb = TRUE;
	SET_SOUND_REFLECTION(FALSE);
	AddSampleToRequestedQueue();
	return TRUE;
}

static float
FindFixedWheelSkidValue(float gasPedalAudio, cTransmission *transmission, float velocityChange)
{
	float relativeVelChange = 0.0f;
	float velChange;
	float relativeVel;

	relativeVel = gasPedalAudio;
	if (relativeVel > 0.4f)
		relativeVel = (gasPedalAudio - 0.4f) * (5.0f / 3.0f);

	velChange = Abs(velocityChange);
	if (velChange > 0.04f)
		relativeVelChange = Min(1.0f, velChange / transmission->fMaxVelocity);
	if (relativeVel > relativeVelChange)
		relativeVelChange = relativeVel;

	return relativeVelChange;
}

static float
FindTurnSkidValue(CAutomobile *automobile)
{
	return Min(1.0f, Abs(automobile->m_vecTurnSpeed.z) * 20.0f);
}

static float
FindRelativeVelocityChange(cTransmission *transmission, float velocityChange)
{
	return Min(1.0f, Abs(velocityChange) / transmission->fMaxVelocity);
}

float
cAudioManager::GetVehicleDriveWheelSkidValue(uint8 wheel, CAutomobile *automobile, cTransmission *transmission, float velocityChange)
{
	float relativeVelChange = 0.0f;
	float gasPedalAudio = automobile->m_fGasPedalAudio;

	switch (automobile->m_aWheelState[wheel])
	{
	case WHEEL_STATE_SPINNING:
		if (gasPedalAudio > 0.4f)
			relativeVelChange = (gasPedalAudio - 0.4f) * (5.0f / 3.0f) * 0.75f;
		break;
	case WHEEL_STATE_SKIDDING:
		relativeVelChange = FindRelativeVelocityChange(transmission, velocityChange);
		break;
	case WHEEL_STATE_FIXED:
		relativeVelChange = FindFixedWheelSkidValue(gasPedalAudio, transmission, velocityChange);

		break;
	default:
		break;
	}

	return Max(relativeVelChange, FindTurnSkidValue(automobile));
}

float
cAudioManager::GetVehicleNonDriveWheelSkidValue(uint8 wheel, CAutomobile *automobile, cTransmission *transmission, float velocityChange)
{
	float relativeVelChange = 0.0f;

	if (automobile->m_aWheelState[wheel] == WHEEL_STATE_SKIDDING)
		relativeVelChange = FindRelativeVelocityChange(transmission, velocityChange);

	return Max(relativeVelChange, FindTurnSkidValue(automobile));
}

static bool
IsBackingUp(CVehicle *veh)
{
	return veh->bEngineOn && veh->m_fGasPedal < 0.0f;
}

bool8
cAudioManager::ProcessVehicleReverseWarning(cVehicleParams& params)
{
	CVehicle *veh = params.m_pVehicle;

	if (params.m_fDistance < SQR(VEHICLE_REVERSE_WARNING_MAX_DIST)) {
		if (IsBackingUp(veh)) {
			CalculateDistance(params.m_bDistanceCalculated, params.m_fDistance);
			m_sQueueSample.m_nVolume = ComputeVolume(VEHICLE_REVERSE_WARNING_VOLUME, VEHICLE_REVERSE_WARNING_MAX_DIST, m_sQueueSample.m_fDistance);
			if (m_sQueueSample.m_nVolume > 0) {
				m_sQueueSample.m_nCounter = 12;
				m_sQueueSample.m_nSampleIndex = SFX_REVERSE_WARNING;
				m_sQueueSample.m_nBankIndex = SFX_BANK_0;
				m_sQueueSample.m_bIs2D = FALSE;
				m_sQueueSample.m_nPriority = 2;
				m_sQueueSample.m_nFrequency = (100 * m_sQueueSample.m_nEntityIndex % 1024) + SampleManager.GetSampleBaseFrequency(SFX_REVERSE_WARNING);
				m_sQueueSample.m_nLoopCount = 0;
				SET_EMITTING_VOLUME(VEHICLE_REVERSE_WARNING_VOLUME);
				SET_LOOP_OFFSETS(m_sQueueSample.m_nSampleIndex)
				m_sQueueSample.m_fSpeedMultiplier = 3.0f;
				m_sQueueSample.m_MaxDistance = VEHICLE_REVERSE_WARNING_MAX_DIST;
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

static bool
HasDoorHitItsLimit(int8 doorState)
{
	return doorState == DOORST_OPEN || doorState == DOORST_CLOSED;
}

static float
FindDoorHitVelocity(CAutomobile *automobile, uint8 door)
{
	if (!(automobile->Damage.GetDoorStatus(door) == DOOR_STATUS_SWINGING))
		return 0.0f;

	if (!(HasDoorHitItsLimit(automobile->Doors[door].m_nDoorState)))
		return 0.0f;

	return Min(0.3f, Abs(automobile->Doors[door].m_fAngVel));
}

bool8
cAudioManager::ProcessVehicleDoors(cVehicleParams& params)
{
	CAutomobile *automobile;
	uint8 Vol;
	float velocity;

	if (!(params.m_fDistance < SQR(VEHICLE_DOORS_MAX_DIST)))
		return FALSE;

	automobile = (CAutomobile *)params.m_pVehicle;
	CalculateDistance(params.m_bDistanceCalculated, params.m_fDistance);
	for (uint8 i = 0; i < ARRAY_SIZE(automobile->Doors); i++) {
		velocity = FindDoorHitVelocity(automobile, i);
		if (!(velocity > 0.0035f))
			continue;

		Vol = (VEHICLE_DOORS_VOLUME * velocity / 0.3f);
		m_sQueueSample.m_nVolume = ComputeVolume(Vol, VEHICLE_DOORS_MAX_DIST, m_sQueueSample.m_fDistance);
		if (!(m_sQueueSample.m_nVolume > 0))
			continue;

		m_sQueueSample.m_nCounter = i + 6;
		m_sQueueSample.m_nSampleIndex = m_anRandomTable[1] % 6 + SFX_COL_CAR_PANEL_1;
		m_sQueueSample.m_nFrequency = SampleManager.GetSampleBaseFrequency(m_sQueueSample.m_nSampleIndex) + RandomDisplacement(1000);
		m_sQueueSample.m_nBankIndex = SFX_BANK_0;
		m_sQueueSample.m_bIs2D = FALSE;
		m_sQueueSample.m_nPriority = 10;
		m_sQueueSample.m_nLoopCount = 1;
		SET_EMITTING_VOLUME(Vol);
		RESET_LOOP_OFFSETS
		m_sQueueSample.m_fSpeedMultiplier = 1.0f;
		m_sQueueSample.m_MaxDistance = VEHICLE_DOORS_MAX_DIST;
		m_sQueueSample.m_bStatic = TRUE;
		m_sQueueSample.m_bReverb = TRUE;
		SET_SOUND_REFLECTION(TRUE);
		AddSampleToRequestedQueue();
	}
	return TRUE;
}

static bool
HasJustBraked(cVehicleParams &params, CAutomobile *automobile)
{
	return automobile->bEngineOn && (automobile->m_fVelocityChangeForAudio >= 0.025f && params.m_fVelocityChange < 0.025f ||
	       automobile->m_fVelocityChangeForAudio <= -0.025f && params.m_fVelocityChange > 0.025f);
}

bool8
cAudioManager::ProcessAirBrakes(cVehicleParams& params)
{
	CAutomobile *automobile;
	uint8 Vol;

	if (params.m_fDistance < SQR(AIR_BRAKES_MAX_DIST)) {
		automobile = (CAutomobile *)params.m_pVehicle;
		if (HasJustBraked(params, automobile)) {
			CalculateDistance(params.m_bDistanceCalculated, params.m_fDistance);
			Vol = m_anRandomTable[0] % 10 + AIR_BRAKES_VOLUME;
			m_sQueueSample.m_nVolume = ComputeVolume(Vol, AIR_BRAKES_MAX_DIST, m_sQueueSample.m_fDistance);
			if (m_sQueueSample.m_nVolume > 0) {
				m_sQueueSample.m_nCounter = 13;
				m_sQueueSample.m_nSampleIndex = SFX_AIR_BRAKES;
				m_sQueueSample.m_nFrequency = SampleManager.GetSampleBaseFrequency(SFX_AIR_BRAKES);
				m_sQueueSample.m_nFrequency += RandomDisplacement(m_sQueueSample.m_nFrequency >> 4);
				m_sQueueSample.m_nBankIndex = SFX_BANK_0;
				m_sQueueSample.m_bIs2D = FALSE;
				m_sQueueSample.m_nPriority = 10;
				m_sQueueSample.m_nLoopCount = 1;
				SET_EMITTING_VOLUME(Vol);
				RESET_LOOP_OFFSETS
				m_sQueueSample.m_fSpeedMultiplier = 0.0f;
				m_sQueueSample.m_MaxDistance = AIR_BRAKES_MAX_DIST;
				m_sQueueSample.m_bStatic = TRUE;
				m_sQueueSample.m_bReverb = TRUE;
				SET_SOUND_REFLECTION(FALSE);
				AddSampleToRequestedQueue();
			}
		}
		return TRUE;
	}
	return FALSE;
}

bool8
cAudioManager::ProcessEngineDamage(cVehicleParams& params)
{
	CAutomobile *veh;
	uint8 engineStatus;
	uint8 Vol;

	if (params.m_fDistance < SQR(ENGINE_DAMAGE_MAX_DIST)) {
		veh = (CAutomobile *)params.m_pVehicle;
		if (veh->bEngineOn) {
			engineStatus = veh->Damage.GetEngineStatus();
			if (engineStatus > 250 || engineStatus < 100)
				return TRUE;
			if (engineStatus >= 225) {
				Vol = ENGINE_DAMAGE_ON_FIRE_VOLUME;
				m_sQueueSample.m_nSampleIndex = SFX_CAR_ON_FIRE;
				m_sQueueSample.m_nPriority = 7;
				m_sQueueSample.m_nFrequency = SampleManager.GetSampleBaseFrequency(SFX_CAR_ON_FIRE);
			} else {
				m_sQueueSample.m_nSampleIndex = SFX_JUMBO_TAXI;
				Vol = ENGINE_DAMAGE_VOLUME;
				m_sQueueSample.m_nPriority = 7;
				m_sQueueSample.m_nFrequency = 40000;
			}
			CalculateDistance(params.m_bDistanceCalculated, params.m_fDistance);
			m_sQueueSample.m_nVolume = ComputeVolume(Vol, ENGINE_DAMAGE_MAX_DIST, m_sQueueSample.m_fDistance);
			if (m_sQueueSample.m_nVolume > 0) {
				m_sQueueSample.m_nCounter = 28;
				m_sQueueSample.m_nBankIndex = SFX_BANK_0;
				m_sQueueSample.m_bIs2D = FALSE;
				m_sQueueSample.m_nLoopCount = 0;
				SET_EMITTING_VOLUME(Vol);
				SET_LOOP_OFFSETS(m_sQueueSample.m_nSampleIndex)
				m_sQueueSample.m_fSpeedMultiplier = 2.0f;
				m_sQueueSample.m_MaxDistance = ENGINE_DAMAGE_MAX_DIST;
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

void
cAudioManager::PlayNearTrainSound(uint8 Vol)
{
	m_sQueueSample.m_nVolume = ComputeVolume(Vol, TRAIN_NOISE_NEAR_MAX_DIST, m_sQueueSample.m_fDistance);
	if (m_sQueueSample.m_nVolume > 0) {
		m_sQueueSample.m_nCounter = 33;
		m_sQueueSample.m_nSampleIndex = SFX_TRAIN_NEAR;
		m_sQueueSample.m_nBankIndex = SFX_BANK_0;
		m_sQueueSample.m_bIs2D = FALSE;
		m_sQueueSample.m_nPriority = 5;
		m_sQueueSample.m_nFrequency = SampleManager.GetSampleBaseFrequency(SFX_TRAIN_NEAR) + 100 * m_sQueueSample.m_nEntityIndex % 987;
		m_sQueueSample.m_nLoopCount = 0;
		SET_EMITTING_VOLUME(Vol);
		SET_LOOP_OFFSETS(m_sQueueSample.m_nSampleIndex)
		m_sQueueSample.m_fSpeedMultiplier = 6.0f;
		m_sQueueSample.m_MaxDistance = TRAIN_NOISE_NEAR_MAX_DIST;
		m_sQueueSample.m_bStatic = FALSE;
		m_sQueueSample.m_nFramesToPlay = 3;
		m_sQueueSample.m_bReverb = TRUE;
		SET_SOUND_REFLECTION(FALSE);
		AddSampleToRequestedQueue();
	}
}

bool8
cAudioManager::ProcessTrainNoise(cVehicleParams& params)
{
	CTrain *train;
	uint8 Vol;
	float speedMultipler;

	if (!(params.m_fDistance < SQR(TRAIN_NOISE_FAR_MAX_DIST)))
		return FALSE;

	if (params.m_fVelocityChange > 0.0f) {
		CalculateDistance(params.m_bDistanceCalculated, params.m_fDistance);
		train = (CTrain *)params.m_pVehicle;
		speedMultipler = Min(1.0f, train->m_fSpeed * 250.0f / 51.0f);
		Vol = (TRAIN_NOISE_VOLUME * speedMultipler);
		if (train->m_fWagonPosition == 0.0f) {
			m_sQueueSample.m_nVolume = ComputeVolume(Vol, TRAIN_NOISE_FAR_MAX_DIST, m_sQueueSample.m_fDistance);
			if (m_sQueueSample.m_nVolume > 0) {
				m_sQueueSample.m_nCounter = 32;
				m_sQueueSample.m_nSampleIndex = SFX_TRAIN_FAR;
				m_sQueueSample.m_nBankIndex = SFX_BANK_0;
				m_sQueueSample.m_bIs2D = FALSE;
				m_sQueueSample.m_nPriority = 2;
				m_sQueueSample.m_nFrequency = SampleManager.GetSampleBaseFrequency(SFX_TRAIN_FAR);
				m_sQueueSample.m_nLoopCount = 0;
				SET_EMITTING_VOLUME(Vol);
				SET_LOOP_OFFSETS(m_sQueueSample.m_nSampleIndex)
				m_sQueueSample.m_fSpeedMultiplier = 3.0f;
				m_sQueueSample.m_MaxDistance = TRAIN_NOISE_FAR_MAX_DIST;
				m_sQueueSample.m_bStatic = FALSE;
				m_sQueueSample.m_nFramesToPlay = 3;
				m_sQueueSample.m_bReverb = TRUE;
				SET_SOUND_REFLECTION(FALSE);
				AddSampleToRequestedQueue();
			}
		}
		if (params.m_fDistance < SQR(TRAIN_NOISE_NEAR_MAX_DIST)) {
			PlayNearTrainSound(Vol);
		}
	}
	return TRUE;
}

static bool
IsMovingInWater(cVehicleParams& params, float velocityChange)
{
	return velocityChange > 0.0005f && ((CBoat*)params.m_pVehicle)->bBoatInWater;
}

bool8
cAudioManager::ProcessBoatMovingOverWater(cVehicleParams& params)
{
	float velocityChange;
	uint8 Vol;
	float multiplier;

	if (params.m_fDistance < SQR(BOAT_MOVING_OVER_WATER_MAX_DIST)) {
		velocityChange = Abs(params.m_fVelocityChange);
		if (IsMovingInWater(params, velocityChange)) {
			velocityChange = Min(0.75f, velocityChange);
			multiplier = (velocityChange - 0.0005f) / (1499.0f / 2000.0f);
			CalculateDistance(params.m_bDistanceCalculated, params.m_fDistance);
			Vol = (BOAT_MOVING_OVER_WATER_VOLUME * multiplier);
			m_sQueueSample.m_nVolume = ComputeVolume(Vol, BOAT_MOVING_OVER_WATER_MAX_DIST, m_sQueueSample.m_fDistance);
			if (m_sQueueSample.m_nVolume > 0) {
				m_sQueueSample.m_nCounter = 38;
				m_sQueueSample.m_nSampleIndex = SFX_BOAT_WATER_LOOP;
				m_sQueueSample.m_nBankIndex = SFX_BANK_0;
				m_sQueueSample.m_bIs2D = FALSE;
				m_sQueueSample.m_nPriority = 3;
				m_sQueueSample.m_nFrequency = (6050 * multiplier) + 16000;
				m_sQueueSample.m_nLoopCount = 0;
				SET_EMITTING_VOLUME(Vol);
				SET_LOOP_OFFSETS(m_sQueueSample.m_nSampleIndex)
				m_sQueueSample.m_fSpeedMultiplier = 2.0f;
				m_sQueueSample.m_MaxDistance = BOAT_MOVING_OVER_WATER_MAX_DIST;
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
