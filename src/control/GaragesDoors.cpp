#include "common.h"

#include "Garages.h"
#include "main.h"
#include "ModelIndices.h"
#include "Replay.h"
#include "Vehicle.h"
#include "World.h"

#define DISTANCE_TO_CONSIDER_DOOR_FOR_GARAGE (20.0f)

void CGarage::UpdateDoorsHeight()
{
	RefreshDoorPointers(false);
	if (m_pDoor1) {
		m_pDoor1->GetMatrix().GetPosition().z = m_fDoorPos + m_fDoor1Z;
		if (m_bRotatedDoor)
			BuildRotatedDoorMatrix(m_pDoor1, m_fDoorPos / m_fDoorHeight);
		m_pDoor1->GetMatrix().UpdateRW();
		m_pDoor1->UpdateRwFrame();
	}
	if (!m_pDoor2)
		return;
	m_pDoor2->GetMatrix().GetPosition().z = m_fDoorPos + m_fDoor2Z;
	if (m_bRotatedDoor)
		BuildRotatedDoorMatrix(m_pDoor2, m_fDoorPos / m_fDoorHeight);
	m_pDoor2->GetMatrix().UpdateRW();
	m_pDoor2->UpdateRwFrame();
}

void CGarage::BuildRotatedDoorMatrix(CEntity * pDoor, float fPosition)
{
	float fAngle = -fPosition * HALFPI;
	CVector up(-Sin(fAngle) * pDoor->GetForward().y, Sin(fAngle) * pDoor->GetForward().x, Cos(fAngle));
	pDoor->GetRight() = CrossProduct(up, pDoor->GetForward());
	pDoor->GetUp() = up;
}

void CGarage::UpdateCrusherAngle()
{
	RefreshDoorPointers(false);
	m_pDoor2->GetMatrix().SetRotateXOnly(TWOPI - m_fDoorPos);
	m_pDoor2->GetMatrix().UpdateRW();
	m_pDoor2->UpdateRwFrame();
}

void CGarage::UpdateCrusherShake(float X, float Y)
{
	RefreshDoorPointers(false);
	m_pDoor1->GetMatrix().GetPosition().x += X;
	m_pDoor1->GetMatrix().GetPosition().y += Y;
	m_pDoor1->GetMatrix().UpdateRW();
	m_pDoor1->UpdateRwFrame();
	m_pDoor1->GetMatrix().GetPosition().x -= X;
	m_pDoor1->GetMatrix().GetPosition().y -= Y;
	m_pDoor2->GetMatrix().GetPosition().x += X;
	m_pDoor2->GetMatrix().GetPosition().y += Y;
	m_pDoor2->GetMatrix().UpdateRW();
	m_pDoor2->UpdateRwFrame();
	m_pDoor2->GetMatrix().GetPosition().x -= X;
	m_pDoor2->GetMatrix().GetPosition().y -= Y;
}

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

static void
DropDoorOnSameSide(CGarage *garage)
{
	CVector2D vecDoor1ToGarage(garage->m_pDoor1->GetPosition().x - garage->GetGarageCenterX(), garage->m_pDoor1->GetPosition().y - garage->GetGarageCenterY());
	CVector2D vecDoor2ToGarage(garage->m_pDoor2->GetPosition().x - garage->GetGarageCenterX(), garage->m_pDoor2->GetPosition().y - garage->GetGarageCenterY());
	if (DotProduct2D(vecDoor1ToGarage, vecDoor2ToGarage) > 0.0f) {
		if (vecDoor1ToGarage.MagnitudeSqr() >= vecDoor2ToGarage.MagnitudeSqr()) {
			garage->m_pDoor1 = garage->m_pDoor2;
			garage->m_bDoor1IsDummy = garage->m_bDoor2IsDummy;
		}
		garage->m_pDoor2 = nil;
		garage->m_bDoor2IsDummy = false;
	}
}

static void
FindDoorsInSector(CGarage *garage, CSector *s)
{
	garage->FindDoorsEntitiesSectorList(s->m_lists[ENTITYLIST_OBJECTS], false);
	garage->FindDoorsEntitiesSectorList(s->m_lists[ENTITYLIST_OBJECTS_OVERLAP], false);
	garage->FindDoorsEntitiesSectorList(s->m_lists[ENTITYLIST_DUMMIES], true);
	garage->FindDoorsEntitiesSectorList(s->m_lists[ENTITYLIST_DUMMIES_OVERLAP], true);
}

static bool
IsPartOfCrusher(CEntity *pDoor)
{
	return pDoor->GetModelIndex() == MI_CRUSHERBODY || pDoor->GetModelIndex() == MI_CRUSHERLID;
}

void CGarage::FindDoorsEntities()
{
	m_pDoor1 = nil;
	m_pDoor2 = nil;
	int xstart = Max(0, CWorld::GetSectorIndexX(m_fX1));
	int xend = Min(NUMSECTORS_X - 1, CWorld::GetSectorIndexX(m_fX2));
	int ystart = Max(0, CWorld::GetSectorIndexY(m_fY1));
	int yend = Min(NUMSECTORS_Y - 1, CWorld::GetSectorIndexY(m_fY2));
	assert(xstart <= xend);
	assert(ystart <= yend);

	CWorld::AdvanceCurrentScanCode();

	for (int y = ystart; y <= yend; y++) {
		for (int x = xstart; x <= xend; x++) {
			CSector* s = CWorld::GetSector(x, y);
			FindDoorsInSector(this, s);
		}
	}
	if (!m_pDoor1 || !m_pDoor2)
		return;
	if (IsPartOfCrusher(m_pDoor1))
		return;
	DropDoorOnSameSide(this);
}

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

void CGarages::SetGarageDoorToRotate(int16 garage)
{
	if (aGarages[garage].m_bRotatedDoor)
		return;
	aGarages[garage].m_bRotatedDoor = true;
	aGarages[garage].m_fDoorHeight /= 2.0f;
	aGarages[garage].m_fDoorHeight -= 0.1f;
}

float CGarages::FindDoorHeightForMI(int32 mi)
{
	return CModelInfo::GetColModel(mi)->boundingBox.max.z - CModelInfo::GetColModel(mi)->boundingBox.min.z - 0.1f;
}

static void
ResetDoorHeights(int i)
{
	if (CGarages::aGarages[i].m_pDoor1) {
		CGarages::aGarages[i].m_pDoor1->GetMatrix().GetPosition().z = CGarages::aGarages[i].m_fDoor1Z;
		if (CGarages::aGarages[i].m_pDoor1->IsObject())
			((CObject*)CGarages::aGarages[i].m_pDoor1)->m_objectMatrix.GetPosition().z = CGarages::aGarages[i].m_fDoor1Z;
		if (CGarages::aGarages[i].m_bRotatedDoor)
			CGarages::aGarages[i].BuildRotatedDoorMatrix(CGarages::aGarages[i].m_pDoor1, 0.0f);
		CGarages::aGarages[i].m_pDoor1->GetMatrix().UpdateRW();
		CGarages::aGarages[i].m_pDoor1->UpdateRwFrame();
	}
	if (!CGarages::aGarages[i].m_pDoor2)
		return;
	CGarages::aGarages[i].m_pDoor2->GetMatrix().GetPosition().z = CGarages::aGarages[i].m_fDoor2Z;
	if (CGarages::aGarages[i].m_pDoor2->IsObject())
		((CObject*)CGarages::aGarages[i].m_pDoor2)->m_objectMatrix.GetPosition().z = CGarages::aGarages[i].m_fDoor2Z;
	if (CGarages::aGarages[i].m_bRotatedDoor)
		CGarages::aGarages[i].BuildRotatedDoorMatrix(CGarages::aGarages[i].m_pDoor2, 0.0f);
	CGarages::aGarages[i].m_pDoor2->GetMatrix().UpdateRW();
	CGarages::aGarages[i].m_pDoor2->UpdateRwFrame();
}

void CGarages::SetAllDoorsBackToOriginalHeight()
{
	for (int i = 0; i < NUM_GARAGES; i++) {
		switch (aGarages[i].m_eGarageType) {
		case GARAGE_NONE:
			continue;
		default:
			aGarages[i].RefreshDoorPointers(true);
			ResetDoorHeights(i);
		}
	}
}

static bool
IsCrusherPart(uint32 id)
{
	return id == MI_CRUSHERBODY ||
		id == MI_CRUSHERLID;
}

static bool
IsTowerGarageDoor(uint32 id)
{
	return id == MI_GARAGEDOOR25 ||
		id == MI_GARAGEDOOR26 ||
		id == MI_GARAGEDOOR27;
}

static bool
IsCompoundDoor(uint32 id)
{
	return id == MI_GARAGEDOOR14 ||
		id == MI_GARAGEDOOR15 ||
		id == MI_GARAGEDOOR16 ||
		id == MI_GARAGEDOOR17 ||
		id == MI_GARAGEDOOR18;
}

bool
CGarages::IsModelIndexADoor(uint32 id)
{
	return id == MI_GARAGEDOOR1 ||
		id == MI_GARAGEDOOR2 ||
		id == MI_GARAGEDOOR3 ||
		id == MI_GARAGEDOOR4 ||
		id == MI_GARAGEDOOR5 ||
		id == MI_GARAGEDOOR6 ||
		id == MI_GARAGEDOOR7 ||
		id == MI_GARAGEDOOR9 ||
		id == MI_GARAGEDOOR10 ||
		id == MI_GARAGEDOOR11 ||
		id == MI_GARAGEDOOR12 ||
		id == MI_GARAGEDOOR13 ||
		IsCompoundDoor(id) ||
		id == MI_GARAGEDOOR19 ||
		id == MI_GARAGEDOOR20 ||
		id == MI_GARAGEDOOR21 ||
		id == MI_GARAGEDOOR22 ||
		id == MI_GARAGEDOOR23 ||
		id == MI_GARAGEDOOR24 ||
		IsTowerGarageDoor(id) ||
		id == MI_GARAGEDOOR28 ||
		id == MI_GARAGEDOOR29 ||
		id == MI_GARAGEDOOR30 ||
		id == MI_GARAGEDOOR31 ||
		id == MI_GARAGEDOOR32 ||
		IsCrusherPart(id);
}
