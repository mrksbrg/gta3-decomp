#include "common.h"

#include "AudioManager.h"
#include "audio_enums.h"

#include "Camera.h"
#include "DMAudio.h"
#include "ModelIndices.h"
#include "Ped.h"
#include "World.h"
#include "sampman.h"
#include "PedCommentQueue.h"
#include "PedCommentDistances.h"

extern uint32 gNextCryTime;

static uint8
FindPedCommentVolume(cAudioManager *audio, uint16 sound)
{
	uint8 Vol;

	switch (sound) {
	case SOUND_AMMUNATION_WELCOME_1:
	case SOUND_AMMUNATION_WELCOME_2:
	case SOUND_AMMUNATION_WELCOME_3:
		Vol = PED_COMMENT_VOLUME;
		break;
	default:
		if (CWorld::GetIsLineOfSightClear(TheCamera.GetPosition(), audio->m_sQueueSample.m_vecPos, { true, false, false, false, false, false, false }))
			Vol = PED_COMMENT_VOLUME;
		else
			Vol = PED_COMMENT_VOLUME_BEHIND_WALL;
		break;
	}

	return Vol;
}

static void
QueuePedComment(cAudioManager *audio, uint16 sound, float maxDist, tPedComment &pedComment)
{
	uint8 Vol;

	Vol = FindPedCommentVolume(audio, sound);
	audio->m_sQueueSample.m_nVolume = audio->ComputeVolume(Vol, maxDist, audio->m_sQueueSample.m_fDistance);
	pedComment.m_nLoadingTimeout = 10;
	if (audio->m_sQueueSample.m_nVolume > 0) {
		pedComment.m_nEntityIndex = audio->m_sQueueSample.m_nEntityIndex;
		pedComment.m_vecPos = audio->m_sQueueSample.m_vecPos;
		pedComment.m_fDistance = audio->m_sQueueSample.m_fDistance;
		pedComment.m_nVolume = audio->m_sQueueSample.m_nVolume;
#if defined(EXTERNAL_3D_SOUND) && defined(FIX_BUGS)
		pedComment.m_nEmittingVolume = Vol;
#endif
		audio->m_sPedComments.Add(&pedComment);
	}
}

static bool
HasNothingToSay(cAudioManager *audio, CPed *ped, uint16 sound, tPedComment &pedComment)
{
	switch (sound) {
	case SOUND_AMMUNATION_WELCOME_1:
		pedComment.m_nSampleIndex = SFX_AMMU_D;
		break;
	case SOUND_AMMUNATION_WELCOME_2:
		pedComment.m_nSampleIndex = SFX_AMMU_E;
		break;
	case SOUND_AMMUNATION_WELCOME_3:
		pedComment.m_nSampleIndex = SFX_AMMU_F;
		break;
	default:
		pedComment.m_nSampleIndex = audio->GetPedCommentSfx(ped, sound);
		if (pedComment.m_nSampleIndex == NO_SAMPLE)
			return true;
		break;
	}
	return false;
}

static bool
SetupCommentOfInjured(cAudioManager *audio, uint16 sound, float &maxDist, tPedComment &pedComment)
{
	switch (sound) {
	case SOUND_PED_BODYCAST_HIT:
		if (CTimer::GetTimeInMilliseconds() <= gNextCryTime)
			return false;
		maxDist = PED_COMMENT_MAX_DIST;
		gNextCryTime = CTimer::GetTimeInMilliseconds() + 500;
		pedComment.m_nSampleIndex = audio->m_anRandomTable[audio->m_sQueueSample.m_nEntityIndex % 4] % 4 + SFX_PLASTER_BLOKE_1;
		break;
	case SOUND_INJURED_PED_MALE_OUCH:
	case SOUND_INJURED_PED_MALE_PRISON:
		maxDist = PED_COMMENT_MAX_DIST;
		pedComment.m_nSampleIndex = audio->m_anRandomTable[audio->m_sQueueSample.m_nEntityIndex % 4] % 15 + SFX_GENERIC_MALE_GRUNT_1;
		break;
	case SOUND_INJURED_PED_FEMALE:
		maxDist = PED_COMMENT_MAX_DIST;
		pedComment.m_nSampleIndex = audio->m_anRandomTable[audio->m_sQueueSample.m_nEntityIndex % 4] % 11 + SFX_GENERIC_FEMALE_GRUNT_1;
		break;
	default:
		return false;
	}
	return true;
}

static bool
SetupCommentOfNobody(cAudioManager *audio, uint16 sound, float &maxDist, tPedComment &pedComment)
{
	switch (sound) {
#ifdef GTA_PS2
	case SOUND_PAGER:
		maxDist = PED_COMMENT_MAX_DIST;
		pedComment.m_nSampleIndex = SFX_PAGER;
		break;
#endif
	case SOUND_PED_HELI_PLAYER_FOUND:
		maxDist = PED_COMMENT_POLICE_HELI_MAX_DIST;
		pedComment.m_nSampleIndex = audio->m_anRandomTable[audio->m_sQueueSample.m_nEntityIndex % 4] % 29 + SFX_POLICE_HELI_1;
		break;
	default:
		return SetupCommentOfInjured(audio, sound, maxDist, pedComment);
	}
	return true;
}

void
cAudioManager::SetupPedComments(cPedParams &params, uint16 sound)
{
	CPed *ped = params.m_pPed;
	float maxDist;
	tPedComment pedComment;

	if (ped != nil) {
		if (HasNothingToSay(this, ped, sound, pedComment))
			return;

		maxDist = PED_COMMENT_MAX_DIST;
	} else if (!SetupCommentOfNobody(this, sound, maxDist, pedComment)) {
		return;
	}

	if (!(params.m_fDistance < SQR(maxDist)))
		return;

	CalculateDistance(params.m_bDistanceCalculated, params.m_fDistance);
	if (sound != SOUND_PAGER) {
		QueuePedComment(this, sound, maxDist, pedComment);
	}
#ifdef GTA_PS2
	else {
		m_sQueueSample.m_nVolume = MAX_VOLUME;
		pedComment.m_nLoadingTimeout = 40;
	}
#endif
}
