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

#if GTA_VERSION < GTA3_PC_10
static void
SetLengthOfStaticSample(cAudioManager *audio)
{
	if (audio->m_sQueueSample.m_bStatic) {
		if (audio->m_sQueueSample.m_nLoopCount > 0)
			audio->m_sQueueSample.unk = audio->m_nTimeSpent * SampleManager.GetSampleLength(audio->m_sQueueSample.m_nSampleIndex) / audio->m_sQueueSample.m_nFrequency;
		else
			audio->m_sQueueSample.unk = -3;
	}
}
#endif

static void
RequestQueueSample(cAudioManager *audio)
{
	uint32 finalPriority;
	uint8 sampleIndex;
#ifdef AUDIO_REFLECTIONS
	bool8 bReflections;
#endif

	if (audio->m_sQueueSample.m_nSampleIndex < TOTAL_AUDIO_SAMPLES) {
		finalPriority = audio->m_sQueueSample.m_nPriority * (MAX_VOLUME - audio->m_sQueueSample.m_nVolume);
		sampleIndex = audio->m_nRequestedCount[audio->m_nActiveQueue];
		if (sampleIndex >= audio->m_nActiveSamples) {
			sampleIndex = audio->m_aRequestedOrderList[audio->m_nActiveQueue][audio->m_nActiveSamples - 1];
			if (audio->m_aRequestedQueue[audio->m_nActiveQueue][sampleIndex].m_nFinalPriority <= finalPriority)
				return;
		} else
			audio->m_nRequestedCount[audio->m_nActiveQueue]++;
#if GTA_VERSION < GTA3_PC_10
		SetLengthOfStaticSample(audio);
#endif
		audio->m_sQueueSample.m_nFinalPriority = finalPriority;
		audio->m_sQueueSample.m_bIsPlayingFinished = FALSE;
#ifdef AUDIO_REFLECTIONS
		bReflections = TakeReflectionRequest(audio);
#endif

		audio->m_aRequestedQueue[audio->m_nActiveQueue][sampleIndex] = audio->m_sQueueSample;

		audio->AddDetailsToRequestedOrderList(sampleIndex);
#ifdef AUDIO_REFLECTIONS
		if (bReflections)
			audio->AddReflectionsToRequestedQueue();
#endif
	}
}

void
cAudioManager::AddSampleToRequestedQueue()
{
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
	RequestQueueSample(this);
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

void
cAudioManager::ClearRequestedQueue()
{
	for (uint8 i = 0; i < m_nActiveSamples; i++)
		m_aRequestedOrderList[m_nActiveQueue][i] = m_nActiveSamples;
	m_nRequestedCount[m_nActiveQueue] = 0;
}
