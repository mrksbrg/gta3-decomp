#include "common.h"

#include "main.h"
#include "RpAnimBlend.h"
#include "Ped.h"
#include "AnimBlendAssociation.h"
#include "General.h"
#include "PedPlacement.h"
#include "Script.h"
#include "Automobile.h"
#include "DMAudio.h"
#include "PlayerPed.h"
#include "World.h"

// defined in PedCarDoor.cpp
extern CVector vecPedQuickDraggedOutCarAnimOffset;
extern CVector vecPedDraggedOutCarAnimOffset;

static bool
IsPlayerOrKiller(CPed *ped)
{
	return ped->IsPlayer() || ped->m_objective == OBJECTIVE_KILL_CHAR_ON_FOOT || ped->m_objective == OBJECTIVE_KILL_CHAR_ANY_MEANS;
}

static bool
CanCarJack(CPed *ped, CVehicle *car)
{
	return ped->m_fHealth > 0.0f && (IsPlayerOrKiller(ped) ||
	       (car->VehicleCreatedBy != MISSION_VEHICLE && car->GetModelIndex() != MI_DODO));
}

static bool
CanBeCarJacked(CPed *pedInSeat)
{
	return pedInSeat && !pedInSeat->IsPedDoingDriveByShooting() && pedInSeat->m_nPedState == PED_DRIVING;
}

static bool
IsDoorUnused(CVehicle *car, uint8 doorFlag)
{
	return !car->bIsBeingCarJacked && !(doorFlag & car->m_nGettingInFlags) && !(doorFlag & car->m_nGettingOutFlags);
}

static CPed*
GetPedToJackOnRightSide(CPed *ped, CVehicle *car)
{
	CPed *pedInSeat = nil;

	if (car->pPassengers[0]) {
		pedInSeat = car->pPassengers[0];
	} else if (ped->m_nPedType == PEDTYPE_COP) {
		pedInSeat = car->pDriver;
	}

	return pedInSeat;
}

static bool
IsFreeToCarJack(CPed *ped)
{
	return ped->m_nPedState != PED_CARJACK && !ped->m_pVehicleAnim;
}

static bool
CanStartCarJack(CPed *ped, CVehicle *car, CPed *pedInSeat)
{
	if (!CanCarJack(ped, car))
		return false;
	if (!CanBeCarJacked(pedInSeat))
		return false;
	return IsFreeToCarJack(ped);
}

static void
ChooseDriverOfBus(CVehicle *car, CPed *&pedInSeat)
{
	if(car->bIsBus)
		pedInSeat = car->pDriver;
}

static bool
IsDoorUsable(CVehicle *car, eDoors door)
{
	return car->IsDoorReady(door) || car->IsDoorFullyOpen(door);
}

static void
StartCarJackAtDoor(CPed *ped, CVehicle *car, const eDoors &door, uint8 doorFlag)
{
	if (!((IsDoorUsable(car, door))))
		return;
	if (!IsDoorUnused(car, doorFlag))
		return;
	ped->SetCarJack_AllClear(car, ped->m_vehDoor, doorFlag);
}

void
CPed::SetCarJack(CVehicle* car)
{
	uint8 doorFlag;
	eDoors door;
	CPed *pedInSeat = nil;

	if (car->IsBoat())
		return;

	switch (m_vehDoor) {
		case CAR_DOOR_RF:
			doorFlag = CAR_DOOR_FLAG_RF;
			door = DOOR_FRONT_RIGHT;
			pedInSeat = GetPedToJackOnRightSide(this, car);
			break;
		case CAR_DOOR_RR:
			doorFlag = CAR_DOOR_FLAG_RR;
			door = DOOR_REAR_RIGHT;
			pedInSeat = car->pPassengers[2];
			break;
		case CAR_DOOR_LF:
			doorFlag = CAR_DOOR_FLAG_LF;
			door = DOOR_FRONT_LEFT;
			pedInSeat = car->pDriver;
			break;
		case CAR_DOOR_LR:
			doorFlag = CAR_DOOR_FLAG_LR;
			door = DOOR_REAR_LEFT;
			pedInSeat = car->pPassengers[1];
			break;
		default:
			doorFlag = CAR_DOOR_FLAG_UNKNOWN;
			break;
	}

	ChooseDriverOfBus(car, pedInSeat);

	if (!CanStartCarJack(this, car, pedInSeat))
		return;
	StartCarJackAtDoor(this, car, door, doorFlag);
}

static bool
IsAtLeftDoor(CPed *ped)
{
	return ped->m_vehDoor == CAR_DOOR_LF || ped->m_vehDoor == CAR_DOOR_LR;
}

void
CPed::SetCarJack_AllClear(CVehicle *car, uint32 doorNode, uint32 doorFlag)
{
	RemoveWeaponWhenEnteringVehicle();
	if (m_nPedState != PED_SEEK_CAR)
		SetStoredState();

	m_pSeekTarget = car;
	m_pSeekTarget->RegisterReference((CEntity**)&m_pSeekTarget);
	SetPedState(PED_CARJACK);
	car->bIsBeingCarJacked = true;
	m_pMyVehicle = (CVehicle*)m_pSeekTarget;
	m_pMyVehicle->RegisterReference((CEntity**)&m_pMyVehicle);
	((CVehicle*)m_pSeekTarget)->m_nNumGettingIn++;

	Say(m_nPedType == PEDTYPE_COP ? SOUND_PED_ARREST_COP : SOUND_PED_CAR_JACKING);
	CVector carEnterPos;
	carEnterPos = GetPositionToOpenCarDoor(car, m_vehDoor);

	car->m_nGettingInFlags |= doorFlag;
	m_vecOffsetSeek = carEnterPos - GetPosition();
	m_nPedStateTimer = CTimer::GetTimeInMilliseconds() + 600;
	float zDiff = Max(0.0f, carEnterPos.z - GetPosition().z);
	bUsesCollision = false;

	if (IsAtLeftDoor(this))
		m_pVehicleAnim = CAnimManager::BlendAnimation(GetClump(), ASSOCGRP_STD, zDiff > 4.4f ? ANIM_STD_CAR_ALIGNHI_DOOR_LHS : ANIM_STD_CAR_ALIGN_DOOR_LHS, 4.0f);
	else
		m_pVehicleAnim = CAnimManager::BlendAnimation(GetClump(), ASSOCGRP_STD, zDiff > 4.4f ? ANIM_STD_CAR_ALIGNHI_DOOR_RHS : ANIM_STD_CAR_ALIGN_DOOR_RHS, 4.0f);

	m_pVehicleAnim->SetFinishCallback(PedAnimAlignCB, this);
}

void
CPed::SetBeingDraggedFromCar(CVehicle *veh, uint32 vehEnterType, bool quickJack)
{
	if (m_nPedState == PED_DRAG_FROM_CAR)
		return;

	bUsesCollision = false;
	m_vecMoveSpeed = CVector(0.0f, 0.0f, 0.0f);
	m_nLastPedState = PED_IDLE;
	SetMoveState(PEDMOVE_STILL);
	m_pSeekTarget = veh;
	m_pSeekTarget->RegisterReference((CEntity **) &m_pSeekTarget);
	m_vehDoor = vehEnterType;
	if (m_vehDoor == CAR_DOOR_LF) {
		if (veh->pDriver && veh->pDriver->IsPlayer())
			veh->SetStatus(STATUS_PLAYER_DISABLED);
		else
			veh->SetStatus(STATUS_ABANDONED);
	}
	RemoveInCarAnims();
	SetMoveState(PEDMOVE_NONE);
	LineUpPedWithCar(LINE_UP_TO_CAR_START);
	m_pVehicleAnim = nil;
	SetPedState(PED_DRAG_FROM_CAR);
	bChangedSeat = false;
	bWillBeQuickJacked = quickJack;

	SetHeading(m_fRotationCur);

	Say(SOUND_PED_CAR_JACKED);
	SetRadioStation();
	veh->m_nGettingOutFlags |= GetCarDoorFlag(m_vehDoor);
}

static CAnimBlendAssociation*
FindSitAnim(CPed *ped)
{
	CAnimBlendAssociation *animAssoc = RpAnimBlendClumpGetAssociation(ped->GetClump(), ANIM_STD_CAR_SIT);
	if (!animAssoc) {
		animAssoc = RpAnimBlendClumpGetAssociation(ped->GetClump(), ANIM_STD_CAR_SIT_LO);
		if (!animAssoc) {
			animAssoc = RpAnimBlendClumpGetAssociation(ped->GetClump(), ANIM_STD_CAR_SIT_P);
			if (!animAssoc)
				animAssoc = RpAnimBlendClumpGetAssociation(ped->GetClump(), ANIM_STD_CAR_SIT_P_LO);
		}
	}
	return animAssoc;
}

static void
StopSitAnim(CPed *ped)
{
	CAnimBlendAssociation *animAssoc = FindSitAnim(ped);
	if (animAssoc)
		animAssoc->blendDelta = -1000.0f;
}

static AnimationId
ChooseLeftDraggedOutAnim(CPed *ped)
{
	AnimationId enterAnim;

	if (ped->bWillBeQuickJacked) {
		enterAnim = ANIM_STD_QUICKJACKED;
	} else if (ped->m_pMyVehicle->bLowVehicle) {
		enterAnim = ANIM_STD_JACKEDCAR_LO_LHS;
	} else {
		enterAnim = ANIM_STD_JACKEDCAR_LHS;
	}

	return enterAnim;
}

static void
PlayDraggedOutAnim(CPed *ped)
{
	AnimationId enterAnim;
	bool dontRunAnim = false;

	if (IsAtLeftDoor(ped)) {
		enterAnim = ChooseLeftDraggedOutAnim(ped);
	} else if (ped->m_vehDoor == CAR_DOOR_RF || ped->m_vehDoor == CAR_DOOR_RR) {
		if (ped->m_pMyVehicle->bLowVehicle)
			enterAnim = ANIM_STD_JACKEDCAR_LO_RHS;
		else
			enterAnim = ANIM_STD_JACKEDCAR_RHS;
	} else
		dontRunAnim = true;


	if (!dontRunAnim)
		ped->m_pVehicleAnim = CAnimManager::AddAnimation(ped->GetClump(), ASSOCGRP_STD, enterAnim);
}

void
CPed::BeingDraggedFromCar(void)
{
	PedLineUpPhase lineUpType;

	if (!m_pVehicleAnim) {
		CAnimManager::BlendAnimation(GetClump(), m_animGroup, ANIM_STD_IDLE, 100.0f);
		StopSitAnim(this);

		PlayDraggedOutAnim(this);

		m_pVehicleAnim->SetFinishCallback(PedSetDraggedOutCarCB, this);
		lineUpType = LINE_UP_TO_CAR_START;
	} else if (m_pVehicleAnim->currentTime <= 1.4f) {
		m_vecMoveSpeed = CVector(0.0f, 0.0f, 0.0f);
		lineUpType = LINE_UP_TO_CAR_START;
	} else {
		lineUpType = LINE_UP_TO_CAR_2;
	}
	
	LineUpPedWithCar(lineUpType);
#ifdef VC_PED_PORTS
	if (m_objective == OBJECTIVE_LEAVE_CAR_AND_DIE) {
		if (m_pMyVehicle) {
			m_pMyVehicle->ProcessOpenDoor(m_vehDoor, ANIM_STD_NUM, m_pVehicleAnim->currentTime * 5.0f);
		}
	}
#endif
}

static bool
AreNotOfMission(CPed *ped, CVehicle *veh)
{
	return ped->CharCreatedBy != MISSION_CHAR && veh->VehicleCreatedBy != MISSION_VEHICLE;
}

static bool
WillReclaimCarFromPlayer(CPed *ped, CVehicle *veh)
{
	return ped->m_pedStats->m_temper > ped->m_pedStats->m_fear
	       && AreNotOfMission(ped, veh)
	       && veh->pDriver && veh->pDriver->IsPlayer()
	       && !CTheScripts::IsPlayerOnAMission();
}

#ifdef VC_PED_PORTS
static bool
WillReclaimDriverlessCar(CPed *ped, CVehicle *veh)
{
	return ped->m_pedStats->m_temper > ped->m_pedStats->m_fear
	       && AreNotOfMission(ped, veh)
	       && !veh->pDriver && FindPlayerPed()->m_carInObjective == veh
	       && !CTheScripts::IsPlayerOnAMission();
}
#endif

static bool
CannotTakeCarBack(CPed *ped, CPed *driver)
{
	return !driver || driver == ped || driver->IsPlayer() && CTheScripts::IsPlayerOnAMission();
}

static void
TakeCarBackOrFlee(CPed *ped, CVehicle *veh)
{
	CPed *driver = veh->pDriver;
	if (CannotTakeCarBack(ped, driver)) {
		ped->SetFlee(veh->GetPosition(), 14000);
	} else {
		ped->ClearObjective();
		ped->SetObjective(OBJECTIVE_ENTER_CAR_AS_DRIVER, veh);
	}
	ped->bUsePedNodeSeek = true;
	ped->m_pNextPathNode = nil;
	ped->Say(SOUND_PED_FLEE_RUN);
}

static bool
WantsToFightBack(CPed *ped)
{
	return ped->m_pedInObjective && CGeneral::GetRandomNumber() & 1;
}

static void
StandUpToCarJacker(CPed *ped, CVehicle *veh)
{
	ped->bGonnaKillTheCarJacker = false;
	if (WantsToFightBack(ped)) {
		if (ped->m_objective != OBJECTIVE_KILL_CHAR_ON_FOOT)
			ped->SetObjective(OBJECTIVE_KILL_CHAR_ON_FOOT, ped->m_pedInObjective);

	} else {
		TakeCarBackOrFlee(ped, veh);
	}
}

static void
RunAwayFromCar(CPed *ped, CVehicle *veh)
{
	ped->SetFindPathAndFlee(veh->GetPosition(), 10000);
	if (CGeneral::GetRandomNumber() & 1 || ped->m_pedStats->m_fear > 70) {
		ped->SetMoveState(PEDMOVE_SPRINT);
		ped->Say(SOUND_PED_FLEE_SPRINT);
	} else {
		ped->Say(SOUND_PED_FLEE_RUN);
	}
}

static void
ReactToQuickJack(CPed *ped, CVehicle *veh)
{
	if (ped->bFleeAfterExitingCar) {
		ped->bFleeAfterExitingCar = false;
		ped->SetFlee(veh->GetPosition(), 14000);

	} else if (ped->bWanderPathAfterExitingCar) {
		ped->SetWanderPath(CGeneral::GetRandomNumberInRange(0.0f, 8.0f));
		ped->bWanderPathAfterExitingCar = false;

	} else if (ped->bGonnaKillTheCarJacker) {
		StandUpToCarJacker(ped, veh);
	} else if (WillReclaimCarFromPlayer(ped, veh)) {

#ifndef VC_PED_PORTS
		if (CGeneral::GetRandomNumber() < MYRAND_MAX / 2) {
			ped->SetObjective(OBJECTIVE_KILL_CHAR_ON_FOOT, veh->pDriver);
		} else
#endif
			ped->SetObjective(OBJECTIVE_ENTER_CAR_AS_DRIVER, veh);

#ifdef VC_PED_PORTS
	} else if (WillReclaimDriverlessCar(ped, veh)) {
		ped->SetObjective(OBJECTIVE_ENTER_CAR_AS_DRIVER, veh);
#endif
	} else {
		RunAwayFromCar(ped, veh);
	}
}

static void
TurnFromCar(CPed *ped, CVehicle *veh)
{
	ped->m_fRotationDest = veh->GetForward().Heading() - HALFPI;
	ped->m_fRotationCur = ped->m_fRotationDest;
	ped->CalculateNewOrientation();

	if (!veh->IsRoomForPedToLeaveCar(ped->m_vehDoor, &vecPedQuickDraggedOutCarAnimOffset))
		ped->PositionPedOutOfCollision();
}

void
CPed::PedSetQuickDraggedOutCarPositionCB(CAnimBlendAssociation *animAssoc, void *arg)
{
	CPed *ped = (CPed*)arg;

	CVehicle *veh = ped->m_pMyVehicle;

	CVector finalPos;
	CVector draggedOutOffset;

	CMatrix pedMat(ped->GetMatrix());
	ped->bUsesCollision = true;
	ped->RestartNonPartialAnims();
	draggedOutOffset = vecPedQuickDraggedOutCarAnimOffset;
	if (ped->m_vehDoor == CAR_DOOR_RF || ped->m_vehDoor == CAR_DOOR_RR)
		draggedOutOffset.x = -draggedOutOffset.x;

	finalPos = Multiply3x3(pedMat, draggedOutOffset) + ped->GetPosition();
	CPedPlacement::FindZCoorForPed(&finalPos);
	ped->m_vecMoveSpeed = CVector(0.0f, 0.0f, 0.0f);
	ped->SetPosition(finalPos);

	if (veh) {
		TurnFromCar(ped, veh);
	}

	if (!ped->CanSetPedState())
		return;

	ped->SetIdle();
	if (veh) {
		ReactToQuickJack(ped, veh);
	}
	if (ped->m_nLastPedState == PED_IDLE)
		ped->m_nLastPedState = PED_WANDER_PATH;
}

#ifdef VC_PED_PORTS
static bool
WillReturnToDriverlessCar(CPed *ped, CPed *driver)
{
	return ped->m_pedStats->m_temper > ped->m_pedStats->m_fear && AreNotOfMission(ped, ped->m_pMyVehicle) && !driver
	       && FindPlayerPed()->m_carInObjective == ped->m_pMyVehicle && !CTheScripts::IsPlayerOnAMission();
}
#endif

static bool
WillTakeCarBackFromPlayer(CPed *ped, CPed *driver)
{
	return ped->m_pedStats->m_temper > ped->m_pedStats->m_fear && AreNotOfMission(ped, ped->m_pMyVehicle) && driver
		&& driver->IsPlayer() && !CTheScripts::IsPlayerOnAMission();
}

static void
ConfrontCarJacker(CPed *ped, CPed *driver)
{
	// Kill objective is already set at this point.

	ped->bGonnaKillTheCarJacker = false;
	if (!ped->m_pedInObjective || !(CGeneral::GetRandomNumber() & 1)) {
		if (CannotTakeCarBack(ped, driver)) {
			ped->SetPedState(PED_NONE);
			ped->m_nLastPedState = PED_NONE;
			ped->SetFlee(ped->m_pMyVehicle->GetPosition(), 4000);
		} else {
			ped->ClearObjective();
			ped->SetObjective(OBJECTIVE_ENTER_CAR_AS_DRIVER, ped->m_pMyVehicle);
		}
	}
}

static void
TakeCarBackFromPlayer(CPed *ped, CPed *driver)
{
#ifndef VC_PED_PORTS
	if (CGeneral::GetRandomNumber() & 1)
		ped->SetObjective(OBJECTIVE_KILL_CHAR_ON_FOOT, driver);
	else
#endif
		ped->SetObjective(OBJECTIVE_ENTER_CAR_AS_DRIVER, ped->m_pMyVehicle);
}

static void
ReactToBeingDraggedOut(CPed *ped, CPed *driver)
{
	if (ped->IsPlayer()) {
		ped->SetIdle();

	} else if (ped->bFleeAfterExitingCar) {
		ped->bFleeAfterExitingCar = false;
		ped->SetFlee(ped->m_pMyVehicle->GetPosition(), 4000);

	} else if (ped->bWanderPathAfterExitingCar) {
		ped->SetWanderPath(CGeneral::GetRandomNumberInRange(0.0f, 8.0f));
		ped->bWanderPathAfterExitingCar = false;

	} else if (ped->bGonnaKillTheCarJacker) {
		ConfrontCarJacker(ped, driver);

	} else if (WillTakeCarBackFromPlayer(ped, driver)) {
		TakeCarBackFromPlayer(ped, driver);

	} else {
#ifdef VC_PED_PORTS
		if (WillReturnToDriverlessCar(ped, driver))
			ped->SetObjective(OBJECTIVE_ENTER_CAR_AS_DRIVER, ped->m_pMyVehicle);
		else
#endif
		{
			ped->SetPedState(PED_NONE);
			ped->m_nLastPedState = PED_NONE;
			ped->SetFindPathAndFlee(ped->m_pMyVehicle->GetPosition(), 10000);
		}
	}
}

static bool
HasNoRoomToGetOut(CPed *ped)
{
	return ped->m_pMyVehicle && !ped->m_pMyVehicle->IsRoomForPedToLeaveCar(ped->m_vehDoor, &vecPedDraggedOutCarAnimOffset);
}

void
CPed::PedSetDraggedOutCarPositionCB(CAnimBlendAssociation* animAssoc, void* arg)
{
	CPed *ped = (CPed*)arg;

	ped->bUsesCollision = true;
	ped->RestartNonPartialAnims();
	bool itsRearDoor = false;

	if (ped->m_vehDoor == CAR_DOOR_RF || ped->m_vehDoor == CAR_DOOR_RR)
		itsRearDoor = true;

	CMatrix pedMat(ped->GetMatrix());
	CVector posAfterBeingDragged = Multiply3x3(pedMat, (itsRearDoor ? -vecPedDraggedOutCarAnimOffset : vecPedDraggedOutCarAnimOffset));
	posAfterBeingDragged += ped->GetPosition();
#ifndef VC_PED_PORTS
	posAfterBeingDragged.z += 1.0f;
#endif
	CPedPlacement::FindZCoorForPed(&posAfterBeingDragged);
	ped->m_vecMoveSpeed = CVector(0.0f, 0.0f, 0.0f);
	ped->SetPosition(posAfterBeingDragged);

	if (HasNoRoomToGetOut(ped)) {
		ped->PositionPedOutOfCollision();
	}

	if (!ped->CanSetPedState())
		return;
	
	if (!ped->m_pMyVehicle) {
		ped->SetIdle();
		ped->SetGetUp();
		return;
	}

	CPed *driver = ped->m_pMyVehicle->pDriver;

	ReactToBeingDraggedOut(ped, driver);
	ped->SetGetUp();
}

static bool
IsDraggedOutSlowly(CPed *ped)
{
	return ped->m_pMyVehicle->bLowVehicle || ped->m_nPedType == PEDTYPE_COP;
}

bool
CPed::IsRoomToBeCarJacked(void)
{
	if (!m_pMyVehicle)
		return false;

	CVector offset;
	if (IsDraggedOutSlowly(this)) {
		offset = vecPedDraggedOutCarAnimOffset;
	} else {
		offset = vecPedQuickDraggedOutCarAnimOffset;
	}

	offset.z = 0.0f;
	if (m_pMyVehicle->IsRoomForPedToLeaveCar(CAR_DOOR_LF, &offset)) {
		return true;
	}

	return false;
}
