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

static bool
CanQuickJackDriver(CVehicle *veh)
{
	return !veh->bLowVehicle
	       && veh->pDriver->CharCreatedBy != MISSION_CHAR
	       && veh->pDriver->m_nPedState == PED_DRIVING;
}

static void
PlayLockedDoorAnim(CPed *ped, eDoors enterDoor)
{
	if (enterDoor != DOOR_FRONT_LEFT && enterDoor != DOOR_REAR_LEFT)
		ped->m_pVehicleAnim = CAnimManager::AddAnimation(ped->GetClump(), ASSOCGRP_STD, ANIM_STD_CARDOOR_LOCKED_RHS);
	else
		ped->m_pVehicleAnim = CAnimManager::AddAnimation(ped->GetClump(), ASSOCGRP_STD, ANIM_STD_CARDOOR_LOCKED_LHS);
}

static bool
WantsSeatOfDriver(CPed *ped, CVehicle *veh)
{
	return ped->m_objective == OBJECTIVE_ENTER_CAR_AS_DRIVER && veh->pDriver;
}

static bool
IsDoorOnRightSide(eDoors enterDoor)
{
	return enterDoor != DOOR_FRONT_LEFT && enterDoor != DOOR_REAR_LEFT;
}

static void
PlayOpenRightDoorAnim(CPed *ped, bool itsVan, bool itsBus)
{
	if (itsVan) {
		ped->m_pVehicleAnim = CAnimManager::AddAnimation(ped->GetClump(), ASSOCGRP_STD, ANIM_STD_VAN_OPEN_DOOR_REAR_RHS);
	} else if (itsBus) {
		ped->m_pVehicleAnim = CAnimManager::AddAnimation(ped->GetClump(), ASSOCGRP_STD, ANIM_STD_COACH_OPEN_RHS);
	} else {
		ped->m_pVehicleAnim = CAnimManager::AddAnimation(ped->GetClump(), ASSOCGRP_STD, ANIM_STD_CAR_OPEN_DOOR_RHS);
	}
}

static void
QuickJackDriver(CPed *ped, CVehicle *veh)
{
	ped->m_pVehicleAnim = CAnimManager::AddAnimation(ped->GetClump(), ASSOCGRP_STD, ANIM_STD_QUICKJACK);
	ped->m_pVehicleAnim->SetFinishCallback(CPed::PedAnimGetInCB, ped);
	veh->pDriver->SetBeingDraggedFromCar(veh, ped->m_vehDoor, true);

	if (veh->pDriver->IsGangMember())
		veh->pDriver->RegisterThreatWithGangPeds(ped);
}

static void
StopAnim(CAnimBlendAssociation *animAssoc)
{
	if (animAssoc)
		animAssoc->blendDelta = -1000.0f;
}

static bool
IsDoorOpenAlready(CVehicle *veh, eDoors enterDoor)
{
	return veh->IsDoorMissing(enterDoor) || veh->IsDoorFullyOpen(enterDoor);
}

void
CPed::PedAnimAlignCB(CAnimBlendAssociation *animAssoc, void *arg)
{
	CPed *ped = (CPed*)arg;

	CVehicle *veh = ped->m_pMyVehicle;
	StopAnim(animAssoc);

	if (!ped->IsNotInWreckedVehicle())
		return;

	if (!ped->EnteringCar()) {
#ifdef VC_PED_PORTS
		if (ped->m_nPedState != PED_DRIVING)
#endif
			ped->QuitEnteringCar();

		return;
	}
	if (ped->m_fHealth == 0.0f) {
		ped->QuitEnteringCar();
		return;
	}
	bool itsVan = !!veh->bIsVan;
	bool itsBus = !!veh->bIsBus;
#ifdef FIX_BUGS
	bool itsLow = !!veh->bLowVehicle;
#endif
	eDoors enterDoor;
	AnimationId enterAnim;

	switch (ped->m_vehDoor) {
		case CAR_DOOR_RF:
			itsVan = false;
			enterDoor = DOOR_FRONT_RIGHT;
			break;
		case CAR_DOOR_RR:
			enterDoor = DOOR_REAR_RIGHT;
			break;
		case CAR_DOOR_LF:
			itsVan = false;
			enterDoor = DOOR_FRONT_LEFT;
			break;
		case CAR_DOOR_LR:
			enterDoor = DOOR_REAR_LEFT;
			break;
		default:
			break;
	}

	if (IsDoorOpenAlready(veh, enterDoor)) {

		veh->AutoPilot.m_nCruiseSpeed = 0;
		if (ped->m_nPedState == PED_CARJACK) {
			ped->PedAnimDoorOpenCB(nil, ped);
			return;
		}
		if (IsDoorOnRightSide(enterDoor)) {
			if (itsVan) {
				enterAnim = ANIM_STD_VAN_GET_IN_REAR_RHS;
			} else if (itsBus) {
				enterAnim = ANIM_STD_COACH_GET_IN_RHS;
#ifdef FIX_BUGS
			} else if (itsLow) {
				enterAnim = ANIM_STD_CAR_GET_IN_LO_RHS;
#endif
			} else {
				enterAnim = ANIM_STD_CAR_GET_IN_RHS;
			}
		} else if (itsVan) {
			enterAnim = ANIM_STD_VAN_GET_IN_REAR_LHS;
		} else if (itsBus) {
			enterAnim = ANIM_STD_COACH_GET_IN_LHS;
#ifdef FIX_BUGS
		} else if (itsLow) {
			enterAnim = ANIM_STD_CAR_GET_IN_LO_LHS;
#endif
		} else {
			enterAnim = ANIM_STD_CAR_GET_IN_LHS;
		}
		ped->m_pVehicleAnim = CAnimManager::AddAnimation(ped->GetClump(), ASSOCGRP_STD, enterAnim);
		ped->m_pVehicleAnim->SetFinishCallback(PedAnimGetInCB, ped);

	} else if (veh->CanPedOpenLocks(ped)) {

		veh->AutoPilot.m_nCruiseSpeed = 0;
		if (IsDoorOnRightSide(enterDoor)) {
			PlayOpenRightDoorAnim(ped, itsVan, itsBus);
		} else if (itsVan) {
			ped->m_pVehicleAnim = CAnimManager::AddAnimation(ped->GetClump(), ASSOCGRP_STD, ANIM_STD_VAN_OPEN_DOOR_REAR_LHS);
		} else if (itsBus) {
			ped->m_pVehicleAnim = CAnimManager::AddAnimation(ped->GetClump(), ASSOCGRP_STD, ANIM_STD_COACH_OPEN_LHS);
		} else {

			if (WantsSeatOfDriver(ped, veh)) {

				if (CanQuickJackDriver(veh)) {

					QuickJackDriver(ped, veh);
					return;
				}
			}
			ped->m_pVehicleAnim = CAnimManager::AddAnimation(ped->GetClump(), ASSOCGRP_STD, ANIM_STD_CAR_OPEN_DOOR_LHS);
		}
		ped->m_pVehicleAnim->SetFinishCallback(PedAnimDoorOpenCB, ped);

	} else {
		PlayLockedDoorAnim(ped, enterDoor);

		ped->bCancelEnteringCar = true;
		ped->m_pVehicleAnim->SetFinishCallback(PedAnimDoorOpenCB, ped);
	}
}

static bool
CanNoLongerEnterCar(CPed *ped, CPed *pedInSeat)
{
	return ped->m_fHealth == 0.0f || CPad::GetPad(0)->ArePlayerControlsDisabled() && pedInSeat && pedInSeat->IsPlayer();
}

#ifdef CANCELLABLE_CAR_ENTER
static bool
CanLeaveDoorSwinging(CPed *ped, CVehicle *veh, eDoors door)
{
	return !veh->IsDoorMissing(door) && veh->CanPedOpenLocks(ped) && veh->IsCar();
}
#endif

static CPed*
GetPedAtDoor(CPed *ped, CVehicle *veh)
{
	CPed *pedToDragOut = nil;
	switch (ped->m_vehDoor) {
		case CAR_DOOR_RF: pedToDragOut = veh->pPassengers[0]; break;
		case CAR_DOOR_RR: pedToDragOut = veh->pPassengers[2]; break;
		case CAR_DOOR_LF: pedToDragOut = veh->pDriver; break;
		case CAR_DOOR_LR: pedToDragOut = veh->pPassengers[1]; break;
		default: assert(0);
	}
	return pedToDragOut;
}

static void
GetWantedForTryingCopCar(CPed *ped, CVehicle *veh)
{
	if (ped->IsPlayer()) {
		if (veh->pDriver) {
			if (veh->pDriver->m_nPedType == PEDTYPE_COP) {
				FindPlayerPed()->SetWantedLevelNoDrop(1);
			}
		}
	}
}

static void
FallAwayFromCar(CPed *ped)
{
	if (ped->m_vehDoor != CAR_DOOR_LF && ped->m_vehDoor != CAR_DOOR_LR)
		ped->SetFall(1000, ANIM_STD_HIGHIMPACT_LEFT, false);
	else
		ped->SetFall(1000, ANIM_STD_HIGHIMPACT_RIGHT, false);
}

static void
StartDraggingOut(CPed *ped, CVehicle *veh, CPed *pedToDragOut)
{
	if (pedToDragOut) {
		pedToDragOut->SetBeingDraggedFromCar(veh, ped->m_vehDoor, false);
		if (pedToDragOut->IsGangMember())
			pedToDragOut->RegisterThreatWithGangPeds(ped);
	}
}

static void
GiveUpOnUpsideDownCar(CPed *ped, bool vehUpsideDown)
{
	if (vehUpsideDown) {
		ped->QuitEnteringCar();
		if (ped->m_nPedType == PEDTYPE_COP)
			((CCopPed*)ped)->SetArrestPlayer(ped->m_pedInObjective);
	}
}

static void
StartPullingOut(CPed *ped, CPed *&pedToDragOut, bool isLow)
{
	if (pedToDragOut->m_nPedState != PED_DRIVING || pedToDragOut->bDontDragMeOutCar) {

		// BUG: Player freezes in that condition due to its objective isn't restored. It's an unfinished feature, used in VC.
		ped->QuitEnteringCar();
		pedToDragOut = nil;
	} else {
		if (isLow)
			ped->m_pVehicleAnim = CAnimManager::AddAnimation(ped->GetClump(), ASSOCGRP_STD, ANIM_STD_CAR_PULL_OUT_PED_LO_LHS);
		else
			ped->m_pVehicleAnim = CAnimManager::AddAnimation(ped->GetClump(), ASSOCGRP_STD, ANIM_STD_CAR_PULL_OUT_PED_LHS);
	
		ped->m_pVehicleAnim->SetFinishCallback(CPed::PedAnimPullPedOutCB, ped);
	}
}

static CPed*
DragOutOnLeftSide(CPed *ped, CPed *pedToDragOut, bool isLow)
{
	if (pedToDragOut) {
		StartPullingOut(ped, pedToDragOut, isLow);
	} else {
		if (isLow)
			ped->m_pVehicleAnim = CAnimManager::AddAnimation(ped->GetClump(), ASSOCGRP_STD, ANIM_STD_CAR_GET_IN_LO_LHS);
		else
			ped->m_pVehicleAnim = CAnimManager::AddAnimation(ped->GetClump(), ASSOCGRP_STD, ANIM_STD_CAR_GET_IN_LHS);

		ped->m_pVehicleAnim->SetFinishCallback(CPed::PedAnimGetInCB, ped);
	}
	return pedToDragOut;
}

static void
ArrestPedInCar(CPed *ped, CVehicle *veh)
{
	if (ped->m_pedInObjective && ped->m_pedInObjective->m_nPedState == PED_DRIVING) {
		veh->SetStatus(STATUS_PLAYER_DISABLED);
		((CCopPed*)ped)->SetArrestPlayer(ped->m_pedInObjective);
	} else if (!veh->IsDoorMissing(DOOR_FRONT_RIGHT)) {
		((CAutomobile*)veh)->Damage.SetDoorStatus(DOOR_FRONT_RIGHT, DOOR_STATUS_SWINGING);
	}
}

static void
PullPedOutOnRightSide(CPed *ped, bool isLow)
{
	if (isLow)
		ped->m_pVehicleAnim = CAnimManager::AddAnimation(ped->GetClump(), ASSOCGRP_STD, ANIM_STD_CAR_PULL_OUT_PED_LO_RHS);
	else
		ped->m_pVehicleAnim = CAnimManager::AddAnimation(ped->GetClump(), ASSOCGRP_STD, ANIM_STD_CAR_PULL_OUT_PED_RHS);

	ped->m_pVehicleAnim->SetFinishCallback(CPed::PedAnimPullPedOutCB, ped);
}

static void
SitDownFromRightSide(CPed *ped, bool isLow)
{
	// BUG: Probably we will sit on top of the passenger if his m_ped_flagF4 is true.
	if (isLow)
		ped->m_pVehicleAnim = CAnimManager::AddAnimation(ped->GetClump(), ASSOCGRP_STD, ANIM_STD_CAR_GET_IN_LO_LHS);
	else
		ped->m_pVehicleAnim = CAnimManager::AddAnimation(ped->GetClump(), ASSOCGRP_STD, ANIM_STD_CAR_GET_IN_LHS);

	ped->m_pVehicleAnim->SetFinishCallback(CPed::PedAnimGetInCB, ped);
}

static CPed*
DragOutOnRightSide(CPed *ped, CVehicle *veh, CPed *pedToDragOut, bool isLow)
{
	if (pedToDragOut && !pedToDragOut->bDontDragMeOutCar) {
		if (pedToDragOut->m_nPedState != PED_DRIVING) {
			ped->QuitEnteringCar();
			pedToDragOut = nil;
		} else {
			PullPedOutOnRightSide(ped, isLow);
		}
	} else if (ped->m_nPedType == PEDTYPE_COP) {
		ped->QuitEnteringCar();
		ArrestPedInCar(ped, veh);
	} else {
		SitDownFromRightSide(ped, isLow);
	}

	return pedToDragOut;
}

static void
DragOutOrSitDown(CPed *ped, CVehicle *veh, bool isLow, bool vehUpsideDown)
{
	CPed *pedToDragOut = GetPedAtDoor(ped, veh);

	GiveUpOnUpsideDownCar(ped, vehUpsideDown);

	if (ped->m_vehDoor != CAR_DOOR_LF && ped->m_vehDoor != CAR_DOOR_LR) {
		pedToDragOut = DragOutOnRightSide(ped, veh, pedToDragOut, isLow);
	} else {
		pedToDragOut = DragOutOnLeftSide(ped, pedToDragOut, isLow);
	}

	StartDraggingOut(ped, veh, pedToDragOut);
}

static void
ChooseGetInAnimOnRightSide(AnimationId &animToPlay, bool isVan, bool isBus, bool isLow)
{
	if (isVan) {
		animToPlay = ANIM_STD_VAN_GET_IN_REAR_RHS;
	} else if (isBus) {
		animToPlay = ANIM_STD_COACH_GET_IN_RHS;
	} else if (isLow) {
		animToPlay = ANIM_STD_CAR_GET_IN_LO_RHS;
	} else {
		animToPlay = ANIM_STD_CAR_GET_IN_RHS;
	}
}

static void
MakeDriverLookAtPed(CPed *ped, CVehicle *veh)
{
	if (veh->pDriver && ped) {
		veh->pDriver->SetLookFlag(ped, true);
		veh->pDriver->SetLookTimer(1000);
	}
}

static bool
IsAtRightDoor(CPed *ped)
{
	return ped->m_vehDoor != CAR_DOOR_LF && ped->m_vehDoor != CAR_DOOR_LR;
}

static bool
IsAtFrontDoor(CPed *ped)
{
	return ped->m_vehDoor == CAR_DOOR_LF || ped->m_vehDoor == CAR_DOOR_RF;
}

static bool
IsCarWithDoor(CVehicle *veh, eDoors door)
{
	return !veh->IsDoorMissing(door) && veh->IsCar();
}

static void
LeaveDoorOpen(CVehicle *veh, eDoors door)
{
	if (IsCarWithDoor(veh, door)) {
		((CAutomobile*)veh)->Damage.SetDoorStatus(door, DOOR_STATUS_SWINGING);
	}
}

static void
TreatFrontDoorOfVanAsCar(CPed *ped, bool &isVan)
{
	if (IsAtFrontDoor(ped))
		isVan = false;
}

static void
CancelEntering(CPed *ped)
{
	ped->QuitEnteringCar();
	ped->RestorePreviousObjective();
	ped->bCancelEnteringCar = false;
}

static void
ChooseGetInAnimOnLeftSide(AnimationId &animToPlay, bool isVan, bool isBus, bool isLow)
{
	if (isVan) {
		animToPlay = ANIM_STD_VAN_GET_IN_REAR_LHS;
	} else if (isBus) {
		animToPlay = ANIM_STD_COACH_GET_IN_LHS;
	} else if (isLow) {
		animToPlay = ANIM_STD_CAR_GET_IN_LO_LHS;
	} else {
		animToPlay = ANIM_STD_CAR_GET_IN_LHS;
	}
}

void
CPed::PedAnimDoorOpenCB(CAnimBlendAssociation* animAssoc, void* arg)
{
	CPed* ped = (CPed*)arg;

	CVehicle* veh = ped->m_pMyVehicle;

	StopAnim(animAssoc);

	if (!ped->IsNotInWreckedVehicle())
		return;

	if (!ped->EnteringCar()) {
#ifdef VC_PED_PORTS
		if (ped->m_nPedState != PED_DRIVING)
#endif
			ped->QuitEnteringCar();

		return;
	}

	eDoors door;
	CPed *pedInSeat = nil;
	switch (ped->m_vehDoor) {
		case CAR_DOOR_RF: door = DOOR_FRONT_RIGHT; pedInSeat = veh->pPassengers[0]; break;
		case CAR_DOOR_RR: door = DOOR_REAR_RIGHT; pedInSeat = veh->pPassengers[2]; break;
		case CAR_DOOR_LF: door = DOOR_FRONT_LEFT; pedInSeat = veh->pDriver; break;
		case CAR_DOOR_LR: door = DOOR_REAR_LEFT; pedInSeat = veh->pPassengers[1]; break;
		default: assert(0);
	}

	if (CanNoLongerEnterCar(ped, pedInSeat)) {
		ped->QuitEnteringCar();
		return;
	}

	bool isVan = veh->bIsVan;
	bool isBus = veh->bIsBus;
	bool isLow = veh->bLowVehicle;
	bool vehUpsideDown = veh->IsUpsideDown();
	if (ped->bCancelEnteringCar) {
		GetWantedForTryingCopCar(ped, veh);
#ifdef CANCELLABLE_CAR_ENTER
		if (CanLeaveDoorSwinging(ped, veh, door)) {
			((CAutomobile*)veh)->Damage.SetDoorStatus(door, DOOR_STATUS_SWINGING);
		}
#endif
		CancelEntering(ped);
		return;
	}
	LeaveDoorOpen(veh, door);

	if (veh->m_vecMoveSpeed.Magnitude() > 0.2f) {
		ped->QuitEnteringCar();
		FallAwayFromCar(ped);
		
		return;
	}
	veh->ProcessOpenDoor(ped->m_vehDoor, ANIM_STD_CAR_OPEN_DOOR_LHS, 1.0f);

	TreatFrontDoorOfVanAsCar(ped, isVan);

	if (ped->m_nPedState != PED_CARJACK || isBus) {
		AnimationId animToPlay;
		if (IsAtRightDoor(ped)) {

			ChooseGetInAnimOnRightSide(animToPlay, isVan, isBus, isLow);
		} else {
			ChooseGetInAnimOnLeftSide(animToPlay, isVan, isBus, isLow);
		}
		ped->m_pVehicleAnim = CAnimManager::AddAnimation(ped->GetClump(), ASSOCGRP_STD, animToPlay);
		ped->m_pVehicleAnim->SetFinishCallback(PedAnimGetInCB, ped);
	} else {
		DragOutOrSitDown(ped, veh, isLow, vehUpsideDown);
	}

	MakeDriverLookAtPed(ped, veh);
	return;
}

static bool
IsDoorInUse(CVehicle *car, uint8 doorFlag)
{
	return doorFlag & car->m_nGettingInFlags || doorFlag & car->m_nGettingOutFlags;
}

static bool
IsUnableToEnterCar(CPed *ped)
{
	return !ped->IsPedInControl() || ped->m_fHealth <= 0.0f;
}

static bool
IsCarJackedOrPedAnimated(CPed *ped, CVehicle *car)
{
	return car->bIsBeingCarJacked || ped->m_pVehicleAnim;
}

static bool
CannotEnterCar(CPed *ped, CVehicle *car, uint8 doorFlag, eDoors door)
{
	return IsUnableToEnterCar(ped)
		|| IsDoorInUse(car, doorFlag)
		|| IsCarJackedOrPedAnimated(ped, car)
		|| doorFlag && !car->IsDoorReady(door) && !car->IsDoorFullyOpen(door);
}

void
CPed::SetEnterCar(CVehicle *car, uint32 unused)
{
	if (CCranes::IsThisCarBeingCarriedByAnyCrane(car)) {
		RestorePreviousState();
		RestorePreviousObjective();
	} else {
		uint8 doorFlag;
		eDoors door;
		switch (m_vehDoor) {
			case CAR_DOOR_RF:
				doorFlag = CAR_DOOR_FLAG_RF;
				door = DOOR_FRONT_RIGHT;
				break;
			case CAR_DOOR_RR:
				doorFlag = CAR_DOOR_FLAG_RR;
				door = DOOR_REAR_RIGHT;
				break;
			case CAR_DOOR_LF:
				doorFlag = CAR_DOOR_FLAG_LF;
				door = DOOR_FRONT_LEFT;
				break;
			case CAR_DOOR_LR:
				doorFlag = CAR_DOOR_FLAG_LR;
				door = DOOR_REAR_LEFT;
				break;
			default:
				doorFlag = CAR_DOOR_FLAG_UNKNOWN;
				break;
		}
		if (CannotEnterCar(this, car, doorFlag, door))
			SetMoveState(PEDMOVE_STILL);
		else
			SetEnterCar_AllClear(car, m_vehDoor, doorFlag);
	}
}

static bool
WillPullDriverOut(CPed *ped, CVehicle *car)
{
	return ped->m_vehDoor == CAR_DOOR_RF && ped->m_objective == OBJECTIVE_ENTER_CAR_AS_DRIVER && car->m_vehType != VEHICLE_TYPE_BIKE;
}

static void
PlayAlignAnim(CPed *ped, float zDiff)
{
	if (zDiff > 4.4f) {
		if (ped->m_vehDoor == CAR_DOOR_RF || ped->m_vehDoor == CAR_DOOR_RR)
			ped->m_pVehicleAnim = CAnimManager::BlendAnimation(ped->GetClump(), ASSOCGRP_STD, ANIM_STD_CAR_ALIGNHI_DOOR_RHS, 4.0f);
		else
			ped->m_pVehicleAnim = CAnimManager::BlendAnimation(ped->GetClump(), ASSOCGRP_STD, ANIM_STD_CAR_ALIGNHI_DOOR_LHS, 4.0f);

	} else {
		if (ped->m_vehDoor == CAR_DOOR_RF || ped->m_vehDoor == CAR_DOOR_RR)
			ped->m_pVehicleAnim = CAnimManager::BlendAnimation(ped->GetClump(), ASSOCGRP_STD, ANIM_STD_CAR_ALIGN_DOOR_RHS, 4.0f);
		else
			ped->m_pVehicleAnim = CAnimManager::BlendAnimation(ped->GetClump(), ASSOCGRP_STD, ANIM_STD_CAR_ALIGN_DOOR_LHS, 4.0f);
	}
}

static void
StartEnteringCar(CPed *ped, CVehicle *car, uint32 doorNode)
{
	ped->m_pSeekTarget = car;
	ped->m_pSeekTarget->RegisterReference((CEntity **) &ped->m_pSeekTarget);
	ped->m_vehDoor = doorNode;
	ped->SetPedState(PED_ENTER_CAR);
	if (WillPullDriverOut(ped, car)) {
		car->bIsBeingCarJacked = true;
	}
}

static void
PrepareToEnterCar(CPed *ped, CVehicle *car, uint32 doorFlag)
{
	ped->RemoveWeaponWhenEnteringVehicle();
	car->m_nGettingInFlags |= doorFlag;
	ped->bVehEnterDoorIsBlocked = false;
	if (ped->m_nPedState != PED_SEEK_CAR && ped->m_nPedState != PED_SEEK_IN_BOAT)
		ped->SetStoredState();
}

void
CPed::SetEnterCar_AllClear(CVehicle *car, uint32 doorNode, uint32 doorFlag)
{
	float zDiff = 0.0f;
	PrepareToEnterCar(this, car, doorFlag);

	StartEnteringCar(this, car, doorNode);

	m_pMyVehicle = (CVehicle*)m_pSeekTarget;
	m_pMyVehicle->RegisterReference((CEntity**) &m_pMyVehicle);
	((CVehicle*)m_pSeekTarget)->m_nNumGettingIn++;
	bUsesCollision = false;
	CVector doorOpenPos = GetPositionToOpenCarDoor(car, m_vehDoor);

	// Because buses have stairs
	if (!m_pMyVehicle->bIsBus)
		zDiff = Max(0.0f, doorOpenPos.z - GetPosition().z);

	m_vecOffsetSeek = doorOpenPos - GetPosition();
	m_nPedStateTimer = CTimer::GetTimeInMilliseconds() + 600;
	if (car->IsBoat()) {
#ifndef FIX_BUGS
		m_pVehicleAnim = CAnimManager::BlendAnimation(GetClump(), ASSOCGRP_STD, ANIM_STD_BOAT_DRIVE, 100.0f);
#else
		m_pVehicleAnim = CAnimManager::BlendAnimation(GetClump(), ASSOCGRP_STD, car->GetDriverAnim(), 100.0f);
#endif

		// Otherwise boat enter key sometimes processed multiple times, so you enter/exit instantly
#if defined VC_PED_PORTS || defined FIX_BUGS
		PedSetInCarCB(nil, this);
		bVehExitWillBeInstant = true;
#else
		m_pVehicleAnim->SetFinishCallback(PedSetInCarCB, this);
#endif
		if (IsPlayer())
			CWaterLevel::AllocateBoatWakeArray();
	} else {
		PlayAlignAnim(this, zDiff);
		m_pVehicleAnim->SetFinishCallback(PedAnimAlignCB, this);
		car->AutoPilot.m_nCruiseSpeed = 0;
	}
}

static void
OpenDoorAndLineUp(CPed *ped)
{
	CVehicle *veh = (CVehicle*)ped->m_pSeekTarget;

	// Not used.
	// CVector posForDoor = GetPositionToOpenCarDoor(veh, m_vehDoor);

	if (veh->CanPedOpenLocks(ped)) {
		if (ped->m_vehDoor && ped->m_pVehicleAnim) {
			veh->ProcessOpenDoor(ped->m_vehDoor, ped->m_pVehicleAnim->animId, ped->m_pVehicleAnim->currentTime);
		}
	}
	ped->bIsInTheAir = false;
	ped->LineUpPedWithCar(LINE_UP_TO_CAR_START);
}

void
CPed::EnterCar(void)
{
	if (IsNotInWreckedVehicle() && m_fHealth > 0.0f) {
		OpenDoorAndLineUp(this);
	} else {
		QuitEnteringCar();
		SetDie(ANIM_STD_KO_FRONT, 4.0f, 0.0f);
	}
}

static void
FadeOutVehicleAnim(CPed *ped)
{
	if (ped->m_pVehicleAnim) {
		ped->m_pVehicleAnim->blendDelta = -4.0f;
		ped->m_pVehicleAnim->flags |= ASSOC_DELETEFADEDOUT;
		ped->m_pVehicleAnim->flags &= ~ASSOC_RUNNING;
	}
}

static void
StopGettingIntoCar(CPed *ped, CVehicle *veh)
{
	if (ped->m_objective == OBJECTIVE_ENTER_CAR_AS_DRIVER || ped->m_nPedState == PED_CARJACK)
		veh->bIsBeingCarJacked = false;

	if (veh->m_nNumGettingIn != 0)
		veh->m_nNumGettingIn--;
}

static void
ReturnToIdleAnim(CPed *ped)
{
	if (ped->m_pVehicleAnim)
		ped->m_pVehicleAnim->blendDelta = -1000.0f;

	ped->RestartNonPartialAnims();

	if (!RpAnimBlendClumpGetAssociation(ped->GetClump(), ANIM_STD_IDLE))
		CAnimManager::BlendAnimation(ped->GetClump(), ped->m_animGroup, ANIM_STD_IDLE, 100.0f);
}

static void
EndVehicleAnim(CPed *ped)
{
	if (ped->DyingOrDead()) {
		FadeOutVehicleAnim(ped);
	} else
		ped->SetIdle();

	ped->m_pVehicleAnim = nil;
}

void
CPed::QuitEnteringCar(void)
{
	CVehicle *veh = m_pMyVehicle;
	ReturnToIdleAnim(this);
	
	if (veh) {
		StopGettingIntoCar(this, veh);

#ifdef VC_PED_PORTS
		if (m_objective == OBJECTIVE_ENTER_CAR_AS_DRIVER || m_objective == OBJECTIVE_ENTER_CAR_AS_PASSENGER)
			RestorePreviousObjective();
#endif

		veh->m_nGettingInFlags &= ~GetCarDoorFlag(m_vehDoor);
	}

	bUsesCollision = true;

	ReplaceWeaponWhenExitingVehicle();

	EndVehicleAnim(this);
	
	if (veh) {
#ifdef VC_PED_PORTS
		if (veh->AutoPilot.m_nCruiseSpeed == 0 && veh->VehicleCreatedBy == RANDOM_VEHICLE)
#else
		if (veh->AutoPilot.m_nCruiseSpeed == 0)
#endif
			veh->AutoPilot.m_nCruiseSpeed = 17;
	}
}

static void
CloseRollingDoor(CAutomobile *veh)
{
	if (veh->bLowVehicle) {
		veh->ProcessOpenDoor(CAR_DOOR_LF, ANIM_STD_CAR_CLOSE_DOOR_ROLLING_LO_LHS, 1.0f);
	} else {
		veh->ProcessOpenDoor(CAR_DOOR_LF, ANIM_STD_CAR_CLOSE_DOOR_ROLLING_LHS, 1.0f);
	}
}

void
CPed::PedAnimDoorCloseRollingCB(CAnimBlendAssociation* animAssoc, void* arg)
{
	CPed* ped = (CPed*)arg;

	CAutomobile* veh = (CAutomobile*)(ped->m_pMyVehicle);

	StopAnim(animAssoc);

	CloseRollingDoor(veh);

	veh->m_nGettingOutFlags &= ~CAR_DOOR_FLAG_LF;

	if (veh->Damage.GetDoorStatus(DOOR_FRONT_LEFT) == DOOR_STATUS_SWINGING)
		veh->Damage.SetDoorStatus(DOOR_FRONT_LEFT, DOOR_STATUS_OK);
}
