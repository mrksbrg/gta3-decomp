#include "common.h"

#include "Garages.h"
#include "main.h"
#include "ModelIndices.h"
#include "Replay.h"
#include "Vehicle.h"
#include "World.h"

#define DISTANCE_TO_CONSIDER_DOOR_FOR_GARAGE (20.0f)

static bool
IsNotDoor(CEntity *pEntity)
{
	return !pEntity || !CGarages::IsModelIndexADoor(pEntity->GetModelIndex());
}

static void
SetFirstFreeDoor(CGarage *garage, CEntity *pEntity, bool dummy)
{
	if (!garage->m_pDoor1) {
		garage->m_pDoor1 = pEntity;
		garage->m_bDoor1IsDummy = dummy;
		if (dummy)
			garage->m_bDoor1PoolIndex = (CPools::GetDummyPool()->GetIndex((CDummy*)pEntity)) & 0x7F;
		else
			garage->m_bDoor1PoolIndex = (CPools::GetObjectPool()->GetIndex((CObject*)pEntity)) & 0x7F;
		return;
	}
	garage->m_pDoor2 = pEntity;
	garage->m_bDoor2IsDummy = dummy;
	if (dummy)
		garage->m_bDoor2PoolIndex = (CPools::GetDummyPool()->GetIndex((CDummy*)pEntity)) & 0x7F;
	else
		garage->m_bDoor2PoolIndex = (CPools::GetObjectPool()->GetIndex((CObject*)pEntity)) & 0x7F;
}

static void
SetDoorIfNear(CGarage *garage, CEntity *pEntity, bool dummy)
{
	if (Abs(pEntity->GetPosition().y - garage->GetGarageCenterY()) >= DISTANCE_TO_CONSIDER_DOOR_FOR_GARAGE)
		return;
	if (pEntity->GetModelIndex() == MI_CRUSHERBODY) {
		garage->m_pDoor1 = pEntity;
		garage->m_bDoor1IsDummy = dummy;
		// very odd pool operations, they could have used GetJustIndex
		if (dummy)
			garage->m_bDoor1PoolIndex = (CPools::GetDummyPool()->GetIndex((CDummy*)pEntity)) & 0x7F;
		else
			garage->m_bDoor1PoolIndex = (CPools::GetObjectPool()->GetIndex((CObject*)pEntity)) & 0x7F;
		return;
	}
	if (pEntity->GetModelIndex() == MI_CRUSHERLID) {
		garage->m_pDoor2 = pEntity;
		garage->m_bDoor2IsDummy = dummy;
		if (dummy)
			garage->m_bDoor2PoolIndex = (CPools::GetDummyPool()->GetIndex((CDummy*)pEntity)) & 0x7F;
		else
			garage->m_bDoor2PoolIndex = (CPools::GetObjectPool()->GetIndex((CObject*)pEntity)) & 0x7F;
		return;
	}
	SetFirstFreeDoor(garage, pEntity, dummy);
}

void CGarage::FindDoorsEntitiesSectorList(CPtrList& list, bool dummy)
{
	CPtrNode* node;
	for (node = list.first; node; node = node->next) {
		CEntity* pEntity = (CEntity*)node->item;
		if (pEntity->m_scanCode == CWorld::GetCurrentScanCode())
			continue;
		pEntity->m_scanCode = CWorld::GetCurrentScanCode();
		if (IsNotDoor(pEntity))
			continue;
		if (Abs(pEntity->GetPosition().x - GetGarageCenterX()) >= DISTANCE_TO_CONSIDER_DOOR_FOR_GARAGE)
			continue;
		SetDoorIfNear(this, pEntity, dummy);
	}
}
