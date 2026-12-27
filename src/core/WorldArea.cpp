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
IsInRange(float value, float min, float max)
{
	return value >= min && value <= max;
}

static bool
IsInBox(const CVector &position, const CAreaToClear &area)
{
	return IsInRange(position.x, area.x1, area.x2) && IsInRange(position.y, area.y1, area.y2) && IsInRange(position.z, area.z1, area.z2);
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
			if(IsInBox(position, { x1, y1, z1, x2, y2, z2 }) && CanClearCar(pVehicle)) {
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
			if(CanClearPed(pPed) && IsInBox(position, { x1, y1, z1, x2, y2, z2 })) {
				CPopulation::RemovePed(pPed);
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
