#include "common.h"

#include "DMAudio.h"
#include "Entity.h"
#include "AudioCollision.h"
#include "AudioManager.h"
#include "AudioSamples.h"
#include "SurfaceTable.h"
#include "sampman.h"

static bool
IsTooWeakToHear(float collisionPower, float velocity)
{
	return velocity < 0.0016f && collisionPower < 0.01f;
}

static bool
CannotReportCollisions(cAudioManager *manager)
{
	return !manager->m_bIsInitialised || manager->m_nCollisionEntity < 0 || manager->m_bIsPaused;
}

static bool
IsNotWorthReporting(cAudioManager *manager, float collisionPower, float velocity)
{
	return CannotReportCollisions(manager) ||
		IsTooWeakToHear(collisionPower, velocity);
}

void
cAudioManager::ReportCollision(CEntity *entity1, CEntity *entity2, uint8 surface1, uint8 surface2, float collisionPower,
                               float velocity)
{
	float distSquared;
	CVector v1;
	CVector v2;

	if(IsNotWorthReporting(this, collisionPower, velocity))
		return;

	if(entity1->IsBuilding()) {
		v1 = v2 = entity2->GetPosition();
	} else if(entity2->IsBuilding()) {
		v1 = v2 = entity1->GetPosition();
	} else {
		v1 = entity1->GetPosition();
		v2 = entity2->GetPosition();
	}
	CVector pos = (v1 + v2) * 0.5f;
	distSquared = GetDistanceSquared(pos);
	if(distSquared < SQR(COLLISION_MAX_DIST)) {
		m_sCollisionManager.m_sQueue.m_pEntity1 = entity1;
		m_sCollisionManager.m_sQueue.m_pEntity2 = entity2;
		m_sCollisionManager.m_sQueue.m_bSurface1 = surface1;
		m_sCollisionManager.m_sQueue.m_bSurface2 = surface2;
		m_sCollisionManager.m_sQueue.m_fIntensity1 = collisionPower;
		m_sCollisionManager.m_sQueue.m_fIntensity2 = velocity;
		m_sCollisionManager.m_sQueue.m_vecPosition = pos;
		m_sCollisionManager.m_sQueue.m_fDistance = distSquared;
		m_sCollisionManager.AddCollisionToRequestedQueue();
	}
}

static void
InsertByDistance(cAudioCollisionManager *manager, uint32 collisionsIndex)
{
	uint32 i;

	i = 0;
	if(collisionsIndex) {
		while(manager->m_asCollisions1[manager->m_bIndicesTable[i]].m_fDistance <= manager->m_asCollisions1[collisionsIndex].m_fDistance) {
			if(++i >= collisionsIndex) {
				manager->m_bIndicesTable[i] = collisionsIndex;
				return;
			}
		}
		memmove(&manager->m_bIndicesTable[i + 1], &manager->m_bIndicesTable[i], NUMAUDIOCOLLISIONS - 1 - i);
	}
	manager->m_bIndicesTable[i] = collisionsIndex;
}

void
cAudioCollisionManager::AddCollisionToRequestedQueue()
{
	uint32 collisionsIndex;


	if (m_bCollisionsInQueue < NUMAUDIOCOLLISIONS)
		collisionsIndex = m_bCollisionsInQueue++;
	else {
		collisionsIndex = m_bIndicesTable[NUMAUDIOCOLLISIONS - 1];
		if (m_sQueue.m_fDistance >= m_asCollisions1[collisionsIndex].m_fDistance) return;
	}

	m_asCollisions1[collisionsIndex] = m_sQueue;

	InsertByDistance(this, collisionsIndex);
}

static void
AddToNewCollisions(cAudioManager *manager, int index, int &j, bool8 *abRepeatedCollision2)
{
	for (j = 0; j < NUMAUDIOCOLLISIONS; j++) {
		if (!abRepeatedCollision2[j]) {
			manager->m_sCollisionManager.m_asCollisions2[j].m_nBaseVolume = 1;
			manager->m_sCollisionManager.m_asCollisions2[j].m_pEntity1 = manager->m_sCollisionManager.m_asCollisions1[index].m_pEntity1;
			manager->m_sCollisionManager.m_asCollisions2[j].m_pEntity2 = manager->m_sCollisionManager.m_asCollisions1[index].m_pEntity2;
			manager->m_sCollisionManager.m_asCollisions2[j].m_bSurface1 = manager->m_sCollisionManager.m_asCollisions1[index].m_bSurface1;
			manager->m_sCollisionManager.m_asCollisions2[j].m_bSurface2 = manager->m_sCollisionManager.m_asCollisions1[index].m_bSurface2;
			break;
		}
	}
}

static bool
IsSameCollision(cAudioManager *manager, int index, int j)
{
	return (manager->m_sCollisionManager.m_asCollisions1[index].m_pEntity1 == manager->m_sCollisionManager.m_asCollisions2[j].m_pEntity1)
		&& (manager->m_sCollisionManager.m_asCollisions1[index].m_pEntity2 == manager->m_sCollisionManager.m_asCollisions2[j].m_pEntity2)
		&& (manager->m_sCollisionManager.m_asCollisions1[index].m_bSurface1 == manager->m_sCollisionManager.m_asCollisions2[j].m_bSurface1)
		&& (manager->m_sCollisionManager.m_asCollisions1[index].m_bSurface2 == manager->m_sCollisionManager.m_asCollisions2[j].m_bSurface2);
}

static void
ForgetEndedCollisions(cAudioManager *manager, bool8 *abRepeatedCollision2)
{
	int i;

	for (i = 0; i < NUMAUDIOCOLLISIONS; i++) {
		if (!abRepeatedCollision2[i]) {
			manager->m_sCollisionManager.m_asCollisions2[i].m_pEntity1 = nil;
			manager->m_sCollisionManager.m_asCollisions2[i].m_pEntity2 = nil;
			manager->m_sCollisionManager.m_asCollisions2[i].m_bSurface1 = SURFACE_DEFAULT;
			manager->m_sCollisionManager.m_asCollisions2[i].m_bSurface2 = SURFACE_DEFAULT;
			manager->m_sCollisionManager.m_asCollisions2[i].m_fIntensity2 = 0.0f;
			manager->m_sCollisionManager.m_asCollisions2[i].m_fIntensity1 = 0.0f;
			manager->m_sCollisionManager.m_asCollisions2[i].m_vecPosition = CVector(0.0f, 0.0f, 0.0f);
			manager->m_sCollisionManager.m_asCollisions2[i].m_fDistance = 0.0f;
		}
	}
}

static void
StartNewCollisions(cAudioManager *manager, const bool8 *abRepeatedCollision1, bool8 *abRepeatedCollision2)
{
	int i, j;

	for (i = 0; i < manager->m_sCollisionManager.m_bCollisionsInQueue; i++) {
		int index = manager->m_sCollisionManager.m_bIndicesTable[i];
		if (!abRepeatedCollision1[index]) {
			AddToNewCollisions(manager, index, j, abRepeatedCollision2);
			manager->SetUpOneShotCollisionSound(manager->m_sCollisionManager.m_asCollisions1[index]);
			manager->SetUpLoopingCollisionSound(manager->m_sCollisionManager.m_asCollisions1[index], j);
		}
	}
}

void
cAudioManager::ServiceCollisions()
{
	int i, j;
	bool8 abRepeatedCollision1[NUMAUDIOCOLLISIONS];
	bool8 abRepeatedCollision2[NUMAUDIOCOLLISIONS];

	m_sQueueSample.m_nEntityIndex = m_nCollisionEntity;

	for (int i = 0; i < NUMAUDIOCOLLISIONS; i++)
		abRepeatedCollision1[i] = abRepeatedCollision2[i] = FALSE;

	for (i = 0; i < m_sCollisionManager.m_bCollisionsInQueue; i++) {
		for (j = 0; j < NUMAUDIOCOLLISIONS; j++) {
			int index = m_sCollisionManager.m_bIndicesTable[i];
			if (IsSameCollision(this, index, j)
				) {
				abRepeatedCollision1[index] = TRUE;
				abRepeatedCollision2[j] = TRUE;
				m_sCollisionManager.m_asCollisions1[index].m_nBaseVolume = ++m_sCollisionManager.m_asCollisions2[j].m_nBaseVolume;
				SetUpLoopingCollisionSound(m_sCollisionManager.m_asCollisions1[index], j);
				break;
			}
		}
	}

	ForgetEndedCollisions(this, abRepeatedCollision2);

	StartNewCollisions(this, abRepeatedCollision1, abRepeatedCollision2);

	for (int i = 0; i < NUMAUDIOCOLLISIONS; i++)
		m_sCollisionManager.m_bIndicesTable[i] = NUMAUDIOCOLLISIONS;
	m_sCollisionManager.m_bCollisionsInQueue = 0;
}
