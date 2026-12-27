#include "common.h"

#include "Garages.h"
#include "main.h"
#include "ModelIndices.h"
#include "PlayerPed.h"
#include "Replay.h"
#include "Vehicle.h"
#include "World.h"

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
