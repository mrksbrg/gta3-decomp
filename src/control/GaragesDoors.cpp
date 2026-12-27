#include "common.h"

#include "Garages.h"
#include "main.h"
#include "ModelIndices.h"
#include "Replay.h"
#include "Vehicle.h"
#include "World.h"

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

void CGarages::SetGarageDoorToRotate(int16 garage)
{
	if (aGarages[garage].m_bRotatedDoor)
		return;
	aGarages[garage].m_bRotatedDoor = true;
	aGarages[garage].m_fDoorHeight /= 2.0f;
	aGarages[garage].m_fDoorHeight -= 0.1f;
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

