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

static AnimationId
ChooseGetInAnimAfterPull(CPed *ped, bool isLow)
{
	AnimationId animToPlay;
	if (ped->m_vehDoor != CAR_DOOR_LF && ped->m_vehDoor != CAR_DOOR_LR) {
		if (isLow)
			animToPlay = ANIM_STD_CAR_GET_IN_LO_RHS;
		else
			animToPlay = ANIM_STD_CAR_GET_IN_RHS;
	} else if (isLow) {
		animToPlay = ANIM_STD_CAR_GET_IN_LO_LHS;
	} else {
		animToPlay = ANIM_STD_CAR_GET_IN_LHS;
	}
	return animToPlay;
}

static void
FindPadOfPlayer(CPed *ped, int &padNo)
{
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
}

void
CPed::PedAnimPullPedOutCB(CAnimBlendAssociation* animAssoc, void* arg)
{
	CPed* ped = (CPed*)arg;

	CVehicle* veh = ped->m_pMyVehicle;
	StopAnim(animAssoc);

	if (!ped->EnteringCar()) {
		ped->QuitEnteringCar();
		return;
	}

	if (!ped->IsNotInWreckedVehicle())
		return;

#ifdef CANCELLABLE_CAR_ENTER
	if (ped->bCancelEnteringCar) {
		ped->QuitEnteringCar();
		ped->RestorePreviousObjective();
		ped->bCancelEnteringCar = false;
		return;
	}
#endif

	bool isLow = !!veh->bLowVehicle;

	int padNo;
	if (ped->IsPlayer()) {

		// BUG? This will cause crash if m_nPedType is bigger then 1, there are only 2 pads
		FindPadOfPlayer(ped, padNo);
		CPad *pad = CPad::GetPad(padNo);

		if (!pad->ArePlayerControlsDisabled()) {

			if (HasMovementInput(pad)) {
				ped->QuitEnteringCar();
				ped->RestorePreviousObjective();
				return;
			}
		}
	}

	if (ped->m_objective == OBJECTIVE_ENTER_CAR_AS_DRIVER) {
		AnimationId animToPlay;
		animToPlay = ChooseGetInAnimAfterPull(ped, isLow);
		ped->m_pVehicleAnim = CAnimManager::AddAnimation(ped->GetClump(), ASSOCGRP_STD, animToPlay);
		ped->m_pVehicleAnim->SetFinishCallback(PedAnimGetInCB, ped);
	} else {
		ped->QuitEnteringCar();
	}
}

static bool
IsPlayerBeingArrested(CPed *ped)
{
	return ped->IsPlayer() && ped->bGonnaKillTheCarJacker && ((CPlayerPed*)ped)->m_pArrestingCop;
}

static bool
IsPlayerPressingPedal()
{
	return Pads[0].GetAccelerate() >= 255.0f || Pads[0].GetBrake() >= 255.0f;
}

static bool
IsPlayerDrivingOffAtOnce(CPed *ped, CVehicle *veh)
{
	return ped->IsPlayer() && ped->m_vehDoor == CAR_DOOR_LF
	       && (IsPlayerPressingPedal())
	       && veh->IsCar();
}

static bool
ShouldRemoveDriver(CPed *ped, CPed *driver)
{
	return driver && (ped->m_objective == OBJECTIVE_ENTER_CAR_AS_DRIVER || ped->m_nPedState == PED_CARJACK);
}

static bool
WillDriverFlee(CPed *driver, CVehicle *veh)
{
	return driver->m_pedStats->m_temper <= driver->m_pedStats->m_fear
	       || driver->CharCreatedBy == MISSION_CHAR
	       || veh->VehicleCreatedBy == MISSION_VEHICLE;
}

static void
ReportJackedCop(CPed *ped, CVehicle *veh)
{
	if (veh->pDriver->m_nPedType == PEDTYPE_COP && ped->IsPlayer()) {
		FindPlayerPed()->SetWantedLevelNoDrop(1);
	}
}

static void
MakeDriverFight(CPed *ped, CVehicle *veh, CPed *driver)
{
	driver->bGonnaKillTheCarJacker = true;
	veh->pDriver->SetObjective(OBJECTIVE_KILL_CHAR_ON_FOOT, ped);

	ReportJackedCop(ped, veh);
}

static void
MakeDriverFleeOrFight(CPed *ped, CVehicle *veh, CPed *driver)
{
	if (!driver->IsPlayer()) {
		driver->bUsePedNodeSeek = true;
		driver->m_pLastPathNode = nil;
		if (WillDriverFlee(driver, veh)) {
			driver->bFleeAfterExitingCar = true;
		} else {
			MakeDriverFight(ped, veh, driver);
		}
	}
}

static bool
IsTryingToKill(CPed *ped)
{
	return ped->m_objective == OBJECTIVE_KILL_CHAR_ON_FOOT
	       || ped->m_objective == OBJECTIVE_KILL_CHAR_ANY_MEANS;
}

static bool
ShouldLeaveBusAgain(CPed *ped)
{
	return ped->m_nPedType == PEDTYPE_COP
		|| IsTryingToKill(ped);
}

static AnimationId
ChooseCloseDoorAnim(eDoors enterDoor, bool isVan, bool isLow)
{
	AnimationId animToPlay;
	if (enterDoor != DOOR_FRONT_LEFT && enterDoor != DOOR_REAR_LEFT) {
		if (isVan) {
			animToPlay = ANIM_STD_VAN_CLOSE_DOOR_REAR_RHS;
		} else if (isLow) {
			animToPlay = ANIM_STD_CAR_CLOSE_DOOR_LO_RHS;
		} else {
			animToPlay = ANIM_STD_CAR_CLOSE_DOOR_RHS;
		}
	} else if (isVan) {
		animToPlay = ANIM_STD_VAN_CLOSE_DOOR_REAR_LHS;
	} else if (isLow) {
		animToPlay = ANIM_STD_CAR_CLOSE_DOOR_LO_LHS;
	} else {
		animToPlay = ANIM_STD_CAR_CLOSE_DOOR_LHS;
	}
	return animToPlay;
}

static void
HoldCar(CVehicle *veh)
{
	veh->bIsHandbrakeOn = true;
	veh->SetStatus(STATUS_PLAYER_DISABLED);
}

static void
ArrestPed(CPed *ped)
{
	ped->m_nLastPedState = ped->m_nPedState;
	ped->SetPedState(PED_ARRESTED);
	ped->bGonnaKillTheCarJacker = false;
}

static void
GetArrestedInCar(CPed *ped, CVehicle *veh)
{
	CPed::PedSetInCarCB(nil, ped);
	ArrestPed(ped);
	if (veh) {
		veh->m_nNumGettingIn = 0;
		veh->m_nGettingInFlags = 0;	
		HoldCar(veh);
	}
}

static void
LeaveBusAsDriver(CVehicle *veh, CPed *driver)
{
	driver->SetObjective(OBJECTIVE_LEAVE_CAR, veh);
	if (driver->IsPlayer()) {
		HoldCar(veh);
	}
	driver->bBusJacked = true;
}

static void
TakeOverBus(CPed *ped, CVehicle *veh, CPed *driver)
{
	LeaveBusAsDriver(veh, driver);
	veh->bIsBeingCarJacked = false;
	CPed::PedSetInCarCB(nil, ped);
	if (ShouldLeaveBusAgain(ped)) {
		ped->SetObjective(OBJECTIVE_LEAVE_CAR, veh);
	}
	ped->m_leaveCarTimer = CTimer::GetTimeInMilliseconds() + 400;
}

static bool
AreFromDifferentServices(CPed *ped, CVehicle *veh)
{
	return (ped->m_nPedType != PEDTYPE_EMERGENCY || veh->pDriver->m_nPedType != PEDTYPE_EMERGENCY)
		&& (ped->m_nPedType != PEDTYPE_COP || veh->pDriver->m_nPedType != PEDTYPE_COP);
}

static void
ClearDriverSeat(CPed *ped, CVehicle *veh, CPed *driver)
{
	MakeDriverFleeOrFight(ped, veh, driver);
	if (AreFromDifferentServices(ped, veh)) {
		veh->pDriver->SetObjective(OBJECTIVE_LEAVE_CAR, veh);
		veh->pDriver->Say(SOUND_PED_CAR_JACKED);
#ifdef VC_PED_PORTS
		veh->pDriver->SetRadioStation();
#endif
	} else {
		ped->m_objective = OBJECTIVE_ENTER_CAR_AS_PASSENGER;
	}
}

static void
LeaveDriverDoorSwinging(CVehicle *veh)
{
	if (((CAutomobile*)veh)->Damage.GetDoorStatus(DOOR_FRONT_LEFT) != DOOR_STATUS_MISSING)
		((CAutomobile*)veh)->Damage.SetDoorStatus(DOOR_FRONT_LEFT, DOOR_STATUS_SWINGING);
}

static void
LeaveDoorSwinging(CVehicle *veh, eDoors enterDoor)
{
	if (!veh->IsDoorMissing(enterDoor)) {
		if (veh->IsCar())
			((CAutomobile*)veh)->Damage.SetDoorStatus(enterDoor, DOOR_STATUS_SWINGING);
	}
}

static void
ClearSeatFromOtherSide(CPed *ped, CVehicle *veh, CPed *driver)
{
	if (driver != ped && ped->m_vehDoor != CAR_DOOR_LF) {
		ClearDriverSeat(ped, veh, driver);
	}
}

static bool
HasNoDoorToClose(CVehicle *veh, eDoors enterDoor, bool isBus)
{
	return veh->IsDoorMissing(enterDoor) || isBus;
}

void
CPed::PedAnimGetInCB(CAnimBlendAssociation *animAssoc, void *arg)
{
	CPed *ped = (CPed*) arg;

	CVehicle *veh = ped->m_pMyVehicle;
	StopAnim(animAssoc);

	if (!ped->IsNotInWreckedVehicle() || ped->DyingOrDead())
		return;

	if (!ped->EnteringCar()) {
#ifdef VC_PED_PORTS
		if(ped->m_nPedState != PED_DRIVING)
#endif
			ped->QuitEnteringCar();
		return;
	}

	if (IsPlayerBeingArrested(ped)) {
		GetArrestedInCar(ped, veh);
		return;
	}
	if (IsPlayerDrivingOffAtOnce(ped, veh)) {
		LeaveDriverDoorSwinging(veh);

		PedSetInCarCB(nil, ped);
		return;
	}
	bool isVan = !!veh->bIsVan;
	bool isBus = !!veh->bIsBus;
	bool isLow = !!veh->bLowVehicle;
	eDoors enterDoor;
	switch (ped->m_vehDoor) {
		case CAR_DOOR_RF:
			isVan = false;
			enterDoor = DOOR_FRONT_RIGHT;
			break;
		case CAR_DOOR_RR:
			enterDoor = DOOR_REAR_RIGHT;
			break;
		case CAR_DOOR_LF:
			isVan = false;
			enterDoor = DOOR_FRONT_LEFT;
			break;
		case CAR_DOOR_LR:
			enterDoor = DOOR_REAR_LEFT;
			break;
		default:
			break;
	}
	LeaveDoorSwinging(veh, enterDoor);
	CPed *driver = veh->pDriver;
	if (ShouldRemoveDriver(ped, driver)) {
		if (veh->bIsBus) {
			TakeOverBus(ped, veh, driver);
			return;
		}
		ClearSeatFromOtherSide(ped, veh, driver);
	}
	if (HasNoDoorToClose(veh, enterDoor, isBus)) {
		PedAnimDoorCloseCB(nil, ped);
	} else {
		AnimationId animToPlay;
		animToPlay = ChooseCloseDoorAnim(enterDoor, isVan, isLow);
		ped->m_pVehicleAnim = CAnimManager::AddAnimation(ped->GetClump(), ASSOCGRP_STD, animToPlay);
		ped->m_pVehicleAnim->SetFinishCallback(PedAnimDoorCloseCB, ped);
	}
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
SitDownAndLeaveAgain(CPed *ped, CVehicle *veh)
{
	ped->m_objective = OBJECTIVE_ENTER_CAR_AS_PASSENGER;
	CPed::PedSetInCarCB(nil, ped);

	ped->SetObjective(OBJECTIVE_LEAVE_CAR, veh);
	if (!ped->IsPlayer())
		ped->bFleeAfterExitingCar = true;

	ped->bUsePedNodeSeek = true;
	ped->m_pNextPathNode = nil;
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

		eDoors door;
		switch (ped->m_vehDoor) {
			case CAR_DOOR_RF: door = DOOR_FRONT_RIGHT; break;
			case CAR_DOOR_RR: door = DOOR_REAR_RIGHT; break;
			case CAR_DOOR_LF: door = DOOR_FRONT_LEFT; break;
			case CAR_DOOR_LR: door = DOOR_REAR_LEFT; break;
			default: assert(0);
		}

		CloseSwingingDoor(veh, door);

		if (CanSitDownAtOnce(ped, veh, door)) {
			PedSetInCarCB(nil, ped);
		} else if (ped->m_vehDoor == CAR_DOOR_RF
				&& (veh->m_nGettingInFlags & CAR_DOOR_FLAG_LF ||
					(veh->pDriver != nil && 
						(veh->pDriver->m_objective != OBJECTIVE_LEAVE_CAR
#ifdef VC_PED_PORTS
							&& veh->pDriver->m_objective != OBJECTIVE_LEAVE_CAR_AND_DIE
#endif
							|| !veh->IsRoomForPedToLeaveCar(CAR_DOOR_LF, nil))))) {

			if (ped->m_objective == OBJECTIVE_ENTER_CAR_AS_DRIVER
#if defined VC_PED_PORTS || defined FIX_BUGS
				|| ped->m_nPedState == PED_CARJACK
#endif
				)
				veh->bIsBeingCarJacked = false;

			SitDownAndLeaveAgain(ped, veh);

		} else {
			StopAnim(animAssoc);

			if (isLow)
				ped->m_pVehicleAnim = CAnimManager::AddAnimation(ped->GetClump(), ASSOCGRP_STD, ANIM_STD_CAR_SHUFFLE_LO_RHS);
			else
				ped->m_pVehicleAnim = CAnimManager::AddAnimation(ped->GetClump(), ASSOCGRP_STD, ANIM_STD_CAR_SHUFFLE_RHS);

			ped->m_pVehicleAnim->SetFinishCallback(PedSetInCarCB, ped);
		}
	} else {
#ifdef VC_PED_PORTS
		if (ped->m_nPedState != PED_DRIVING)
#endif
			ped->QuitEnteringCar();
	}
}
