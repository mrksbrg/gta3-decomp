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
SetFireOrVehicleExplosionSample(cAudioManager *audio, uint8 type)
{
	switch (type) {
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
	default:
		SetFireOrVehicleExplosionSample(audio, type);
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
