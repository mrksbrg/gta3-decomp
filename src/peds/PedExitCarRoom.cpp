#include "common.h"
#include "Ped.h"
#include "Automobile.h"
#include "PedExitCarRoom.h"

static bool
CannotUseSideSeat(CPed *ped, CPed *pedOnSideSeat)
{
	return !pedOnSideSeat || !ped->IsPlayer() && ped->CharCreatedBy != MISSION_CHAR;
}

static uint32
GetDoorOnOtherSide(uint32 optedDoorNode)
{
	switch (optedDoorNode) {
		case CAR_DOOR_RF:
			optedDoorNode = CAR_DOOR_LF;
			break;
		case CAR_DOOR_RR:
			optedDoorNode = CAR_DOOR_LR;
			break;
		case CAR_DOOR_LF:
			optedDoorNode = CAR_DOOR_RF;
			break;
		case CAR_DOOR_LR:
			optedDoorNode = CAR_DOOR_RR;
			break;
		default:
			break;
	}
	return optedDoorNode;
}

static bool
IsRandomPed(CPed *ped)
{
	return !ped->IsPlayer() && ped->CharCreatedBy != MISSION_CHAR;
}

static bool
IsDriverSeatTaken(CVehicle *veh)
{
	return veh->pDriver || veh->m_nGettingInFlags & CAR_DOOR_FLAG_LF;
}

static bool
IsRearLeftSeatTaken(CVehicle *veh)
{
	return veh->pPassengers[1] || veh->m_nGettingInFlags & CAR_DOOR_FLAG_LR;
}

static bool
IsFrontPassengerSeatTaken(CVehicle *veh)
{
	return veh->pPassengers[0] || veh->m_nGettingInFlags & CAR_DOOR_FLAG_RF;
}

static bool
IsRearRightSeatTaken(CVehicle *veh)
{
	return veh->pPassengers[2] || veh->m_nGettingInFlags & CAR_DOOR_FLAG_RR;
}

static bool
StaysBesideSomeone(CPed *ped, bool trySideSeat, CPed *pedOnSideSeat, uint32 &optedDoorNode)
{
	if (trySideSeat) {
		if (CannotUseSideSeat(ped, pedOnSideSeat))
			return true;

		optedDoorNode = GetDoorOnOtherSide(optedDoorNode);
	}
	return false;
}

static bool
MovesToOtherDoor(CPed *ped, CVehicle *veh, uint32 &optedDoorNode)
{
	bool trySideSeat = false;
	CPed *pedOnSideSeat = nil;
	switch (optedDoorNode) {
		case CAR_DOOR_RF:
			if (IsDriverSeatTaken(veh)) {
				pedOnSideSeat = veh->pDriver;
				trySideSeat = true;
			} else
				optedDoorNode = CAR_DOOR_LF;

			break;
		case CAR_DOOR_RR:
			if (IsRearLeftSeatTaken(veh)) {
				pedOnSideSeat = veh->pPassengers[1];
				trySideSeat = true;
			} else
				optedDoorNode = CAR_DOOR_LR;

			break;
		case CAR_DOOR_LF:
			if (IsFrontPassengerSeatTaken(veh)) {
				pedOnSideSeat = veh->pPassengers[0];
				trySideSeat = true;
			} else
				optedDoorNode = CAR_DOOR_RF;

			break;
		case CAR_DOOR_LR:
			if (IsRearRightSeatTaken(veh)) {
				pedOnSideSeat = (CPed*)veh->pPassengers[2];
				trySideSeat = true;
			} else
				optedDoorNode = CAR_DOOR_RR;

			break;
		default:
			break;
	}
	if (StaysBesideSomeone(ped, trySideSeat, pedOnSideSeat, optedDoorNode))
		return false;
	return true;
}

static bool
GetsOutWithoutRoom(CPed *ped, CVehicle *veh, uint32 optedDoorNode, bool &teleportNeeded)
{
	if (!veh->IsRoomForPedToLeaveCar(optedDoorNode, nil)) {
		if (IsRandomPed(ped))
			return false;

		teleportNeeded = true;
	}
	return true;
}

bool
FindsRoomToLeaveCar(CPed *ped, CVehicle *veh, uint32 &optedDoorNode, bool &teleportNeeded)
{
	bool thereIsRoom = veh->IsRoomForPedToLeaveCar(optedDoorNode, nil);
	if (veh->IsOnItsSide()) {
		teleportNeeded = true;
	} else if (!thereIsRoom) {
		if (!MovesToOtherDoor(ped, veh, optedDoorNode))
			return false;
		// ...
		// CVector exitPos = GetPositionToOpenCarDoor(veh, optedDoorNode);
		if (!GetsOutWithoutRoom(ped, veh, optedDoorNode, teleportNeeded))
			return false;
	}
	return true;
}
