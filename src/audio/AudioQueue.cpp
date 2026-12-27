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

void
cAudioManager::AddDetailsToRequestedOrderList(uint8 sample)
{
	uint32 i = 0;
	if (sample != 0) {
		for (; i < sample; i++) {
			if (m_aRequestedQueue[m_nActiveQueue][m_aRequestedOrderList[m_nActiveQueue][i]].m_nFinalPriority >
			    m_aRequestedQueue[m_nActiveQueue][sample].m_nFinalPriority)
				break;
		}
		if (i < sample)
			memmove(&m_aRequestedOrderList[m_nActiveQueue][i + 1], &m_aRequestedOrderList[m_nActiveQueue][i], m_nActiveSamples - i - 1);
	}
	m_aRequestedOrderList[m_nActiveQueue][i] = sample;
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
		tSound &sample = m_aRequestedQueue[queue][m_aRequestedOrderList[queue][i]];
		if (sample.m_bIsPlayingFinished)
			continue;

		toProcess[i] = FALSE;
		FindInActiveQueue(this, sample, toProcess, i);
		if (toProcess[i])
			continue;

#ifdef AUDIO_REFLECTIONS
		if (sample.m_nCounter <= 255 || sample.m_nReflectionDelay == 0) // check if not delayed reflection
#endif
		{
#ifdef ATTACH_RELEASING_SOUNDS_TO_ENTITIES
			FollowEntityWhileReleasing(this, sample);
#endif
#ifdef FIX_BUGS
			// fixing emitting volume not being lowered and high fps bugs
			if (sample.m_nFramesToPlay <= 0)
				continue;
			if (sample.m_nLoopCount == 0) {
				StartFadingOut(sample);
				if (sample.m_nVolume <= sample.m_nVolumeChange * CTimer::GetTimeStepFix()) {
					sample.m_nFramesToPlay = 0;
					continue;
				}
				sample.m_nVolume -= sample.m_nVolumeChange * CTimer::GetTimeStepFix();
#ifdef EXTERNAL_3D_SOUND
				if (sample.m_nEmittingVolume <= sample.m_nEmittingVolumeChange * CTimer::GetTimeStepFix()) {
					sample.m_nFramesToPlay = 0;
					continue;
				}
				sample.m_nEmittingVolume -= sample.m_nEmittingVolumeChange * CTimer::GetTimeStepFix();
#endif
			}
			sample.m_nFramesToPlay -= CTimer::GetTimeStepFix();
			if (sample.m_nFramesToPlay < 0)
				sample.m_nFramesToPlay = 0;
#else
			if (sample.m_nFramesToPlay == 0)
				continue;
			if (sample.m_nLoopCount == 0) {
				if (sample.m_nVolumeChange == -1) {
					sample.m_nVolumeChange = sample.m_nVolume / sample.m_nFramesToPlay;
					if (sample.m_nVolumeChange <= 0)
						sample.m_nVolumeChange = 1;
				}
				if (sample.m_nVolume <= sample.m_nVolumeChange) {
					sample.m_nFramesToPlay = 0;
					continue;
				}
				sample.m_nVolume -= sample.m_nVolumeChange;
			}
			sample.m_nFramesToPlay--;
#endif
			LowerReleasingPriority(this, sample);
			sample.m_bStatic = FALSE;
		}
		memcpy(&m_sQueueSample, &sample, sizeof(tSound));
		AddSampleToRequestedQueue();
	}
}

void
cAudioManager::ClearRequestedQueue()
{
	for (uint8 i = 0; i < m_nActiveSamples; i++)
		m_aRequestedOrderList[m_nActiveQueue][i] = m_nActiveSamples;
	m_nRequestedCount[m_nActiveQueue] = 0;
}
