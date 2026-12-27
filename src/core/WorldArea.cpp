#include "common.h"
#include "Camera.h"
#include "CarCtrl.h"
#include "CopPed.h"
#include "CutsceneMgr.h"
#include "DMAudio.h"
#include "EventList.h"
#include "Explosion.h"
#include "Fire.h"
#include "Garages.h"
#include "Glass.h"
#include "Messages.h"
#include "ModelIndices.h"
#include "ParticleObject.h"
#include "Population.h"
#include "ProjectileInfo.h"
#include "Record.h"
#include "References.h"
#include "Replay.h"
#include "RpAnimBlend.h"
#include "Shadows.h"
#include "TempColModels.h"
#include "WaterLevel.h"
#include "World.h"

static void
RemovePassengers(CVehicle *pVehicle)
{
	for(int32 j = 0; j < pVehicle->m_nNumMaxPassengers; ++j) {
		if(pVehicle->pPassengers[j]) {
			CPopulation::RemovePed(pVehicle->pPassengers[j]);
			pVehicle->pPassengers[j] = nil;
			--pVehicle->m_nNumPassengers;
		}
	}
}

static void
RemoveVehicleOccupants(CVehicle *pVehicle)
{
	if(pVehicle->pDriver) {
		CPopulation::RemovePed(pVehicle->pDriver);
		pVehicle->pDriver = nil;
	}
	for(int32 j = 0; j < pVehicle->m_nNumMaxPassengers; ++j) {
		if(pVehicle->pPassengers[j]) {
			CPopulation::RemovePed(pVehicle->pPassengers[j]);
			pVehicle->pPassengers[j] = nil;
			--pVehicle->m_nNumPassengers;
		}
	}
}

static bool
ShouldRemoveVehicle(CVehicle *pVehicle, const CVector &pos, float radius)
{
	return pVehicle && CVector2D(pVehicle->GetPosition() - pos).MagnitudeSqr() < SQR(radius) &&
		!pVehicle->bIsLocked && pVehicle->CanBeDeleted();
}

static void
RemoveVehiclesObjectsAndFires(const CVector &pos, float radius)
{
	CVehiclePool *VehiclePool = CPools::GetVehiclePool();
	for(int32 i = 0; i < VehiclePool->GetSize(); i++) {
		CVehicle *pVehicle = VehiclePool->GetSlot(i);
		if(ShouldRemoveVehicle(pVehicle, pos, radius)) {
			RemoveVehicleOccupants(pVehicle);
			CCarCtrl::RemoveFromInterestingVehicleList(pVehicle);
			CWorld::Remove(pVehicle);
			delete pVehicle;
		}
	}
	CObject::DeleteAllTempObjectsInArea(pos, radius);
	gFireManager.ExtinguishPoint(pos, radius);
}

static bool
ShouldRemovePed(CPed *pPed, const CVector &pos, float radius)
{
	return pPed && !pPed->IsPlayer() && pPed->CanBeDeleted() &&
		CVector2D(pPed->GetPosition() - pos).MagnitudeSqr() < SQR(radius);
}

void
CWorld::ClearExcitingStuffFromArea(const CVector &pos, float radius, bool bRemoveProjectilesAndTidyUpShadows)
{
	CPedPool *pedPool = CPools::GetPedPool();
	for(int32 i = 0; i < pedPool->GetSize(); i++) {
		CPed *pPed = pedPool->GetSlot(i);
		if(ShouldRemovePed(pPed, pos, radius)) {
			CPopulation::RemovePed(pPed);
		}
	}
	RemoveVehiclesObjectsAndFires(pos, radius);
	ExtinguishAllCarFiresInArea(pos, radius);
	CExplosion::RemoveAllExplosionsInArea(pos, radius);
	if(bRemoveProjectilesAndTidyUpShadows) {
		CProjectileInfo::RemoveAllProjectiles();
		CShadows::TidyUpShadows();
	}
}

static void
RemoveCarWithPassengers(CVehicle *pVehicle)
{
	RemovePassengers(pVehicle);
	CCarCtrl::RemoveFromInterestingVehicleList(pVehicle);
	CWorld::Remove(pVehicle);
	delete pVehicle;
}

static bool
IsBetween(float value, float min, float max)
{
	return value > min && value < max;
}

static bool
IsInArea(const CVector &position, float x1, float y1, float x2, float y2)
{
	return IsBetween(position.x, x1, x2) && IsBetween(position.y, y1, y2);
}

static bool
IsInRange(float value, float min, float max)
{
	return value >= min && value <= max;
}

static bool
IsInBox(const CVector &position, float x1, float y1, float z1, float x2, float y2, float z2)
{
	return IsInRange(position.x, x1, x2) && IsInRange(position.y, y1, y2) && IsInRange(position.z, z1, z2);
}

static bool
CanClearCar(CVehicle *pVehicle)
{
	return !pVehicle->bIsLocked && pVehicle->CanBeDeleted();
}

static void
RemoveDriver(CVehicle *pVehicle)
{
	if(pVehicle->pDriver) {
		CPopulation::RemovePed(pVehicle->pDriver);
		pVehicle->pDriver = nil;
	}
}

void
CWorld::ClearCarsFromArea(float x1, float y1, float z1, float x2, float y2, float z2)
{
	CVehiclePool *pVehiclePool = CPools::GetVehiclePool();
	for(int32 i = 0; i < pVehiclePool->GetSize(); i++) {
		CVehicle *pVehicle = CPools::GetVehiclePool()->GetSlot(i);
		if(pVehicle) {
			const CVector &position = pVehicle->GetPosition();
			if(IsInBox(position, x1, y1, z1, x2, y2, z2) && CanClearCar(pVehicle)) {
				RemoveDriver(pVehicle);
				RemoveCarWithPassengers(pVehicle);
			}
		}
	}
}

static bool
CanClearPed(CPed *pPed)
{
	return !pPed->IsPlayer() && pPed->CanBeDeleted();
}

void
CWorld::ClearPedsFromArea(float x1, float y1, float z1, float x2, float y2, float z2)
{
	CPedPool *pPedPool = CPools::GetPedPool();
	for(int32 i = 0; i < pPedPool->GetSize(); i++) {
		CPed *pPed = CPools::GetPedPool()->GetSlot(i);
		if(pPed) {
			const CVector &position = pPed->GetPosition();
			if(CanClearPed(pPed) && IsInBox(position, x1, y1, z1, x2, y2, z2)) {
				CPopulation::RemovePed(pPed);
			}
		}
	}
}

void
CWorld::CallOffChaseForArea(float x1, float y1, float x2, float y2)
{
	AdvanceCurrentScanCode();
	float fStartX = x1 - 10.0f;
	float fStartY = y1 - 10.0f;
	float fEndX = x2 + 10.0f;
	float fEndY = y2 + 10.0f;
	const int32 nStartX = Max(GetSectorIndexX(fStartX), 0);
	const int32 nStartY = Max(GetSectorIndexY(fStartY), 0);
	const int32 nEndX = Min(GetSectorIndexX(fEndX), NUMSECTORS_X - 1);
	const int32 nEndY = Min(GetSectorIndexY(fEndY), NUMSECTORS_Y - 1);
	for(int32 y = nStartY; y <= nEndY; y++) {
		for(int32 x = nStartX; x <= nEndX; x++) {
			CSector *pSector = GetSector(x, y);
			CallOffChaseForAreaSectorListVehicles(pSector->m_lists[ENTITYLIST_VEHICLES], x1, y1, x2,
			                                              y2, fStartX, fStartY, fEndX, fEndY);
			CallOffChaseForAreaSectorListVehicles(pSector->m_lists[ENTITYLIST_VEHICLES_OVERLAP], x1,
			                                              y1, x2, y2, fStartX, fStartY, fEndX, fEndY);
			CallOffChaseForAreaSectorListPeds(pSector->m_lists[ENTITYLIST_PEDS], x1, y1, x2, y2);
			CallOffChaseForAreaSectorListPeds(pSector->m_lists[ENTITYLIST_PEDS_OVERLAP], x1, y1, x2,
			                                          y2);
		}
	}
}

static void
StopVehicleAtArea(CVehicle *pVehicle, float x1, float y1, float x2, float y2)
{
	if(pVehicle->GetPosition().x <= (x1 + x2) * 0.5f)
		pVehicle->m_vecMoveSpeed.x = Min(pVehicle->m_vecMoveSpeed.x, 0.0f);
	else
		pVehicle->m_vecMoveSpeed.x = Max(pVehicle->m_vecMoveSpeed.x, 0.0f);
	if(pVehicle->GetPosition().y <= (y1 + y2) * 0.5f)
		pVehicle->m_vecMoveSpeed.y = Min(pVehicle->m_vecMoveSpeed.y, 0.0f);
	else
		pVehicle->m_vecMoveSpeed.y = Max(pVehicle->m_vecMoveSpeed.y, 0.0f);
}

static bool
IsChaseMission(uint8 carMission)
{
	return carMission == MISSION_RAMPLAYER_FARAWAY || carMission == MISSION_RAMPLAYER_CLOSE ||
	       carMission == MISSION_BLOCKPLAYER_FARAWAY || carMission == MISSION_BLOCKPLAYER_CLOSE;
}

static bool
OverlapsRange(float value, float fRadius, float min, float max)
{
	return value + fRadius > min && value - fRadius < max;
}

static bool
IsPoliceCarInChase(uint8 carMission, CVehicle *pVehicle)
{
	return pVehicle->bIsLawEnforcer &&
		IsChaseMission(carMission);
}

static void
CallOffChaseOfVehicle(CVehicle *pVehicle, float x1, float y1, float x2, float y2)
{
	pVehicle->AutoPilot.m_nTimeTempAction = CTimer::GetTimeInMilliseconds() + 2000;
	CColModel *pColModel = pVehicle->GetColModel();
	bool bInsideSphere = false;
	for(int32 i = 0; i < pColModel->numSpheres; i++) {
		CVector pos = pVehicle->GetMatrix() * pColModel->spheres[i].center;
		float fRadius = pColModel->spheres[i].radius;
		if(OverlapsRange(pos.x, fRadius, x1, x2) && OverlapsRange(pos.y, fRadius, y1, y2))
			bInsideSphere = true;
		// Maybe break the loop when bInsideSphere is set to true?
	}
	if(bInsideSphere)
		StopVehicleAtArea(pVehicle, x1, y1, x2, y2);
}

void
CWorld::CallOffChaseForAreaSectorListVehicles(CPtrList &list, float x1, float y1, float x2, float y2, float fStartX,
                                              float fStartY, float fEndX, float fEndY)
{
	for(CPtrNode *pNode = list.first; pNode; pNode = pNode->next) {
		CVehicle *pVehicle = (CVehicle *)pNode->item;
		if(pVehicle->m_scanCode != GetCurrentScanCode()) {
			pVehicle->m_scanCode = GetCurrentScanCode();
			const CVector &vehiclePos = pVehicle->GetPosition();
			uint8 carMission = pVehicle->AutoPilot.m_nCarMission;
			if(pVehicle != FindPlayerVehicle() && IsInArea(vehiclePos, fStartX, fStartY, fEndX, fEndY) &&
			   IsPoliceCarInChase(carMission, pVehicle)) {
				CallOffChaseOfVehicle(pVehicle, x1, y1, x2, y2);
			}
		}
	}
}

static void
StopChaseOfPed(CPed *pPed)
{
	if(pPed->IsPedInControl()) {
		if(pPed->m_nPedType == PEDTYPE_COP)
			((CCopPed *)pPed)->ClearPursuit();
		else
			pPed->SetIdle();
		pPed->SetObjective(OBJECTIVE_NONE);
	} else {
		pPed->m_prevObjective = OBJECTIVE_NONE;
		pPed->m_nLastPedState = PED_IDLE;
	}
}

static bool
IsPedChasingPlayer(CPed *pPed)
{
	return (pPed->m_pedInObjective == FindPlayerPed() ||
		pPed->m_carInObjective && pPed->m_carInObjective == FindPlayerVehicle()) &&
		pPed->m_nPedState != PED_DEAD && pPed->m_nPedState != PED_DIE &&
		(pPed->m_objective == OBJECTIVE_KILL_CHAR_ON_FOOT ||
		pPed->m_objective == OBJECTIVE_ENTER_CAR_AS_DRIVER ||
		pPed->m_objective == OBJECTIVE_KILL_CHAR_ANY_MEANS);
}

static bool
IsNotWithPlayer(CPed *pPed)
{
	return pPed != FindPlayerPed() && pPed->m_leader != FindPlayerPed();
}

void
CWorld::CallOffChaseForAreaSectorListPeds(CPtrList &list, float x1, float y1, float x2, float y2)
{
	for(CPtrNode *pNode = list.first; pNode; pNode = pNode->next) {
		CPed *pPed = (CPed *)pNode->item;
		const CVector &pedPos = pPed->GetPosition();
		if(pPed->m_scanCode != GetCurrentScanCode()) {
			pPed->m_scanCode = GetCurrentScanCode();
			if(IsNotWithPlayer(pPed) && IsInArea(pedPos, x1, y1, x2, y2) &&
			   IsPedChasingPlayer(pPed)) {
				StopChaseOfPed(pPed);
			}
		}
	}
}

void
CWorld::ExtinguishAllCarFiresInArea(CVector point, float range)
{
	int poolSize = CPools::GetVehiclePool()->GetSize();
	for(int poolIndex = 0; poolIndex < poolSize; poolIndex++) {
		CVehicle *veh = CPools::GetVehiclePool()->GetSlot(poolIndex);
		if(veh) {
			if((point - veh->GetPosition()).MagnitudeSqr() < sq(range)) veh->ExtinguishCarFire();
		}
	}
}
