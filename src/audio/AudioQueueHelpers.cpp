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

#ifdef AUDIO_REFLECTIONS
bool8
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

void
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
UpdateVolumeOfPedComment(cAudioManager *manager, tSound &sample)
{
	uint8 vol;
	if (CWorld::GetIsLineOfSightClear(TheCamera.GetPosition(), sample.m_vecPos, true, false, false, false, false, false))
		vol = PED_COMMENT_VOLUME;
	else
		vol = PED_COMMENT_VOLUME_BEHIND_WALL;
#ifdef EXTERNAL_3D_SOUND
	sample.m_nEmittingVolume = vol;
#endif
	sample.m_nVolume = manager->ComputeVolume(vol, sample.m_MaxDistance, sample.m_fDistance);
}

void
FollowEntityWhileReleasing(cAudioManager *manager, tSound &sample)
{
	if (sample.m_nCounter <= 255 && !sample.m_bIs2D) { // check if not reflection and is a 3D sound
		CEntity* entity = (CEntity*)manager->GetEntityPointer(sample.m_nEntityIndex);
		if (entity && manager->m_asAudioEntities[sample.m_nEntityIndex].m_nType == AUDIOTYPE_PHYSICAL) {
			sample.m_vecPos = entity->GetPosition();
			float oldDistance = sample.m_fDistance;
			sample.m_fDistance = Sqrt(manager->GetDistanceSquared(sample.m_vecPos));
			if (sample.m_nSampleIndex >= SAMPLEBANK_PED_START && sample.m_nSampleIndex <= SAMPLEBANK_PED_END) { // check if it's ped comment
				UpdateVolumeOfPedComment(manager, sample);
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
void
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
