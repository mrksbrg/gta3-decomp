#include "common.h"

#include "Garages.h"
#include "main.h"
#include "ModelIndices.h"
#include "PlayerPed.h"
#include "Replay.h"
#include "Vehicle.h"
#include "World.h"

static bool
IsVehicleOutsideFloor(CGarage *garage, CVehicle *pVehicle)
{
	return pVehicle->GetPosition().x < garage->m_fX1 || pVehicle->GetPosition().x > garage->m_fX2 ||
		pVehicle->GetPosition().y < garage->m_fY1 || pVehicle->GetPosition().y > garage->m_fY2;
}

static bool
IsPlayerNotDrivingCar()
{
	if (!FindPlayerVehicle())
		return true;
	if (!FindPlayerVehicle()->IsCar())
		return true;
	if (FindPlayerPed()->GetPedState() != PED_DRIVING)
		return true;
	return false;
}

static bool
IsMoving(CVehicle *pVehicle)
{
	return Abs(pVehicle->GetSpeed().x) > 0.01f ||
		Abs(pVehicle->GetSpeed().y) > 0.01f ||
		Abs(pVehicle->GetSpeed().z) > 0.01f;
}

bool CGarage::IsStaticPlayerCarEntirelyInside()
{
	if(IsPlayerNotDrivingCar())
		return false;
	if (FindPlayerPed()->m_objective == OBJECTIVE_LEAVE_CAR)
		return false;
	CVehicle* pVehicle = FindPlayerVehicle();
	if (IsVehicleOutsideFloor(this, pVehicle))
		return false;
	if (IsMoving(pVehicle))
		return false;
	if (pVehicle->GetSpeed().MagnitudeSqr() > SQR(0.01f))
		return false;
	return IsEntityEntirelyInside3D(pVehicle, 0.0f);
}

static bool
IsEntityCentreOutsideFloor(CGarage *garage, CEntity *pEntity)
{
	return pEntity->GetPosition().x < garage->m_fX1 || pEntity->GetPosition().x > garage->m_fX2 ||
		pEntity->GetPosition().y < garage->m_fY1 || pEntity->GetPosition().y > garage->m_fY2;
}

static bool
IsSphereStickingOut2D(CGarage *pGarage, CVector pos, float radius)
{
	return pos.x - radius < pGarage->m_fX1 || pos.x + radius > pGarage->m_fX2 ||
		pos.y - radius < pGarage->m_fY1 || pos.y + radius > pGarage->m_fY2;
}

static bool
IsAnySphereStickingOut2D(CGarage *garage, CEntity *pEntity)
{
	CColModel* pColModel = pEntity->GetColModel();
	for (int i = 0; i < pColModel->numSpheres; i++) {
		CVector pos = pEntity->GetMatrix() * pColModel->spheres[i].center;
		float radius = pColModel->spheres[i].radius;
		if (IsSphereStickingOut2D(garage, pos, radius))
			return true;
	}
	return false;
}

bool CGarage::IsEntityEntirelyInside(CEntity * pEntity)
{
	if (IsEntityCentreOutsideFloor(this, pEntity))
		return false;
	if (IsAnySphereStickingOut2D(this, pEntity))
		return false;
	return true;
}

static bool
IsCentreOutside(CGarage *garage, CEntity *pEntity, float fMargin)
{
	return pEntity->GetPosition().x < garage->m_fX1 - fMargin || pEntity->GetPosition().x > garage->m_fX2 + fMargin ||
		pEntity->GetPosition().y < garage->m_fY1 - fMargin || pEntity->GetPosition().y > garage->m_fY2 + fMargin ||
		pEntity->GetPosition().z < garage->m_fZ1 - fMargin || pEntity->GetPosition().z > garage->m_fZ2 + fMargin;
}

static bool
IsSphereOutsideMargin(CGarage *pGarage, CVector pos, float radius, float fMargin)
{
	return pos.x + radius < pGarage->m_fX1 - fMargin || pos.x - radius > pGarage->m_fX2 + fMargin ||
		pos.y + radius < pGarage->m_fY1 - fMargin || pos.y - radius > pGarage->m_fY2 + fMargin ||
		pos.z + radius < pGarage->m_fZ1 - fMargin || pos.z - radius > pGarage->m_fZ2 + fMargin;
}

static bool
IsAnySphereOutsideMargin(CGarage *garage, CEntity *pEntity, float fMargin)
{
	CColModel* pColModel = pEntity->GetColModel();
	for (int i = 0; i < pColModel->numSpheres; i++) {
		CVector pos = pEntity->GetMatrix() * pColModel->spheres[i].center;
		float radius = pColModel->spheres[i].radius;
		if (IsSphereOutsideMargin(garage, pos, radius, fMargin))
			return true;
	}
	return false;
}

bool CGarage::IsEntityEntirelyInside3D(CEntity * pEntity, float fMargin)
{
	if (IsCentreOutside(this, pEntity, fMargin))
		return false;
	if (IsAnySphereOutsideMargin(this, pEntity, fMargin))
		return false;
	return true;
}

static bool
IsNearFloor(CGarage *garage, CEntity *pEntity, float fMargin)
{
	return pEntity->GetPosition().x > garage->m_fX1 - fMargin && pEntity->GetPosition().x < garage->m_fX2 + fMargin &&
		pEntity->GetPosition().y > garage->m_fY1 - fMargin && pEntity->GetPosition().y < garage->m_fY2 + fMargin;
}

static bool
IsSphereWithinMargin2D(CGarage *pGarage, CVector pos, float radius, float fMargin)
{
	return pos.x + radius > pGarage->m_fX1 - fMargin && pos.x - radius < pGarage->m_fX2 + fMargin &&
		pos.y + radius > pGarage->m_fY1 - fMargin && pos.y - radius < pGarage->m_fY2 + fMargin;
}

static bool
IsAnySphereWithinMargin2D(CGarage *garage, CEntity *pEntity, float fMargin)
{
	CColModel* pColModel = pEntity->GetColModel();
	for (int i = 0; i < pColModel->numSpheres; i++) {
		CVector pos = pEntity->GetMatrix() * pColModel->spheres[i].center;
		float radius = pColModel->spheres[i].radius;
		if (IsSphereWithinMargin2D(garage, pos, radius, fMargin))
			return true;
	}
	return false;
}

bool CGarage::IsEntityEntirelyOutside(CEntity * pEntity, float fMargin)
{
	if (IsNearFloor(this, pEntity, fMargin))
		return false;
	if (IsAnySphereWithinMargin2D(this, pEntity, fMargin))
		return false;
	return true;
}

bool CGarage::IsGarageEmpty()
{
	int16 num;
	CWorld::FindObjectsIntersectingCube(CVector(m_fX1, m_fY1, m_fZ1), CVector(m_fX2, m_fY2, m_fZ2), &num, 2, nil, false, true, true, false, false);
	return num == 0;
}

bool CGarage::IsPlayerOutsideGarage()
{
	if (FindPlayerVehicle())
		return IsEntityEntirelyOutside(FindPlayerVehicle(), 0.0f);
	return IsEntityEntirelyOutside(FindPlayerPed(), 0.0f);
}

static bool
IsOutOfReach(CGarage *garage, float radius, CEntity *pEntity)
{
	return garage->m_fX1 - radius > pEntity->GetPosition().x || garage->m_fX2 + radius < pEntity->GetPosition().x ||
		garage->m_fY1 - radius > pEntity->GetPosition().y || garage->m_fY2 + radius < pEntity->GetPosition().y ||
		garage->m_fZ1 - radius > pEntity->GetPosition().z || garage->m_fZ2 + radius < pEntity->GetPosition().z;
}

static bool
IsSphereTouching(CGarage *garage, CVector pos, float radius)
{
	return pos.x + radius > garage->m_fX1 && pos.x - radius < garage->m_fX2 &&
		pos.y + radius > garage->m_fY1 && pos.y - radius < garage->m_fY2 &&
		pos.z + radius > garage->m_fZ1 && pos.z - radius < garage->m_fZ2;
}

bool CGarage::IsEntityTouching3D(CEntity * pEntity)
{
	float radius = pEntity->GetBoundRadius();
	if (IsOutOfReach(this, radius, pEntity))
		return false;
	CColModel* pColModel = pEntity->GetColModel();
	for (int i = 0; i < pColModel->numSpheres; i++) {
		CVector pos = pEntity->GetMatrix() * pColModel->spheres[i].center;
		radius = pColModel->spheres[i].radius;
		if (IsSphereTouching(this, pos, radius))
			return true;
	}
	return false;
}

static bool
IsSphereWayOutside(CGarage *pGarage, CVector pos, float radius, float fMargin)
{
	return pos.x + radius + fMargin < pGarage->m_fX1 || pos.x - radius - fMargin > pGarage->m_fX2 ||
		pos.y + radius + fMargin < pGarage->m_fY1 || pos.y - radius - fMargin > pGarage->m_fY2 ||
		pos.z + radius + fMargin < pGarage->m_fZ1 || pos.z - radius - fMargin > pGarage->m_fZ2;
}

bool CGarage::EntityHasASphereWayOutsideGarage(CEntity * pEntity, float fMargin)
{
	CColModel* pColModel = pEntity->GetColModel();
	for (int i = 0; i < pColModel->numSpheres; i++) {
		CVector pos = pEntity->GetMatrix() * pColModel->spheres[i].center;
		float radius = pColModel->spheres[i].radius;
		if (IsSphereWayOutside(this, pos, radius, fMargin))
			return true;
	}
	return false;
}

static bool
IsMissingOrException(CEntity *pEntity, CEntity *pException)
{
	return !pEntity || pEntity == pException;
}

static bool
IsAnySphereTouching(CGarage *garage, CEntity *pEntity, CColModel *pColModel)
{
	for (int i = 0; i < pColModel->numSpheres; i++) {
		CVector pos = pEntity->GetMatrix() * pColModel->spheres[i].center;
		float radius = pColModel->spheres[i].radius;
		if (IsSphereTouching(garage, pos, radius))
			return true;
	}
	return false;
}

bool CGarage::IsAnyOtherCarTouchingGarage(CVehicle * pException)
{
	uint32 i = CPools::GetVehiclePool()->GetSize();
	while (i--) {
		CVehicle* pVehicle = CPools::GetVehiclePool()->GetSlot(i);
		if (IsMissingOrException(pVehicle, pException))
			continue;
		if (!IsEntityTouching3D(pVehicle))
			continue;
		CColModel* pColModel = pVehicle->GetColModel();
		if (IsAnySphereTouching(this, pVehicle, pColModel))
			return true;
	}
	return false;
}

bool CGarage::IsAnyOtherPedTouchingGarage(CPed * pException)
{
	uint32 i = CPools::GetPedPool()->GetSize();
	while (i--) {
		CPed* pPed = CPools::GetPedPool()->GetSlot(i);
		if (IsMissingOrException(pPed, pException))
			continue;
		if (!IsEntityTouching3D(pPed))
			continue;
		CColModel* pColModel = pException->GetColModel();
		for (int i = 0; i < pColModel->numSpheres; i++) {
			CVector pos = pPed->GetMatrix() * pColModel->spheres[i].center;
			float radius = pColModel->spheres[i].radius;
			if (IsSphereTouching(this, pos, radius))
				return true;
		}
	}
	return false;
}

static bool
IsSphereOutside(CGarage *pGarage, CVector pos, float radius)
{
	return pos.x + radius < pGarage->m_fX1 || pos.x - radius > pGarage->m_fX2 ||
		pos.y + radius < pGarage->m_fY1 || pos.y - radius > pGarage->m_fY2 ||
		pos.z + radius < pGarage->m_fZ1 || pos.z - radius > pGarage->m_fZ2;
}

static bool
IsAnySphereOutside(CGarage *self, CVehicle *pVehicle)
{
	CColModel* pColModel = pVehicle->GetColModel();
	for (int i = 0; i < pColModel->numSpheres; i++) {
		CVector pos = pVehicle->GetMatrix() * pColModel->spheres[i].center;
		float radius = pColModel->spheres[i].radius;
		if (IsSphereOutside(self, pos, radius))
			return true;
	}
	return false;
}

static bool
IsBlockingDoor(CGarage *garage, CVehicle *pVehicle)
{
	return pVehicle && garage->IsEntityTouching3D(pVehicle) && IsAnySphereOutside(garage, pVehicle);
}

bool CGarage::IsAnyCarBlockingDoor()
{
	uint32 i = CPools::GetVehiclePool()->GetSize();
	while (i--) {
		CVehicle* pVehicle = CPools::GetVehiclePool()->GetSlot(i);
		if (IsBlockingDoor(this, pVehicle))
			return true;
	}
	return false;
}

static bool
IsCentreOverFloor(CGarage *self, CVehicle *pVehicle)
{
	return pVehicle->GetPosition().x > self->m_fX1 && pVehicle->GetPosition().x < self->m_fX2 &&
		pVehicle->GetPosition().y > self->m_fY1 && pVehicle->GetPosition().y < self->m_fY2;
}

static bool
IsCentreInside(CGarage *garage, CVehicle *pVehicle)
{
	return IsCentreOverFloor(garage, pVehicle) &&
	       pVehicle->GetPosition().z > garage->m_fZ1 && pVehicle->GetPosition().z < garage->m_fZ2;
}

int32 CGarage::CountCarsWithCenterPointWithinGarage(CEntity * pException)
{
	int32 total = 0;
	uint32 i = CPools::GetVehiclePool()->GetSize();
	while (i--) {
		CVehicle* pVehicle = CPools::GetVehiclePool()->GetSlot(i);
		if (IsMissingOrException(pVehicle, pException))
			continue;
		if (IsCentreInside(this, pVehicle))
			total++;
	}
	return total;
}

static void
FindDistToRange(float value, float min, float max, float &dist)
{
	if (value < min)
		dist = min - value;
	else if (value > max)
		dist = value - max;
	else
		dist = 0.0f;
}

float CGarage::CalcDistToGarageRectangleSquared(float X, float Y)
{
	float distX, distY;
	FindDistToRange(X, m_fX1, m_fX2, distX);
	FindDistToRange(Y, m_fY1, m_fY2, distY);
	return SQR(distX) + SQR(distY);
}

float CGarage::CalcSmallestDistToGarageDoorSquared(float X, float Y)
{
	float dist1 = 10000000.0f;
	float dist2 = 10000000.0f;
	if (m_pDoor1)
		dist1 = SQR(m_fDoor1X - X) + SQR(m_fDoor1Y - Y);
	if (m_pDoor2)
		dist2 = SQR(m_fDoor2X - X) + SQR(m_fDoor2Y - Y);
	return Min(dist1, dist2);
}
