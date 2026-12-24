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
	if (someoneEntersFromOurExitDoor && m_objective == OBJECTIVE_LEAVE_CAR) {
		RestorePreviousObjective();
		return;
	}
	if (CanUseExitDoor(this, veh, someoneExitsFromOurExitDoor)) {
		// Again, unused...
		// CVector exitPos = GetPositionToOpenCarDoor(veh, optedDoorNode);
		bool thereIsRoom = veh->IsRoomForPedToLeaveCar(optedDoorNode, nil);
		if (veh->IsOnItsSide()) {
			teleportNeeded = true;
		} else if (!thereIsRoom) {
			bool trySideSeat = false;
			CPed *pedOnSideSeat = nil;
			switch (optedDoorNode) {
				case CAR_DOOR_RF:
					if (veh->pDriver || veh->m_nGettingInFlags & CAR_DOOR_FLAG_LF) {
						pedOnSideSeat = veh->pDriver;
						trySideSeat = true;
					} else
						optedDoorNode = CAR_DOOR_LF;

					break;
				case CAR_DOOR_RR:
					if (veh->pPassengers[1] || veh->m_nGettingInFlags & CAR_DOOR_FLAG_LR) {
						pedOnSideSeat = veh->pPassengers[1];
						trySideSeat = true;
					} else
						optedDoorNode = CAR_DOOR_LR;

					break;
				case CAR_DOOR_LF:
					if (veh->pPassengers[0] || veh->m_nGettingInFlags & CAR_DOOR_FLAG_RF) {
						pedOnSideSeat = veh->pPassengers[0];
						trySideSeat = true;
					} else
						optedDoorNode = CAR_DOOR_RF;

					break;
				case CAR_DOOR_LR:
					if (veh->pPassengers[2] || veh->m_nGettingInFlags & CAR_DOOR_FLAG_RR) {
						pedOnSideSeat = (CPed*)veh->pPassengers[2];
						trySideSeat = true;
					} else
						optedDoorNode = CAR_DOOR_RR;

					break;
				default:
					break;
			}
			if (trySideSeat) {
				if (CannotUseSideSeat(this, pedOnSideSeat))
					return;

				optedDoorNode = GetDoorOnOtherSide(optedDoorNode);
			}
			// ...
			// CVector exitPos = GetPositionToOpenCarDoor(veh, optedDoorNode);
			if (!veh->IsRoomForPedToLeaveCar(optedDoorNode, nil)) {
				if (IsRandomPed(this))
					return;

				teleportNeeded = true;
			}
		}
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
}

static bool
ShouldLineUpAtEnd(AnimationId exitAnim, float animTime)
{
	return exitAnim == ANIM_STD_CAR_CLOSE_RHS || exitAnim == ANIM_STD_CAR_CLOSE_LHS || animTime > 0.3f;
}

static void
LineUpWhileExiting(CPed *ped, AnimationId exitAnim, float animTime)
{
	// Car is upside down
	if (ped->m_pMyVehicle->GetUp().z > -0.8f) {
		if (ShouldLineUpAtEnd(exitAnim, animTime))
			ped->LineUpPedWithCar(LINE_UP_TO_CAR_END);
		else
			ped->LineUpPedWithCar((ped->m_pMyVehicle->GetModelIndex() == MI_DODO ? LINE_UP_TO_CAR_END : LINE_UP_TO_CAR_START));
	} else {
		ped->LineUpPedWithCar(LINE_UP_TO_CAR_END);
	}
}

static bool
ShouldKnockOver(CPed *foundPed, float animTime)
{
	return foundPed && animTime > 0.4f && foundPed->IsPedInControl();
}

void
CPed::ExitCar(void)
{
	if (!m_pVehicleAnim)
		return;

	AnimationId exitAnim = (AnimationId) m_pVehicleAnim->animId;
	float animTime = m_pVehicleAnim->currentTime;

	m_pMyVehicle->ProcessOpenDoor(m_vehDoor, exitAnim, animTime);

	if (m_pSeekTarget) {
		LineUpWhileExiting(this, exitAnim, animTime);
	}

	// If there is someone in front of the door, make him fall while we exit.
	if (m_nPedState == PED_EXIT_CAR) {
		CPed *foundPed = nil;
		for (int i = 0; i < m_numNearPeds; i++) {
			if ((m_nearPeds[i]->GetPosition() - GetPosition()).MagnitudeSqr2D() < 0.04f) {
				foundPed = m_nearPeds[i];
				break;
			}
		}
		if (ShouldKnockOver(foundPed, animTime))
			foundPed->SetFall(1000, ANIM_STD_HIGHIMPACT_FRONT, 1);
	}
}

static void
StopRightAndDrivebyAnims(CPed *ped)
{
	CAnimBlendAssociation *animAssoc;

	animAssoc = RpAnimBlendClumpGetAssociation(ped->GetClump(), ANIM_STD_CAR_DRIVE_LEFT);
	StopAnim(animAssoc);
	animAssoc = RpAnimBlendClumpGetAssociation(ped->GetClump(), ANIM_STD_CAR_DRIVE_RIGHT);
	StopAnim(animAssoc);
	animAssoc = RpAnimBlendClumpGetAssociation(ped->GetClump(), ANIM_STD_CAR_DRIVEBY_LEFT);
	StopAnim(animAssoc);
	animAssoc = RpAnimBlendClumpGetAssociation(ped->GetClump(), ANIM_STD_CAR_DRIVEBY_RIGHT);
	StopAnim(animAssoc);
}

void
CPed::RemoveInCarAnims(void)
{
	if (!IsPlayer())
		return;

	CAnimBlendAssociation *animAssoc;

	if (m_pMyVehicle && m_pMyVehicle->bLowVehicle) {
		animAssoc = RpAnimBlendClumpGetAssociation(GetClump(), ANIM_STD_CAR_DRIVE_LEFT_LO);
		StopAnim(animAssoc);
		animAssoc = RpAnimBlendClumpGetAssociation(GetClump(), ANIM_STD_CAR_DRIVE_RIGHT_LO);
		StopAnim(animAssoc);
		animAssoc = RpAnimBlendClumpGetAssociation(GetClump(), ANIM_STD_CAR_DRIVEBY_LEFT);
		StopAnim(animAssoc);
		animAssoc = RpAnimBlendClumpGetAssociation(GetClump(), ANIM_STD_CAR_DRIVEBY_RIGHT);
		StopAnim(animAssoc);
	} else {
		StopRightAndDrivebyAnims(this);
	}

#ifdef VC_PED_PORTS
	animAssoc = RpAnimBlendClumpGetAssociation(GetClump(), ANIM_STD_BOAT_DRIVE);
	if (animAssoc)
		animAssoc->blendDelta = -1000.0f;
#endif

	animAssoc = RpAnimBlendClumpGetAssociation(GetClump(), ANIM_STD_CAR_LOOKBEHIND);
	StopAnim(animAssoc);
}

static bool
IsFreePlaceNearVehicle(CPed *ped, CVector &vehPos, CVector &potentialPos, CVector &adjustedPotentialPos)
{
	return CWorld::GetIsLineOfSightClear(vehPos, adjustedPotentialPos, true, false, false, true, false, false, false)
		&& !CWorld::TestSphereAgainstWorld(potentialPos, 0.6f, ped, true, false, false, true, false, false);
}

static bool
IsNoPlaceFree(bool putSomewhereClose, bool putNearVeh)
{
	return !putSomewhereClose && !putNearVeh;
}

bool
CPed::PositionPedOutOfCollision(void)
{
	CVehicle *veh;
	CVector posNearVeh;
	CVector posSomewhereClose;
	bool putNearVeh = false;
	bool putSomewhereClose = false;
	int smallestDistNearVeh = 999;
	int smallestDistSomewhereClose = 999;

	if (!m_pMyVehicle)
		return false;

	CVector vehPos = m_pMyVehicle->GetPosition();
	CVector potentialPos;
	potentialPos.y = GetPosition().y - 3.5f;
	potentialPos.z = GetPosition().z;

	for (int yTry = 0; yTry < 15; yTry++) {
		potentialPos.x = GetPosition().x - 3.5f;

		for (int xTry = 0; xTry < 15; xTry++) {
			CPedPlacement::FindZCoorForPed(&potentialPos);
			CVector distVec = potentialPos - vehPos;
			float dist = distVec.Magnitude();

			// Makes close distances bigger for some reason.
			float mult = (0.6f + dist) / dist;
			CVector adjustedPotentialPos = distVec * mult + vehPos;
			if (IsFreePlaceNearVehicle(this, vehPos, potentialPos, adjustedPotentialPos)) {

				float potentialChangeSqr = (potentialPos - GetPosition()).MagnitudeSqr();
				veh = (CVehicle*)CWorld::TestSphereAgainstWorld(potentialPos, 0.6f, this, false, true, false, false, false, false);
				if (veh) {
					if (potentialChangeSqr < smallestDistNearVeh) {
						posNearVeh = potentialPos;
						putNearVeh = true;
						smallestDistNearVeh = potentialChangeSqr;
					}
				} else if (potentialChangeSqr < smallestDistSomewhereClose) {
					smallestDistSomewhereClose = potentialChangeSqr;
					posSomewhereClose = potentialPos;
					putSomewhereClose = true;
				}
			}
			potentialPos.x += 0.5f;
		}
		potentialPos.y += 0.5f;
	}

	if (IsNoPlaceFree(putSomewhereClose, putNearVeh))
		return false;

	// We refrain from using posNearVeh, probably because of it may be top of the vehicle.
	if (putSomewhereClose) {
		SetPosition(posSomewhereClose);
	} else {
		CVector vehSize = veh->GetModelInfo()->GetColModel()->boundingBox.max;
		posNearVeh.z += vehSize.z;
		SetPosition(posNearVeh);
	}
	return true;
}
