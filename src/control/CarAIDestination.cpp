#include "common.h"

#include "CarAI.h"

#include "Accident.h"
#include "CarCtrl.h"
#include "Fire.h"
#include "CarAIDestination.h"

static void
DriveOnWithoutSiren(CVehicle *pVehicle)
{
	CCarCtrl::JoinCarWithRoadSystem(pVehicle);
	pVehicle->AutoPilot.m_nCarMission = MISSION_CRUISE;
	pVehicle->m_bSirenOrAlarm = false;
	pVehicle->AutoPilot.m_nCruiseSpeed = 17;
}

static void
TakeAmbulanceOffDuty(CVehicle *pVehicle)
{
	if (pVehicle->bIsAmbulanceOnDuty){
		pVehicle->bIsAmbulanceOnDuty = false;
		--CCarCtrl::NumAmbulancesOnDuty;
	}
}

static void
StopAmbulance(CVehicle *pVehicle)
{
	float distance = 30.0f;
	if (gAccidentManager.FindNearestAccident(pVehicle->AutoPilot.m_vecDestinationCoors, &distance)){
		CCarAI::TellOccupantsToLeaveCar(pVehicle);
		pVehicle->AutoPilot.m_nCarMission = MISSION_STOP_FOREVER;
	}else{
		DriveOnWithoutSiren(pVehicle);
		TakeAmbulanceOffDuty(pVehicle);
	}
}

static void
StopFireTruck(CVehicle *pVehicle)
{
	float distance = 30.0f;
	if (gFireManager.FindNearestFire(pVehicle->AutoPilot.m_vecDestinationCoors, &distance)) {
		CCarAI::TellOccupantsToLeaveCar(pVehicle);
		pVehicle->AutoPilot.m_nCarMission = MISSION_STOP_FOREVER;
	}
	else {
		DriveOnWithoutSiren(pVehicle);
		if (pVehicle->bIsFireTruckOnDuty) {
			pVehicle->bIsFireTruckOnDuty = false;
			--CCarCtrl::NumFiretrucksOnDuty;
		}
	}
}

static bool
ShouldTakeRoads(CVehicle *pVehicle, float distance)
{
	return distance > CCarAI::FindSwitchDistanceFarNormalVehicle(pVehicle) &&
		!pVehicle->AutoPilot.m_bIgnorePathfinding && (CTimer::GetFrameCounter() & 7) == 0;
}

static void
TakeRoads(CVehicle *pVehicle, eCarMission straightMission, eCarMission roadMission)
{
	pVehicle->AutoPilot.m_nTempAction = TEMPACT_NONE;
	pVehicle->AutoPilot.m_nCarMission = (CCarCtrl::JoinCarWithRoadSystemGotoCoors(pVehicle, pVehicle->AutoPilot.m_vecDestinationCoors, true)) ?
		straightMission : roadMission;
}

static bool
IsOnEmergencyDuty(CVehicle *pVehicle)
{
	return (pVehicle->bIsAmbulanceOnDuty || pVehicle->bIsFireTruckOnDuty);
}

void
DriveStraightToPlace(CVehicle *pVehicle)
{
	float distance = (pVehicle->AutoPilot.m_vecDestinationCoors - pVehicle->GetPosition()).Magnitude2D();
	if (IsOnEmergencyDuty(pVehicle) && distance < 20.0f)
		pVehicle->AutoPilot.m_nCarMission = MISSION_EMERGENCYVEHICLE_STOP;
	if (distance < 5.0f){
		pVehicle->AutoPilot.m_nCarMission = MISSION_NONE;
		pVehicle->AutoPilot.m_nTempAction = TEMPACT_NONE;
	}
	else if (ShouldTakeRoads(pVehicle, distance)){
		TakeRoads(pVehicle, MISSION_GOTOCOORDS_STRAIGHT, MISSION_GOTOCOORDS);
	}
}

void
StopEmergencyVehicle(CVehicle *pVehicle)
{
	if (pVehicle->GetMoveSpeed().Magnitude2D() < 0.01f){
		if (pVehicle->bIsAmbulanceOnDuty){
			StopAmbulance(pVehicle);
		}
		if (pVehicle->bIsFireTruckOnDuty) {
			StopFireTruck(pVehicle);
		}
	}
}

void
DriveStraightToExactPlace(CVehicle *pVehicle)
{
	float distance = (pVehicle->AutoPilot.m_vecDestinationCoors - pVehicle->GetPosition()).Magnitude2D();
	if (distance < 1.0f) {
		pVehicle->AutoPilot.m_nCarMission = MISSION_NONE;
		pVehicle->AutoPilot.m_nTempAction = TEMPACT_NONE;
	}
	else if (ShouldTakeRoads(pVehicle, distance)) {
		TakeRoads(pVehicle, MISSION_GOTO_COORDS_STRAIGHT_ACCURATE, MISSION_GOTOCOORDS_ACCURATE);
	}
}
