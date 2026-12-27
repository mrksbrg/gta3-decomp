#include "common.h"

#include "AudioManager.h"
#include "audio_enums.h"
#include "Automobile.h"
#include "DMAudio.h"
#include "ModelIndices.h"
#include "Ped.h"
#include "Physical.h"
#include "PlayerPed.h"
#include "SurfaceTable.h"
#include "Vehicle.h"
#include "World.h"
#include "sampman.h"
#include "AudioLogicPedOneShot.h"

bool8
SetReflectionsOrStereo(cAudioManager *audio, bool8 stereo)
{
#ifdef AUDIO_REFLECTIONS
	if (audio->m_bDynamicAcousticModelingStatus)
		audio->m_sQueueSample.m_bReflections = TRUE;
	else
#endif
		stereo = TRUE;

	return stereo;
}

void
AdjustFootstepToMoveState(cAudioManager *audio, int32 moveState, uint8 &Vol)
{
	switch (moveState) {
	case PEDMOVE_WALK:
		Vol >>= 2;
		audio->m_sQueueSample.m_nFrequency = 9 * audio->m_sQueueSample.m_nFrequency / 10;
		break;
	case PEDMOVE_RUN:
		Vol >>= 1;
		audio->m_sQueueSample.m_nFrequency = 11 * audio->m_sQueueSample.m_nFrequency / 10;
		break;
	case PEDMOVE_SPRINT:
		audio->m_sQueueSample.m_nFrequency = 12 * audio->m_sQueueSample.m_nFrequency / 10;
		break;
	default:
		break;
	}
}

static void
PanStereoSoundIfNear(cAudioManager *audio, bool8 &stereo)
{
	if (audio->m_sQueueSample.m_fDistance < 0.2f * audio->m_sQueueSample.m_MaxDistance) {
		audio->m_sQueueSample.m_bIs2D = TRUE;
		audio->m_sQueueSample.m_nPan = 0;
	} else
		stereo = FALSE;
}

void
HalveVolumeUnlessPlayer(cAudioManager *audio, uint8 &Vol)
{
	if (FindPlayerPed() != audio->m_asAudioEntities[audio->m_sQueueSample.m_nEntityIndex].m_pEntity)
		Vol >>= 1;
}

void
RestartCounterIfNarrow(bool8 narrowSoundRange, uint8 &iSound)
{
	if (narrowSoundRange && iSound > 60)
		iSound = 21;
}

void
SetSampleOfFall(cAudioManager *audio, CPed *ped, int16 sound)
{
	if (ped->m_nSurfaceTouched == SURFACE_WATER)
		audio->m_sQueueSample.m_nSampleIndex = (audio->m_anRandomTable[3] % 4) + SFX_FOOTSTEP_WATER_1;
	else if (sound == SOUND_FALL_LAND)
		audio->m_sQueueSample.m_nSampleIndex = SFX_BODY_LAND;
	else
		audio->m_sQueueSample.m_nSampleIndex = SFX_BODY_LAND_AND_FALL;
}

static void
TakeNextCounter(cAudioManager *audio, uint8 &iSound)
{
	audio->m_sQueueSample.m_nCounter = iSound++;
	if (iSound > 60)
		iSound = 21;
}

void
QueueOtherStereoSide(cAudioManager *audio, CWeapon *weapon, int16 event, uint8 &iSound)
{
	audio->m_sQueueSample.m_nPan = 127;
	audio->m_sQueueSample.m_nSampleIndex++;
	if (event == SOUND_WEAPON_SHOT_FIRED &&
	    weapon->m_eWeaponType == WEAPONTYPE_FLAMETHROWER)
		audio->m_sQueueSample.m_nCounter++;
	else {
		TakeNextCounter(audio, iSound);
	}
	audio->AddSampleToRequestedQueue();
}

void
QueueFirstSide(cAudioManager *audio, bool8 &stereo)
{
	if (stereo) {
		PanStereoSoundIfNear(audio, stereo);
	}
	audio->m_sQueueSample.m_bReverb = TRUE;
	audio->AddSampleToRequestedQueue();
}

void
SetSampleOfFlamethrower(cAudioManager *audio, uint8 &Vol, float &maxDist)
{
	audio->m_sQueueSample.m_nSampleIndex = SFX_FLAMETHROWER_LEFT;
	audio->m_sQueueSample.m_nBankIndex = SFX_BANK_0;
	audio->m_sQueueSample.m_nCounter = 9;
	Vol = PED_ONE_SHOT_WEAPON_FLAMETHROWER_VOLUME;
	audio->m_sQueueSample.m_nFrequency = (10 * audio->m_sQueueSample.m_nEntityIndex % 2048) + SampleManager.GetSampleBaseFrequency(SFX_FLAMETHROWER_LEFT);
	audio->m_sQueueSample.m_nPriority = 3;
	audio->m_sQueueSample.m_fSpeedMultiplier = 4.0f;
	audio->m_sQueueSample.m_MaxDistance = PED_ONE_SHOT_WEAPON_FLAMETHROWER_MAX_DIST;
	maxDist = SQR(PED_ONE_SHOT_WEAPON_FLAMETHROWER_MAX_DIST);
}
