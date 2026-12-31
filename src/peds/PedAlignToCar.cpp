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
DragDriverOut(CPed *ped, CVehicle *veh)
{
	veh->pDriver->SetBeingDraggedFromCar(veh, ped->m_vehDoor, true);

	if (veh->pDriver->IsGangMember())
		veh->pDriver->RegisterThreatWithGangPeds(ped);
}

static void
QuickJackDriver(CPed *ped, CVehicle *veh)
{
	ped->m_pVehicleAnim = CAnimManager::AddAnimation(ped->GetClump(), ASSOCGRP_STD, ANIM_STD_QUICKJACK);
	ped->m_pVehicleAnim->SetFinishCallback(CPed::PedAnimGetInCB, ped);
	DragDriverOut(ped, veh);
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

static bool
QuickJacksDriver(CPed *ped, CVehicle *veh)
{
	if (WantsSeatOfDriver(ped, veh)) {

		if (CanQuickJackDriver(veh)) {

			QuickJackDriver(ped, veh);
			return true;
		}
	}
	return false;
}

static void
CancelEnteringCar(CPed *ped)
{
	ped->bCancelEnteringCar = true;
	ped->m_pVehicleAnim->SetFinishCallback(CPed::PedAnimDoorOpenCB, ped);
}

static void
FindEnterDoor(CPed *ped, eDoors &enterDoor, bool &itsVan)
{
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
}

static void
QuitUnlessDriving(CPed *ped)
{
#ifdef VC_PED_PORTS
	if (ped->m_nPedState != PED_DRIVING)
#endif
		ped->QuitEnteringCar();
}

// What kind of car a ped wants to open
struct CarToOpen
{
	bool itsVan;
	bool itsBus;
};

static void
StartOpeningDoor(CPed *ped, CVehicle *veh, const eDoors &enterDoor, const CarToOpen &car)
{
	veh->AutoPilot.m_nCruiseSpeed = 0;
	if (IsDoorOnRightSide(enterDoor)) {
		PlayOpenRightDoorAnim(ped, car.itsVan, car.itsBus);
	} else if (car.itsVan) {
		ped->m_pVehicleAnim = CAnimManager::AddAnimation(ped->GetClump(), ASSOCGRP_STD, ANIM_STD_VAN_OPEN_DOOR_REAR_LHS);
	} else if (car.itsBus) {
		ped->m_pVehicleAnim = CAnimManager::AddAnimation(ped->GetClump(), ASSOCGRP_STD, ANIM_STD_COACH_OPEN_LHS);
	} else {

		if (QuickJacksDriver(ped, veh))
			return;
		ped->m_pVehicleAnim = CAnimManager::AddAnimation(ped->GetClump(), ASSOCGRP_STD, ANIM_STD_CAR_OPEN_DOOR_LHS);
	}
	ped->m_pVehicleAnim->SetFinishCallback(CPed::PedAnimDoorOpenCB, ped);
}

static bool
CanGoOnEntering(CPed *ped)
{
	if (!ped->IsNotInWreckedVehicle())
		return false;

	if (!ped->EnteringCar()) {
		QuitUnlessDriving(ped);
		return false;
	}
	if (ped->m_fHealth == 0.0f) {
		ped->QuitEnteringCar();
		return false;
	}
	return true;
}

// What kind of car a ped gets into
struct CarToGetInto
{
	bool itsVan;
	bool itsBus;
#ifdef FIX_BUGS
	bool itsLow;
#endif
};

static AnimationId
FindGetInAnim(const eDoors &enterDoor, const CarToGetInto &car)
{
	AnimationId enterAnim;

	if (IsDoorOnRightSide(enterDoor)) {
		if (car.itsVan) {
			enterAnim = ANIM_STD_VAN_GET_IN_REAR_RHS;
		} else if (car.itsBus) {
			enterAnim = ANIM_STD_COACH_GET_IN_RHS;
#ifdef FIX_BUGS
		} else if (car.itsLow) {
			enterAnim = ANIM_STD_CAR_GET_IN_LO_RHS;
#endif
		} else {
			enterAnim = ANIM_STD_CAR_GET_IN_RHS;
		}
	} else if (car.itsVan) {
		enterAnim = ANIM_STD_VAN_GET_IN_REAR_LHS;
	} else if (car.itsBus) {
		enterAnim = ANIM_STD_COACH_GET_IN_LHS;
#ifdef FIX_BUGS
	} else if (car.itsLow) {
		enterAnim = ANIM_STD_CAR_GET_IN_LO_LHS;
#endif
	} else {
		enterAnim = ANIM_STD_CAR_GET_IN_LHS;
	}
	return enterAnim;
}

void
CPed::PedAnimAlignCB(CAnimBlendAssociation *animAssoc, void *arg)
{
	CPed *ped = (CPed*)arg;

	CVehicle *veh = ped->m_pMyVehicle;
	StopAnim(animAssoc);

	if (!CanGoOnEntering(ped))
		return;
	bool itsVan = !!veh->bIsVan;
	bool itsBus = !!veh->bIsBus;
#ifdef FIX_BUGS
	bool itsLow = !!veh->bLowVehicle;
#endif
	eDoors enterDoor;
	AnimationId enterAnim;

	FindEnterDoor(ped, enterDoor, itsVan);

	if (IsDoorOpenAlready(veh, enterDoor)) {

		veh->AutoPilot.m_nCruiseSpeed = 0;
		if (ped->m_nPedState == PED_CARJACK) {
			ped->PedAnimDoorOpenCB(nil, ped);
			return;
		}
		enterAnim = FindGetInAnim(enterDoor, { itsVan, itsBus
#ifdef FIX_BUGS
			, itsLow
#endif
		});
		ped->m_pVehicleAnim = CAnimManager::AddAnimation(ped->GetClump(), ASSOCGRP_STD, enterAnim);
		ped->m_pVehicleAnim->SetFinishCallback(PedAnimGetInCB, ped);

	} else if (veh->CanPedOpenLocks(ped)) {

		StartOpeningDoor(ped, veh, enterDoor, { itsVan, itsBus });

	} else {
		PlayLockedDoorAnim(ped, enterDoor);

		CancelEnteringCar(ped);
	}
}
