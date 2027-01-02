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


static bool8
StartWaitIfOver(uint32 frame, uint32 &nextFrame)
{
	if (frame <= nextFrame)
		return FALSE;
	nextFrame = frame + 5;
	return TRUE;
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

struct tFrontEndSound
{
	int16 sound;
	uint32 sampleIndex;
	bool8 stereo;
	bool8 frontendBank;
	bool8 pickup;
	bool8 mission;
};

static const tFrontEndSound aFrontEndSounds[] = {
	{ SOUND_FRONTEND_RADIO_TURN_OFF, SFX_RADIO_CLICK, FALSE, FALSE, FALSE, FALSE },
	{ SOUND_FRONTEND_RADIO_CHANGE, SFX_RADIO_CLICK, FALSE, FALSE, FALSE, FALSE },
	{ SOUND_HUD, SFX_INFO, FALSE, FALSE, FALSE, FALSE },
	{ SOUND_FRONTEND_MENU_STARTING, SFX_START_BUTTON_LEFT, TRUE, FALSE, FALSE, FALSE },
	{ SOUND_FRONTEND_MENU_NEW_PAGE, SFX_PAGE_CHANGE_AND_BACK_LEFT, TRUE, TRUE, FALSE, FALSE },
	{ SOUND_FRONTEND_MENU_NAVIGATION, SFX_HIGHLIGHT_LEFT, TRUE, TRUE, FALSE, FALSE },
	{ SOUND_FRONTEND_MENU_SETTING_CHANGE, SFX_SELECT_LEFT, TRUE, TRUE, FALSE, FALSE },
	{ SOUND_FRONTEND_MENU_BACK, SFX_SUB_MENU_BACK_LEFT, TRUE, TRUE, FALSE, FALSE },
	{ SOUND_FRONTEND_STEREO, SFX_STEREO_LEFT, TRUE, TRUE, FALSE, FALSE },
	{ SOUND_FRONTEND_MONO, SFX_MONO, FALSE, TRUE, FALSE, FALSE },
	{ SOUND_FRONTEND_FAIL, SFX_ERROR_LEFT, TRUE, TRUE, FALSE, FALSE },
	{ SOUND_RACE_START_GO, SFX_PART_MISSION_COMPLETE, FALSE, FALSE, FALSE, FALSE },
	{ SOUND_PART_MISSION_COMPLETE, SFX_PART_MISSION_COMPLETE, FALSE, FALSE, FALSE, TRUE },
	{ SOUND_RACE_START_3, SFX_TIMER_BEEP, FALSE, FALSE, FALSE, FALSE },
	{ SOUND_RACE_START_2, SFX_TIMER_BEEP, FALSE, FALSE, FALSE, FALSE },
	{ SOUND_RACE_START_1, SFX_TIMER_BEEP, FALSE, FALSE, FALSE, FALSE },
	{ SOUND_CLOCK_TICK, SFX_TIMER_BEEP, FALSE, FALSE, FALSE, FALSE },
	{ SOUND_WEAPON_SNIPER_SHOT_NO_ZOOM, SFX_ERROR_FIRE_RIFLE, FALSE, FALSE, FALSE, FALSE },
	{ SOUND_WEAPON_ROCKET_SHOT_NO_ZOOM, SFX_ERROR_FIRE_ROCKET_LAUNCHER, FALSE, FALSE, FALSE, FALSE },
	{ SOUND_PICKUP_WEAPON_BOUGHT, SFX_PICKUP_1_LEFT, TRUE, FALSE, TRUE, FALSE },
	{ SOUND_PICKUP_WEAPON, SFX_PICKUP_1_LEFT, TRUE, FALSE, TRUE, FALSE },
	{ SOUND_PICKUP_BONUS, SFX_PICKUP_3_LEFT, TRUE, FALSE, TRUE, FALSE },
	{ SOUND_PICKUP_MONEY, SFX_PICKUP_3_LEFT, TRUE, FALSE, TRUE, FALSE },
	{ SOUND_PICKUP_HIDDEN_PACKAGE, SFX_PICKUP_3_LEFT, TRUE, FALSE, TRUE, FALSE },
	{ SOUND_PICKUP_PACMAN_PILL, SFX_PICKUP_3_LEFT, TRUE, FALSE, TRUE, FALSE },
	{ SOUND_PICKUP_PACMAN_PACKAGE, SFX_PICKUP_3_LEFT, TRUE, FALSE, TRUE, FALSE },
	{ SOUND_PICKUP_FLOAT_PACKAGE, SFX_PICKUP_3_LEFT, TRUE, FALSE, TRUE, FALSE },
	{ SOUND_PICKUP_ERROR, SFX_PICKUP_ERROR_LEFT, TRUE, FALSE, TRUE, FALSE },
	{ SOUND_GARAGE_NO_MONEY, SFX_PICKUP_ERROR_LEFT, TRUE, FALSE, FALSE, FALSE },
	{ SOUND_GARAGE_BAD_VEHICLE, SFX_PICKUP_ERROR_LEFT, TRUE, FALSE, FALSE, FALSE },
	{ SOUND_GARAGE_BOMB_ALREADY_SET, SFX_PICKUP_ERROR_LEFT, TRUE, FALSE, FALSE, FALSE },
	{ SOUND_GARAGE_OPENING, SFX_PICKUP_2_LEFT, TRUE, FALSE, TRUE, FALSE },
	{ SOUND_GARAGE_BOMB1_SET, SFX_PICKUP_2_LEFT, TRUE, FALSE, TRUE, FALSE },
	{ SOUND_GARAGE_BOMB2_SET, SFX_PICKUP_2_LEFT, TRUE, FALSE, TRUE, FALSE },
	{ SOUND_GARAGE_BOMB3_SET, SFX_PICKUP_2_LEFT, TRUE, FALSE, TRUE, FALSE },
	{ SOUND_41, SFX_PICKUP_2_LEFT, TRUE, FALSE, TRUE, FALSE },
	{ SOUND_GARAGE_VEHICLE_DECLINED, SFX_PICKUP_2_LEFT, TRUE, FALSE, TRUE, FALSE },
	{ SOUND_GARAGE_VEHICLE_ACCEPTED, SFX_PICKUP_2_LEFT, TRUE, FALSE, TRUE, FALSE },
	{ SOUND_PICKUP_HEALTH, SFX_PICKUP_2_LEFT, TRUE, FALSE, TRUE, FALSE },
	{ SOUND_4B, SFX_PICKUP_2_LEFT, TRUE, FALSE, TRUE, FALSE },
	{ SOUND_PICKUP_ADRENALINE, SFX_PICKUP_2_LEFT, TRUE, FALSE, TRUE, FALSE },
	{ SOUND_PICKUP_ARMOUR, SFX_PICKUP_2_LEFT, TRUE, FALSE, TRUE, FALSE },
	{ SOUND_EVIDENCE_PICKUP, SFX_PICKUP_2_LEFT, TRUE, FALSE, TRUE, FALSE },
	{ SOUND_UNLOAD_GOLD, SFX_PICKUP_2_LEFT, TRUE, FALSE, TRUE, FALSE },
};

static const tFrontEndSound*
FindFrontEndSound(int16 sound)
{
	for (const tFrontEndSound &row : aFrontEndSounds)
		if (row.sound == sound)
			return &row;
	return nil;
}

static bool8
ChooseSoundOutsideTable(cAudioManager *audio, int16 sound, bool8 &frontendBank)
{
	switch (sound) {
	case SOUND_FRONTEND_AUDIO_TEST:
		audio->m_sQueueSample.m_nSampleIndex = audio->m_anRandomTable[0] % 3 + SFX_NOISE_BURST_1;
		frontendBank = TRUE;
		break;
	case SOUND_PAGER:
#ifdef GTA_PS2
	{
		cPedParams pedParams;
		pedParams.m_bDistanceCalculated = TRUE;
		audio->SetupPedComments(pedParams, SOUND_PAGER);
		return FALSE;
	}
#else
		audio->m_sQueueSample.m_nSampleIndex = SFX_PAGER;
		break;
#endif
	default:
		return FALSE;
	}
	return TRUE;
}

// What is known about a sound of the menu when it is queued
struct FrontEndChoice
{
	bool8 stereo;
	bool8 processedPickup;
	bool8 processedMission;
	bool8 frontendBank;
};

static bool
ChooseFrontEndSound(cAudioManager *audio, int16 sound, const tFrontEndSound *row, FrontEndChoice &choice)
{
	if (row != nil) {
		audio->m_sQueueSample.m_nSampleIndex = row->sampleIndex;
		choice.stereo = row->stereo;
		choice.frontendBank = row->frontendBank;
		choice.processedPickup = row->pickup;
		choice.processedMission = row->mission;
	} else if (!ChooseSoundOutsideTable(audio, sound, choice.frontendBank))
		return false;
	return true;
}

void
cAudioManager::ProcessFrontEnd()
{
	FrontEndChoice choice;
	int16 sound;

	static uint8 iSound = 0;
	static uint32 cPickupNextFrame = 0;
	static uint32 cPartMisComNextFrame = 0;

	for (uint32 i = 0; i < m_asAudioEntities[m_sQueueSample.m_nEntityIndex].m_AudioEvents; i++) {
		choice.processedPickup = FALSE;
		choice.stereo = FALSE;
		choice.processedMission = FALSE;
		choice.frontendBank = FALSE;
		sound = m_asAudioEntities[m_sQueueSample.m_nEntityIndex].m_awAudioEvent[i];
		const tFrontEndSound *row = FindFrontEndSound(sound);
		if (!ChooseFrontEndSound(this, sound, row, choice))
			continue;

		if (MustPickupSoundWait(choice.processedPickup, m_FrameCounter, cPickupNextFrame))
			continue;
		if (MustMissionSoundWait(choice.processedPickup, choice.processedMission, m_FrameCounter, cPartMisComNextFrame))
			continue;

		QueueFrontEndSample(i, choice.stereo, choice.frontendBank, iSound);
	}
}
