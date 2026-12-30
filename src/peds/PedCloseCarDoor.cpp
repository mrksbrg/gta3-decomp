#include "common.h"
#include "main.h"
#include "RpAnimBlend.h"
#include "Ped.h"
#include "AnimBlendAssociation.h"
#include "Pad.h"
#include "CopPed.h"
#include "WaterLevel.h"
#include "Cranes.h"
#include "Automobile.h"
#include "DMAudio.h"
#include "PlayerPed.h"

static void
StopAnim(CAnimBlendAssociation *animAssoc)
{
	if (animAssoc)
		animAssoc->blendDelta = -1000.0f;
}

static bool
CanSitDownAtOnce(CPed *ped, CAutomobile *veh, eDoors door)
{
	return door == DOOR_FRONT_LEFT || ped->m_objective == OBJECTIVE_ENTER_CAR_AS_PASSENGER || veh->bIsBus;
}

static void
CloseSwingingDoor(CAutomobile *veh, eDoors door)
{
	if (veh->Damage.GetDoorStatus(door) == DOOR_STATUS_SWINGING)
		veh->Damage.SetDoorStatus(door, DOOR_STATUS_OK);
}

static void
SwingDoorWhileClosing(CPed *ped, CAutomobile *veh)
{
	if (!veh->bIsBus)
		veh->ProcessOpenDoor(ped->m_vehDoor, ANIM_STD_CAR_CLOSE_DOOR_LHS, 1.0f);
}

static void
LeaveCarAgain(CPed *ped, CVehicle *veh)
{
	ped->SetObjective(OBJECTIVE_LEAVE_CAR, veh);
	if (!ped->IsPlayer())
		ped->bFleeAfterExitingCar = true;

	ped->bUsePedNodeSeek = true;
	ped->m_pNextPathNode = nil;
}

static void
SitDownAndLeaveAgain(CPed *ped, CVehicle *veh)
{
	ped->m_objective = OBJECTIVE_ENTER_CAR_AS_PASSENGER;
	CPed::PedSetInCarCB(nil, ped);

	LeaveCarAgain(ped, veh);
}

static bool
IsDriverSeatTaken(CAutomobile *veh)
{
	return veh->m_nGettingInFlags & CAR_DOOR_FLAG_LF ||
		(veh->pDriver != nil &&
			(veh->pDriver->m_objective != OBJECTIVE_LEAVE_CAR
#ifdef VC_PED_PORTS
				&& veh->pDriver->m_objective != OBJECTIVE_LEAVE_CAR_AND_DIE
#endif
				|| !veh->IsRoomForPedToLeaveCar(CAR_DOOR_LF, nil)));
}

static bool
IsTakingOverCar(CPed *ped)
{
	return ped->m_objective == OBJECTIVE_ENTER_CAR_AS_DRIVER
#if defined VC_PED_PORTS || defined FIX_BUGS
		|| ped->m_nPedState == PED_CARJACK
#endif
		;
}

static void
EndCarJacking(CPed *ped, CAutomobile *veh)
{
	if (IsTakingOverCar(ped))
		veh->bIsBeingCarJacked = false;
}

static bool
CannotMoveOver(CPed *ped, CAutomobile *veh)
{
	return ped->m_vehDoor == CAR_DOOR_RF && IsDriverSeatTaken(veh);
}

static void
QuitUnlessDriving(CPed *ped)
{
#ifdef VC_PED_PORTS
	if (ped->m_nPedState != PED_DRIVING)
#endif
		ped->QuitEnteringCar();
}

// The door that a ped has closed, and what kind of car it is on
struct ClosedDoor
{
	eDoors door;
	bool isLow;
};

static void
SitDownOrMoveOver(CPed *ped, CAutomobile *veh, CAnimBlendAssociation *animAssoc, const ClosedDoor &closed)
{
	if (CanSitDownAtOnce(ped, veh, closed.door)) {
		CPed::PedSetInCarCB(nil, ped);
	} else if (CannotMoveOver(ped, veh)) {

		EndCarJacking(ped, veh);

		SitDownAndLeaveAgain(ped, veh);

	} else {
		StopAnim(animAssoc);

		if (closed.isLow)
			ped->m_pVehicleAnim = CAnimManager::AddAnimation(ped->GetClump(), ASSOCGRP_STD, ANIM_STD_CAR_SHUFFLE_LO_RHS);
		else
			ped->m_pVehicleAnim = CAnimManager::AddAnimation(ped->GetClump(), ASSOCGRP_STD, ANIM_STD_CAR_SHUFFLE_RHS);

		ped->m_pVehicleAnim->SetFinishCallback(CPed::PedSetInCarCB, ped);
	}
}

static eDoors
FindDoorToClose(CPed *ped)
{
	eDoors door;
	switch (ped->m_vehDoor) {
		case CAR_DOOR_RF: door = DOOR_FRONT_RIGHT; break;
		case CAR_DOOR_RR: door = DOOR_REAR_RIGHT; break;
		case CAR_DOOR_LF: door = DOOR_FRONT_LEFT; break;
		case CAR_DOOR_LR: door = DOOR_REAR_LEFT; break;
		default: assert(0);
	}
	return door;
}

void
CPed::PedAnimDoorCloseCB(CAnimBlendAssociation *animAssoc, void *arg)
{
	CPed *ped = (CPed*)arg;

	CAutomobile *veh = (CAutomobile*)(ped->m_pMyVehicle);
	
	if (!ped->IsNotInWreckedVehicle() || ped->DyingOrDead())
		return;

	if (ped->EnteringCar()) {
		bool isLow = !!veh->bLowVehicle;

		SwingDoorWhileClosing(ped, veh);

		eDoors door = FindDoorToClose(ped);

		CloseSwingingDoor(veh, door);

		SitDownOrMoveOver(ped, veh, animAssoc, { door, isLow });
	} else {
		QuitUnlessDriving(ped);
	}
}
