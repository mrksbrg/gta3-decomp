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

// The seat on the other side of a car, and the door that a ped takes to get out
struct SeatBeside
{
	bool isTaken;
	CPed *pedOnIt;
	uint32 doorNode;
};

static void
FindDriverBeside(CVehicle *veh, SeatBeside &seat)
{
	if (IsDriverSeatTaken(veh)) {
		seat.pedOnIt = veh->pDriver;
		seat.isTaken = true;
	} else
		seat.doorNode = CAR_DOOR_LF;
}

static void
FindFrontPassengerBeside(CVehicle *veh, SeatBeside &seat)
{
	if (IsFrontPassengerSeatTaken(veh)) {
		seat.pedOnIt = veh->pPassengers[0];
		seat.isTaken = true;
	} else
		seat.doorNode = CAR_DOOR_RF;
}

static void
FindSeatBeside(CVehicle *veh, SeatBeside &seat)
{
	switch (seat.doorNode) {
		case CAR_DOOR_RF:
			FindDriverBeside(veh, seat);
			break;
		case CAR_DOOR_RR:
			if (IsRearLeftSeatTaken(veh)) {
				seat.pedOnIt = veh->pPassengers[1];
				seat.isTaken = true;
			} else
				seat.doorNode = CAR_DOOR_LR;

			break;
		case CAR_DOOR_LF:
			FindFrontPassengerBeside(veh, seat);
			break;
		case CAR_DOOR_LR:
			if (IsRearRightSeatTaken(veh)) {
				seat.pedOnIt = (CPed*)veh->pPassengers[2];
				seat.isTaken = true;
			} else
				seat.doorNode = CAR_DOOR_RR;

			break;
		default:
			break;
	}
}

static bool
MovesToOtherDoor(CPed *ped, CVehicle *veh, uint32 &optedDoorNode)
{
	SeatBeside seat = { false, nil, optedDoorNode };
	FindSeatBeside(veh, seat);
	optedDoorNode = seat.doorNode;
	if (StaysBesideSomeone(ped, seat.isTaken, seat.pedOnIt, optedDoorNode))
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
