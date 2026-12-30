#include "common.h"

#include "Garages.h"
#include "main.h"
#include "ModelIndices.h"
#include "Replay.h"
#include "Vehicle.h"
#include "World.h"

static void
CheckDummyDoor(CEntity *door, uint8 poolIndex, bool &bNeedToFindDoorEntities)
{
	if (CPools::GetDummyPool()->GetIsFree(CPools::GetDummyPool()->GetJustIndex_NoFreeAssert((CDummy*)door)))
		bNeedToFindDoorEntities = true;
	else {
		if (poolIndex != (CPools::GetDummyPool()->GetIndex((CDummy*)door) & 0x7F))
			bNeedToFindDoorEntities = true;
		if (!CGarages::IsModelIndexADoor(door->GetModelIndex()))
			bNeedToFindDoorEntities = true;
	}
}

static void
CheckFirstDoor(CGarage *self, bool &bNeedToFindDoorEntities)
{
	if (self->m_bDoor1IsDummy) {
		CheckDummyDoor(self->m_pDoor1, self->m_bDoor1PoolIndex, bNeedToFindDoorEntities);
	}
	else {
		if (CPools::GetObjectPool()->GetIsFree(CPools::GetObjectPool()->GetJustIndex_NoFreeAssert((CObject*)self->m_pDoor1)))
			bNeedToFindDoorEntities = true;
		else {
			if (self->m_bDoor1PoolIndex != (CPools::GetObjectPool()->GetIndex((CObject*)self->m_pDoor1) & 0x7F))
				bNeedToFindDoorEntities = true;
			if (!CGarages::IsModelIndexADoor(self->m_pDoor1->GetModelIndex()))
				bNeedToFindDoorEntities = true;
		}
	}
}

static void
CheckSecondDoor(CGarage *self, bool &bNeedToFindDoorEntities)
{
	if (self->m_bDoor2IsDummy) {
		CheckDummyDoor(self->m_pDoor2, self->m_bDoor2PoolIndex, bNeedToFindDoorEntities);
	}
	else {
		if (CPools::GetObjectPool()->GetIsFree(CPools::GetObjectPool()->GetJustIndex_NoFreeAssert((CObject*)self->m_pDoor2)))
			bNeedToFindDoorEntities = true;
		else {
			if (self->m_bDoor2PoolIndex != (CPools::GetObjectPool()->GetIndex((CObject*)self->m_pDoor2) & 0x7F))
				bNeedToFindDoorEntities = true;
			if (!CGarages::IsModelIndexADoor(self->m_pDoor2->GetModelIndex()))
				bNeedToFindDoorEntities = true;
		}
	}
}

void CGarage::RefreshDoorPointers(bool bCreate)
{
	bool bNeedToFindDoorEntities = bCreate || m_bRecreateDoorOnNextRefresh;
	m_bRecreateDoorOnNextRefresh = false;
	if (m_pDoor1) {
		CheckFirstDoor(this, bNeedToFindDoorEntities);
	}
	if (m_pDoor2) {
		CheckSecondDoor(this, bNeedToFindDoorEntities);
	}
	if (bNeedToFindDoorEntities)
		FindDoorsEntities();
}
