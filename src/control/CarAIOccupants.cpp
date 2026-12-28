#include "common.h"
#include "CarAI.h"
#include "Wanted.h"
#include "DMAudio.h"
#include "Pools.h"
#include "World.h"

static void
SetupThreePassengers(CVehicle *pVehicle)
{
	for (int i = 0; i < 3; i++)
		pVehicle->SetupPassenger(i);
}

static void
SetUpOfficers(CVehicle *pVehicle)
{
	pVehicle->SetUpDriver();
	if (FindPlayerPed()->m_pWanted->GetWantedLevel() > 1)
		pVehicle->SetupPassenger(0);
}

void CCarAI::AddPoliceCarOccupants(CVehicle* pVehicle)
{
	if (pVehicle->bOccupantsHaveBeenGenerated)
		return;
	pVehicle->bOccupantsHaveBeenGenerated = true;
	switch (pVehicle->GetModelIndex()){
	case MI_FBICAR:
	case MI_ENFORCER:
		pVehicle->SetUpDriver();
		SetupThreePassengers(pVehicle);
		return;
	case MI_POLICE:
	case MI_RHINO:
	case MI_BARRACKS:
		SetUpOfficers(pVehicle);
		return;
	default:
		return;
	}
}

void CCarAI::AddAmbulanceOccupants(CVehicle* pVehicle)
{
	pVehicle->SetUpDriver();
	pVehicle->SetupPassenger(1);
}

void CCarAI::AddFiretruckOccupants(CVehicle* pVehicle)
{
	pVehicle->SetUpDriver();
	pVehicle->SetupPassenger(0);
}

static void
TellDriverToLeaveCar(CVehicle *pVehicle)
{
	pVehicle->pDriver->SetObjective(OBJECTIVE_LEAVE_CAR, pVehicle);
	switch (pVehicle->GetModelIndex()) {
	case MI_FIRETRUCK:
	case MI_FBICAR:
	case MI_ENFORCER:
	case MI_BARRACKS:
	case MI_RHINO:
	case MI_POLICE:
		break;
	case MI_AMBULAN:
		pVehicle->pDriver->Say(SOUND_PED_LEAVE_VEHICLE);
		break;
	}
}

void CCarAI::TellOccupantsToLeaveCar(CVehicle* pVehicle)
{
	if (pVehicle->pDriver){
		TellDriverToLeaveCar(pVehicle);
	}
	int timer = 100;
	for (int i = 0; i < pVehicle->m_nNumMaxPassengers; i++){
		if (pVehicle->pPassengers[i]) {
			pVehicle->pPassengers[i]->SetObjective(OBJECTIVE_LEAVE_CAR, pVehicle);
		}
	}
}
