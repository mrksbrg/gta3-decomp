#include "common.h"

#include "CarCtrl.h"

#include "CutsceneMgr.h"
#include "General.h"
#include "Ped.h"
#include "PlayerInfo.h"
#include "PlayerPed.h"
#include "Vehicle.h"
#include "World.h"

#define VEHICLE_HEIGHT_DIFF_TO_CONSIDER_WEAVING 4.0f
#define PED_HEIGHT_DIFF_TO_CONSIDER_WEAVING 4.0f
#define OBJECT_HEIGHT_DIFF_TO_CONSIDER_WEAVING 8.0f
#define WIDTH_COEF_TO_WEAVE_SAFELY 1.2f
#define OBJECT_WIDTH_TO_WEAVE 0.3f
#define PED_WIDTH_TO_WEAVE 0.8f

struct SearchArea
{
	float x_inf;
	float y_inf;
	float x_sup;
	float y_sup;
};

static bool
IsOutsideArea(const CVector& position, const SearchArea &area)
{
	return position.x < area.x_inf || position.x > area.x_sup ||
		position.y < area.y_inf || position.y > area.y_sup;
}

static bool
IsSkippedWhenWeaving(CEntity* pEntity, CPhysical* pTarget)
{
	return pEntity->m_scanCode == CWorld::GetCurrentScanCode() || !pEntity->bUsesCollision || pEntity == pTarget;
}

void CCarCtrl::WeaveThroughCarsSectorList(CPtrList& lst, CVehicle* pVehicle, CPhysical* pTarget, float x_inf, float y_inf, float x_sup, float y_sup, float* pAngleToWeaveLeft, float* pAngleToWeaveRight)
{
	for (CPtrNode* pNode = lst.first; pNode != nil; pNode = pNode->next) {
		CVehicle* pTestVehicle = (CVehicle*)pNode->item;
		if (IsSkippedWhenWeaving(pTestVehicle, pTarget))
			continue;
		pTestVehicle->m_scanCode = CWorld::GetCurrentScanCode();
		if (IsOutsideArea(pTestVehicle->GetBoundCentre(), { x_inf, y_inf, x_sup, y_sup }) ||
			Abs(pTestVehicle->GetPosition().z - pVehicle->GetPosition().z) >= VEHICLE_HEIGHT_DIFF_TO_CONSIDER_WEAVING)
			continue;
		if (pTestVehicle != pVehicle)
			WeaveForOtherCar(pTestVehicle, pVehicle, pAngleToWeaveLeft, pAngleToWeaveRight);
	}
}

void CCarCtrl::WeaveThroughPedsSectorList(CPtrList& lst, CVehicle* pVehicle, CPhysical* pTarget, float x_inf, float y_inf, float x_sup, float y_sup, float* pAngleToWeaveLeft, float* pAngleToWeaveRight)
{
	for (CPtrNode* pNode = lst.first; pNode != nil; pNode = pNode->next) {
		CPed* pPed = (CPed*)pNode->item;
		if (IsSkippedWhenWeaving(pPed, pTarget))
			continue;
		pPed->m_scanCode = CWorld::GetCurrentScanCode();
		if (IsOutsideArea(pPed->GetPosition(), { x_inf, y_inf, x_sup, y_sup }) ||
			Abs(pPed->GetPosition().z - pVehicle->GetPosition().z) >= PED_HEIGHT_DIFF_TO_CONSIDER_WEAVING)
			continue;
		if (pPed->m_pCurSurface != pVehicle)
			WeaveForPed(pPed, pVehicle, pAngleToWeaveLeft, pAngleToWeaveRight);
	}

}

void CCarCtrl::WeaveThroughObjectsSectorList(CPtrList& lst, CVehicle* pVehicle, float x_inf, float y_inf, float x_sup, float y_sup, float* pAngleToWeaveLeft, float* pAngleToWeaveRight)
{
	for (CPtrNode* pNode = lst.first; pNode != nil; pNode = pNode->next) {
		CObject* pObject = (CObject*)pNode->item;
		if (IsSkippedWhenWeaving(pObject, nil))
			continue;
		pObject->m_scanCode = CWorld::GetCurrentScanCode();
		if (IsOutsideArea(pObject->GetPosition(), { x_inf, y_inf, x_sup, y_sup }) ||
			Abs(pObject->GetPosition().z - pVehicle->GetPosition().z) >= OBJECT_HEIGHT_DIFF_TO_CONSIDER_WEAVING)
			continue;
		if (pObject->GetUp().z > 0.9f)
			WeaveForObject(pObject, pVehicle, pAngleToWeaveLeft, pAngleToWeaveRight);
	}
}

