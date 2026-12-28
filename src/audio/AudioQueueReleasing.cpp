#include "common.h"
#include "harness.h"
#include "AudioManager.h"
#include "audio_enums.h"
#include "AudioScriptObject.h"
#include "MusicManager.h"
#include "Timer.h"
#include "DMAudio.h"
#include "sampman.h"
#include "Camera.h"
#include "World.h"
#include "Entity.h"
#include "AudioQueueHelpers.h"

#ifndef FIX_BUGS
static void
StartFadingOutByFrames(tSound &sample)
{
	if (sample.m_nVolumeChange == -1) {
		sample.m_nVolumeChange = sample.m_nVolume / sample.m_nFramesToPlay;
		if (sample.m_nVolumeChange <= 0)
			sample.m_nVolumeChange = 1;
	}
}
#endif

#ifdef FIX_BUGS
static bool
HasVolumeFadedOut(tSound &sample)
{
	if (sample.m_nLoopCount == 0) {
		StartFadingOut(sample);
		if (sample.m_nVolume <= sample.m_nVolumeChange * CTimer::GetTimeStepFix()) {
			sample.m_nFramesToPlay = 0;
			return true;
		}
		sample.m_nVolume -= sample.m_nVolumeChange * CTimer::GetTimeStepFix();
#ifdef EXTERNAL_3D_SOUND
		if (sample.m_nEmittingVolume <= sample.m_nEmittingVolumeChange * CTimer::GetTimeStepFix()) {
			sample.m_nFramesToPlay = 0;
			return true;
		}
		sample.m_nEmittingVolume -= sample.m_nEmittingVolumeChange * CTimer::GetTimeStepFix();
#endif
	}
	return false;
}
#endif

static bool
HasFadedOut(tSound &sample)
{
#ifdef FIX_BUGS
	// fixing emitting volume not being lowered and high fps bugs
	if (sample.m_nFramesToPlay <= 0)
		return true;
	if (HasVolumeFadedOut(sample))
		return true;
	sample.m_nFramesToPlay -= CTimer::GetTimeStepFix();
	if (sample.m_nFramesToPlay < 0)
		sample.m_nFramesToPlay = 0;
#else
	if (sample.m_nFramesToPlay == 0)
		return true;
	if (sample.m_nLoopCount == 0) {
		StartFadingOutByFrames(sample);
		if (sample.m_nVolume <= sample.m_nVolumeChange) {
			sample.m_nFramesToPlay = 0;
			return true;
		}
		sample.m_nVolume -= sample.m_nVolumeChange;
	}
	sample.m_nFramesToPlay--;
#endif
	return false;
}

static void
AddReleasingSound(cAudioManager *audio, uint8 queue, bool8 *toProcess, uint8 i)
{
	tSound &sample = audio->m_aRequestedQueue[queue][audio->m_aRequestedOrderList[queue][i]];
	if (sample.m_bIsPlayingFinished)
		return;

	toProcess[i] = FALSE;
	FindInActiveQueue(audio, sample, toProcess, i);
	if (toProcess[i])
		return;

#ifdef AUDIO_REFLECTIONS
	if (sample.m_nCounter <= 255 || sample.m_nReflectionDelay == 0) // check if not delayed reflection
#endif
	{
#ifdef ATTACH_RELEASING_SOUNDS_TO_ENTITIES
		FollowEntityWhileReleasing(audio, sample);
#endif
		if (HasFadedOut(sample))
			return;
		LowerReleasingPriority(audio, sample);
		sample.m_bStatic = FALSE;
	}
	memcpy(&audio->m_sQueueSample, &sample, sizeof(tSound));
	audio->AddSampleToRequestedQueue();
}

void
cAudioManager::AddReleasingSounds()
{
	// in case someone would want to increase it
#ifdef FIX_BUGS
	bool8 toProcess[NUM_CHANNELS_GENERIC];
#else
	bool8 toProcess[44];
#endif

	uint8 queue = m_nActiveQueue == 0 ? 1 : 0;

	for (uint8 i = 0; i < m_nRequestedCount[queue]; i++) {
		AddReleasingSound(this, queue, toProcess, i);
	}
}
