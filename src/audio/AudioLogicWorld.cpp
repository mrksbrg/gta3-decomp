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

enum
{
	EXPLOSION_DEFAULT_MAX_DIST = 400,
	EXPLOSION_MOLOTOV_MAX_DIST = 200,
	EXPLOSION_MINE_MAX_DIST = 300,

	WATER_CANNON_MAX_DIST = 30,
	WATER_CANNON_VOLUME = 50,

	FRONTEND_VOLUME = 110,

	CRANE_MAX_DIST = 80,
	CRANE_VOLUME = 100,

	PROJECTILE_ROCKET_MAX_DIST = 90,
	PROJECTILE_ROCKET_VOLUME = MAX_VOLUME,

	PROJECTILE_MOLOTOV_MAX_DIST = 30,
	PROJECTILE_MOLOTOV_VOLUME = 50,

	GARAGES_MAX_DIST = 80,
	GARAGES_VOLUME = 90,
	GARAGES_DOOR_VOLUME = 60,

	FIRE_HYDRANT_MAX_DIST = 35,
	FIRE_HYDRANT_VOLUME = 40,

	BRIDGE_MOTOR_MAX_DIST = 400,
	BRIDGE_MOTOR_VOLUME = MAX_VOLUME,
	BRIDGE_MAX_DIST = BRIDGE_MOTOR_MAX_DIST + 50,

	BRIDGE_WARNING_VOLUME = 100,
};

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

static bool8
StartWaitIfOver(uint32 frame, uint32 &nextFrame)
{
	if (frame <= nextFrame)
		return FALSE;
	nextFrame = frame + 5;
	return TRUE;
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

static bool8
MustMissionSoundWait(bool8 processedPickup, bool8 processedMission, uint32 frame, uint32 &nextFrame)
{
	return !processedPickup && processedMission && !StartWaitIfOver(frame, nextFrame);
}

static bool8
MustPickupSoundWait(bool8 processedPickup, uint32 frameCounter, uint32 &nextFrame)
{
	return processedPickup && !StartWaitIfOver(frameCounter, nextFrame);
}

void
cAudioManager::ProcessFrontEnd()
{
	bool8 stereo;
	bool8 processedPickup;
	bool8 processedMission;
	bool8 frontendBank;

	static uint8 iSound = 0;
	static uint32 cPickupNextFrame = 0;
	static uint32 cPartMisComNextFrame = 0;

	for (uint32 i = 0; i < m_asAudioEntities[m_sQueueSample.m_nEntityIndex].m_AudioEvents; i++) {
		processedPickup = FALSE;
		stereo = FALSE;
		processedMission = FALSE;
		frontendBank = FALSE;
		switch (m_asAudioEntities[m_sQueueSample.m_nEntityIndex].m_awAudioEvent[i]) {
		case SOUND_FRONTEND_RADIO_TURN_OFF:
		case SOUND_FRONTEND_RADIO_CHANGE:
			m_sQueueSample.m_nSampleIndex = SFX_RADIO_CLICK;
			break;
		case SOUND_HUD:
			m_sQueueSample.m_nSampleIndex = SFX_INFO;
			break;
		case SOUND_FRONTEND_MENU_STARTING:
			m_sQueueSample.m_nSampleIndex = SFX_START_BUTTON_LEFT;
			stereo = TRUE;
			break;
		case SOUND_FRONTEND_MENU_NEW_PAGE:
			m_sQueueSample.m_nSampleIndex = SFX_PAGE_CHANGE_AND_BACK_LEFT;
			stereo = TRUE;
			frontendBank = TRUE;
			break;
		case SOUND_FRONTEND_MENU_NAVIGATION:
			m_sQueueSample.m_nSampleIndex = SFX_HIGHLIGHT_LEFT;
			stereo = TRUE;
			frontendBank = TRUE;
			break;
		case SOUND_FRONTEND_MENU_SETTING_CHANGE:
			m_sQueueSample.m_nSampleIndex = SFX_SELECT_LEFT;
			stereo = TRUE;
			frontendBank = TRUE;
			break;
		case SOUND_FRONTEND_MENU_BACK:
			m_sQueueSample.m_nSampleIndex = SFX_SUB_MENU_BACK_LEFT;
			stereo = TRUE;
			frontendBank = TRUE;
			break;
		case SOUND_FRONTEND_STEREO:
			m_sQueueSample.m_nSampleIndex = SFX_STEREO_LEFT;
			stereo = TRUE;
			frontendBank = TRUE;
			break;
		case SOUND_FRONTEND_MONO:
			m_sQueueSample.m_nSampleIndex = SFX_MONO;
			frontendBank = TRUE;
			break;
		case SOUND_FRONTEND_AUDIO_TEST:
			m_sQueueSample.m_nSampleIndex = m_anRandomTable[0] % 3 + SFX_NOISE_BURST_1;
			frontendBank = TRUE;
			break;
		case SOUND_FRONTEND_FAIL:
			m_sQueueSample.m_nSampleIndex = SFX_ERROR_LEFT;
			frontendBank = TRUE;
			stereo = TRUE;
			break;
		case SOUND_RACE_START_GO:
			m_sQueueSample.m_nSampleIndex = SFX_PART_MISSION_COMPLETE;
			break;
		case SOUND_PART_MISSION_COMPLETE:
			m_sQueueSample.m_nSampleIndex = SFX_PART_MISSION_COMPLETE;
			processedMission = TRUE;
			break;
		case SOUND_RACE_START_3:
		case SOUND_RACE_START_2:
		case SOUND_RACE_START_1:
		case SOUND_CLOCK_TICK:
			m_sQueueSample.m_nSampleIndex = SFX_TIMER_BEEP;
			break;
		case SOUND_PAGER:
#ifdef GTA_PS2
		{
			cPedParams pedParams;
			pedParams.m_bDistanceCalculated = TRUE;
			SetupPedComments(pedParams, SOUND_PAGER);
			continue;
		}
#else
			m_sQueueSample.m_nSampleIndex = SFX_PAGER;
			break;
#endif
		case SOUND_WEAPON_SNIPER_SHOT_NO_ZOOM:
			m_sQueueSample.m_nSampleIndex = SFX_ERROR_FIRE_RIFLE;
			break;
		case SOUND_WEAPON_ROCKET_SHOT_NO_ZOOM:
			m_sQueueSample.m_nSampleIndex = SFX_ERROR_FIRE_ROCKET_LAUNCHER;
			break;
		case SOUND_PICKUP_WEAPON_BOUGHT:
		case SOUND_PICKUP_WEAPON:
			m_sQueueSample.m_nSampleIndex = SFX_PICKUP_1_LEFT;
			processedPickup = TRUE;
			stereo = TRUE;
			break;
		case SOUND_PICKUP_BONUS:
		case SOUND_PICKUP_MONEY:
		case SOUND_PICKUP_HIDDEN_PACKAGE:
		case SOUND_PICKUP_PACMAN_PILL:
		case SOUND_PICKUP_PACMAN_PACKAGE:
		case SOUND_PICKUP_FLOAT_PACKAGE:
			m_sQueueSample.m_nSampleIndex = SFX_PICKUP_3_LEFT;
			processedPickup = TRUE;
			stereo = TRUE;
			break;
		case SOUND_PICKUP_ERROR:
			m_sQueueSample.m_nSampleIndex = SFX_PICKUP_ERROR_LEFT;
			processedPickup = TRUE;
			stereo = TRUE;
			break;
		case SOUND_GARAGE_NO_MONEY:
		case SOUND_GARAGE_BAD_VEHICLE:
		case SOUND_GARAGE_BOMB_ALREADY_SET:
			m_sQueueSample.m_nSampleIndex = SFX_PICKUP_ERROR_LEFT;
			stereo = TRUE;
			break;
		case SOUND_GARAGE_OPENING:
		case SOUND_GARAGE_BOMB1_SET:
		case SOUND_GARAGE_BOMB2_SET:
		case SOUND_GARAGE_BOMB3_SET:
		case SOUND_41:
		case SOUND_GARAGE_VEHICLE_DECLINED:
		case SOUND_GARAGE_VEHICLE_ACCEPTED:
		case SOUND_PICKUP_HEALTH:
		case SOUND_4B:
		case SOUND_PICKUP_ADRENALINE:
		case SOUND_PICKUP_ARMOUR:
		case SOUND_EVIDENCE_PICKUP:
		case SOUND_UNLOAD_GOLD:
			m_sQueueSample.m_nSampleIndex = SFX_PICKUP_2_LEFT;
			processedPickup = TRUE;
			stereo = TRUE;
			break;
		default:
			continue;
		}

		if (MustPickupSoundWait(processedPickup, m_FrameCounter, cPickupNextFrame))
			continue;
		if (MustMissionSoundWait(processedPickup, processedMission, m_FrameCounter, cPartMisComNextFrame))
			continue;

		QueueFrontEndSample(i, stereo, frontendBank, iSound);
	}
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
				if (m_sQueueSample.m_nVolume > 0) {
					if (CGarages::aGarages[i].m_eGarageType == GARAGE_CRUSHER) {
						if (CGarages::aGarages[i].m_eGarageState == GS_AFTERDROPOFF) {
							if (m_FrameCounter & 1) {
								SetCrushedCarSample(this, iSound);
							} else
								goto CheckGarageEvents; // premature exit to go straight to the for loop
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
		}
CheckGarageEvents:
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
