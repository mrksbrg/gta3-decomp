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
cAudioManager::AddSampleToRequestedQueue()
{
	uint32 finalPriority;
	uint8 sampleIndex;
#ifdef AUDIO_REFLECTIONS
	bool8 bReflections;
#endif

#ifdef REPLAY_HARNESS
	if (CHarness::IsActive()) {
		// the request as the audio logic made it, field by field (no struct padding)
		uint8 buf[96];
		uint8 *p = buf;
#define HARNESS_PUT(v) do { memcpy(p, &(v), sizeof(v)); p += sizeof(v); } while(0)
		HARNESS_PUT(m_sQueueSample.m_nEntityIndex);
		HARNESS_PUT(m_sQueueSample.m_nCounter);
		HARNESS_PUT(m_sQueueSample.m_nSampleIndex);
		HARNESS_PUT(m_sQueueSample.m_nBankIndex);
		HARNESS_PUT(m_sQueueSample.m_bIs2D);
		HARNESS_PUT(m_sQueueSample.m_nPriority);
		HARNESS_PUT(m_sQueueSample.m_nFrequency);
		HARNESS_PUT(m_sQueueSample.m_nVolume);
		HARNESS_PUT(m_sQueueSample.m_fDistance);
		HARNESS_PUT(m_sQueueSample.m_nLoopCount);
#ifndef GTA_PS2
		HARNESS_PUT(m_sQueueSample.m_nLoopStart);
		HARNESS_PUT(m_sQueueSample.m_nLoopEnd);
#endif
#ifdef EXTERNAL_3D_SOUND
		HARNESS_PUT(m_sQueueSample.m_nEmittingVolume);
#endif
		HARNESS_PUT(m_sQueueSample.m_fSpeedMultiplier);
		HARNESS_PUT(m_sQueueSample.m_MaxDistance);
		HARNESS_PUT(m_sQueueSample.m_bStatic);
		HARNESS_PUT(m_sQueueSample.m_vecPos.x);
		HARNESS_PUT(m_sQueueSample.m_vecPos.y);
		HARNESS_PUT(m_sQueueSample.m_vecPos.z);
		HARNESS_PUT(m_sQueueSample.m_bReverb);
#undef HARNESS_PUT
		CHarness::AddAudioRequest(buf, p - buf);
	}
#endif
	if (m_sQueueSample.m_nSampleIndex < TOTAL_AUDIO_SAMPLES) {
		finalPriority = m_sQueueSample.m_nPriority * (MAX_VOLUME - m_sQueueSample.m_nVolume);
		sampleIndex = m_nRequestedCount[m_nActiveQueue];
		if (sampleIndex >= m_nActiveSamples) {
			sampleIndex = m_aRequestedOrderList[m_nActiveQueue][m_nActiveSamples - 1];
			if (m_aRequestedQueue[m_nActiveQueue][sampleIndex].m_nFinalPriority <= finalPriority)
				return;
		} else
			m_nRequestedCount[m_nActiveQueue]++;
#if GTA_VERSION < GTA3_PC_10
		if (m_sQueueSample.m_bStatic) {
			if (m_sQueueSample.m_nLoopCount > 0)
				m_sQueueSample.unk = m_nTimeSpent * SampleManager.GetSampleLength(m_sQueueSample.m_nSampleIndex) / m_sQueueSample.m_nFrequency;
			else
				m_sQueueSample.unk = -3;
		}
#endif
		m_sQueueSample.m_nFinalPriority = finalPriority;
		m_sQueueSample.m_bIsPlayingFinished = FALSE;
#ifdef AUDIO_REFLECTIONS
		bReflections = TakeReflectionRequest(this);
#endif

		m_aRequestedQueue[m_nActiveQueue][sampleIndex] = m_sQueueSample;

		AddDetailsToRequestedOrderList(sampleIndex);
#ifdef AUDIO_REFLECTIONS
		if (bReflections)
			AddReflectionsToRequestedQueue();
#endif
	}
}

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
				StartFadingOutByFrames(sample);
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
