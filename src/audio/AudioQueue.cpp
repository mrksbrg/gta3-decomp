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

#ifdef AUDIO_REFLECTIONS
static bool8
TakeReflectionRequest(cAudioManager *manager)
{
	bool8 bReflections;
	if (manager->m_sQueueSample.m_bIs2D) {
		manager->m_sQueueSample.m_bReflections = FALSE;
		manager->m_sQueueSample.m_nReflectionDelay = 0;
	}
	if (manager->m_bDynamicAcousticModelingStatus && manager->m_sQueueSample.m_nLoopCount > 0) {
		bReflections = manager->m_sQueueSample.m_bReflections;
	} else {
		bReflections = FALSE;
		manager->m_sQueueSample.m_nReflectionDelay = 0;
	}
	manager->m_sQueueSample.m_bReflections = FALSE;

	if (!manager->m_bDynamicAcousticModelingStatus)
		manager->m_sQueueSample.m_bReverb = FALSE;
	return bReflections;
}
#endif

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

static void
FindInActiveQueue(cAudioManager *manager, tSound &sample, bool8 *toProcess, uint8 i)
{
	for (uint8 j = 0; j < manager->m_nRequestedCount[manager->m_nActiveQueue]; j++) {
		if (sample.m_nEntityIndex == manager->m_aRequestedQueue[manager->m_nActiveQueue][manager->m_aRequestedOrderList[manager->m_nActiveQueue][j]].m_nEntityIndex &&
		    sample.m_nCounter == manager->m_aRequestedQueue[manager->m_nActiveQueue][manager->m_aRequestedOrderList[manager->m_nActiveQueue][j]].m_nCounter) {
			toProcess[i] = TRUE;
			break;
		}
	}
}

static void
LowerReleasingPriority(cAudioManager *manager, tSound &sample)
{
	if (manager->m_bReduceReleasingPriority) {
		if (sample.m_nPriority < 20)
			sample.m_nPriority++;
	}
}

#ifdef ATTACH_RELEASING_SOUNDS_TO_ENTITIES
static void
ChangeVolumeWithDistance(tSound &sample, float oldDistance)
{
	// calculate new volume with changed distance
	float volumeDiff = sq((sample.m_MaxDistance - sample.m_fDistance) / (sample.m_MaxDistance - oldDistance));
	if (volumeDiff > 0.0f) {
		uint8 newVolume = volumeDiff * sample.m_nVolume;
		if (sample.m_nVolumeChange > 0)
			sample.m_nVolumeChange = volumeDiff * sample.m_nVolumeChange;
#if defined(FIX_BUGS) && defined(EXTERNAL_3D_SOUND)
		if (sample.m_nEmittingVolumeChange > 0)
			sample.m_nEmittingVolumeChange = volumeDiff * sample.m_nEmittingVolumeChange;
#endif
		sample.m_nVolume = Min(MAX_VOLUME, newVolume);
	}
}
#endif

#ifdef ATTACH_RELEASING_SOUNDS_TO_ENTITIES
static void
FollowEntityWhileReleasing(cAudioManager *manager, tSound &sample)
{
	if (sample.m_nCounter <= 255 && !sample.m_bIs2D) { // check if not reflection and is a 3D sound
		CEntity* entity = (CEntity*)manager->GetEntityPointer(sample.m_nEntityIndex);
		if (entity && manager->m_asAudioEntities[sample.m_nEntityIndex].m_nType == AUDIOTYPE_PHYSICAL) {
			sample.m_vecPos = entity->GetPosition();
			float oldDistance = sample.m_fDistance;
			sample.m_fDistance = Sqrt(manager->GetDistanceSquared(sample.m_vecPos));
			if (sample.m_nSampleIndex >= SAMPLEBANK_PED_START && sample.m_nSampleIndex <= SAMPLEBANK_PED_END) { // check if it's ped comment
				uint8 vol;
				if (CWorld::GetIsLineOfSightClear(TheCamera.GetPosition(), sample.m_vecPos, true, false, false, false, false, false))
					vol = PED_COMMENT_VOLUME;
				else
					vol = PED_COMMENT_VOLUME_BEHIND_WALL;
#ifdef EXTERNAL_3D_SOUND
				sample.m_nEmittingVolume = vol;
#endif
				sample.m_nVolume = manager->ComputeVolume(vol, sample.m_MaxDistance, sample.m_fDistance);
			} else {
				ChangeVolumeWithDistance(sample, oldDistance);
			}
			if (sample.m_nVolume == 0)
				sample.m_nFramesToPlay = 0;
		}
	}
}
#endif

#ifdef FIX_BUGS
static void
StartFadingOut(tSound &sample)
{
	if (sample.m_nVolumeChange == -1) {
		sample.m_nVolumeChange = sample.m_nVolume / sample.m_nFramesToPlay;
		if (sample.m_nVolumeChange <= 0)
			sample.m_nVolumeChange = 1;
#ifdef EXTERNAL_3D_SOUND
		sample.m_nEmittingVolumeChange = sample.m_nEmittingVolume / sample.m_nFramesToPlay;
		if (sample.m_nEmittingVolumeChange <= 0)
			sample.m_nEmittingVolumeChange = 1;
#endif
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
