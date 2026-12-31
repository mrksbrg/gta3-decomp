#include "common.h"

#include "Script.h"
#include "ScriptCommands.h"

#include "Camera.h"
#include "CarCtrl.h"
#include "CivilianPed.h"
#include "CopPed.h"
#include "EmergencyPed.h"
#include "General.h"
#include "HandlingMgr.h"
#include "Messages.h"
#include "Population.h"
#include "Replay.h"
#include "Zones.h"

static void
PutOnGroundIfNoHeight(CVector &pos)
{
	if (pos.z <= MAP_Z_LOW_LIMIT)
		pos.z = CWorld::FindGroundZForCoord(pos.x, pos.y);
}

static CVehicle*
FindVehicleOfPed(CPed *ped)
{
	CVehicle* vehicle;
	if (ped->bInVehicle)
		vehicle = ped->m_pMyVehicle;
	else
		vehicle = nil;
	return vehicle;
}

struct MissionAtCar
{
	uint8 mission;
};

static const MissionAtCar aMissionsAtCar[] = {
	{ MISSION_RAMCAR_FARAWAY },
	{ MISSION_RAMCAR_CLOSE },
	{ MISSION_BLOCKCAR_FARAWAY },
	{ MISSION_BLOCKCAR_CLOSE },
	{ MISSION_BLOCKCAR_HANDBRAKESTOP },
};

static void
JoinRoadsToCoords(CVehicle *car)
{
	for (const MissionAtCar &atCar : aMissionsAtCar) {
		if (atCar.mission == car->AutoPilot.m_nCarMission) {
			CCarCtrl::JoinCarWithRoadSystemGotoCoors(car, car->AutoPilot.m_pTargetCar->GetPosition(), false);
			return;
		}
	}

	switch (car->AutoPilot.m_nCarMission) {
	case MISSION_GOTOCOORDS:
	case MISSION_GOTOCOORDS_STRAIGHT:
		CCarCtrl::JoinCarWithRoadSystemGotoCoors(car, car->AutoPilot.m_vecDestinationCoors, false);
		break;
	case MISSION_GOTOCOORDS_ACCURATE:
	case MISSION_GOTO_COORDS_STRAIGHT_ACCURATE:
		CCarCtrl::JoinCarWithRoadSystemGotoCoors(car, car->AutoPilot.m_vecDestinationCoors, false);
		break;
	default:
		break;
	}
}

static void
JoinRoadsForMission(CVehicle *car)
{
	switch (car->AutoPilot.m_nCarMission) {
	case MISSION_CRUISE:
		CCarCtrl::JoinCarWithRoadSystem(car);
		break;
	case MISSION_RAMPLAYER_FARAWAY:
	case MISSION_RAMPLAYER_CLOSE:
	case MISSION_BLOCKPLAYER_FARAWAY:
	case MISSION_BLOCKPLAYER_CLOSE:
	case MISSION_BLOCKPLAYER_HANDBRAKESTOP:
		CCarCtrl::JoinCarWithRoadSystemGotoCoors(car, FindPlayerCoors(), false);
		break;
	default:
		JoinRoadsToCoords(car);
		break;
	}
}

int8 CRunningScript::SetCarCoordinates()
{
	CollectParameters(&m_nIp, 4);
	CVehicle* car = CPools::GetVehiclePool()->GetAt(ScriptParams[0]);
	script_assert(car);
	CVector pos = *(CVector*)&ScriptParams[1];
	PutOnGroundIfNoHeight(pos);
	pos.z += car->GetDistanceFromCentreOfMassToBaseOfModel();
	car->SetIsStatic(false);
	/* Again weird usage of virtual functions. */
	if (car->IsBoat()) {
		car->Teleport(pos);
		CTheScripts::ClearSpaceForMissionEntity(pos, car);
	}
	else {
		car->Teleport(pos);
		CTheScripts::ClearSpaceForMissionEntity(pos, car);
		/* May the following be inlined CCarCtrl function? */
		JoinRoadsForMission(car);
	}
	return 0;
}

int8 CRunningScript::SetCharCoordinates(int32 command)
{
	CollectParameters(&m_nIp, 4);
	CPed* ped = CPools::GetPedPool()->GetAt(ScriptParams[0]);
	script_assert(ped);
	CVehicle* vehicle;
	vehicle = FindVehicleOfPed(ped);
	CVector pos = *(CVector*)&ScriptParams[1];
	PutOnGroundIfNoHeight(pos);
	/* The following block was once again written
	 * by someone not familiar with virtual functions.
	 * It doesn't require any ifs at all.
	 * To keep as close to original as possible, I'll keep it.
	 * Maybe there was more commented out/debug
	 * stuff, but I doubt it.
	 */
	if (!vehicle) {
		pos.z += ped->GetDistanceFromCentreOfMassToBaseOfModel();
		ped->Teleport(pos);
		CTheScripts::ClearSpaceForMissionEntity(pos, ped);
	}
	else if (vehicle->IsBoat()) {
		pos.z += vehicle->GetDistanceFromCentreOfMassToBaseOfModel();
		vehicle->Teleport(pos);
		CTheScripts::ClearSpaceForMissionEntity(pos, vehicle);
	}
	else {
		pos.z += vehicle->GetDistanceFromCentreOfMassToBaseOfModel();
		vehicle->Teleport(pos);
		CTheScripts::ClearSpaceForMissionEntity(pos, vehicle);
	}
	/* Short version of this command.
	 *
	 * CollectParameters(&m_nIp, 4);
	 * CPed* ped = CPools::GetPedPool()->GetAt(ScriptParams[0]);
	 * script_assert(ped);
	 * CEntity* entityToMove = ped->bInVehicle ? ped->m_pMyVehicle : ped;
	 * CVector pos = *(CVector*)&ScriptParams[1];
	 * if (pos.z <= MAP_Z_LOW_LIMIT)
	 *	pos.z = CWorld::FindGroundZForCoord(pos.x, pos.y);
	 * pos.z += entityToMove->GetDistanceFromCentreOfMassToBaseOfModel();
	 * entityToMove->Teleport(pos);
	 * CTheScripts::ClearSpaceForMissionEntity(pos, entityToMove);
	 *
	 */
	return 0;
}
