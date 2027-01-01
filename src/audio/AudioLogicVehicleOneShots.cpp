#include "common.h"

#include "AudioManager.h"
#include "audio_enums.h"
#include "DMAudio.h"
#include "sampman.h"
#include "AudioLogicVehicleShared.h"
#include "AudioLogicVehicleSettings.h"

static uint32
FindDoorOpenSample(uint8 doorType)
{
	switch (doorType) {
	case OLD_DOOR:
		return SFX_OLD_CAR_DOOR_OPEN;
	case NEW_DOOR:
	default:
		return SFX_NEW_CAR_DOOR_OPEN;
	case TRUCK_DOOR:
		return SFX_TRUCK_DOOR_OPEN;
	case BUS_DOOR:
		return SFX_AIR_BRAKES;
	}
}

static uint32
FindDoorCloseSample(uint8 doorType)
{
	switch (doorType) {
	case OLD_DOOR:
		return SFX_OLD_CAR_DOOR_CLOSE;
	case NEW_DOOR:
	default:
		return SFX_NEW_CAR_DOOR_CLOSE;
	case TRUCK_DOOR:
		return SFX_TRUCK_DOOR_CLOSE;
	case BUS_DOOR:
		return SFX_AIR_BRAKES;
	}
}

static void
SetupPedCommentsAboutVehicle(cAudioManager *audio, cVehicleParams &params, uint16 sound)
{
	cPedParams pedParams;
	pedParams.m_bDistanceCalculated = params.m_bDistanceCalculated;
	pedParams.m_fDistance = params.m_fDistance;
	audio->SetupPedComments(pedParams, sound);
}

static void
SetDoorFrequencyAndRange(cAudioManager *audio)
{
	audio->m_sQueueSample.m_nFrequency = SampleManager.GetSampleBaseFrequency(audio->m_sQueueSample.m_nSampleIndex);
	audio->m_sQueueSample.m_nFrequency += audio->RandomDisplacement(audio->m_sQueueSample.m_nFrequency >> 5);
	audio->m_sQueueSample.m_nPriority = 3;
	audio->m_sQueueSample.m_fSpeedMultiplier = 0.0f;
	audio->m_sQueueSample.m_MaxDistance = VEHICLE_ONE_SHOT_DOOR_MAX_DIST;
}

static uint8
TakeCounterAndAdvance(uint8 &counter, uint8 first, uint8 last)
{
	uint8 taken = counter++;
	if (counter > last)
		counter = first;
	return taken;
}

static uint32
FindHydraulicFrequency(int16 event)
{
	if (event == SOUND_CAR_HYDRAULIC_1)
		return 15600;
	return 13118;
}

static void
SetLooping(tSound &sample, bool8 bLoop)
{
	if (bLoop) {
		sample.m_nLoopCount = 0;
		sample.m_bStatic = FALSE;
	} else {
		sample.m_nLoopCount = 1;
		sample.m_bStatic = TRUE;
	}
}

static void
SetBombTickSample(cAudioManager *audio)
{
	audio->m_sQueueSample.m_nSampleIndex = SFX_BOMB_BEEP;
	audio->m_sQueueSample.m_nBankIndex = SFX_BANK_0;
	audio->m_sQueueSample.m_nCounter = 80;
	audio->m_sQueueSample.m_nFrequency = SampleManager.GetSampleBaseFrequency(SFX_BOMB_BEEP);
	audio->m_sQueueSample.m_nPriority = 3;
	audio->m_sQueueSample.m_fSpeedMultiplier = 0.0f;
	audio->m_sQueueSample.m_MaxDistance = VEHICLE_ONE_SHOT_CAR_BOMB_TICK_MAX_DIST;
}

static void
SetBrokenLightSample(cAudioManager *audio)
{
	audio->m_sQueueSample.m_nSampleIndex = SFX_GLASS_SHARD_1;
	audio->m_sQueueSample.m_nBankIndex = SFX_BANK_0;
	audio->m_sQueueSample.m_nCounter = 37;
	audio->m_sQueueSample.m_nFrequency = 9 * SampleManager.GetSampleBaseFrequency(SFX_GLASS_SHARD_1) / 10;
	audio->m_sQueueSample.m_nFrequency += audio->RandomDisplacement(audio->m_sQueueSample.m_nFrequency >> 3);
	audio->m_sQueueSample.m_nPriority = 5;
	audio->m_sQueueSample.m_fSpeedMultiplier = 0.0f;
	audio->m_sQueueSample.m_MaxDistance = VEHICLE_ONE_SHOT_WINDSHIELD_CRACK_MAX_DIST;
}

static float
SetHydraulicsSample(cAudioManager *audio)
{
	float maxDist;
	audio->m_sQueueSample.m_nFrequency += audio->RandomDisplacement(audio->m_sQueueSample.m_nFrequency >> 3);
	audio->m_sQueueSample.m_nPriority = 5;
	audio->m_sQueueSample.m_fSpeedMultiplier = 0.0f;
	audio->m_sQueueSample.m_MaxDistance = VEHICLE_ONE_SHOT_CAR_HYDRAULIC_MAX_DIST;
	maxDist = SQR(VEHICLE_ONE_SHOT_CAR_HYDRAULIC_MAX_DIST);
	return maxDist;
}

static void
SetPriorityAndRange(cAudioManager *audio, uint8 priority, float speedMultiplier, float maxDistance)
{
	audio->m_sQueueSample.m_nPriority = priority;
	audio->m_sQueueSample.m_fSpeedMultiplier = speedMultiplier;
	audio->m_sQueueSample.m_MaxDistance = maxDistance;
}

static void
SetSampleAndFrequency(cAudioManager *audio, uint32 sample, uint8 counter)
{
	audio->m_sQueueSample.m_nSampleIndex = sample;
	audio->m_sQueueSample.m_nBankIndex = SFX_BANK_0;
	audio->m_sQueueSample.m_nCounter = counter;
	audio->m_sQueueSample.m_nFrequency = SampleManager.GetSampleBaseFrequency(sample);
}

static void
LimitTurretVolume(float &eventVol)
{
	if (eventVol > 96.0f / 2500.0f)
		eventVol = 96.0f / 2500.0f;
}

void
cAudioManager::PlayVehicleOneShot(cVehicleParams &params, uint8 Vol, float maxDist, bool8 bLoop)
{
	if (!(params.m_fDistance < maxDist))
		return;

	CalculateDistance(params.m_bDistanceCalculated, params.m_fDistance);
	m_sQueueSample.m_nVolume = ComputeVolume(Vol, m_sQueueSample.m_MaxDistance, m_sQueueSample.m_fDistance);
	if (!(m_sQueueSample.m_nVolume > 0))
		return;

	SetLooping(m_sQueueSample, bLoop);
	SET_LOOP_OFFSETS(m_sQueueSample.m_nSampleIndex)
	SET_EMITTING_VOLUME(Vol);
	m_sQueueSample.m_bReverb = TRUE;
	m_sQueueSample.m_bIs2D = FALSE;
	AddSampleToRequestedQueue();
}

static void
SetTrainDoorSound(cAudioManager *audio, uint8 &Vol, float &maxDist)
{
	audio->m_sQueueSample.m_nSampleIndex = SFX_AIR_BRAKES;
	audio->m_sQueueSample.m_nBankIndex = SFX_BANK_0;
	audio->m_sQueueSample.m_nCounter = 59;
	audio->m_sQueueSample.m_nFrequency = audio->RandomDisplacement(1000) + 11025;
	SetPriorityAndRange(audio, 5, 5.0f, VEHICLE_ONE_SHOT_TRAIN_DOOR_MAX_DIST);
	maxDist = SQR(VEHICLE_ONE_SHOT_TRAIN_DOOR_MAX_DIST);
	Vol = audio->m_anRandomTable[1] % 20 + VEHICLE_ONE_SHOT_TRAIN_DOOR_VOLUME;
}

static void
SetVehicleHitSound(cAudioManager *audio, uint8 &Vol, float &maxDist)
{
	audio->m_sQueueSample.m_nSampleIndex = audio->m_anRandomTable[audio->m_sQueueSample.m_nEntityIndex % ARRAY_SIZE(audio->m_anRandomTable)] % 6 + SFX_BULLET_CAR_1;
	audio->m_sQueueSample.m_nBankIndex = SFX_BANK_0;
	audio->m_sQueueSample.m_nCounter = 34;
	audio->m_sQueueSample.m_nFrequency = SampleManager.GetSampleBaseFrequency(audio->m_sQueueSample.m_nSampleIndex);
	audio->m_sQueueSample.m_nFrequency += audio->RandomDisplacement(audio->m_sQueueSample.m_nFrequency >> 5);
	SetPriorityAndRange(audio, 7, 0.0f, VEHICLE_ONE_SHOT_WEAPON_HIT_VEHICLE_MAX_DIST);
	maxDist = SQR(VEHICLE_ONE_SHOT_WEAPON_HIT_VEHICLE_MAX_DIST);
	Vol = audio->m_anRandomTable[3] % 20 + VEHICLE_ONE_SHOT_WEAPON_HIT_VEHICLE_VOLUME;
}

static void
SetFastHydraulicsSound(cAudioManager *audio, int16 event, uint8 &Vol, float &maxDist)
{
	audio->m_sQueueSample.m_nFrequency = FindHydraulicFrequency(event);
	audio->m_sQueueSample.m_nSampleIndex = SFX_SUSPENSION_FAST_MOVE;
	audio->m_sQueueSample.m_nBankIndex = SFX_BANK_0;
	audio->m_sQueueSample.m_nCounter = 51;
	maxDist = SetHydraulicsSample(audio);
	Vol = audio->m_anRandomTable[0] % 15 + VEHICLE_ONE_SHOT_CAR_HYDRAULIC_VOLUME;
}

static void
SetTankTurretSound(cAudioManager *audio, float eventVol, uint8 &Vol, float &maxDist)
{
	audio->m_sQueueSample.m_nSampleIndex = SFX_TANK_TURRET;
	audio->m_sQueueSample.m_nBankIndex = SFX_BANK_0;
	audio->m_sQueueSample.m_nCounter = 79;
	audio->m_sQueueSample.m_nFrequency = (3000 * eventVol / (96.0f / 2500.0f)) + 9000;
	audio->m_sQueueSample.m_nPriority = 2;
	audio->m_sQueueSample.m_fSpeedMultiplier = 2.0f;
	audio->m_sQueueSample.m_nFramesToPlay = 3;
	audio->m_sQueueSample.m_MaxDistance = VEHICLE_ONE_SHOT_CAR_TANK_TURRET_MAX_DIST;
	Vol = (37 * eventVol / (96.0f / 2500.0f)) + VEHICLE_ONE_SHOT_CAR_TANK_TURRET_VOLUME;
	maxDist = SQR(VEHICLE_ONE_SHOT_CAR_TANK_TURRET_MAX_DIST);
}

static void
SetCarSplashSample(cAudioManager *audio, float eventRelVol, uint8 &WaveIndex)
{
	audio->m_sQueueSample.m_nSampleIndex = (audio->m_anRandomTable[0] % 2) + SFX_BOAT_SPLASH_1;
	audio->m_sQueueSample.m_nBankIndex = SFX_BANK_0;
	audio->m_sQueueSample.m_nCounter = TakeCounterAndAdvance(WaveIndex, 41, 46);
	audio->m_sQueueSample.m_nFrequency = (7000 * eventRelVol) + 6000;
	SetPriorityAndRange(audio, 3, 2.0f, VEHICLE_ONE_SHOT_CAR_SPLASH_MAX_DIST);
}

static void
SetBoatSlowdownSound(cAudioManager *audio, uint16 i, uint8 &Vol, float &maxDist)
{
	audio->m_sQueueSample.m_nSampleIndex = SFX_POLICE_BOAT_THUMB_OFF;
	audio->m_sQueueSample.m_nBankIndex = SFX_BANK_0;
	audio->m_sQueueSample.m_nCounter = 47;
	audio->m_sQueueSample.m_nFrequency = audio->RandomDisplacement(600) + SampleManager.GetSampleBaseFrequency(SFX_POLICE_BOAT_THUMB_OFF);
	SetPriorityAndRange(audio, 2, 0.0f, VEHICLE_ONE_SHOT_BOAT_SLOWDOWN_MAX_DIST);
	Vol = audio->m_asAudioEntities[audio->m_sQueueSample.m_nEntityIndex].m_afVolume[i];
	maxDist = SQR(VEHICLE_ONE_SHOT_BOAT_SLOWDOWN_MAX_DIST);
}

static void
SetWaterFallSound(cAudioManager *audio, float &maxDist)
{
	audio->m_sQueueSample.m_nSampleIndex = SFX_SPLASH_1;
	audio->m_sQueueSample.m_nBankIndex = SFX_BANK_0;
	audio->m_sQueueSample.m_nCounter = 15;
	audio->m_sQueueSample.m_nFrequency = audio->RandomDisplacement(1000) + 16000;
	SetPriorityAndRange(audio, 1, 0.0f, VEHICLE_ONE_SHOT_WATER_FALL_MAX_DIST);
	maxDist = SQR(VEHICLE_ONE_SHOT_WATER_FALL_MAX_DIST);
}

static void
SetPedCollisionSound(cAudioManager *audio, float &maxDist)
{
	audio->m_sQueueSample.m_nSampleIndex = (audio->m_anRandomTable[2] % 4) + SFX_FIGHT_1;
	audio->m_sQueueSample.m_nBankIndex = SFX_BANK_0;
	audio->m_sQueueSample.m_nCounter = 50;
	audio->m_sQueueSample.m_nFrequency = SampleManager.GetSampleBaseFrequency(audio->m_sQueueSample.m_nSampleIndex) >> 1;
	SetPriorityAndRange(audio, 1, 0.0f, VEHICLE_ONE_SHOT_CAR_PED_COLLISION_MAX_DIST);
	maxDist = SQR(VEHICLE_ONE_SHOT_CAR_PED_COLLISION_MAX_DIST);
}

static void
SetSlowHydraulicsSound(cAudioManager *audio, bool8 &bLoop, float &maxDist)
{
	SetSampleAndFrequency(audio, SFX_SUSPENSION_SLOW_MOVE_LOOP, 86);
	SetPriorityAndRange(audio, 5, 0.0f, VEHICLE_ONE_SHOT_CAR_HYDRAULIC_MAX_DIST);
	audio->m_sQueueSample.m_nFramesToPlay = 7;
	bLoop = TRUE;
	maxDist = SQR(VEHICLE_ONE_SHOT_CAR_HYDRAULIC_MAX_DIST);
}

static void
SetEngineStartSound(cAudioManager *audio, uint8 &Vol, float &maxDist)
{
	Vol = VEHICLE_ONE_SHOT_CAR_ENGINE_START_VOLUME;
	maxDist = SQR(VEHICLE_ONE_SHOT_CAR_ENGINE_START_MAX_DIST);
	SetSampleAndFrequency(audio, SFX_CAR_STARTER, 33);
	SetPriorityAndRange(audio, 1, 2.0f, VEHICLE_ONE_SHOT_CAR_ENGINE_START_MAX_DIST);
}

static void
SetPlaneLandingSound(cAudioManager *audio, uint8 &Vol, float &maxDist)
{
	SetSampleAndFrequency(audio, SFX_JUMBO_LAND_WHEELS, 81);
	SetPriorityAndRange(audio, 2, 0.0f, VEHICLE_ONE_SHOT_PLANE_ON_GROUND_MAX_DIST);
	maxDist = SQR(VEHICLE_ONE_SHOT_PLANE_ON_GROUND_MAX_DIST);
	Vol = audio->m_anRandomTable[4] % 25 + VEHICLE_ONE_SHOT_PLANE_ON_GROUND_VOLUME;
}

static void
SetLightBreakSound(cAudioManager *audio, uint8 &Vol, float &maxDist)
{
	SetBrokenLightSample(audio);
	maxDist = SQR(VEHICLE_ONE_SHOT_WINDSHIELD_CRACK_MAX_DIST);
	Vol = audio->m_anRandomTable[4] % 10 + VEHICLE_ONE_SHOT_CAR_LIGHT_BREAK_VOLUME;
}

static void
SetCarJumpSound(cAudioManager *audio, cVehicleParams &params, uint8 &iWheelIndex, uint8 &Vol)
{
	audio->m_sQueueSample.m_nSampleIndex = SFX_TYRE_BUMP;
	audio->m_sQueueSample.m_nBankIndex = SFX_BANK_0;
	audio->m_sQueueSample.m_nCounter = TakeCounterAndAdvance(iWheelIndex, 82, 85);
	audio->m_sQueueSample.m_nFrequency = SampleManager.GetSampleBaseFrequency(SFX_TYRE_BUMP);
	audio->m_sQueueSample.m_nFrequency += audio->RandomDisplacement(audio->m_sQueueSample.m_nFrequency >> 4);
	if (params.m_nIndex == RCBANDIT) {
		audio->m_sQueueSample.m_nFrequency <<= 1;
		Vol >>= 1;
	}
	SetPriorityAndRange(audio, 6, 2.0f, VEHICLE_ONE_SHOT_CAR_JUMP_MAX_DIST);
}

static float
FindSplashVolume(cAudioManager *audio, uint16 i, float eventVol)
{
	if (eventVol > 1200)
		audio->m_asAudioEntities[audio->m_sQueueSample.m_nEntityIndex].m_afVolume[i] = 1200;
	return (audio->m_asAudioEntities[audio->m_sQueueSample.m_nEntityIndex].m_afVolume[i] - 300) / (1200 - 300);
}

void
cAudioManager::ReflectVehicleSound(void)
{
	SET_SOUND_REFLECTION(TRUE);
}

// An event of a vehicle, and how its sound is played
struct tVehicleOneShot
{
	uint16 index;
	int16 event;
	uint8 volume;
	bool8 loop;
	float maxDist;
	float eventVolume;
};

static void
SetBombArmedSound(cAudioManager *audio, tVehicleOneShot &shot)
{
	SetSampleAndFrequency(audio, SFX_ARM_BOMB, 36);
	SetPriorityAndRange(audio, 0, 0.0f, VEHICLE_ONE_SHOT_BOMB_ARMED_MAX_DIST);
	audio->ReflectVehicleSound();
	shot.volume = VEHICLE_ONE_SHOT_BOMB_ARMED_VOLUME;
	shot.maxDist = SQR(VEHICLE_ONE_SHOT_BOMB_ARMED_MAX_DIST);
}

static void
SetDoorOpenSound(cAudioManager *audio, cVehicleParams &params, tVehicleOneShot &shot)
{
	shot.maxDist = SQR(VEHICLE_ONE_SHOT_DOOR_MAX_DIST);
	shot.volume = audio->m_anRandomTable[1] % (MAX_VOLUME - VEHICLE_ONE_SHOT_DOOR_CLOSE_VOLUME) + VEHICLE_ONE_SHOT_DOOR_CLOSE_VOLUME;
	audio->m_sQueueSample.m_nSampleIndex = FindDoorOpenSample(aVehicleSettings[params.m_nIndex].m_bDoorType);
	audio->m_sQueueSample.m_nBankIndex = SFX_BANK_0;
#ifdef THIS_IS_STUPID
	audio->m_sQueueSample.m_nCounter = audio->m_asAudioEntities[audio->m_sQueueSample.m_nEntityIndex].m_awAudioEvent[shot.index] + 10;
#else
	audio->m_sQueueSample.m_nCounter = shot.event + 10;
#endif
	SetDoorFrequencyAndRange(audio);
}

static void
SetDoorCloseCounter(cAudioManager *audio, tVehicleOneShot &shot)
{
#ifdef THIS_IS_STUPID
	audio->m_sQueueSample.m_nCounter = audio->m_asAudioEntities[audio->m_sQueueSample.m_nEntityIndex].m_awAudioEvent[shot.index] + 22;
#else
	audio->m_sQueueSample.m_nCounter = shot.event + 22;
#endif
}

static void
SetTurretRotationSound(cAudioManager *audio, tVehicleOneShot &shot)
{
	shot.eventVolume = audio->m_asAudioEntities[audio->m_sQueueSample.m_nEntityIndex].m_afVolume[shot.index];
	LimitTurretVolume(shot.eventVolume);
	SetTankTurretSound(audio, shot.eventVolume, shot.volume, shot.maxDist);
	shot.loop = TRUE;
}

static void
SetCarSplashSound(cAudioManager *audio, uint8 &WaveIndex, tVehicleOneShot &shot)
{
	float eventRelVol;

	eventRelVol = FindSplashVolume(audio, shot.index, shot.eventVolume);
	SetCarSplashSample(audio, eventRelVol, WaveIndex);
	shot.volume = (VEHICLE_ONE_SHOT_CAR_SPLASH_VOLUME * eventRelVol);
	shot.maxDist = SQR(VEHICLE_ONE_SHOT_CAR_SPLASH_MAX_DIST);
}

static bool
ChooseVehicleHitsPedOneShot(cAudioManager *audio, cVehicleParams &params, tVehicleOneShot &shot)
{
	switch (shot.event) {
	case SOUND_CAR_PED_COLLISION:
		shot.eventVolume = Min(20.0f, audio->m_asAudioEntities[audio->m_sQueueSample.m_nEntityIndex].m_afVolume[shot.index]);
		shot.volume = (shot.eventVolume / 20 * MAX_VOLUME);
		if (shot.volume == 0)
			return true;

		SetPedCollisionSound(audio, shot.maxDist);
		break;
	case SOUND_PED_HELI_PLAYER_FOUND:
		SetupPedCommentsAboutVehicle(audio, params, SOUND_PED_HELI_PLAYER_FOUND);
		return true;
	case SOUND_PED_BODYCAST_HIT:
		SetupPedCommentsAboutVehicle(audio, params, SOUND_PED_BODYCAST_HIT);
		return true;
	default:
		return true;
	}
	return false;
}

static bool
ChooseHydraulicsOneShot(cAudioManager *audio, cVehicleParams &params, tVehicleOneShot &shot)
{
	switch (shot.event) {
	case SOUND_CAR_JERK: 
		audio->m_sQueueSample.m_nSampleIndex = SFX_SHAG_SUSPENSION;
		audio->m_sQueueSample.m_nBankIndex = SFX_BANK_0;
		audio->m_sQueueSample.m_nCounter = 87;
		audio->m_sQueueSample.m_nFrequency = SampleManager.GetSampleBaseFrequency(SFX_SHAG_SUSPENSION);
		shot.maxDist = SetHydraulicsSample(audio);
		shot.volume = audio->m_anRandomTable[1] % 15 + VEHICLE_ONE_SHOT_CAR_HYDRAULIC_VOLUME;
		break;
	case SOUND_CAR_HYDRAULIC_1:
	case SOUND_CAR_HYDRAULIC_2:
		SetFastHydraulicsSound(audio, shot.event, shot.volume, shot.maxDist);
		break;
	case SOUND_CAR_HYDRAULIC_3:
		SetSlowHydraulicsSound(audio, shot.loop, shot.maxDist);
		shot.volume = audio->m_anRandomTable[0] % 15 + VEHICLE_ONE_SHOT_CAR_HYDRAULIC_VOLUME;
		break;
	default:
		return ChooseVehicleHitsPedOneShot(audio, params, shot);
	}
	return false;
}

static bool
ChooseOffRoadOneShot(cAudioManager *audio, cVehicleParams &params, tVehicleOneShot &shot)
{
	switch (shot.event) {
	case SOUND_PLANE_ON_GROUND: 
		SetPlaneLandingSound(audio, shot.volume, shot.maxDist);
		break;
	case SOUND_WATER_FALL:
		SetWaterFallSound(audio, shot.maxDist);
		audio->ReflectVehicleSound();
		shot.volume = audio->m_anRandomTable[4] % 20 + VEHICLE_ONE_SHOT_WATER_FALL_VOLUME;
		break;
	case SOUND_BOAT_SLOWDOWN:
		SetBoatSlowdownSound(audio, shot.index, shot.volume, shot.maxDist);
		break;
	case SOUND_TRAIN_DOOR_CLOSE:
	case SOUND_TRAIN_DOOR_OPEN:
		SetTrainDoorSound(audio, shot.volume, shot.maxDist);
		break;
	default:
		return ChooseHydraulicsOneShot(audio, params, shot);
	}
	return false;
}

static bool
ChooseBombOneShot(cAudioManager *audio, cVehicleParams &params, tVehicleOneShot &shot)
{
	switch (shot.event) {
	case SOUND_BOMB_TIMED_ACTIVATED:
	case SOUND_55:
	case SOUND_BOMB_ONIGNITION_ACTIVATED:
	case SOUND_BOMB_TICK:
		SetBombArmedSound(audio, shot);
		break;
	case SOUND_CAR_BOMB_TICK:
		SetBombTickSample(audio);
		shot.maxDist = SQR(VEHICLE_ONE_SHOT_CAR_BOMB_TICK_MAX_DIST);
		audio->ReflectVehicleSound();
		shot.volume = VEHICLE_ONE_SHOT_CAR_BOMB_TICK_VOLUME;
		break;
	default:
		return ChooseOffRoadOneShot(audio, params, shot);
	}
	return false;
}

static bool
ChooseDamageOneShot(cAudioManager *audio, cVehicleParams &params, tVehicleOneShot &shot)
{
	switch (shot.event) {
	case SOUND_CAR_WINDSHIELD_CRACK:
		shot.maxDist = SQR(VEHICLE_ONE_SHOT_WINDSHIELD_CRACK_MAX_DIST);
		audio->m_sQueueSample.m_nSampleIndex = SFX_GLASS_CRACK;
		audio->m_sQueueSample.m_nBankIndex = SFX_BANK_0;
		audio->m_sQueueSample.m_nCounter = 68;
		shot.volume = audio->m_anRandomTable[1] % 30 + VEHICLE_ONE_SHOT_WINDSHIELD_CRACK_VOLUME;
		audio->m_sQueueSample.m_nFrequency = SampleManager.GetSampleBaseFrequency(SFX_GLASS_CRACK);
		audio->m_sQueueSample.m_nPriority = 5;
		audio->m_sQueueSample.m_fSpeedMultiplier = 0.0f;
		audio->m_sQueueSample.m_MaxDistance = VEHICLE_ONE_SHOT_WINDSHIELD_CRACK_MAX_DIST;
		break;
	case SOUND_WEAPON_HIT_VEHICLE:
		SetVehicleHitSound(audio, shot.volume, shot.maxDist);
		break;
	case SOUND_CAR_LIGHT_BREAK:
		SetLightBreakSound(audio, shot.volume, shot.maxDist);
		break;
	case SOUND_CAR_TANK_TURRET_ROTATE:
		SetTurretRotationSound(audio, shot);
		break;
	default:
		return ChooseBombOneShot(audio, params, shot);
	}
	return false;
}

static bool
ChooseDoorCloseOneShot(cAudioManager *audio, cVehicleParams &params, tVehicleOneShot &shot)
{
	switch (shot.event) {
	case SOUND_CAR_DOOR_CLOSE_BONNET:
	case SOUND_CAR_DOOR_CLOSE_BUMPER:
	case SOUND_CAR_DOOR_CLOSE_FRONT_LEFT:
	case SOUND_CAR_DOOR_CLOSE_FRONT_RIGHT:
	case SOUND_CAR_DOOR_CLOSE_BACK_LEFT:
	case SOUND_CAR_DOOR_CLOSE_BACK_RIGHT:
		shot.maxDist = SQR(VEHICLE_ONE_SHOT_DOOR_MAX_DIST);
		shot.volume = audio->m_anRandomTable[2] % (MAX_VOLUME - VEHICLE_ONE_SHOT_DOOR_OPEN_VOLUME) + VEHICLE_ONE_SHOT_DOOR_OPEN_VOLUME;
		audio->m_sQueueSample.m_nSampleIndex = FindDoorCloseSample(aVehicleSettings[params.m_nIndex].m_bDoorType);
		audio->m_sQueueSample.m_nBankIndex = SFX_BANK_0;
		SetDoorCloseCounter(audio, shot);
		SetDoorFrequencyAndRange(audio);
		audio->ReflectVehicleSound();
		break;
	default:
		return ChooseDamageOneShot(audio, params, shot);
	}
	return false;
}

static bool
ChooseDoorOpenOneShot(cAudioManager *audio, cVehicleParams &params, tVehicleOneShot &shot)
{
	switch (shot.event) {
	case SOUND_CAR_DOOR_OPEN_BONNET:
	case SOUND_CAR_DOOR_OPEN_BUMPER:
	case SOUND_CAR_DOOR_OPEN_FRONT_LEFT:
	case SOUND_CAR_DOOR_OPEN_FRONT_RIGHT:
	case SOUND_CAR_DOOR_OPEN_BACK_LEFT:
	case SOUND_CAR_DOOR_OPEN_BACK_RIGHT:
		SetDoorOpenSound(audio, params, shot);
		audio->ReflectVehicleSound();
		break;
	default:
		return ChooseDoorCloseOneShot(audio, params, shot);
	}
	return false;
}

static bool
ChooseVehicleOneShot(cAudioManager *audio, cVehicleParams &params, const tVehicleSoundCounters &counters, tVehicleOneShot &shot)
{
	switch (shot.event) {
	case SOUND_CAR_ENGINE_START: 
		SetEngineStartSound(audio, shot.volume, shot.maxDist);
		audio->ReflectVehicleSound();
		break;
	case SOUND_CAR_SPLASH:
		shot.eventVolume = audio->m_asAudioEntities[audio->m_sQueueSample.m_nEntityIndex].m_afVolume[shot.index];
		if (shot.eventVolume <= 300)
			return true;
		SetCarSplashSound(audio, *counters.wave, shot);
		break;
	case SOUND_CAR_JUMP:
	{
		static uint8 iWheelIndex = 82;
		shot.volume = Max(VEHICLE_ONE_SHOT_CAR_JUMP_VOLUME, 2 * (100 * audio->m_asAudioEntities[audio->m_sQueueSample.m_nEntityIndex].m_afVolume[shot.index]));
		shot.maxDist = SQR(VEHICLE_ONE_SHOT_CAR_JUMP_MAX_DIST);
		SetCarJumpSound(audio, params, iWheelIndex, shot.volume);
		break;
	}
	case SOUND_WEAPON_SHOT_FIRED:
		shot.volume = audio->m_anRandomTable[2];
		shot.maxDist = SQR(VEHICLE_ONE_SHOT_WEAPON_SHOT_FIRED_MAX_DIST);
		audio->m_sQueueSample.m_nSampleIndex = SFX_UZI_LEFT;
		audio->m_sQueueSample.m_nBankIndex = SFX_BANK_0;
		audio->m_sQueueSample.m_nCounter = TakeCounterAndAdvance(*counters.gun, 53, 58);
		shot.volume = shot.volume % 15 + VEHICLE_ONE_SHOT_WEAPON_SHOT_FIRED_VOLUME;
		audio->m_sQueueSample.m_nFrequency = SampleManager.GetSampleBaseFrequency(SFX_UZI_LEFT);
		audio->m_sQueueSample.m_nFrequency += audio->RandomDisplacement(audio->m_sQueueSample.m_nFrequency >> 4);
		SetPriorityAndRange(audio, 3, 0.0f, VEHICLE_ONE_SHOT_WEAPON_SHOT_FIRED_MAX_DIST);
		break;
	case SOUND_SPLATTER:
	{
		static uint8 CrunchOffset = 0;
		audio->m_sQueueSample.m_nSampleIndex = CrunchOffset + SFX_PED_CRUNCH_1;
		audio->m_sQueueSample.m_nBankIndex = SFX_BANK_0;
		audio->m_sQueueSample.m_nCounter = 48;
		audio->m_sQueueSample.m_nFrequency = audio->RandomDisplacement(600) + SampleManager.GetSampleBaseFrequency(SFX_PED_CRUNCH_1);
		audio->m_sQueueSample.m_nPriority = 1;
		audio->m_sQueueSample.m_fSpeedMultiplier = 0.0f;
		audio->m_sQueueSample.m_MaxDistance = VEHICLE_ONE_SHOT_SPLATTER_MAX_DIST;
		CrunchOffset++;
		shot.maxDist = SQR(VEHICLE_ONE_SHOT_SPLATTER_MAX_DIST);
		shot.volume = audio->m_anRandomTable[4] % 20 + VEHICLE_ONE_SHOT_SPLATTER_VOLUME;
		CrunchOffset %= 2;
		audio->ReflectVehicleSound();
		break;
	}
	default:
		return ChooseDoorOpenOneShot(audio, params, shot);
	}
	return false;
}

void
cAudioManager::ProcessVehicleOneShot(cVehicleParams& params, uint16 i, const tVehicleSoundCounters &counters)
{
	tVehicleOneShot shot;
	shot.index = i;

	shot.loop = FALSE;
	SET_SOUND_REFLECTION(FALSE);
	shot.event = m_asAudioEntities[m_sQueueSample.m_nEntityIndex].m_awAudioEvent[shot.index];
	if (ChooseVehicleOneShot(this, params, counters, shot))
		return;
	PlayVehicleOneShot(params, shot.volume, shot.maxDist, shot.loop);
}

void
cAudioManager::ProcessVehicleOneShots(cVehicleParams& params)
{
	static uint8 WaveIndex = 41;
	static uint8 GunIndex = 53;

	for (uint16 i = 0; i < m_asAudioEntities[m_sQueueSample.m_nEntityIndex].m_AudioEvents; i++) {
		ProcessVehicleOneShot(params, i, { &WaveIndex, &GunIndex });
	}
}
