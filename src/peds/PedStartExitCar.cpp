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
HasDoor(CVehicle *veh, eDoors door, int32 doorNode)
{
	return !veh->IsDoorMissing(door) && veh->IsComponentPresent(doorNode);
}

void
AddYardieDoorSmoke(CVehicle *veh, uint32 doorNode)
{
	eDoors door;
	switch (doorNode) {
		case CAR_DOOR_RF:
			door = DOOR_FRONT_RIGHT;
			break;
		case CAR_DOOR_LF:
			door = DOOR_FRONT_LEFT;
			break;
		default:
			break;
	}

	if (HasDoor(veh, door, doorNode)) {
		CVector pos;
#ifdef FIX_BUGS
		veh->GetComponentWorldPosition(doorNode, pos);
#else
		veh->GetComponentWorldPosition(CAR_DOOR_LF, pos);
#endif
		CParticle::AddYardieDoorSmoke(pos, veh->GetMatrix());
	}
}

static bool
IsSpeederUpsideDown(CVehicle *boat)
{
	return boat->GetModelIndex() == MI_SPEEDER && boat->IsUpsideDown();
}

// Seperate function in VC, more logical. Not sure is it inlined in III.
void
CPed::SetExitBoat(CVehicle *boat)
{
#ifndef VC_PED_PORTS
	SetPedState(PED_IDLE);
	CVector firstPos = GetPosition();
	CAnimManager::BlendAnimation(GetClump(), m_animGroup, ANIM_STD_IDLE, 100.0f);
	if (IsSpeederUpsideDown(boat)) {
		m_pVehicleAnim = CAnimManager::BlendAnimation(GetClump(), ASSOCGRP_STD, ANIM_STD_CRAWLOUT_LHS, 8.0f);
		m_pVehicleAnim->SetFinishCallback(PedSetOutCarCB, this);
		m_vehDoor = CAR_DOOR_RF;
		SetPedState(PED_EXIT_CAR);
	} else {
		m_vehDoor = CAR_DOOR_RF;
		PedSetOutCarCB(nil, this);
		bIsStanding = true;
		m_pCurSurface = boat;
		m_pCurSurface->RegisterReference((CEntity**)&m_pCurSurface);
	}
	SetPosition(firstPos);
	SetMoveState(PEDMOVE_STILL);
	m_vecMoveSpeed = boat->m_vecMoveSpeed;
	bTryingToReachDryLand = true;
#else
	SetPedState(PED_IDLE);
	CVector newPos = GetPosition();
	RemoveInCarAnims();
	CColModel* boatCol = boat->GetColModel();
	if (boat->IsUpsideDown()) {
		newPos = { 0.0f, 0.0f, boatCol->boundingBox.min.z };
		newPos = boat->GetMatrix() * newPos;
		newPos.z += 1.0f;
		m_vehDoor = CAR_DOOR_RF;
		PedSetOutCarCB(nil, this);
		bIsStanding = true;
		m_pCurSurface = boat;
		m_pCurSurface->RegisterReference((CEntity**)&m_pCurSurface);
		m_pCurrentPhysSurface = boat;
	} else {
/*		if (boat->m_modelIndex != MI_SKIMMER || boat->bIsInWater) {
			if (boat->m_modelIndex == MI_SKIMMER)
				newPos.z += 2.0f
*/
			m_vehDoor = CAR_DOOR_RF;
			PedSetOutCarCB(nil, this);
			bIsStanding = true;
			m_pCurSurface = boat;
			m_pCurSurface->RegisterReference((CEntity**)&m_pCurSurface);
			m_pCurrentPhysSurface = boat;
			CColPoint foundCol;
			CEntity *foundEnt = nil;
			if (CWorld::ProcessVerticalLine(newPos, newPos.z - 1.4f, foundCol, foundEnt, false, true, false, false, false, false, nil))
				newPos.z = FEET_OFFSET + foundCol.point.z;
/*		// VC specific
		} else {
			m_vehDoor = CAR_DOOR_RF;
			PedSetOutCarCB(nil, this);
			bIsStanding = true;
			SetMoveState(PEDMOVE_STILL);
			bTryingToReachDryLand = true;
			float upMult = 1.04f + boatCol->boundingBox.min.z;
			float rightMult = 0.6f * boatCol->boundingBox.max.x;
			newPos = upMult * boat->GetUp() + rightMult * boat->GetRight() + boat->GetPosition();
			GetPosition() = newPos;
			if (m_pMyVehicle) {
				PositionPedOutOfCollision();
			} else {
				m_pMyVehicle = boat;
				PositionPedOutOfCollision();
				m_pMyVehicle = nil;
			}
			return;
		}
*/	}
	SetPosition(newPos);
	SetMoveState(PEDMOVE_STILL);
	m_vecMoveSpeed = boat->m_vecMoveSpeed;
#endif
	// Not there in VC.
	CWaterLevel::FreeBoatWakeArray();
}

static bool
CannotUseSideSeat(CPed *ped, CPed *pedOnSideSeat)
{
	return !pedOnSideSeat || !ped->IsPlayer() && ped->CharCreatedBy != MISSION_CHAR;
}

static bool
IsPlayingPartialAnim(CPed *ped)
{
	return ped->m_pVehicleAnim && ped->m_pVehicleAnim->flags & ASSOC_PARTIAL;
}

static bool
IsAtRightDoor(CPed *ped)
{
	return ped->m_vehDoor == CAR_DOOR_RF || ped->m_vehDoor == CAR_DOOR_RR;
}

static bool
IsAtLeftDoor(CPed *ped)
{
	return ped->m_vehDoor == CAR_DOOR_LF || ped->m_vehDoor == CAR_DOOR_LR;
}

static void
PlayCrawlOutAnim(CPed *ped)
{
	if (IsAtRightDoor(ped)) {
		ped->m_pVehicleAnim = CAnimManager::AddAnimation(ped->GetClump(), ASSOCGRP_STD, ANIM_STD_CRAWLOUT_RHS);
	} else if (IsAtLeftDoor(ped)) {
		ped->m_pVehicleAnim = CAnimManager::AddAnimation(ped->GetClump(), ASSOCGRP_STD, ANIM_STD_CRAWLOUT_LHS);
	}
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

static void
ReserveDoorForExit(CPed *ped, CVehicle *veh)
{
	switch (ped->m_vehDoor) {
		case CAR_DOOR_RF:
			veh->m_nGettingOutFlags |= CAR_DOOR_FLAG_RF;
			break;
		case CAR_DOOR_RR:
			veh->m_nGettingOutFlags |= CAR_DOOR_FLAG_RR;
			break;
		case CAR_DOOR_LF:
			veh->m_nGettingOutFlags |= CAR_DOOR_FLAG_LF;
			break;
		case CAR_DOOR_LR:
			veh->m_nGettingOutFlags |= CAR_DOOR_FLAG_LR;
			break;
		default:
			break;
	}
}

static void
PlaceOnGroundOrVehicle(CPed *ped)
{
	// This is same code with CPedPlacement::FindZCoorForPed, except we start from z + 1.5 and also check vehicles.
	float zForPed;
	float startZ = ped->GetPosition().z - 100.0f;
	float foundColZ = -100.0f;
	float foundColZ2 = -100.0f;
	CColPoint foundCol;
	CEntity* foundEnt;

	CVector vec = ped->GetPosition();
	vec.z += 1.5f;

	if (CWorld::ProcessVerticalLine(vec, startZ, foundCol, foundEnt, true, true, false, false, true, false, nil))
		foundColZ = foundCol.point.z;

	// Adjust coords and do a second test
	vec.x += 0.1f;
	vec.y += 0.1f;

	if (CWorld::ProcessVerticalLine(vec, startZ, foundCol, foundEnt, true, true, false, false, true, false, nil))
		foundColZ2 = foundCol.point.z;

	zForPed = Max(foundColZ, foundColZ2);

	if (zForPed > -99.0f)
		ped->GetMatrix().GetPosition().z = FEET_OFFSET + zForPed;
}

static void
AbandonCarAsDriver(CPed *ped, CVehicle *veh)
{
	if (veh->pDriver == ped) {
		if (ped->IsPlayer())
			veh->SetStatus(STATUS_PLAYER_DISABLED);
		else
			veh->SetStatus(STATUS_ABANDONED);
	}
}

static void
ChooseMovementAfterExit(CPed *ped)
{
	if (ped->m_nPedState == PED_FLEE_POS) {
		ped->m_nLastPedState = PED_FLEE_POS;
		ped->m_nPrevMoveState = PEDMOVE_RUN;
		ped->SetMoveState(PEDMOVE_SPRINT);
	} else {
		ped->m_nLastPedState = PED_IDLE;
		ped->m_nPrevMoveState = PEDMOVE_STILL;
		ped->SetMoveState(PEDMOVE_STILL);
	}
}

static void
PlayRearRightGetOutAnim(CPed *ped, CVehicle *veh, bool isLow)
{
	if (veh->bIsVan) {
		ped->m_pVehicleAnim = CAnimManager::AddAnimation(ped->GetClump(), ASSOCGRP_STD, ANIM_STD_VAN_GET_OUT_REAR_RHS);
	} else if (isLow) {
		ped->m_pVehicleAnim = CAnimManager::AddAnimation(ped->GetClump(), ASSOCGRP_STD, ANIM_STD_GETOUT_LO_RHS);
	} else {
		ped->m_pVehicleAnim = CAnimManager::AddAnimation(ped->GetClump(), ASSOCGRP_STD, ANIM_STD_GETOUT_RHS);
	}
}

static void
PlayRearLeftGetOutAnim(CPed *ped, CVehicle *veh, bool isLow)
{
	if (veh->bIsVan) {
		ped->m_pVehicleAnim = CAnimManager::AddAnimation(ped->GetClump(), ASSOCGRP_STD, ANIM_STD_VAN_GET_OUT_REAR_LHS);
	} else if (isLow) {
		ped->m_pVehicleAnim = CAnimManager::AddAnimation(ped->GetClump(), ASSOCGRP_STD, ANIM_STD_GETOUT_LO_LHS);
	} else {
		ped->m_pVehicleAnim = CAnimManager::AddAnimation(ped->GetClump(), ASSOCGRP_STD, ANIM_STD_GETOUT_LHS);
	}
}

static void
PlayFrontRightGetOutAnim(CPed *ped, CVehicle *veh, bool isLow, bool addDoorSmoke)
{
	if (veh->bIsBus) {
		ped->m_pVehicleAnim = CAnimManager::AddAnimation(ped->GetClump(), ASSOCGRP_STD, ANIM_STD_COACH_GET_OUT_LHS);
	} else {
		if (isLow)
			ped->m_pVehicleAnim = CAnimManager::AddAnimation(ped->GetClump(), ASSOCGRP_STD, ANIM_STD_GETOUT_LO_RHS);
		else
			ped->m_pVehicleAnim = CAnimManager::AddAnimation(ped->GetClump(), ASSOCGRP_STD, ANIM_STD_GETOUT_RHS);

		if (addDoorSmoke)
			AddYardieDoorSmoke(veh, CAR_DOOR_RF);
	}
}

static void
GetOutOnLeftSide(CPed *ped, CVehicle *veh, bool isLow, bool addDoorSmoke)
{
	if (isLow)
		ped->m_pVehicleAnim = CAnimManager::AddAnimation(ped->GetClump(), ASSOCGRP_STD, ANIM_STD_GETOUT_LO_LHS);
	else
		ped->m_pVehicleAnim = CAnimManager::AddAnimation(ped->GetClump(), ASSOCGRP_STD, ANIM_STD_GETOUT_LHS);

	if (addDoorSmoke)
		AddYardieDoorSmoke(veh, CAR_DOOR_LF);
}

static void
PlayGetOutAnim(CPed *ped, CVehicle *veh, bool isLow)
{
	bool addDoorSmoke = false;
	if (veh->GetModelIndex() == MI_YARDIE)
		addDoorSmoke = true;

	switch (ped->m_vehDoor) {
		case CAR_DOOR_RF:
			PlayFrontRightGetOutAnim(ped, veh, isLow, addDoorSmoke);
			break;
		case CAR_DOOR_RR:
			PlayRearRightGetOutAnim(ped, veh, isLow);
			break;
		case CAR_DOOR_LF:
			if (veh->bIsBus) {
				ped->m_pVehicleAnim = CAnimManager::AddAnimation(ped->GetClump(), ASSOCGRP_STD, ANIM_STD_COACH_GET_OUT_LHS);
			} else {
				GetOutOnLeftSide(ped, veh, isLow, addDoorSmoke);
			}
			break;
		case CAR_DOOR_LR:
			PlayRearLeftGetOutAnim(ped, veh, isLow);
			break;
		default:
			break;
	}
}

static void
StopCarWithoutPlayer(CVehicle *veh)
{
	if (veh->pDriver && !veh->pDriver->IsPlayer()) {
		veh->AutoPilot.m_nCruiseSpeed = 0;
		veh->AutoPilot.m_nCarMission = MISSION_NONE;
	}
}

static bool
IsAlreadyLeavingCar(CPed *ped)
{
	return ped->m_nPedState == PED_EXIT_CAR || ped->m_nPedState == PED_DRAG_FROM_CAR;
}

static bool
CanUseExitDoor(CPed *ped, CVehicle *veh, bool someoneExitsFromOurExitDoor)
{
	return !someoneExitsFromOurExitDoor || ped->m_nPedType == PEDTYPE_COP && veh->bIsBus;
}

static void
PlayExitAnim(CPed *ped, CVehicle *veh, bool isLow)
{
	if (veh->GetUp().z > -0.8f) {
		PlayGetOutAnim(ped, veh, isLow);
		if (!ped->bBusJacked) {
			ReserveDoorForExit(ped, veh);
		}
		ped->m_pVehicleAnim->SetFinishCallback(CPed::PedAnimStepOutCarCB, ped);
	} else {
		PlayCrawlOutAnim(ped);
		ped->m_pVehicleAnim->SetFinishCallback(CPed::PedSetOutCarCB, ped);
	}
}

static uint32
ChooseDoorForExtraSeat(CPed *ped, CVehicle *veh, uint32 optedDoorNode)
{
	for (int i = 3; i < veh->m_nNumMaxPassengers; ++i) {
		if (veh->pPassengers[i] == ped) {
			if (i & 1)
				optedDoorNode = CAR_DOOR_RR;
			else
				optedDoorNode = CAR_DOOR_LR;

			break;
		}
	}

	return optedDoorNode;
}

static void
LeaveCar(CPed *ped, CVehicle *veh, bool teleportNeeded, bool isLow)
{
	if (teleportNeeded) {
		CPed::PedSetOutCarCB(nil, ped);

		PlaceOnGroundOrVehicle(ped);
	} else {
		PlayExitAnim(ped, veh, isLow);
	}
}

static uint32
ChooseExitDoor(CPed *ped, CVehicle *veh)
{
	uint32 optedDoorNode;

	optedDoorNode = CAR_DOOR_LF;
	if (!veh->bIsBus) {
		if (veh->pDriver == ped) {
			optedDoorNode = CAR_DOOR_LF;
		} else if (veh->pPassengers[0] == ped) {
			optedDoorNode = CAR_DOOR_RF;
		} else if (veh->pPassengers[1] == ped) {
			optedDoorNode = CAR_DOOR_LR;
		} else if (veh->pPassengers[2] == ped) {
			optedDoorNode = CAR_DOOR_RR;
		} else {
			optedDoorNode = ChooseDoorForExtraSeat(ped, veh, optedDoorNode);
		}
	}

	return optedDoorNode;
}

static void
StartExitingCar(CPed *ped, uint32 optedDoorNode)
{
	ped->m_pSeekTarget->RegisterReference((CEntity**) &ped->m_pSeekTarget);
	ped->m_vehDoor = optedDoorNode;
	ped->SetPedState(PED_EXIT_CAR);
	if (IsPlayingPartialAnim(ped))
		ped->m_pVehicleAnim->blendDelta = -1000.0f;
}

static void
StopAndChooseExitDoor(CPed *ped, CVehicle *veh, uint32 wantedDoorNode, uint32 &optedDoorNode)
{
	ped->m_vecMoveSpeed = CVector(0.0f, 0.0f, 0.0f);
	ped->m_vecTurnSpeed = CVector(0.0f, 0.0f, 0.0f);
	if (wantedDoorNode == 0) {
		optedDoorNode = ChooseExitDoor(ped, veh);
	}
}

static void
CheckIfSomeoneEnters(CVehicle *veh, uint8 doorFlag, bool &someoneEntersFromOurExitDoor)
{
	if (veh->m_nGettingInFlags & doorFlag)
		someoneEntersFromOurExitDoor = true;
}

static void
CheckIfSomeoneExits(CVehicle *veh, uint8 doorFlag, bool &someoneExitsFromOurExitDoor)
{
	if (veh->m_nGettingOutFlags & doorFlag)
		someoneExitsFromOurExitDoor = true;
}

static bool
IsRandomPed(CPed *ped)
{
	return !ped->IsPlayer() && ped->CharCreatedBy != MISSION_CHAR;
}

static void
ShowPedInBus(CPed *ped, CVehicle *veh)
{
	if (veh->bIsBus)
		ped->bRenderPedInCar = true;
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

static void
CheckWhoUsesExitDoor(CVehicle *veh, uint32 optedDoorNode, bool &someoneEntersFromOurExitDoor, bool &someoneExitsFromOurExitDoor)
{
	switch (optedDoorNode) {
		case CAR_DOOR_RF:
			CheckIfSomeoneEnters(veh, CAR_DOOR_FLAG_RF, someoneEntersFromOurExitDoor);
			CheckIfSomeoneExits(veh, CAR_DOOR_FLAG_RF, someoneExitsFromOurExitDoor);
			break;
		case CAR_DOOR_RR:
			CheckIfSomeoneEnters(veh, CAR_DOOR_FLAG_RR, someoneEntersFromOurExitDoor);
			CheckIfSomeoneExits(veh, CAR_DOOR_FLAG_RR, someoneExitsFromOurExitDoor);
			break;
		case CAR_DOOR_LF:
			CheckIfSomeoneEnters(veh, CAR_DOOR_FLAG_LF, someoneEntersFromOurExitDoor);
			CheckIfSomeoneExits(veh, CAR_DOOR_FLAG_LF, someoneExitsFromOurExitDoor);
			break;
		case CAR_DOOR_LR:
			CheckIfSomeoneEnters(veh, CAR_DOOR_FLAG_LR, someoneEntersFromOurExitDoor);
			CheckIfSomeoneExits(veh, CAR_DOOR_FLAG_LR, someoneExitsFromOurExitDoor);
			break;
		default:
			break;
	}
}

static bool
StaysForEnteringPed(CPed *ped, bool someoneEntersFromOurExitDoor)
{
	if (someoneEntersFromOurExitDoor && ped->m_objective == OBJECTIVE_LEAVE_CAR) {
		ped->RestorePreviousObjective();
		return true;
	}
	return false;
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

static bool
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

// wantedDoorNode = 0 means that func. will determine it
void
CPed::SetExitCar(CVehicle *veh, uint32 wantedDoorNode)
{
	uint32 optedDoorNode = wantedDoorNode;
	bool teleportNeeded = false;
	bool isLow = !!veh->bLowVehicle;
	if (!veh->CanPedExitCar()) {
		StopCarWithoutPlayer(veh);
		return;
	}

	if (IsAlreadyLeavingCar(this))
		return;

	StopAndChooseExitDoor(this, veh, wantedDoorNode, optedDoorNode);
	bool someoneExitsFromOurExitDoor = false;
	bool someoneEntersFromOurExitDoor = false;
	CheckWhoUsesExitDoor(veh, optedDoorNode, someoneEntersFromOurExitDoor, someoneExitsFromOurExitDoor);
	if (StaysForEnteringPed(this, someoneEntersFromOurExitDoor))
		return;
	if (!CanUseExitDoor(this, veh, someoneExitsFromOurExitDoor))
		return;

	// Again, unused...
	// CVector exitPos = GetPositionToOpenCarDoor(veh, optedDoorNode);
	if (!FindsRoomToLeaveCar(this, veh, optedDoorNode, teleportNeeded))
		return;
	ChooseMovementAfterExit(this);

	ReplaceWeaponWhenExitingVehicle();
	bUsesCollision = false;
	m_pSeekTarget = veh;
	StartExitingCar(this, optedDoorNode);
	SetMoveState(PEDMOVE_NONE);
	CAnimManager::BlendAnimation(GetClump(), m_animGroup, ANIM_STD_IDLE, 100.0f);
	RemoveInCarAnims();
	veh->AutoPilot.m_nCruiseSpeed = 0;
	LeaveCar(this, veh, teleportNeeded, isLow);
	bChangedSeat = false;
	ShowPedInBus(this, veh);

	SetRadioStation();
	AbandonCarAsDriver(this, veh);
}
