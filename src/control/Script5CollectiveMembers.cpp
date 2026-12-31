#include "common.h"

#include "Script.h"
#include "ScriptCommands.h"
#include "Pools.h"
#include "World.h"
#include "main.h"

#ifdef GTA_SCRIPT_COLLECTIVE
static bool
CanJoinCollective(CPed* pPed)
{
	return pPed && !pPed->IsPlayer() && pPed->CharCreatedBy != MISSION_CHAR && pPed->m_nPedType != PEDTYPE_COP;
}
#endif

#ifdef GTA_SCRIPT_COLLECTIVE
static void
AddPassengerToCollective(CPed* pPassenger, int colIndex)
{
	if (CanJoinCollective(pPassenger)) {
		int index = CTheScripts::FindFreeSlotInCollectiveArray();
		if (index > -1) {
			CTheScripts::CollectiveArray[index].colIndex = colIndex;
			CTheScripts::CollectiveArray[index].pedIndex = CPools::GetPedPool()->GetIndex(pPassenger);
		}
	}
}
#endif

#ifdef GTA_SCRIPT_COLLECTIVE
static void
AddOccupantsToCollective(CVehicle* pVehicle, int colIndex)
{
	CPed* pDriver = pVehicle->pDriver;
	AddPassengerToCollective(pDriver, colIndex);
	for (int i = 0; i < pVehicle->m_nNumMaxPassengers; i++) {
		CPed* pPassenger = pVehicle->pPassengers[i];
		AddPassengerToCollective(pPassenger, colIndex);
	}
}
#endif

#ifdef GTA_SCRIPT_COLLECTIVE
int CTheScripts::AddPedsInVehicleToCollective(int index)
{
	int colIndex = NextFreeCollectiveIndex;
	AdvanceCollectiveIndex();
	CVehicle* pVehicle = CPools::GetVehiclePool()->GetAt(index);
	script_assert(pVehicle);
	AddOccupantsToCollective(pVehicle, colIndex);
	return colIndex;
}
#endif

#ifdef GTA_SCRIPT_COLLECTIVE
int CTheScripts::AddPedsInAreaToCollective(float x, float y, float z, float radius)
{
	int16 numFound;
	CEntity* pEntities[64];
	int colIndex = NextFreeCollectiveIndex;
	AdvanceCollectiveIndex();
	CWorld::FindObjectsInRange(CVector(x, y, z), { radius, true, &numFound, 64, pEntities }, { false, true, true, false, false });
	for (int16 i = 0; i < numFound; i++) {
		if (pEntities[i]->GetType() == ENTITY_TYPE_PED) {
			CPed* pPed = (CPed*)pEntities[i];
			AddPassengerToCollective(pPed, colIndex);
		}
		else if (pEntities[i]->GetType() == ENTITY_TYPE_VEHICLE) {
			CVehicle* pVehicle = (CVehicle*)pEntities[i];
			AddOccupantsToCollective(pVehicle, colIndex);
		}
	}
	return colIndex;
}
#endif

#ifdef GTA_SCRIPT_COLLECTIVE
int CTheScripts::FindFreeSlotInCollectiveArray()
{
	for (int i = 0; i < MAX_NUM_COLLECTIVES; i++) {
		if (CollectiveArray[i].colIndex == -1)
			return i;
	}
	return -1;
}
#endif

