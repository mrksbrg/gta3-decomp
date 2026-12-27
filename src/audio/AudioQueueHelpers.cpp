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

#ifdef ATTACH_RELEASING_SOUNDS_TO_ENTITIES
#endif

