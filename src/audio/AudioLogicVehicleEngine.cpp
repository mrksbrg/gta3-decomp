#include "common.h"

#include "AudioManager.h"
#include "audio_enums.h"
#include "Automobile.h"
#include "DMAudio.h"
#include "MusicManager.h"
#include "Pad.h"
#include "PlayerPed.h"
#include "Replay.h"
#include "Transmission.h"
#include "Vehicle.h"
#include "sampman.h"
#include "AudioLogicVehicleShared.h"
#include "AudioLogicVehicleSettings.h"

#ifndef GTA_PS2
#define CHANNEL_PLAYER_VEHICLE_ENGINE m_nActiveSamples
#endif

bool8 bPlayerJustEnteredCar;

static float
FindFourWheelDriveTraction(CAutomobile *automobile)
{
	float traction = 0.0f;
	for (uint8 i = 0; i < ARRAY_SIZE(automobile->m_aWheelState); i++) {
		if (automobile->m_aWheelState[i] == WHEEL_STATE_SPINNING)
			traction += 0.05f;
	}
	return traction;
}

static float
FindFrontWheelDriveTraction(CAutomobile *automobile)
{
	float traction = 0.0f;

	if (automobile->m_aWheelState[CARWHEEL_FRONT_LEFT] == WHEEL_STATE_SPINNING)
		traction += 0.1f;
	if (automobile->m_aWheelState[CARWHEEL_FRONT_RIGHT] == WHEEL_STATE_SPINNING)
		traction += 0.1f;

	return traction;
}

static float
FindSpinningWheelTraction(CAutomobile *automobile, cTransmission *transmission)
{
	float traction = 0.0f;

	switch (transmission->nDriveType) {
	case '4':
		traction = FindFourWheelDriveTraction(automobile);
		break;
	case 'F':
		traction = FindFrontWheelDriveTraction(automobile);
		break;
	case 'R':
		if (automobile->m_aWheelState[CARWHEEL_REAR_LEFT] == WHEEL_STATE_SPINNING)
			traction += 0.1f;
		if (automobile->m_aWheelState[CARWHEEL_REAR_RIGHT] == WHEEL_STATE_SPINNING)
			traction += 0.1f;
		break;
	default:
		break;
	}

	return traction;
}

static float
FindTraction(cVehicleParams &params, CAutomobile *automobile, cTransmission *transmission)
{
	float traction = 0.0f;

	if (automobile->bIsHandbrakeOn) {
		if (params.m_fVelocityChange == 0.0f)
			traction = 0.9f;
	} else if (params.m_pVehicle->GetStatus() == STATUS_SIMPLE) {
		traction = 0.0f;
	} else {
		traction = FindSpinningWheelTraction(automobile, transmission);
	}

	return traction;
}

static bool
IsPullingAway(cVehicleParams &params, CAutomobile *automobile, cTransmission *transmission, float traction)
{
	return traction == 0.0f && automobile->GetStatus() != STATUS_SIMPLE &&
	       params.m_fVelocityChange < transmission->Gears[1].fShiftUpVelocity;
}

struct CDrivenCar
{
	CAutomobile *automobile;
	cTransmission *transmission;
};

static float
FindEngineModificator(cVehicleParams &params, const CDrivenCar &car, uint8 currentGear, float traction)
{
	float relativeGearChange;
	float modificator;

	if (car.transmission->fMaxVelocity > 0.0f) {
		if (currentGear > 0) {
			relativeGearChange =
				Min(1.0f, (params.m_fVelocityChange - car.transmission->Gears[currentGear].fShiftDownVelocity) / car.transmission->fMaxVelocity * 2.5f);
			if (IsPullingAway(params, car.automobile, car.transmission, traction)) {
				traction = 0.7f;
			}
			modificator = traction * car.automobile->m_fGasPedalAudio * 0.95f + (1.0f - traction) * relativeGearChange;
		} else
			modificator =
				Min(1.0f, 1.0f - Abs((params.m_fVelocityChange - car.transmission->Gears[0].fShiftDownVelocity) / car.transmission->fMaxReverseVelocity));
	}
	else
		modificator = 0.0f;

	return modificator;
}

static void
SetSimpleEngineSample(float modificator, cAudioManager *audio, cVehicleParams &params, uint32 &freq)
{
	if (modificator < 0.02f) {
		audio->m_sQueueSample.m_nSampleIndex = aVehicleSettings[params.m_nIndex].m_nBank - CAR_SFX_BANKS_OFFSET + SFX_CAR_IDLE_1;
		freq = modificator * 10000 + 22050;
		audio->m_sQueueSample.m_nCounter = 52;
	} else {
		audio->m_sQueueSample.m_nSampleIndex = aVehicleSettings[params.m_nIndex].m_nAccelerationSampleIndex;
		audio->m_sQueueSample.m_nCounter = 2;
	}
}

struct CLoadedCar
{
	CAutomobile *automobile;
	float modificator;
};

static uint32
SetVehicleEngineSample(cAudioManager *audio, cVehicleParams &params, const CLoadedCar &car, uint32 freq)
{
	if (car.automobile->GetStatus() == STATUS_SIMPLE) {
		SetSimpleEngineSample(car.modificator, audio, params, freq);
	} else {
		if (car.automobile->m_fGasPedal < 0.05f) {
			audio->m_sQueueSample.m_nSampleIndex = aVehicleSettings[params.m_nIndex].m_nBank - CAR_SFX_BANKS_OFFSET + SFX_CAR_IDLE_1;
			freq = car.modificator * 10000 + 22050;
			audio->m_sQueueSample.m_nCounter = 52;
		} else {
			audio->m_sQueueSample.m_nSampleIndex = aVehicleSettings[params.m_nIndex].m_nAccelerationSampleIndex;
			audio->m_sQueueSample.m_nCounter = 2;
		}
	}

	return freq;
}

static float
UpdateGasPedalAudioInAir(CAutomobile *automobile)
{
	if (automobile->m_nDriveWheelsOnGround > 0)
		automobile->m_fGasPedalAudio *= 0.4f;

	return automobile->m_fGasPedalAudio;
}

static uint8
FindVehicleEngineVolume(float modificator)
{
	uint8 Vol;

	if (modificator < 0.75f)
		Vol = modificator / 0.75f * (VEHICLE_ENGINE_FULL_VOLUME-VEHICLE_ENGINE_BASE_VOLUME) + VEHICLE_ENGINE_BASE_VOLUME;
	else
		Vol = VEHICLE_ENGINE_FULL_VOLUME;

	return Vol;
}

static uint8
FindOtherVehicleEngineVolume(cVehicleParams &params, CAutomobile *automobile, float &modificator, uint32 &freq)
{
	cTransmission *transmission;
	uint8 currentGear;
	uint8 Vol;
	float traction = 0.0f;

	transmission = params.m_pTransmission;
	if (transmission != nil) {
		currentGear = params.m_pVehicle->m_nCurrentGear;
		if (automobile->m_nWheelsOnGround > 0) {
			traction = FindTraction(params, automobile, transmission);
			modificator = FindEngineModificator(params, { automobile, transmission }, currentGear, traction);
		} else {
			modificator = UpdateGasPedalAudioInAir(automobile);
		}
		if (currentGear == 0 && automobile->m_nWheelsOnGround > 0)
			freq = 13000 * modificator + 14000;
		else
			freq = 1200 * currentGear + 18000 * modificator + 14000;
		Vol = FindVehicleEngineVolume(modificator);
	} else {
		modificator = 0.0f;
		Vol = VEHICLE_ENGINE_BASE_VOLUME;
	}

	return Vol;
}

static bool8
IsTruckEngineSample(uint32 sampleIndex)
{
	return sampleIndex == SFX_CAR_IDLE_6 || sampleIndex == SFX_CAR_REV_6;
}

static bool8
IsWreckOfPlayer(CVehicle *veh)
{
	return FindPlayerVehicle() == veh && veh->GetStatus() == STATUS_WRECKED;
}

bool8
cAudioManager::ProcessVehicleEngine(cVehicleParams& params)
{
	CAutomobile *automobile;
#ifdef FIX_BUGS
	uint32 freq = 0; // uninitialized variable
#else
	uint32 freq;
#endif
	uint8 Vol;
	float modificator;

	if (!(params.m_fDistance < SQR(VEHICLE_ENGINE_MAX_DIST)))
		return FALSE;

	if (IsWreckOfPlayer(params.m_pVehicle)) {
		SampleManager.StopChannel(CHANNEL_PLAYER_VEHICLE_ENGINE);
		return TRUE;
	}
	if (!params.m_pVehicle->bEngineOn)
		return TRUE;

	CalculateDistance(params.m_bDistanceCalculated, params.m_fDistance);
	automobile = (CAutomobile *)params.m_pVehicle;
	if (params.m_nIndex == DODO)
		ProcessCesna(params);
	else if (FindPlayerVehicle() == automobile)
		ProcessPlayersVehicleEngine(params, automobile);
	else {
		Vol = FindOtherVehicleEngineVolume(params, automobile, modificator, freq);
		m_sQueueSample.m_nVolume = ComputeVolume(Vol, VEHICLE_ENGINE_MAX_DIST, m_sQueueSample.m_fDistance);
		if (m_sQueueSample.m_nVolume > 0) {
			freq = SetVehicleEngineSample(this, params, { automobile, modificator }, freq);
			m_sQueueSample.m_nBankIndex = SFX_BANK_0;
			m_sQueueSample.m_bIs2D = FALSE;
			m_sQueueSample.m_nPriority = 3;
			m_sQueueSample.m_nFrequency = freq + 100 * m_sQueueSample.m_nEntityIndex % 1000;
			if (IsTruckEngineSample(m_sQueueSample.m_nSampleIndex))
				m_sQueueSample.m_nFrequency >>= 1;
			m_sQueueSample.m_nLoopCount = 0;
			SET_EMITTING_VOLUME(Vol);
			SET_LOOP_OFFSETS(m_sQueueSample.m_nSampleIndex)
			m_sQueueSample.m_fSpeedMultiplier = 6.0f;
			m_sQueueSample.m_MaxDistance = VEHICLE_ENGINE_MAX_DIST;
			m_sQueueSample.m_bStatic = FALSE;
			m_sQueueSample.m_nFramesToPlay = 8;
			m_sQueueSample.m_bReverb = TRUE;
			SET_SOUND_REFLECTION(FALSE);
			AddSampleToRequestedQueue();
		}
	}
	return TRUE;
}

void
cAudioManager::UpdateGasPedalAudio(CAutomobile *automobile)
{
	float gasPedal = Abs(automobile->m_fGasPedal);
	float gasPedalAudio = automobile->m_fGasPedalAudio;

	if (gasPedalAudio < gasPedal)
		automobile->m_fGasPedalAudio = Min(gasPedalAudio + 0.09f, gasPedal);
	else
		automobile->m_fGasPedalAudio = Max(gasPedalAudio - 0.07f, gasPedal);
}

void
cAudioManager::PlayerJustGotInCar()
{
	if (m_bIsInitialised)
		bPlayerJustEnteredCar = TRUE;
}

void
cAudioManager::PlayerJustLeftCar(void)
{
	// UNUSED: This is a perfectly empty function.
}

struct CPlayerCarSound
{
	uint32 freq;
	uint32 sample;
	uint8 bank;
	uint8 counter;

	CPlayerCarSound(uint32 freq_, uint32 sample_, uint8 bank_, uint8 counter_) : freq(freq_), sample(sample_), bank(bank_), counter(counter_) {}
};

void
cAudioManager::AddPlayerCarSample(uint8 Vol, const CPlayerCarSound &sound, bool8 bLooping)
{
	m_sQueueSample.m_nVolume = ComputeVolume(Vol, VEHICLE_ENGINE_MAX_DIST, m_sQueueSample.m_fDistance);
	if (m_sQueueSample.m_nVolume > 0) {
		m_sQueueSample.m_nCounter = sound.counter;
		m_sQueueSample.m_nSampleIndex = sound.sample;
#ifdef GTA_PS2
		m_sQueueSample.m_nBankIndex = sound.bank;
#else
		m_sQueueSample.m_nBankIndex = SFX_BANK_0;
#endif // GTA_PS2
		m_sQueueSample.m_bIs2D = FALSE;
		m_sQueueSample.m_nPriority = 0;
		m_sQueueSample.m_nFrequency = sound.freq;
		if (bLooping) {
			m_sQueueSample.m_nLoopCount = 0;
			m_sQueueSample.m_nFramesToPlay = 8;
		} else
			m_sQueueSample.m_nLoopCount = 1;
		SET_EMITTING_VOLUME(Vol);
		SET_LOOP_OFFSETS(m_sQueueSample.m_nSampleIndex)
		m_sQueueSample.m_fSpeedMultiplier = 6.0f;
		m_sQueueSample.m_MaxDistance = VEHICLE_ENGINE_MAX_DIST;
		m_sQueueSample.m_bStatic = FALSE;
		m_sQueueSample.m_bReverb = TRUE;
		SET_SOUND_REFLECTION(FALSE);
		AddSampleToRequestedQueue();
	}
}

static void
PlayPlayersCesna(cAudioManager *audio)
{
	static uint8 nAccel = 0;

	if (Pads[0].GetAccelerate() > 0) {
		if (nAccel < 60)
			nAccel++;
	} else
		if (nAccel > 0)
			nAccel--;
	audio->AddPlayerCarSample(PLAYER_VEHICLE_ENGINE_VOLUME * (60 - nAccel) / 60 + 20, CPlayerCarSound(8500 * nAccel / 60 + 17000, SFX_CESNA_IDLE, SFX_BANK_0, 52), TRUE);
	audio->AddPlayerCarSample(PLAYER_VEHICLE_ENGINE_VOLUME * nAccel / 60 + 20, CPlayerCarSound(8500 * nAccel / 60 + 17000, SFX_CESNA_REV, SFX_BANK_0, 2), TRUE);
}

void
cAudioManager::ProcessCesna(cVehicleParams& params)
{
#ifdef THIS_IS_STUPID
	((CAutomobile *)params.m_pVehicle)->Damage.GetEngineStatus();
#endif

	if (FindPlayerVehicle() == params.m_pVehicle) {
		if (params.m_nIndex == DODO) {
			PlayPlayersCesna(this);
		}
		return;
	}
	if (params.m_nIndex == DODO) {
		AddPlayerCarSample(PLAYER_VEHICLE_ENGINE_VOLUME + 20, CPlayerCarSound(17000, SFX_CESNA_IDLE, SFX_BANK_0, 52), TRUE);
		return;
	}
	if (!(params.m_fDistance < SQR(CESNA_IDLE_MAX_DIST)))
		return;

	CalculateDistance(params.m_bDistanceCalculated, params.m_fDistance);
	m_sQueueSample.m_nVolume = ComputeVolume(CESNA_VOLUME, CESNA_IDLE_MAX_DIST, m_sQueueSample.m_fDistance);
	if (m_sQueueSample.m_nVolume > 0) {
		m_sQueueSample.m_nCounter = 52;
		m_sQueueSample.m_nSampleIndex = SFX_CESNA_IDLE;
		m_sQueueSample.m_nBankIndex = SFX_BANK_0;
		m_sQueueSample.m_bIs2D = FALSE;
		m_sQueueSample.m_nPriority = 0;
		m_sQueueSample.m_nFrequency = 12500;
		m_sQueueSample.m_nLoopCount = 0;
		m_sQueueSample.m_nFramesToPlay = 8;
		SET_EMITTING_VOLUME(CESNA_VOLUME);
		SET_LOOP_OFFSETS(m_sQueueSample.m_nSampleIndex)
		m_sQueueSample.m_fSpeedMultiplier = 8.0f;
		m_sQueueSample.m_MaxDistance = CESNA_IDLE_MAX_DIST;
		m_sQueueSample.m_bStatic = FALSE;
		m_sQueueSample.m_bReverb = TRUE;
		SET_SOUND_REFLECTION(FALSE);
		AddSampleToRequestedQueue();
	}
	if (!(params.m_fDistance < SQR(CESNA_REV_MAX_DIST)))
		return;

	m_sQueueSample.m_nVolume = ComputeVolume(CESNA_VOLUME, CESNA_REV_MAX_DIST, m_sQueueSample.m_fDistance);
	if (!(m_sQueueSample.m_nVolume > 0))
		return;

	m_sQueueSample.m_nCounter = 2;
	m_sQueueSample.m_nSampleIndex = SFX_CESNA_REV;
	m_sQueueSample.m_nBankIndex = SFX_BANK_0;
	m_sQueueSample.m_bIs2D = FALSE;
	m_sQueueSample.m_nPriority = 0;
	m_sQueueSample.m_nFrequency = 25000;
	m_sQueueSample.m_nLoopCount = 0;
	m_sQueueSample.m_nFramesToPlay = 4;
	SET_EMITTING_VOLUME(CESNA_VOLUME);
	SET_LOOP_OFFSETS(m_sQueueSample.m_nSampleIndex)
	m_sQueueSample.m_fSpeedMultiplier = 8.0f;
	m_sQueueSample.m_MaxDistance = CESNA_REV_MAX_DIST;
	m_sQueueSample.m_bStatic = FALSE;
	m_sQueueSample.m_bReverb = TRUE;
	SET_SOUND_REFLECTION(FALSE);
	AddSampleToRequestedQueue();
}

struct CDrivingState
{
	int16 accelerateState;
	uint8 currentGear;
};

static bool
IsOnlyRevving(cVehicleParams &params, CAutomobile *automobile, const CDrivingState &driving, bool8 lostTraction)
{
	return driving.accelerateState < 150 || automobile->m_nWheelsOnGround == 0 || automobile->bIsHandbrakeOn || lostTraction ||
	       driving.currentGear < 2 && params.m_fVelocityChange - automobile->m_fVelocityChangeForAudio < 0.01f;
}

static bool
HasNoGrip(CAutomobile *automobile, bool8 lostTraction)
{
	return automobile->m_nWheelsOnGround == 0 || automobile->bIsHandbrakeOn || lostTraction;
}

static bool
HasLostFrontAndRearGrip(CAutomobile *automobile)
{
	return (automobile->m_aWheelState[CARWHEEL_FRONT_LEFT] != WHEEL_STATE_NORMAL || automobile->m_aWheelState[CARWHEEL_FRONT_RIGHT] != WHEEL_STATE_NORMAL) &&
	       (automobile->m_aWheelState[CARWHEEL_REAR_LEFT] != WHEEL_STATE_NORMAL || automobile->m_aWheelState[CARWHEEL_REAR_RIGHT] != WHEEL_STATE_NORMAL);
}

static uint8
CountSlippingWheels(CAutomobile *automobile)
{
	uint8 wheelInUseCounter = 0;
	for (uint8 i = 0; i < ARRAY_SIZE(automobile->m_aWheelState); i++) {
		if (automobile->m_aWheelState[i] != WHEEL_STATE_NORMAL)
			wheelInUseCounter++;
	}
	return wheelInUseCounter;
}

static bool
HasLostRearGrip(CAutomobile *automobile)
{
	return (automobile->m_aWheelState[CARWHEEL_REAR_LEFT] != WHEEL_STATE_NORMAL) || (automobile->m_aWheelState[CARWHEEL_REAR_RIGHT] != WHEEL_STATE_NORMAL);
}

static bool8
HasLostTraction(CAutomobile *automobile, cTransmission *transmission)
{
	bool8 lostTraction = FALSE;

	switch (transmission->nDriveType)
	{
	case '4':
		if (CountSlippingWheels(automobile) > 2)
			lostTraction = TRUE;
		break;
	case 'F':
		if (HasLostFrontAndRearGrip(automobile))
			lostTraction = TRUE;
		break;
	case 'R':
		if (HasLostRearGrip(automobile))
			lostTraction = TRUE;
		break;
	default:
		break;
	}

	return lostTraction;
}

static bool
HasJustLostGrip(CAutomobile *automobile, bool8 lostTraction, bool8 bLostTractionLastFrame, bool8 bHandbrakeOnLastFrame)
{
	return automobile->m_nWheelsOnGround == 0 && automobile->m_nDriveWheelsOnGround > 0 ||
	       (automobile->bIsHandbrakeOn && !bHandbrakeOnLastFrame || lostTraction && !bLostTractionLastFrame) && automobile->m_nWheelsOnGround > 0;
}

static bool
IsLosingLoad(cVehicleParams &params, CAutomobile *automobile, bool8 lostTraction)
{
	return automobile->m_nWheelsOnGround == 0 || automobile->bIsHandbrakeOn || lostTraction ||
	       params.m_fVelocityChange < 0.01f && automobile->m_fGasPedalAudio > 0.2f;
}

static bool
MustStopCruising(cVehicleParams &params, CAutomobile *automobile, const CDrivingState &driving, bool8 lostTraction)
{
	return driving.accelerateState < 150 || automobile->m_nWheelsOnGround == 0 || automobile->bIsHandbrakeOn || lostTraction ||
		driving.currentGear < params.m_pTransmission->nNumberOfGears - 1;
}

static int
FindSlopeFreqModifier(cVehicleParams &params, bool8 slowingDown)
{
	float time;
	int freqModifier;

	if (params.m_fVelocityChange != 0.0f) {
		time = params.m_pVehicle->m_vecMoveSpeed.z / params.m_fVelocityChange;
		if (time > 0.0f)
			freqModifier = -(Min(0.2f, time) * 3000 * 5);
		else
			freqModifier = -(Max(-0.2f, time) * 3000 * 5);
		if (slowingDown)
			freqModifier = -freqModifier;
	} else
		freqModifier = 0;

	return freqModifier;
}

static void
UpdateCruising(cVehicleParams &params, CAutomobile *automobile, int16 accelerateState, uint32 &nCruising)
{
	if (accelerateState < 220 || params.m_fVelocityChange + 0.001f < automobile->m_fVelocityChangeForAudio) {
		if (nCruising > 3)
			nCruising--;
	} else
		if (nCruising < 800)
			nCruising++;
}

static float
FindSlowingGasPedalAudio(cVehicleParams &params, CAutomobile *automobile, bool8 lostTraction)
{
	float gasPedalAudio;

	if (HasNoGrip(automobile, lostTraction))
		gasPedalAudio = automobile->m_fGasPedalAudio;
	else
		gasPedalAudio = Min(1.0f, params.m_fVelocityChange / params.m_pTransmission->fMaxReverseVelocity);

	gasPedalAudio = Max(0.0f, gasPedalAudio);

	return gasPedalAudio;
}

static int32
LowerFreqForTruck(int32 freq, uint8 engineSoundType)
{
	if (engineSoundType == SFX_BANK_TRUCK)
		freq >>= 1;
	return freq;
}

static int
FindRevvingFreqWithoutGrip(CAutomobile *automobile, bool8 justLostGrip, uint8 &vol)
{
	if (justLostGrip)
		automobile->m_fGasPedalAudio *= 0.6f;
	vol = (25 * automobile->m_fGasPedalAudio) + 60;
	return (15000 * automobile->m_fGasPedalAudio) + 14000;
}

static void
PlayFingerOffAccel(cAudioManager *audio, float gasPedalAudio, uint32 soundOffset, uint8 engineSoundType)
{
	int32 freq;

	if (gasPedalAudio > 0.05f) {
		freq = (5000 * (gasPedalAudio - 0.05f) / 0.95f) + 19000;
		freq = LowerFreqForTruck(freq, engineSoundType);
		audio->AddPlayerCarSample((25 * (gasPedalAudio - 0.05f) / 0.95f) + 40, CPlayerCarSound(freq, (soundOffset + SFX_CAR_FINGER_OFF_ACCEL_1), engineSoundType, 63),
		                   FALSE);
	}
}

static int16
FindAccelerateState(CAutomobile *automobile)
{
#ifdef FIX_BUGS // fix acceleration sound on exiting the vehicle
	if (CReplay::IsPlayingBack() || FindPlayerPed()->GetPedState() == PED_EXIT_CAR)
#else
	if (CReplay::IsPlayingBack())
#endif
		return 255 * Clamp(automobile->m_fGasPedal, 0.0f, 1.0f);
	return Pads[0].GetAccelerate();
}

static uint32
FindPlayerEngineChannel(cAudioManager *manager)
{
#ifdef GTA_PS2
	return CHANNEL_PLAYER_VEHICLE_ENGINE;
#else
	return manager->CHANNEL_PLAYER_VEHICLE_ENGINE;
#endif
}

static void
StopEngineSampleIfPlaying(cAudioManager *audio, bool8 channelUsed, bool8 &bAccelSampleStopped)
{
	if (channelUsed) {
		SampleManager.StopChannel(FindPlayerEngineChannel(audio));
		bAccelSampleStopped = TRUE;
	}
}

static void
LowerGasPedalAudio(cVehicleParams& params, CAutomobile *automobile, bool8 lostTraction, float &gasPedalAudio)
{
	if (IsLosingLoad(params, automobile, lostTraction)) {
		automobile->m_fGasPedalAudio *= 0.6f;
		gasPedalAudio = automobile->m_fGasPedalAudio;
	}
}

static void
PlayIdleEngine(cAudioManager *audio, float gasPedalAudio, uint8 engineSoundType)
{
	int32 freq;

	freq = (10000 * gasPedalAudio) + 22050;
	freq = LowerFreqForTruck(freq, engineSoundType);
	audio->AddPlayerCarSample(110 - (40 * gasPedalAudio), CPlayerCarSound(freq, (engineSoundType - CAR_SFX_BANKS_OFFSET + SFX_CAR_IDLE_1), SFX_BANK_0, 52), TRUE);
}

static int
FindRevvingFreqWithGrip(CAutomobile *automobile, float accelerationMultipler, uint8 &vol)
{
	int baseFreq;

	baseFreq = (8000 * accelerationMultipler) + 16000;
	vol = (25 * accelerationMultipler) + 60;
	automobile->m_fGasPedalAudio = accelerationMultipler;

	return baseFreq;
}

static bool
PrepareAccelChannel(uint32 channel, uint32 soundOffset)
{
#ifdef GTA_PS2
	SampleManager.InitialiseChannel(channel, soundOffset + SFX_CAR_ACCEL_1, SFX_BANK_0);
#else
	if (!SampleManager.InitialiseChannel(channel, soundOffset + SFX_CAR_ACCEL_1, SFX_BANK_0))
		return false;
#endif
	SampleManager.SetChannelLoopCount(channel, 1);
#ifndef GTA_PS2
	SampleManager.SetChannelLoopPoints(channel, 0, -1);
#endif
	return true;
}

static void
StartAccelChannel(cAudioManager *manager, uint32 channel)
{
#if GTA_VERSION >= GTA3_PC_10
	SampleManager.SetChannelReverbFlag(channel, manager->m_bDynamicAcousticModelingStatus != FALSE);
#else
	SampleManager.SetChannelReverbFlag(channel, TRUE);
#endif
	SampleManager.StartChannel(channel);
}

static void
PlaceAccelChannel(cAudioManager *manager, uint32 channel, const CVector &pos)
{
#ifdef EXTERNAL_3D_SOUND
	SampleManager.SetChannelEmittingVolume(channel, PLAYER_VEHICLE_ENGINE_VOLUME);
	SampleManager.SetChannel3DPosition(channel, pos.x, pos.y, pos.z);
	SampleManager.SetChannel3DDistances(channel, VEHICLE_ENGINE_MAX_DIST, VEHICLE_ENGINE_MAX_DIST / 4.0f);
#else
	
	SampleManager.SetChannelVolume(channel, manager->ComputeVolume(PLAYER_VEHICLE_ENGINE_VOLUME, VEHICLE_ENGINE_MAX_DIST, manager->m_sQueueSample.m_fDistance));
	SampleManager.SetChannelPan(channel, manager->m_sQueueSample.m_nPan);
#endif
}

struct CruisingEngine
{
	uint32 nCruising;
	int freqModifier;
	uint32 soundOffset;
	uint8 engineSoundType;
};

static void
PlayCruisingEngine(cAudioManager *manager, const CruisingEngine &engine)
{
	int32 freq;

	freq = 27 * engine.nCruising + engine.freqModifier + 22050;
	freq = LowerFreqForTruck(freq, engine.engineSoundType);
	manager->AddPlayerCarSample(PLAYER_VEHICLE_ENGINE_VOLUME, CPlayerCarSound(freq, (engine.soundOffset + SFX_CAR_AFTER_ACCEL_1), engine.engineSoundType, 64), TRUE);
}

struct RevvingEngine
{
	CAutomobile *automobile;
	bool8 lostTraction;
	bool8 justLostGrip;
	int freqModifier;
	uint8 engineSoundType;
	bool8 channelUsed;
};

static void
PlayRevvingEngine(cAudioManager *manager, const RevvingEngine &engine, float accelerationMultipler, bool8 &bAccelSampleStopped)
{
	int freqModifier = engine.freqModifier;
	int baseFreq;
	uint8 vol;
	int32 freq;

	if (HasNoGrip(engine.automobile, engine.lostTraction)) {
		freqModifier = 0;
		baseFreq = FindRevvingFreqWithoutGrip(engine.automobile, engine.justLostGrip, vol);
	} else {
		baseFreq = FindRevvingFreqWithGrip(engine.automobile, accelerationMultipler, vol);
	}
	freq = freqModifier + baseFreq;
	freq = LowerFreqForTruck(freq, engine.engineSoundType);
	StopEngineSampleIfPlaying(manager, engine.channelUsed, bAccelSampleStopped);
	manager->AddPlayerCarSample(vol, CPlayerCarSound(freq, (engine.engineSoundType - CAR_SFX_BANKS_OFFSET + SFX_CAR_REV_1), SFX_BANK_0, 2), TRUE);
}

static void
RestartAccelSample(uint8 currentGear, uint8 &CurrentPretendGear, bool8 &processedAccelSampleStopped, bool8 &bAccelSampleStopped)
{
	if (bAccelSampleStopped) {
		if (CurrentPretendGear != 1 || currentGear != 2)
			CurrentPretendGear = Max(1, currentGear - 1);
		processedAccelSampleStopped = TRUE;
		bAccelSampleStopped = FALSE;
	}
}

static void
PlayAccelSample(cAudioManager *manager, int32 gearFreq, uint8 engineSoundType, bool8 channelUsed)
{
	int32 freq;

	freq = gearFreq;
	freq = LowerFreqForTruck(freq, engineSoundType);
#ifdef USE_TIME_SCALE_FOR_AUDIO
	SampleManager.SetChannelFrequency(FindPlayerEngineChannel(manager), freq * CTimer::GetTimeScale());
#else
	SampleManager.SetChannelFrequency(FindPlayerEngineChannel(manager), freq);
#endif
	if (!channelUsed) {
		StartAccelChannel(manager, FindPlayerEngineChannel(manager));
	}
}

struct CruiseState
{
	CAutomobile *automobile;
	int16 accelerateState;
	uint8 currentGear;
	bool8 lostTraction;
	int freqModifier;
	uint32 soundOffset;
	uint8 engineSoundType;
};

static void
CruiseOrStop(cAudioManager *manager, cVehicleParams &params, uint32 &nCruising, const CruiseState &cruise)
{
	if (MustStopCruising(params, cruise.automobile, { cruise.accelerateState, cruise.currentGear }, cruise.lostTraction)) {
		nCruising = 0;
	} else {
		UpdateCruising(params, cruise.automobile, cruise.accelerateState, nCruising);
		PlayCruisingEngine(manager, { nCruising, cruise.freqModifier, cruise.soundOffset, cruise.engineSoundType });
	}
}

static bool
MustCruiseFromNow(cVehicleParams &params, bool8 processedAccelSampleStopped, uint8 &CurrentPretendGear, uint32 &nCruising)
{
	if (!processedAccelSampleStopped) {
		if (CurrentPretendGear < params.m_pTransmission->nNumberOfGears - 1)
			CurrentPretendGear++;
		else {
			nCruising = 1;
			return true;
		}
	}
	return false;
}

struct EngineOffGas
{
	cAudioManager *manager;
	CAutomobile *automobile;
	bool8 slowingDown;
	int16 LastAccel;
	bool8 lostTraction;
	bool8 channelUsed;
	uint32 soundOffset;
	uint8 engineSoundType;
	float gasPedalAudio;
};

static void
PlayEngineOffGas(cVehicleParams &params, const EngineOffGas &engine, uint32 &nCruising, bool8 &bAccelSampleStopped)
{
	float gasPedalAudio = engine.gasPedalAudio;

	if (engine.slowingDown) {
		StopEngineSampleIfPlaying(engine.manager, engine.channelUsed, bAccelSampleStopped);
		gasPedalAudio = FindSlowingGasPedalAudio(params, engine.automobile, engine.lostTraction);
		engine.automobile->m_fGasPedalAudio = gasPedalAudio;
	} else if (engine.LastAccel > 0) {
		StopEngineSampleIfPlaying(engine.manager, engine.channelUsed, bAccelSampleStopped);
		nCruising = 0;
		LowerGasPedalAudio(params, engine.automobile, engine.lostTraction, gasPedalAudio);
		PlayFingerOffAccel(engine.manager, gasPedalAudio, engine.soundOffset, engine.engineSoundType);
	}
	PlayIdleEngine(engine.manager, gasPedalAudio, engine.engineSoundType);
}

static void
FindEnginePosition(cAudioManager *manager, CVector &pos)
{
	manager->TranslateEntity(&manager->m_sQueueSample.m_vecPos, &pos);
#ifndef EXTERNAL_3D_SOUND
	manager->m_sQueueSample.m_nPan = manager->ComputePan(manager->m_sQueueSample.m_fDistance, &pos);
#endif
}

static float
FindAccelerationMultipler(cVehicleParams &params, cTransmission *transmission)
{
	float relativeVelocityChange;

	relativeVelocityChange = 2.0f * params.m_fVelocityChange / transmission->fMaxVelocity;

	return Clamp(relativeVelocityChange, 0.0f, 1.0f);
}

struct AcceleratingEngine
{
	int freqModifier;
	uint8 engineSoundType;
	bool8 channelUsed;
};

static void
PlayAcceleratingEngine(cAudioManager *manager, CVector &pos, int32 gearFreqAdj, const AcceleratingEngine &engine)
{
	PlaceAccelChannel(manager, FindPlayerEngineChannel(manager), pos);
	PlayAccelSample(manager, gearFreqAdj + engine.freqModifier + 22050, engine.engineSoundType, engine.channelUsed);
}

static void
RememberGrip(CAutomobile *automobile, bool8 lostTraction, bool8 &bHandbrakeOnLastFrame, bool8 &bLostTractionLastFrame)
{
	bHandbrakeOnLastFrame = !!automobile->bIsHandbrakeOn;
	bLostTractionLastFrame = lostTraction;
}

void
cAudioManager::ProcessPlayersVehicleEngine(cVehicleParams& params, CAutomobile *automobile)
{
	static int32 GearFreqAdj[] = {6000, 6000, 3400, 1200, 0, -1000};

	cTransmission *transmission;
	float accelerationMultipler;
	int freqModifier;
	uint32 soundOffset;
	int16 accelerateState;
	bool8 channelUsed;
	uint8 currentGear;
	CVector pos;
	bool8 justLostGrip;
	bool8 slowingDown;

	static int16 LastAccel = 0;
	static int16 LastBrake = 0;
	static uint8 CurrentPretendGear = 1;
	static bool8 bLostTractionLastFrame = FALSE;
	static bool8 bHandbrakeOnLastFrame = FALSE;
	static uint32 nCruising = 0;
	static bool8 bAccelSampleStopped = TRUE;

	bool8 lostTraction = FALSE;
	bool8 processedAccelSampleStopped = FALSE;
	if (bPlayerJustEnteredCar) {
		bAccelSampleStopped = TRUE;
		bPlayerJustEnteredCar = FALSE;
		nCruising = 0;
		LastAccel = 0;
		bLostTractionLastFrame = FALSE;
		LastBrake = 0;
		bHandbrakeOnLastFrame = FALSE;
		CurrentPretendGear = 1;
	}
	accelerateState = FindAccelerateState(automobile);

	slowingDown = params.m_fVelocityChange < -0.001f;
	channelUsed = SampleManager.GetChannelUsedFlag(CHANNEL_PLAYER_VEHICLE_ENGINE);
	transmission = params.m_pTransmission;
	accelerationMultipler = FindAccelerationMultipler(params, transmission);
	currentGear = params.m_pVehicle->m_nCurrentGear;

	lostTraction = HasLostTraction(automobile, transmission);

	freqModifier = FindSlopeFreqModifier(params, slowingDown);

	uint8 engineSoundType = aVehicleSettings[params.m_nIndex].m_nBank;
	soundOffset = 3 * (engineSoundType - CAR_SFX_BANKS_OFFSET);
	if (!(accelerateState > 0)) {
		PlayEngineOffGas(params, { this, automobile, slowingDown, LastAccel, lostTraction, channelUsed, soundOffset, engineSoundType, accelerationMultipler }, nCruising, bAccelSampleStopped);

		CurrentPretendGear = Max(1, currentGear);
	} else if (nCruising > 0) {
		bAccelSampleStopped = TRUE;
		CruiseOrStop(this, params, nCruising, { automobile, accelerateState, currentGear, lostTraction, freqModifier, soundOffset, engineSoundType });
	} else if (IsOnlyRevving(params, automobile, { accelerateState, currentGear }, lostTraction)) { // here could be used abs
		justLostGrip = HasJustLostGrip(automobile, lostTraction, bLostTractionLastFrame, bHandbrakeOnLastFrame);
		PlayRevvingEngine(this, { automobile, lostTraction, justLostGrip, freqModifier, engineSoundType, channelUsed }, accelerationMultipler, bAccelSampleStopped);
	} else {
		FindEnginePosition(this, pos);
		RestartAccelSample(currentGear, CurrentPretendGear, processedAccelSampleStopped, bAccelSampleStopped);

		if (channelUsed) {
			PlayAcceleratingEngine(this, pos, GearFreqAdj[CurrentPretendGear], { freqModifier, engineSoundType, channelUsed });
		} else if (MustCruiseFromNow(params, processedAccelSampleStopped, CurrentPretendGear, nCruising)) {
			bAccelSampleStopped = TRUE;
			CruiseOrStop(this, params, nCruising, { automobile, accelerateState, currentGear, lostTraction, freqModifier, soundOffset, engineSoundType });
		} else if (!PrepareAccelChannel(CHANNEL_PLAYER_VEHICLE_ENGINE, soundOffset)) {
			return;
		} else {
			PlayAcceleratingEngine(this, pos, GearFreqAdj[CurrentPretendGear], { freqModifier, engineSoundType, channelUsed });
		}
	}
	LastAccel = accelerateState;

	RememberGrip(automobile, lostTraction, bHandbrakeOnLastFrame, bLostTractionLastFrame);
}
