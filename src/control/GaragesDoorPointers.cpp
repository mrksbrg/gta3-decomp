#include "common.h"

#include "Garages.h"
#include "main.h"
#include "ModelIndices.h"
#include "Replay.h"
#include "Vehicle.h"
#include "World.h"

static void
CheckFirstDoor(CGarage *self, bool &bNeedToFindDoorEntities)
{
	if (self->m_bDoor1IsDummy) {
		if (CPools::GetDummyPool()->GetIsFree(CPools::GetDummyPool()->GetJustIndex_NoFreeAssert((CDummy*)self->m_pDoor1)))
			bNeedToFindDoorEntities = true;
		else {
			if (self->m_bDoor1PoolIndex != (CPools::GetDummyPool()->GetIndex((CDummy*)self->m_pDoor1) & 0x7F))
				bNeedToFindDoorEntities = true;
			if (!CGarages::IsModelIndexADoor(self->m_pDoor1->GetModelIndex()))
				bNeedToFindDoorEntities = true;
		}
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
		if (CPools::GetDummyPool()->GetIsFree(CPools::GetDummyPool()->GetJustIndex_NoFreeAssert((CDummy*)self->m_pDoor2)))
			bNeedToFindDoorEntities = true;
		else {
			if (self->m_bDoor2PoolIndex != (CPools::GetDummyPool()->GetIndex((CDummy*)self->m_pDoor2) & 0x7F))
				bNeedToFindDoorEntities = true;
			if (!CGarages::IsModelIndexADoor(self->m_pDoor2->GetModelIndex()))
				bNeedToFindDoorEntities = true;
		}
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
