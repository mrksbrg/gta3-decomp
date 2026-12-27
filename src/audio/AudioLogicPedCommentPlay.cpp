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


static bool
IsAmmunationSample(uint32 sampleIndex)
{
	return sampleIndex >= SFX_AMMU_D && sampleIndex <= SFX_AMMU_F;
}

static void
SetReverbOfPedComment(uint32 sampleIndex)
{
	if (IsAmmunationSample(sampleIndex)) {
		AudioManager.m_sQueueSample.m_bReverb = FALSE;
#ifdef AUDIO_REFLECTIONS
		AudioManager.m_sQueueSample.m_bReflections = FALSE;
#endif
#ifdef FIX_BUGS
	}
	else if (sampleIndex >= SFX_POLICE_HELI_1 && sampleIndex <= SFX_POLICE_HELI_29) {
		AudioManager.m_sQueueSample.m_bReverb = TRUE;
#ifdef AUDIO_REFLECTIONS
		AudioManager.m_sQueueSample.m_bReflections = FALSE;
#endif // AUDIO_REFLECTIONS
#endif // FIX_BUGS
	}
	else {
		AudioManager.m_sQueueSample.m_bReverb = TRUE;
#ifdef AUDIO_REFLECTIONS
		AudioManager.m_sQueueSample.m_bReflections = TRUE;
#endif
	}
}

static void
SetMaxDistanceOfPedComment(uint32 sampleIndex)
{
	switch (sampleIndex) {
	case SFX_POLICE_HELI_1:
	case SFX_POLICE_HELI_2:
	case SFX_POLICE_HELI_3:
#ifdef FIX_BUGS
	case SFX_POLICE_HELI_4:
	case SFX_POLICE_HELI_5:
	case SFX_POLICE_HELI_6:
	case SFX_POLICE_HELI_7:
	case SFX_POLICE_HELI_8:
	case SFX_POLICE_HELI_9:
	case SFX_POLICE_HELI_10:
	case SFX_POLICE_HELI_11:
	case SFX_POLICE_HELI_12:
	case SFX_POLICE_HELI_13:
	case SFX_POLICE_HELI_14:
	case SFX_POLICE_HELI_15:
	case SFX_POLICE_HELI_16:
	case SFX_POLICE_HELI_17:
	case SFX_POLICE_HELI_18:
	case SFX_POLICE_HELI_19:
	case SFX_POLICE_HELI_20:
	case SFX_POLICE_HELI_21:
	case SFX_POLICE_HELI_22:
	case SFX_POLICE_HELI_23:
	case SFX_POLICE_HELI_24:
	case SFX_POLICE_HELI_25:
	case SFX_POLICE_HELI_26:
	case SFX_POLICE_HELI_27:
	case SFX_POLICE_HELI_28:
	case SFX_POLICE_HELI_29:
#endif
		AudioManager.m_sQueueSample.m_MaxDistance = PED_COMMENT_POLICE_HELI_MAX_DIST;
		break;
	default:
		AudioManager.m_sQueueSample.m_MaxDistance = PED_COMMENT_MAX_DIST;
		break;
	}
}

void
cPedComments::Process()
{
	uint32 sampleIndex;
	uint8 queue;

	if (AudioManager.m_bIsPaused) return;

	if (m_nPedCommentCount[m_nActiveQueue]) {
		sampleIndex = m_aPedCommentQueue[m_nActiveQueue][m_aPedCommentOrderList[m_nActiveQueue][0]].m_nSampleIndex;
		switch (SampleManager.IsPedCommentLoaded(sampleIndex))
		{
		case LOADING_STATUS_NOT_LOADED:
			SampleManager.LoadPedComment(sampleIndex);
#ifdef GTA_PS2 // on PC ped comment is loaded at once
			break;
#endif
		case LOADING_STATUS_LOADED:
			AudioManager.m_sQueueSample.m_nEntityIndex = m_aPedCommentQueue[m_nActiveQueue][m_aPedCommentOrderList[m_nActiveQueue][0]].m_nEntityIndex;
			AudioManager.m_sQueueSample.m_nCounter = 0;
			AudioManager.m_sQueueSample.m_nSampleIndex = sampleIndex;
			AudioManager.m_sQueueSample.m_nBankIndex = SFX_BANK_PED_COMMENTS;
			AudioManager.m_sQueueSample.m_nPriority = 3;
			AudioManager.m_sQueueSample.m_nVolume = m_aPedCommentQueue[m_nActiveQueue][m_aPedCommentOrderList[m_nActiveQueue][0]].m_nVolume;
			AudioManager.m_sQueueSample.m_fDistance = m_aPedCommentQueue[m_nActiveQueue][m_aPedCommentOrderList[m_nActiveQueue][0]].m_fDistance;
			AudioManager.m_sQueueSample.m_nLoopCount = 1;
#ifndef GTA_PS2
			AudioManager.m_sQueueSample.m_nLoopStart = 0;
			AudioManager.m_sQueueSample.m_nLoopEnd = -1;
#endif // !GTA_PS2
#ifdef EXTERNAL_3D_SOUND
	#ifdef FIX_BUGS
			AudioManager.m_sQueueSample.m_nEmittingVolume = m_aPedCommentQueue[m_nActiveQueue][m_aPedCommentOrderList[m_nActiveQueue][0]].m_nEmittingVolume;
	#else
			AudioManager.m_sQueueSample.m_nEmittingVolume = MAX_VOLUME;
	#endif // FIX_BUGS
#endif // EXTERNAL_3D_SOUND
#ifdef ATTACH_RELEASING_SOUNDS_TO_ENTITIES
			// let's disable doppler because if sounds funny as the sound moves
			// originally position of ped comment doesn't change so this has no effect anyway
			AudioManager.m_sQueueSample.m_fSpeedMultiplier = 0.0f;
#else
			AudioManager.m_sQueueSample.m_fSpeedMultiplier = 3.0f;
#endif
			SetMaxDistanceOfPedComment(sampleIndex);
			AudioManager.m_sQueueSample.m_bStatic = TRUE;
			AudioManager.m_sQueueSample.m_vecPos = m_aPedCommentQueue[m_nActiveQueue][m_aPedCommentOrderList[m_nActiveQueue][0]].m_vecPos;

			SetReverbOfPedComment(sampleIndex);

			AudioManager.m_sQueueSample.m_bIs2D = FALSE;
			AudioManager.m_sQueueSample.m_nFrequency =
				SampleManager.GetSampleBaseFrequency(AudioManager.m_sQueueSample.m_nSampleIndex) + AudioManager.RandomDisplacement(750);
#ifndef USE_TIME_SCALE_FOR_AUDIO
			if (CTimer::GetIsSlowMotionActive())
				AudioManager.m_sQueueSample.m_nFrequency >>= 1;
#endif
			m_aPedCommentQueue[m_nActiveQueue][m_aPedCommentOrderList[m_nActiveQueue][0]].m_nLoadingTimeout = -1;
			AudioManager.AddSampleToRequestedQueue();
			break;
		case LOADING_STATUS_LOADING: break;
		default: break;
		}
	}

	// Switch queue
	SwitchCommentQueue(this, queue);
	KeepWaitingComments(this, queue);

	// clear queue
	ClearCommentQueue(this, queue);
}
