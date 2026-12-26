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

#ifdef CANCELLABLE_CAR_ENTER
static void
LetDoorSwing(CPed *ped, CVehicle *veh, eDoors door)
{
	if (CanLeaveDoorSwinging(ped, veh, door)) {
		((CAutomobile*)veh)->Damage.SetDoorStatus(door, DOOR_STATUS_SWINGING);
	}
}
#endif

static void
QuitUnlessDriving(CPed *ped)
{
#ifdef VC_PED_PORTS
	if (ped->m_nPedState != PED_DRIVING)
#endif
		ped->QuitEnteringCar();
}

static void
OpenDoorAndEnter(CPed *ped, CVehicle *veh, const eDoors &door, CPed *pedInSeat)
{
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
		LetDoorSwing(ped, veh, door);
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
		ped->m_pVehicleAnim->SetFinishCallback(CPed::PedAnimGetInCB, ped);
	} else {
		DragOutOrSitDown(ped, veh, isLow, vehUpsideDown);
	}

	MakeDriverLookAtPed(ped, veh);
	return;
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
		QuitUnlessDriving(ped);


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

	OpenDoorAndEnter(ped, veh, door, pedInSeat);
}
