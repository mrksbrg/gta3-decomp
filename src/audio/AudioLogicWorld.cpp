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
SetExplosionSample(cAudioManager *audio, uint8 type)
{
	switch (type) {
	case EXPLOSION_GRENADE:
	case EXPLOSION_ROCKET:
	case EXPLOSION_BARREL:
	case EXPLOSION_TANK_GRENADE:
		audio->m_sQueueSample.m_MaxDistance = EXPLOSION_DEFAULT_MAX_DIST;
		audio->m_sQueueSample.m_nSampleIndex = SFX_EXPLOSION_2;
#ifdef GTA_PS2
		audio->m_sQueueSample.m_nFrequency = audio->RandomDisplacement(1000) + 19000;
#else
		audio->m_sQueueSample.m_nFrequency = audio->RandomDisplacement(2000) + 38000;
#endif
		audio->m_sQueueSample.m_nPriority = 0;
		audio->m_sQueueSample.m_nBankIndex = SFX_BANK_0;
		break;
	case EXPLOSION_MINE:
	case EXPLOSION_HELI_BOMB:
		audio->m_sQueueSample.m_MaxDistance = EXPLOSION_MINE_MAX_DIST;
		audio->m_sQueueSample.m_nSampleIndex = SFX_ROCKET_LEFT;
		audio->m_sQueueSample.m_nFrequency = audio->RandomDisplacement(1000) + 12347;
		audio->m_sQueueSample.m_nPriority = 0;
		audio->m_sQueueSample.m_nBankIndex = SFX_BANK_0;
		break;
	case EXPLOSION_MOLOTOV:
		audio->m_sQueueSample.m_MaxDistance = EXPLOSION_MOLOTOV_MAX_DIST;
		audio->m_sQueueSample.m_nSampleIndex = SFX_EXPLOSION_3;
		audio->m_sQueueSample.m_nFrequency = audio->RandomDisplacement(1000) + 19000;
		audio->m_sQueueSample.m_nPriority = 0;
		audio->m_sQueueSample.m_nBankIndex = SFX_BANK_0;
		break;
	default:
		audio->m_sQueueSample.m_MaxDistance = EXPLOSION_DEFAULT_MAX_DIST;
		audio->m_sQueueSample.m_nSampleIndex = SFX_EXPLOSION_1;
#ifdef GTA_PS2
		audio->m_sQueueSample.m_nFrequency = audio->RandomDisplacement(1000) + 19000;
#else
		audio->m_sQueueSample.m_nFrequency = audio->RandomDisplacement(2000) + 38000;
#endif
		if (type == EXPLOSION_HELI)
			audio->m_sQueueSample.m_nFrequency = 8 * audio->m_sQueueSample.m_nFrequency / 10;
		audio->m_sQueueSample.m_nPriority = 0;
		audio->m_sQueueSample.m_nBankIndex = SFX_BANK_GENERIC_EXTRA;
		break;
	}
}

void
cAudioManager::ProcessExplosions(int32 id)
{
	uint8 type;
	float distSquared;

	for (uint8 i = 0; i < ARRAY_SIZE(gaExplosion); i++) {
		if (!(CExplosion::GetExplosionActiveCounter(i) == 1))
			continue;

		CExplosion::ResetExplosionActiveCounter(i);
		type = CExplosion::GetExplosionType(i);
		SetExplosionSample(this, type);
		m_sQueueSample.m_vecPos = *CExplosion::GetExplosionPosition(i);
		distSquared = GetDistanceSquared(m_sQueueSample.m_vecPos);
		if (!(distSquared < SQR(m_sQueueSample.m_MaxDistance)))
			continue;

		m_sQueueSample.m_fDistance = Sqrt(distSquared);
		m_sQueueSample.m_nVolume = ComputeVolume(MAX_VOLUME, m_sQueueSample.m_MaxDistance, m_sQueueSample.m_fDistance);
		if (!(m_sQueueSample.m_nVolume > 0))
			continue;

		m_sQueueSample.m_nCounter = i;
		m_sQueueSample.m_fSpeedMultiplier = 2.0f;
		m_sQueueSample.m_bIs2D = FALSE;
		m_sQueueSample.m_nLoopCount = 1;
		m_sQueueSample.m_bStatic = TRUE;
		m_sQueueSample.m_bReverb = TRUE;
		SET_EMITTING_VOLUME(MAX_VOLUME);
		RESET_LOOP_OFFSETS
		m_sQueueSample.m_bReverb = TRUE;
		SET_SOUND_REFLECTION(TRUE);
		AddSampleToRequestedQueue();
	}
}

void
cAudioManager::ProcessWaterCannon(int32 id)
{
	for (uint32 i = 0; i < NUM_WATERCANNONS; i++) {
		if (CWaterCannons::aCannons[i].m_nId) {
			m_sQueueSample.m_vecPos = CWaterCannons::aCannons[0].m_avecPos[CWaterCannons::aCannons[i].m_nCur];
			float distSquared = GetDistanceSquared(m_sQueueSample.m_vecPos);
			if (!(distSquared < SQR(WATER_CANNON_MAX_DIST)))
				continue;

			m_sQueueSample.m_fDistance = Sqrt(distSquared);
#ifdef FIX_BUGS
			m_sQueueSample.m_nVolume = ComputeVolume(WATER_CANNON_VOLUME, WATER_CANNON_MAX_DIST, m_sQueueSample.m_fDistance);
#else
			m_sQueueSample.m_nVolume = ComputeVolume(WATER_CANNON_VOLUME, m_sQueueSample.m_MaxDistance, m_sQueueSample.m_fDistance);
#endif
			if (m_sQueueSample.m_nVolume > 0) {
#ifdef FIX_BUGS
				m_sQueueSample.m_MaxDistance = WATER_CANNON_MAX_DIST;
#else
				m_sQueueSample.m_MaxDistance = SQR(WATER_CANNON_MAX_DIST);
#endif
				m_sQueueSample.m_nSampleIndex = SFX_JUMBO_TAXI;
				m_sQueueSample.m_nBankIndex = SFX_BANK_0;
				m_sQueueSample.m_nFrequency = 15591;
				m_sQueueSample.m_nPriority = 5;
				m_sQueueSample.m_nCounter = i;
				m_sQueueSample.m_fSpeedMultiplier = 2.0f;
				m_sQueueSample.m_nFramesToPlay = 8;
				m_sQueueSample.m_bIs2D = FALSE;
				m_sQueueSample.m_nLoopCount = 0;
				m_sQueueSample.m_bStatic = FALSE;
				SET_EMITTING_VOLUME(WATER_CANNON_VOLUME);
				SET_LOOP_OFFSETS(m_sQueueSample.m_nSampleIndex)
				m_sQueueSample.m_bReverb = TRUE;
				SET_SOUND_REFLECTION(FALSE);
				AddSampleToRequestedQueue();
			}
		}
	}
}

static bool
CanHearRain(void)
{
	return CWeather::Rain > 0.0f && (!CCullZones::CamNoRain() || !CCullZones::PlayerNoRain());
}

void
cAudioManager::ProcessWeather(int32 id)
{
	uint8 Vol;
	static uint8 iSound = 0;

	if (m_asAudioEntities[id].m_AudioEvents > 0 && m_asAudioEntities[id].m_awAudioEvent[0] == SOUND_LIGHTNING) {
		if (m_asAudioEntities[id].m_afVolume[0] < 10) {
			m_sQueueSample.m_nSampleIndex = SFX_EXPLOSION_2;
			m_sQueueSample.m_nBankIndex = SFX_BANK_0;
			m_sQueueSample.m_nFrequency = RandomDisplacement(500) + 4000;
			Vol = (m_asAudioEntities[id].m_afVolume[0] * 10.0f * 0.1f);
			Vol += 35;
		} else {
			m_sQueueSample.m_nSampleIndex = SFX_EXPLOSION_1;
			m_sQueueSample.m_nBankIndex = SFX_BANK_GENERIC_EXTRA;
			m_sQueueSample.m_nFrequency = RandomDisplacement(500) + 4000;
			Vol = ((m_asAudioEntities[id].m_afVolume[0] - 10.0f) * 10.0f * 0.1f);
			Vol += 40;
		}
		m_sQueueSample.m_nVolume = Vol;
		if (TheCamera.SoundDistUp < 20.0f)
			m_sQueueSample.m_nVolume >>= 1;
		if (iSound == 4)
			iSound = 0;
		m_sQueueSample.m_nCounter = iSound++;
		m_sQueueSample.m_nPriority = 0;
		m_sQueueSample.m_nPan = (m_anRandomTable[2] % 16) + 55;
		m_sQueueSample.m_bIs2D = TRUE;
		m_sQueueSample.m_nLoopCount = 1;
		m_sQueueSample.m_bStatic = TRUE;
		SET_EMITTING_VOLUME(m_sQueueSample.m_nVolume);
		RESET_LOOP_OFFSETS
		m_sQueueSample.m_bReverb = FALSE;
		SET_SOUND_REFLECTION(FALSE);
		AddSampleToRequestedQueue();
	}
	if (CanHearRain()) {
		m_sQueueSample.m_nSampleIndex = SFX_RAIN;
		m_sQueueSample.m_nFrequency = SampleManager.GetSampleBaseFrequency(SFX_RAIN);
		m_sQueueSample.m_nVolume = (uint8)(25.0f * CWeather::Rain);
		m_sQueueSample.m_nCounter = 4;
		m_sQueueSample.m_nBankIndex = SFX_BANK_0;
		m_sQueueSample.m_nPriority = 0;
		m_sQueueSample.m_nPan = 63;
		m_sQueueSample.m_bIs2D = TRUE;
		m_sQueueSample.m_nLoopCount = 0;
		m_sQueueSample.m_bStatic = FALSE;
		m_sQueueSample.m_nFramesToPlay = 30;
		m_sQueueSample.m_bReverb = FALSE;
		SET_EMITTING_VOLUME(m_sQueueSample.m_nVolume);
		SET_LOOP_OFFSETS(m_sQueueSample.m_nSampleIndex)
		SET_SOUND_REFLECTION(FALSE);
		AddSampleToRequestedQueue();
	}
}

static void
SetFrontEndFrequency(cAudioManager *audio, uint32 i)
{
	int16 sample;

	sample = audio->m_asAudioEntities[audio->m_sQueueSample.m_nEntityIndex].m_awAudioEvent[i];
	if (sample == SFX_RAIN)
		audio->m_sQueueSample.m_nFrequency = 28509;
	else if (sample == SFX_PICKUP_1_LEFT) {
		if (audio->m_asAudioEntities[audio->m_sQueueSample.m_nEntityIndex].m_afVolume[i] == 1.0f)
			audio->m_sQueueSample.m_nFrequency = 48000;
		else
			audio->m_sQueueSample.m_nFrequency = 32000;
	} else
		audio->m_sQueueSample.m_nFrequency = SampleManager.GetSampleBaseFrequency(audio->m_sQueueSample.m_nSampleIndex);
}

static void
SetFrontEndPan(cAudioManager *audio, bool8 stereo)
{
	if (stereo)
		audio->m_sQueueSample.m_nPan = audio->m_anRandomTable[0] & 31;
	else
		audio->m_sQueueSample.m_nPan = 63;
}

static void
PlaySecondChannelIfStereo(cAudioManager *audio, bool8 stereo, uint8 &iSound)
{
	if (stereo) {
		audio->m_sQueueSample.m_nSampleIndex++;
		audio->m_sQueueSample.m_nCounter = iSound++;
		audio->m_sQueueSample.m_nPan = 127 - audio->m_sQueueSample.m_nPan;
		audio->AddSampleToRequestedQueue();
	}
}

void
cAudioManager::QueueFrontEndSample(uint32 i, bool8 stereo, bool8 frontendBank, uint8 &iSound)
{
	SetFrontEndFrequency(this, i);
	m_sQueueSample.m_nVolume = FRONTEND_VOLUME;
	m_sQueueSample.m_nCounter = iSound++;
	m_sQueueSample.m_nLoopCount = 1;
	m_sQueueSample.m_bStatic = TRUE;
	m_sQueueSample.m_nBankIndex = frontendBank ? SFX_BANK_FRONT_END_MENU : SFX_BANK_0;
	m_sQueueSample.m_nPriority = 0;
	m_sQueueSample.m_bIs2D = TRUE;
	SET_EMITTING_VOLUME(m_sQueueSample.m_nVolume);
	RESET_LOOP_OFFSETS
	SetFrontEndPan(this, stereo);
	m_sQueueSample.m_bReverb = FALSE;
	SET_SOUND_REFLECTION(FALSE);
	AddSampleToRequestedQueue();
	PlaySecondChannelIfStereo(this, stereo, iSound);
}

void
cAudioManager::ProcessCrane()
{
	CCrane *crane = (CCrane *)m_asAudioEntities[m_sQueueSample.m_nEntityIndex].m_pEntity;
	float distSquared;
	bool8 distCalculated = FALSE;

	if (!crane)
		return;

	if (crane->m_nCraneStatus != CCrane::ACTIVATED)
		return;

	if (crane->m_nCraneState == CCrane::IDLE)
		return;

	m_sQueueSample.m_vecPos = crane->m_pCraneEntity->GetPosition();
	distSquared = GetDistanceSquared(m_sQueueSample.m_vecPos);
	if (!(distSquared < SQR(CRANE_MAX_DIST)))
		return;

	CalculateDistance(distCalculated, distSquared);
	m_sQueueSample.m_nVolume = ComputeVolume(CRANE_VOLUME, CRANE_MAX_DIST, m_sQueueSample.m_fDistance);
	if (m_sQueueSample.m_nVolume > 0) {
		m_sQueueSample.m_nCounter = 0;
		m_sQueueSample.m_nSampleIndex = SFX_CRANE_MAGNET;
		m_sQueueSample.m_nBankIndex = SFX_BANK_0;
		m_sQueueSample.m_bIs2D = FALSE;
		m_sQueueSample.m_nPriority = 2;
		m_sQueueSample.m_nFrequency = 6000;
		m_sQueueSample.m_nLoopCount = 0;
		SET_EMITTING_VOLUME(CRANE_VOLUME);
		SET_LOOP_OFFSETS(m_sQueueSample.m_nSampleIndex)
		m_sQueueSample.m_fSpeedMultiplier = 4.0f;
		m_sQueueSample.m_MaxDistance = CRANE_MAX_DIST;
		m_sQueueSample.m_bStatic = FALSE;
		m_sQueueSample.m_nFramesToPlay = 3;
		m_sQueueSample.m_bReverb = TRUE;
		SET_SOUND_REFLECTION(FALSE);
		AddSampleToRequestedQueue();
	}
	if (!(m_asAudioEntities[m_sQueueSample.m_nEntityIndex].m_AudioEvents > 0))
		return;

	m_sQueueSample.m_nCounter = 1;
	m_sQueueSample.m_nSampleIndex = SFX_COL_CAR_2;
	m_sQueueSample.m_nFrequency = SampleManager.GetSampleBaseFrequency(SFX_COL_CAR_2);
	m_sQueueSample.m_nLoopCount = 1;
	m_sQueueSample.m_bStatic = TRUE;
	m_sQueueSample.m_bReverb = TRUE;
	SET_SOUND_REFLECTION(TRUE);
	AddSampleToRequestedQueue();
}

static bool8
SetProjectileSample(cAudioManager *audio, eWeaponType weaponType, uint8 &Vol)
{
	switch (weaponType) {
	case WEAPONTYPE_ROCKETLAUNCHER:
		Vol = PROJECTILE_ROCKET_VOLUME;
		audio->m_sQueueSample.m_MaxDistance = PROJECTILE_ROCKET_MAX_DIST;
		audio->m_sQueueSample.m_nSampleIndex = SFX_ROCKET_FLY;
		audio->m_sQueueSample.m_nBankIndex = SFX_BANK_0;
		audio->m_sQueueSample.m_nFrequency = SampleManager.GetSampleBaseFrequency(SFX_ROCKET_FLY);
		audio->m_sQueueSample.m_nPriority = 3;
		break;
	case WEAPONTYPE_MOLOTOV:
		Vol = PROJECTILE_MOLOTOV_VOLUME;
		audio->m_sQueueSample.m_MaxDistance = PROJECTILE_MOLOTOV_MAX_DIST;
		audio->m_sQueueSample.m_nSampleIndex = SFX_PED_ON_FIRE;
		audio->m_sQueueSample.m_nBankIndex = SFX_BANK_0;
		audio->m_sQueueSample.m_nFrequency = 32 * SampleManager.GetSampleBaseFrequency(SFX_PED_ON_FIRE) / 25;
		audio->m_sQueueSample.m_nPriority = 7;
		break;
	default:
		return FALSE;
	}
	return TRUE;
}

void
cAudioManager::PlayProjectileSound(uint8 i, uint8 Vol)
{
	m_sQueueSample.m_fSpeedMultiplier = 4.0f;
	m_sQueueSample.m_nFramesToPlay = 3;
	m_sQueueSample.m_vecPos = CProjectileInfo::ms_apProjectile[i]->GetPosition();
	float distSquared = GetDistanceSquared(m_sQueueSample.m_vecPos);
	if (!(distSquared < SQR(m_sQueueSample.m_MaxDistance)))
		return;

	m_sQueueSample.m_fDistance = Sqrt(distSquared);
	m_sQueueSample.m_nVolume = ComputeVolume(Vol, m_sQueueSample.m_MaxDistance, m_sQueueSample.m_fDistance);
	if (!(m_sQueueSample.m_nVolume > 0))
		return;

	m_sQueueSample.m_nCounter = i;
	m_sQueueSample.m_bIs2D = FALSE;
	m_sQueueSample.m_nLoopCount = 0;
	SET_EMITTING_VOLUME(Vol);
	SET_LOOP_OFFSETS(m_sQueueSample.m_nSampleIndex)
	m_sQueueSample.m_bStatic = FALSE;
	m_sQueueSample.m_bReverb = TRUE;
	SET_SOUND_REFLECTION(FALSE);
	AddSampleToRequestedQueue();
}

void
cAudioManager::ProcessProjectiles()
{
	uint8 Vol;

	for (uint8 i = 0; i < NUM_PROJECTILES; i++) {
		if (!CProjectileInfo::GetProjectileInfo(i)->m_bInUse)
			continue;

		if (!SetProjectileSample(this, CProjectileInfo::GetProjectileInfo(i)->m_eWeaponType, Vol))
			continue;

		PlayProjectileSound(i, Vol);
	}
}

void
cAudioManager::ProcessFireHydrant()
{
	float distSquared;
	bool8 distCalculated = FALSE;

	m_sQueueSample.m_vecPos = ((CParticleObject*)m_asAudioEntities[m_sQueueSample.m_nEntityIndex].m_pEntity)->GetPosition();
	distSquared = GetDistanceSquared(m_sQueueSample.m_vecPos);
	if (distSquared < SQR(FIRE_HYDRANT_MAX_DIST)) {
		CalculateDistance(distCalculated, distSquared);
		m_sQueueSample.m_nVolume = ComputeVolume(FIRE_HYDRANT_VOLUME, FIRE_HYDRANT_MAX_DIST, m_sQueueSample.m_fDistance);
		if (m_sQueueSample.m_nVolume > 0) {
			m_sQueueSample.m_nCounter = 0;
			m_sQueueSample.m_nSampleIndex = SFX_JUMBO_TAXI;
			m_sQueueSample.m_nBankIndex = SFX_BANK_0;
			m_sQueueSample.m_bIs2D = FALSE;
			m_sQueueSample.m_nPriority = 4;
			m_sQueueSample.m_nFrequency = 15591;
			m_sQueueSample.m_nLoopCount = 0;
			SET_EMITTING_VOLUME(FIRE_HYDRANT_VOLUME);
			SET_LOOP_OFFSETS(m_sQueueSample.m_nSampleIndex)
			m_sQueueSample.m_fSpeedMultiplier = 2.0f;
			m_sQueueSample.m_MaxDistance = FIRE_HYDRANT_MAX_DIST;
			m_sQueueSample.m_bStatic = FALSE;
			m_sQueueSample.m_nFramesToPlay = 3;
			m_sQueueSample.m_bReverb = TRUE;
			SET_SOUND_REFLECTION(FALSE);
			AddSampleToRequestedQueue();
		}
	}
}

#pragma region BRIDGE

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

void
cAudioManager::PlayBridgeOneShot(float maxDist)
{
	m_sQueueSample.m_nVolume = ComputeVolume(BRIDGE_MOTOR_VOLUME, maxDist, m_sQueueSample.m_fDistance);
	if (m_sQueueSample.m_nVolume > 0) {
		m_sQueueSample.m_nCounter = 2;
		m_sQueueSample.m_nBankIndex = SFX_BANK_0;
		m_sQueueSample.m_bIs2D = FALSE;
		m_sQueueSample.m_nPriority = 1;
		m_sQueueSample.m_nFrequency = SampleManager.GetSampleBaseFrequency(m_sQueueSample.m_nSampleIndex);
		m_sQueueSample.m_nLoopCount = 1;
		SET_EMITTING_VOLUME(BRIDGE_MOTOR_VOLUME);
		RESET_LOOP_OFFSETS
		m_sQueueSample.m_fSpeedMultiplier = 2.0f;
		m_sQueueSample.m_MaxDistance = maxDist;
		m_sQueueSample.m_bStatic = TRUE;
		m_sQueueSample.m_bReverb = FALSE;
		SET_SOUND_REFLECTION(FALSE);
		AddSampleToRequestedQueue();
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

#pragma endregion
