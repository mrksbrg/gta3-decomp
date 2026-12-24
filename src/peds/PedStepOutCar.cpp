#include "common.h"
#include "main.h"
#include "Particle.h"
#include "RpAnimBlend.h"
#include "Ped.h"
#include "AnimBlendAssociation.h"
#include "PedPlacement.h"
#include "Pad.h"
#include "WaterLevel.h"
#include "Automobile.h"
#include "World.h"

static bool
HasMovementInput(CPad *pad)
{
	return pad->GetTarget()
	       || pad->NewState.LeftStickX
	       || pad->NewState.LeftStickY
	       || pad->NewState.DPadUp
	       || pad->NewState.DPadDown
	       || pad->NewState.DPadLeft
	       || pad->NewState.DPadRight;
}

static bool
WalksAwayAlready(CVehicle *veh, CPad *pad)
{
	return !pad->ArePlayerControlsDisabled() && veh->m_nDoorLock != CARLOCK_FORCE_SHUT_DOORS
		&& HasMovementInput(pad);
}

static bool
ShouldLeaveDoorOpen(CVehicle *veh, CPad *pad, bool engineIsIntact)
{
	return WalksAwayAlready(veh, pad)
		|| veh->bIsBus
		|| veh->m_pCarFire
		|| engineIsIntact;
}

static void
PlayCloseDoorAnim(CPed *ped, eDoors door)
{
	switch (door) {
		case DOOR_FRONT_LEFT:
			ped->m_pVehicleAnim = CAnimManager::AddAnimation(ped->GetClump(), ASSOCGRP_STD, ANIM_STD_CAR_CLOSE_LHS);
			break;
		case DOOR_FRONT_RIGHT:
			ped->m_pVehicleAnim = CAnimManager::AddAnimation(ped->GetClump(), ASSOCGRP_STD, ANIM_STD_CAR_CLOSE_RHS);
			break;
		case DOOR_REAR_LEFT:
			ped->m_pVehicleAnim = CAnimManager::AddAnimation(ped->GetClump(), ASSOCGRP_STD, ANIM_STD_CAR_CLOSE_LHS);
			break;
		case DOOR_REAR_RIGHT:
			ped->m_pVehicleAnim = CAnimManager::AddAnimation(ped->GetClump(), ASSOCGRP_STD, ANIM_STD_CAR_CLOSE_RHS);
			break;
		default:
			break;
	}
}

static bool
IsInHurryToLeave(CPed *ped)
{
	return ped->bFleeAfterExitingCar || ped->bGonnaKillTheCarJacker;
}

static bool
HasHighEngineStatus(CVehicle *veh)
{
	return veh->IsCar() && ((CAutomobile*)veh)->Damage.GetEngineStatus() >= 225;
}

static bool
CanDoorSwing(CVehicle *veh, eDoors door)
{
	return !veh->IsDoorMissing(door) && !veh->bIsBus;
}

static eDoors
GetDoorOfPed(CPed *ped)
{
	eDoors door;
	switch (ped->m_vehDoor) {
		case CAR_DOOR_RF:
			door = DOOR_FRONT_RIGHT;
			break;
		case CAR_DOOR_RR:
			door = DOOR_REAR_RIGHT;
			break;
		case CAR_DOOR_LF:
			door = DOOR_FRONT_LEFT;
			break;
		case CAR_DOOR_LR:
			door = DOOR_REAR_LEFT;
			break;
		default:
			break;
	}

	return door;
}

static int
GetPadOfPlayer(CPed *ped)
{
	int padNo;
	switch (ped->m_nPedType) {
		case PEDTYPE_PLAYER1:
			padNo = 0;
			break;
		case PEDTYPE_PLAYER2:
			padNo = 1;
			break;
		case PEDTYPE_PLAYER3:
			padNo = 2;
			break;
		case PEDTYPE_PLAYER4:
			padNo = 3;
			break;
	}

	return padNo;
}

static void
OpenDoorUnlessBus(CPed *ped, CVehicle *veh)
{
	if (!veh->bIsBus)
		veh->ProcessOpenDoor(ped->m_vehDoor, ANIM_STD_GETOUT_LHS, 1.0f);
}

static void
WakeCarAndOpenDoor(CPed *ped, CVehicle *veh)
{
	veh->m_nStaticFrames = 0;
	veh->m_vecMoveSpeed += CVector(0.001f, 0.001f, 0.001f);
	veh->m_vecTurnSpeed += CVector(0.001f, 0.001f, 0.001f);
	OpenDoorUnlessBus(ped, veh);
}

static void
DecideWhetherToCloseDoor(CPed *ped, CVehicle *veh, bool &closeDoor)
{
	int padNo;
	if (ped->IsPlayer()) {

		// BUG? This will cause crash if m_nPedType is bigger then 1, there are only 2 pads
		padNo = GetPadOfPlayer(ped);
		CPad* pad = CPad::GetPad(padNo);
		bool engineIsIntact = HasHighEngineStatus(veh);
		if (ShouldLeaveDoorOpen(veh, pad, engineIsIntact)) {
			closeDoor = false;
		}
	}
}

static void
LeaveDoorSwingingAndGetOut(CPed *ped, CVehicle *veh, eDoors door)
{
	if (CanDoorSwing(veh, door)) {
		((CAutomobile*)veh)->Damage.SetDoorStatus(door, DOOR_STATUS_SWINGING);
	}
	CPed::PedSetOutCarCB(nil, ped);
}

static void
StopAnim(CAnimBlendAssociation *animAssoc)
{
	if (animAssoc)
		animAssoc->blendDelta = -1000.0f;
}

static void
GetOutAfterAnim(CPed *ped)
{
	if (ped->m_pVehicleAnim)
		ped->m_pVehicleAnim->SetFinishCallback(CPed::PedSetOutCarCB, ped);
}

void
CPed::PedAnimStepOutCarCB(CAnimBlendAssociation* animAssoc, void* arg)
{
	CPed* ped = (CPed*)arg;

	CVehicle* veh = ped->m_pMyVehicle;
	StopAnim(animAssoc);

	if (!veh) {
		PedSetOutCarCB(nil, ped);
		return;
	}
#ifdef VC_PED_PORTS
	CVector posForZ = ped->GetPosition();
	CPedPlacement::FindZCoorForPed(&posForZ);
	if (ped->GetPosition().z - 0.5f > posForZ.z) {
		PedSetOutCarCB(nil, ped);
		return;
	}
#endif
	WakeCarAndOpenDoor(ped, veh);

	/* 
	// Duplicate and only in PC for some reason
	if (!veh) {
		PedSetOutCarCB(nil, ped);
		return;
	}
	*/
	eDoors door;
	door = GetDoorOfPed(ped);
	bool closeDoor = !veh->IsDoorMissing(door);

	DecideWhetherToCloseDoor(ped, veh, closeDoor);

#ifdef VC_PED_PORTS
	if (ped->m_objective == OBJECTIVE_LEAVE_CAR_AND_DIE)
		closeDoor = false;
#endif

	if (!closeDoor) {
		LeaveDoorSwingingAndGetOut(ped, veh, door);
		return;
	}

	if (IsInHurryToLeave(ped)) {
#ifdef FIX_BUGS
		if (!veh->IsDoorMissing(door))
			((CAutomobile*)veh)->Damage.SetDoorStatus(door, DOOR_STATUS_SWINGING);
		PedSetOutCarCB(nil, ped);
		return;
#else
		if (!veh->IsDoorMissing(door))
			((CAutomobile*)veh)->Damage.SetDoorStatus(DOOR_FRONT_LEFT, DOOR_STATUS_SWINGING);
#endif
	} else {
		PlayCloseDoorAnim(ped, door);
	}

	GetOutAfterAnim(ped);
	return;
}
