#include "common.h"

#include "AudioManager.h"
#include "audio_enums.h"

#include "DMAudio.h"
#include "Entity.h"
#include "Fire.h"
#include "PlayerPed.h"
#include "Replay.h"
#include "SurfaceTable.h"
#include "sampman.h"
#include "AudioLogicScriptObjectShared.h"
#include "AudioLogicScriptOneShotSamples.h"
#include "OneOf.h"

static bool
LacksShellSampleForGround(cAudioManager *audio, CPlayerPed *playerPed)
{
	if (playerPed == nil) {
		SetShellOnHardGroundSample(audio);
		return false;
	}
	if (IsOneOf(playerPed->m_nSurfaceTouched, SURFACE_GRASS, SURFACE_GRAVEL, SURFACE_MUD_DRY, SURFACE_TRANSPARENT_CLOTH,
	            SURFACE_PED, SURFACE_SAND, SURFACE_RUBBER, SURFACE_HEDGE)) {
		SetShellOnSoftGroundSample(audio);
	} else switch (playerPed->m_nSurfaceTouched) {
	case SURFACE_WATER:
		return true;
	default:
		SetShellOnHardGroundSample(audio);
		break;
	}

	return false;
}

static bool
LacksScriptGunfireSample(cAudioManager *audio, uint8 sound, const uint8 &iSound, uint8 &Vol)
{
	switch (sound) {
	case SCRIPT_SOUND_GUNSHELL_DROP:
	{
		CPlayerPed *playerPed = FindPlayerPed();
		if (LacksShellSampleForGround(audio, playerPed))
			return true;
		Vol = SetShellRangeAndChooseVolume(audio);
		break;
	}
	case SCRIPT_SOUND_GUNSHELL_DROP_SOFT:
		SetShellOnSoftGroundSample(audio);
		Vol = SetShellRangeAndChooseVolume(audio);
		break;
	case SCRIPT_SOUND_BULLET_HIT_GROUND_1:
	case SCRIPT_SOUND_BULLET_HIT_GROUND_2:
	case SCRIPT_SOUND_BULLET_HIT_GROUND_3:
		audio->m_sQueueSample.m_MaxDistance = SCRIPT_OBJECT_BULLET_HIT_GROUND_MAX_DIST;
		audio->m_sQueueSample.m_nSampleIndex = audio->m_anRandomTable[iSound % 5] % 3 + SFX_BULLET_WALL_1;
		audio->m_sQueueSample.m_nBankIndex = SFX_BANK_0;
		audio->m_sQueueSample.m_nFrequency = SampleManager.GetSampleBaseFrequency(audio->m_sQueueSample.m_nSampleIndex);
		audio->m_sQueueSample.m_nFrequency += audio->RandomDisplacement(audio->m_sQueueSample.m_nFrequency >> 5);
		audio->m_sQueueSample.m_nPriority = 9;
		audio->m_sQueueSample.m_fSpeedMultiplier = 0.0f;
		audio->m_sQueueSample.m_bIs2D = FALSE;
		Vol = audio->m_anRandomTable[2] % 20 + SCRIPT_OBJECT_BULLET_HIT_GROUND_VOLUME;
		break;
	default:
		return true;
	}
	return false;
}

bool
cAudioManager::LacksScriptPlaceSample(uint8 sound, const uint8 &iSound, uint8 &Vol)
{
	switch (sound) {
	case SCRIPT_SOUND_TRAIN_ANNOUNCEMENT_1:
	case SCRIPT_SOUND_TRAIN_ANNOUNCEMENT_2:
		if (SampleManager.IsSampleBankLoaded(SFX_BANK_TRAIN) != LOADING_STATUS_LOADED)
			return true;
		m_sQueueSample.m_MaxDistance = SCRIPT_OBJECT_TRAIN_ANNOUNCEMENT_MAX_DIST;
		m_sQueueSample.m_nSampleIndex = SFX_TRAIN_STATION_ANNOUNCE;
		m_sQueueSample.m_nBankIndex = SFX_BANK_TRAIN;
		Vol = SCRIPT_OBJECT_TRAIN_ANNOUNCEMENT_VOLUME;
		m_sQueueSample.m_nFrequency = SampleManager.GetSampleBaseFrequency(SFX_TRAIN_STATION_ANNOUNCE);
		m_sQueueSample.m_nPriority = 0;
		m_sQueueSample.m_fSpeedMultiplier = 2.0f;
		m_sQueueSample.m_bIs2D = FALSE;
		break;
	case SCRIPT_SOUND_PAYPHONE_RINGING:
		m_sQueueSample.m_MaxDistance = SCRIPT_OBJECT_PAYPHONE_RINGING_MAX_DIST;
		m_sQueueSample.m_nSampleIndex = SFX_PHONE_RING;
		m_sQueueSample.m_nBankIndex = SFX_BANK_0;
		Vol = SCRIPT_OBJECT_PAYPHONE_RINGING_VOLUME;
		m_sQueueSample.m_nFrequency = SampleManager.GetSampleBaseFrequency(SFX_PHONE_RING);
		m_sQueueSample.m_nPriority = 1;
		m_sQueueSample.m_fSpeedMultiplier = 2.0f;
		m_sQueueSample.m_bIs2D = FALSE;
		SET_SOUND_REFLECTION(FALSE);
		break;
	case SCRIPT_SOUND_GATE_START_CLUNK:
	case SCRIPT_SOUND_GATE_STOP_CLUNK:
		m_sQueueSample.m_MaxDistance = SCRIPT_OBJECT_GATE_MAX_DIST;
		SetGateClunkSample(this, sound);
		m_sQueueSample.m_nPriority = 1;
		m_sQueueSample.m_fSpeedMultiplier = 0.0f;
		m_sQueueSample.m_bIs2D = FALSE;
		SET_SOUND_REFLECTION(TRUE);
		Vol = RandomDisplacement(10) + 50;
		break;
	default:
		return LacksScriptGunfireSample(this, sound, iSound, Vol);
	}

	return false;
}

bool
cAudioManager::LacksScriptBreakingSample(uint8 sound, const uint8 &iSound, uint8 &Vol)
{
	switch (sound) {
	case SCRIPT_SOUND_BOX_DESTROYED_1:
		m_sQueueSample.m_MaxDistance = SCRIPT_OBJECT_BOX_DESTROYED_MAX_DIST;
		m_sQueueSample.m_nSampleIndex = SFX_WOODEN_BOX_SMASH;
		m_sQueueSample.m_nBankIndex = SFX_BANK_0;
		m_sQueueSample.m_nFrequency = RandomDisplacement(1500) + 18600;
		m_sQueueSample.m_nPriority = 3;
		m_sQueueSample.m_fSpeedMultiplier = 0.0f;
		m_sQueueSample.m_bIs2D = FALSE;
		SET_SOUND_REFLECTION(TRUE);
		Vol = m_anRandomTable[2] % 20 + SCRIPT_OBJECT_BOX_DESTROYED_VOLUME;
		break;
	case SCRIPT_SOUND_BOX_DESTROYED_2:
		m_sQueueSample.m_MaxDistance = SCRIPT_OBJECT_BOX_DESTROYED_MAX_DIST;
		m_sQueueSample.m_nSampleIndex = SFX_CARDBOARD_BOX_SMASH;
		m_sQueueSample.m_nBankIndex = SFX_BANK_0;
		m_sQueueSample.m_nFrequency = RandomDisplacement(1500) + 18600;
		m_sQueueSample.m_nPriority = 3;
		m_sQueueSample.m_fSpeedMultiplier = 0.0f;
		m_sQueueSample.m_bIs2D = FALSE;
		SET_SOUND_REFLECTION(TRUE);
		Vol = m_anRandomTable[2] % 20 + SCRIPT_OBJECT_BOX_DESTROYED_VOLUME;
		break;
	case SCRIPT_SOUND_GLASS_BREAK_L:
		SetGlassSmashSample(this);
		Vol = SCRIPT_OBJECT_GLASS_BREAK_LONG_VOLUME;
		break;
	case SCRIPT_SOUND_GLASS_BREAK_S:
		SetGlassSmashSample(this);
		Vol = SCRIPT_OBJECT_GLASS_BREAK_SHORT_VOLUME;
		break;
	case SCRIPT_SOUND_GLASS_CRACK:
		m_sQueueSample.m_MaxDistance = SCRIPT_OBJECT_GLASS_BREAK_MAX_DIST;
		m_sQueueSample.m_nSampleIndex = SFX_GLASS_CRACK;
		m_sQueueSample.m_nBankIndex = SFX_BANK_0;
		Vol = SCRIPT_OBJECT_GLASS_BREAK_LONG_VOLUME;
		m_sQueueSample.m_nFrequency = SampleManager.GetSampleBaseFrequency(SFX_GLASS_CRACK);
		m_sQueueSample.m_nPriority = 3;
		m_sQueueSample.m_fSpeedMultiplier = 0.0f;
		m_sQueueSample.m_bIs2D = FALSE;
		SET_SOUND_REFLECTION(TRUE);
		break;
	case SCRIPT_SOUND_GLASS_LIGHT_BREAK:
		Vol = SetLightBreakSampleAndChooseVolume(this);
		break;
	default:
		return LacksScriptPlaceSample(sound, iSound, Vol);
	}

	return false;
}

bool
cAudioManager::LacksScriptOneShotSample(uint8 sound, const uint8 &iSound, uint8 &Vol)
{
	switch (sound) {
	case SCRIPT_SOUND_METAL_COLLISION:
		SetCollisionSample(this, m_anRandomTable[3] % 5 + SFX_COL_CAR_1);
		SET_SOUND_REFLECTION(TRUE);
		Vol = m_anRandomTable[2] % 30 + SCRIPT_OBJECT_METAL_COLLISION_VOLUME;
		break;
	case SCRIPT_SOUND_TIRE_COLLISION:
		SetCollisionSample(this, SFX_TYRE_BUMP);
		SET_SOUND_REFLECTION(TRUE);
		Vol = m_anRandomTable[2] % 30 + SCRIPT_OBJECT_TIRE_COLLISION_VOLUME;
		break;
	case SCRIPT_SOUND_INJURED_PED_MALE_OUCH_S:
	case SCRIPT_SOUND_INJURED_PED_MALE_OUCH_L:
	{
		cPedParams pedParams;
		pedParams.m_fDistance = GetDistanceSquared(m_sQueueSample.m_vecPos);
		SetupPedComments(pedParams, SOUND_INJURED_PED_MALE_OUCH);
		return true;
	}
	case SCRIPT_SOUND_INJURED_PED_FEMALE_OUCH_S:
	case SCRIPT_SOUND_INJURED_PED_FEMALE_OUCH_L:
	{
		cPedParams pedParams;
		pedParams.m_fDistance = GetDistanceSquared(m_sQueueSample.m_vecPos);
		SetupPedComments(pedParams, SOUND_INJURED_PED_FEMALE);
		return true;
	}
	default:
		return LacksScriptBreakingSample(sound, iSound, Vol);
	}

	return false;
}

void
cAudioManager::ProcessOneShotScriptObject(uint8 sound)
{
	uint8 Vol;

	static uint8 iSound = 0;

	if (LacksScriptOneShotSample(sound, iSound, Vol))
		return;


	if (!CanHearScriptObject(this, Vol))
		return;

	m_sQueueSample.m_nCounter = iSound++;
	m_sQueueSample.m_nLoopCount = 1;
	m_sQueueSample.m_bStatic = TRUE;
	SET_EMITTING_VOLUME(Vol);
	RESET_LOOP_OFFSETS
	m_sQueueSample.m_bReverb = TRUE;
	AddSampleToRequestedQueue();
}
