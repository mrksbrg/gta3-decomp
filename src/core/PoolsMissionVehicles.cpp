#include "common.h"
#include "Pools.h"
#include "CarCtrl.h"
#include "GenericGameStorage.h"
#include "SaveBuf.h"
#include "Streaming.h"
#include "World.h"
#include "PoolsMissionVehicles.h"

bool
HasPassenger(CVehicle *pVehicle)
{
	bool bHasPassenger = false;
	for (int j = 0; j < ARRAY_SIZE(pVehicle->pPassengers); j++) {
		if (pVehicle->pPassengers[j])
			bHasPassenger = true;
	}
	return bHasPassenger;
}

bool
IsVehicleEmpty(CVehicle *pVehicle, bool bHasPassenger)
{
	return !pVehicle->pDriver && !bHasPassenger;
}

#ifdef MISSION_REPLAY
bool
IsKeptInSave(CVehicle *pVehicle, bool bForceSaving)
{
	return pVehicle->VehicleCreatedBy == MISSION_VEHICLE || bForceSaving;
}
#endif

#ifdef MISSION_REPLAY
bool
IsCarOfQuickSave(CVehicle *pVehicle)
{
	return CWorld::Players[CWorld::PlayerInFocus].m_pPed->m_pMyVehicle == pVehicle && IsQuickSave;
}
#endif

#ifdef MISSION_REPLAY
static void
CountKeptVehicle(CVehicle *pVehicle, bool bForceSaving, int &nNumCars, int &nNumBoats)
{
	if (pVehicle->IsCar() && IsKeptInSave(pVehicle, bForceSaving))
		++nNumCars;
	if (pVehicle->IsBoat() && IsKeptInSave(pVehicle, bForceSaving))
		++nNumBoats;
}
#endif

static void
CountMissionVehicle(CVehicle *pVehicle, int &nNumCars, int &nNumBoats)
{
	bool bHasPassenger = HasPassenger(pVehicle);
#ifdef MISSION_REPLAY
	bool bForceSaving = IsCarOfQuickSave(pVehicle);
#ifdef FIX_BUGS
	if ((IsVehicleEmpty(pVehicle, bHasPassenger)) || bForceSaving) {
#else
	if (IsVehicleEmpty(pVehicle, bHasPassenger)) {
#endif
		CountKeptVehicle(pVehicle, bForceSaving, nNumCars, nNumBoats);
#else
	if (IsVehicleEmpty(pVehicle, bHasPassenger)) {
		if (pVehicle->IsCar() && pVehicle->VehicleCreatedBy == MISSION_VEHICLE)
			++nNumCars;
		if (pVehicle->IsBoat() && pVehicle->VehicleCreatedBy == MISSION_VEHICLE)
			++nNumBoats;
#endif
	}
}

void
CountMissionVehicles(int nPoolSize, int &nNumCars, int &nNumBoats)
{
	for (int i = 0; i < nPoolSize; i++) {
		CVehicle* pVehicle = CPools::GetVehiclePool()->GetSlot(i);
		if (!pVehicle)
			continue;
		CountMissionVehicle(pVehicle, nNumCars, nNumBoats);
	}
}
