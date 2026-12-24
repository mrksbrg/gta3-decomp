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
CannotEnterCar(CPed *ped, CVehicle *car, uint8 doorFlag, const eDoors &door)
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
PlayLowAlignAnim(CPed *ped)
{
	if (ped->m_vehDoor == CAR_DOOR_RF || ped->m_vehDoor == CAR_DOOR_RR)
		ped->m_pVehicleAnim = CAnimManager::BlendAnimation(ped->GetClump(), ASSOCGRP_STD, ANIM_STD_CAR_ALIGN_DOOR_RHS, 4.0f);
	else
		ped->m_pVehicleAnim = CAnimManager::BlendAnimation(ped->GetClump(), ASSOCGRP_STD, ANIM_STD_CAR_ALIGN_DOOR_LHS, 4.0f);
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
		PlayLowAlignAnim(ped);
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
	
	if (!veh)
		return;

#ifdef VC_PED_PORTS
	if (veh->AutoPilot.m_nCruiseSpeed == 0 && veh->VehicleCreatedBy == RANDOM_VEHICLE)
#else
	if (veh->AutoPilot.m_nCruiseSpeed == 0)
#endif
		veh->AutoPilot.m_nCruiseSpeed = 17;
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
