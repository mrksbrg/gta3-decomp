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
static bool
IsReflectionHeard(float reflectionDistance, float maxDistance)
{
	return reflectionDistance > 0.0f && reflectionDistance < 100.0f && reflectionDistance < maxDistance;
}

static void
LowerFrequency(cAudioManager *manager)
{
	int32 noise;

	noise = manager->RandomDisplacement(manager->m_sQueueSample.m_nFrequency >> 5);
	if (noise > 0)
		manager->m_sQueueSample.m_nFrequency -= noise;
	else
		manager->m_sQueueSample.m_nFrequency += noise;
}

static void
AddReflection(cAudioManager *manager, uint32 oldCounter, uint8 emittingVolume, uint32 i)
{
	manager->m_sQueueSample.m_nVolume = manager->ComputeVolume(emittingVolume, manager->m_sQueueSample.m_MaxDistance, manager->m_sQueueSample.m_fDistance);
	if (manager->m_sQueueSample.m_nVolume > emittingVolume >> 4) {
		manager->m_sQueueSample.m_nCounter = oldCounter + ((i + 1) << 8);
		if (manager->m_sQueueSample.m_nLoopCount > 0) {
			LowerFrequency(manager);
		}
		manager->m_sQueueSample.m_nPriority += 20;
		manager->m_sQueueSample.m_vecPos = manager->m_avecReflectionsPos[i];
		manager->AddSampleToRequestedQueue();
	}
}

void
cAudioManager::AddReflectionsToRequestedQueue()
{
	float reflectionDistance;
	uint32 oldCounter = m_sQueueSample.m_nCounter;
	uint8 emittingVolume = (m_sQueueSample.m_nVolume >> 1) + (m_sQueueSample.m_nVolume >> 3);

	for (uint32 i = 0; i < ARRAY_SIZE(m_afReflectionsDistances); i++) {
		reflectionDistance = m_afReflectionsDistances[i];
		if (IsReflectionHeard(reflectionDistance, m_sQueueSample.m_MaxDistance)) {
			m_sQueueSample.m_nReflectionDelay = (reflectionDistance * 500.0f / 1029.0f);
			if (m_sQueueSample.m_nReflectionDelay > 5) {
				m_sQueueSample.m_fDistance = m_afReflectionsDistances[i];
				SET_EMITTING_VOLUME(emittingVolume);
				AddReflection(this, oldCounter, emittingVolume, i);
			}
		}
	}
}

static void
UpdateReflectionAbove(cAudioManager *manager)
{
	CVector camPos;
	CColPoint colpoint;
	CEntity *ent;

	camPos = TheCamera.GetPosition();
	manager->m_avecReflectionsPos[4] = camPos;
	manager->m_avecReflectionsPos[4].z += 50.0f;
	if (CWorld::ProcessVerticalLine(camPos, manager->m_avecReflectionsPos[4].z, colpoint, ent, true, false, false, false, true, false, nil))
		manager->m_afReflectionsDistances[4] = colpoint.point.z - camPos.z;
	else
		manager->m_afReflectionsDistances[4] = 50.0f;
}

void
cAudioManager::UpdateReflections()
{
	CVector camPos;
	CColPoint colpoint;
	CEntity *ent;

	if (m_FrameCounter % 8 == 0) {
		camPos = TheCamera.GetPosition();
		m_avecReflectionsPos[0] = camPos;
		m_avecReflectionsPos[0].y += 50.0f;
		if (CWorld::ProcessLineOfSight(camPos, m_avecReflectionsPos[0], colpoint, ent, true, false, false, true, false, true, true))
			m_afReflectionsDistances[0] = Distance(camPos, colpoint.point);
		else
			m_afReflectionsDistances[0] = 50.0f;
	} else if ((m_FrameCounter + 1) % 8 == 0) {
		camPos = TheCamera.GetPosition();
		m_avecReflectionsPos[1] = camPos;
		m_avecReflectionsPos[1].y -= 50.0f;
		if (CWorld::ProcessLineOfSight(camPos, m_avecReflectionsPos[1], colpoint, ent, true, false, false, true, false, true, true))
			m_afReflectionsDistances[1] = Distance(camPos, colpoint.point);
		else
			m_afReflectionsDistances[1] = 50.0f;
	} else if ((m_FrameCounter + 2) % 8 == 0) {
		camPos = TheCamera.GetPosition();
		m_avecReflectionsPos[2] = camPos;
		m_avecReflectionsPos[2].x -= 50.0f;
		if (CWorld::ProcessLineOfSight(camPos, m_avecReflectionsPos[2], colpoint, ent, true, false, false, true, false, true, true))
			m_afReflectionsDistances[2] = Distance(camPos, colpoint.point);
		else
			m_afReflectionsDistances[2] = 50.0f;
	} else if ((m_FrameCounter + 3) % 8 == 0) {
		camPos = TheCamera.GetPosition();
		m_avecReflectionsPos[3] = camPos;
		m_avecReflectionsPos[3].x += 50.0f;
		if (CWorld::ProcessLineOfSight(camPos, m_avecReflectionsPos[3], colpoint, ent, true, false, false, true, false, true, true))
			m_afReflectionsDistances[3] = Distance(camPos, colpoint.point);
		else
			m_afReflectionsDistances[3] = 50.0f;
	} else if ((m_FrameCounter + 4) % 8 == 0) {
		UpdateReflectionAbove(this);
	}
}
#endif // AUDIO_REFLECTIONS
