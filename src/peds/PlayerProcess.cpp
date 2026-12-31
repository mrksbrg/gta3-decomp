#include "common.h"
#include "RwHelper.h"
#include "PlayerPed.h"
#include "Wanted.h"
#include "Fire.h"
#include "DMAudio.h"
#include "Pad.h"
#include "Camera.h"
#include "WeaponEffects.h"
#include "ModelIndices.h"
#include "World.h"
#include "RpAnimBlend.h"
#include "AnimBlendAssociation.h"
#include "General.h"
#include "Pools.h"
#include "Darkel.h"
#include "CarCtrl.h"
#include "SaveBuf.h"
#include "PlayerProcessStates.h"

static bool
IsBetween(float angle, float minAngle, float maxAngle)
{
	return angle > minAngle && angle < maxAngle;
}

static void
TurnHeadAsFarAsPossible(CPlayerPed *player, float &camAngle)
{
	float rightTurnAngle = CGeneral::LimitRadianAngle(player->m_fRotationCur - DEGTORAD(150.0f));
	float leftTurnAngle = CGeneral::LimitRadianAngle(DEGTORAD(150.0f) + player->m_fRotationCur);
	if (player->m_fLookDirection == 999999.0f)
		camAngle = rightTurnAngle;
	else if (Abs(rightTurnAngle - player->m_fLookDirection) < Abs(leftTurnAngle - player->m_fLookDirection))
		camAngle = rightTurnAngle;
	else
		camAngle = leftTurnAngle;
}

static void
LookWhereCameraLooks(CPlayerPed *player)
{
	player->m_lookTimer = 0;
	float camAngle = CGeneral::LimitRadianAngle(TheCamera.Cams[TheCamera.ActiveCam].Front.Heading());
	float angleBetweenPlayerAndCam = Abs(camAngle - player->m_fRotationCur);
	if (player->m_nPedState != PED_ATTACK && IsBetween(angleBetweenPlayerAndCam, DEGTORAD(30.0f), DEGTORAD(330.0f))) {

		if (IsBetween(angleBetweenPlayerAndCam, DEGTORAD(150.0f), DEGTORAD(210.0f))) {
			TurnHeadAsFarAsPossible(player, camAngle);
		}
		player->SetLookFlag(camAngle, true);
		player->SetLookTimer(CTimer::GetTimeStepInMilliseconds() * 5.0f);
	} else {
		player->ClearLookFlag();
	}
}

static bool
IsStandingOnBoat(CPlayerPed *player)
{
	return player->m_pCurrentPhysSurface && player->m_pCurrentPhysSurface->IsVehicle() && ((CVehicle*)player->m_pCurrentPhysSurface)->IsBoat();
}

static bool
IsBoat(CVehicle *veh)
{
	return veh && veh->IsBoat();
}

static void
SearchBoat(CPlayerPed *player)
{
	CVehicle *nearVeh = (CVehicle*)CWorld::TestSphereAgainstWorld(player->GetPosition(), 7.0f, nil,
							{ false, true, false, false, false, false });
	if (IsBoat(nearVeh))
		player->bTryingToReachDryLand = true;
	else
		player->bTryingToReachDryLand = false;
}

static void
LookForBoatNearby(CPlayerPed *player)
{
	if (IsStandingOnBoat(player)) {
		player->bTryingToReachDryLand = true;
	} else if (!(((uint8)CTimer::GetFrameCounter() + player->m_randomSeed) & 0xF)) {
		SearchBoat(player);
	}
}

static bool
IsDrivingAway(CPad *padUsed)
{
	return padUsed && (padUsed->GetAccelerate() != 0.0f || padUsed->GetSteeringLeftRight() != 0.0f || padUsed->GetBrake() != 0.0f);
}

static bool
IsDoorBusy(CPlayerPed *player, CAnimBlendAssociation *rollDoorAssoc)
{
	return player->m_pMyVehicle->m_nGettingOutFlags & CAR_DOOR_FLAG_LF || rollDoorAssoc;
}

static bool
WasLookingBehind()
{
	return TheCamera.Cams[TheCamera.ActiveCam].Mode == CCam::MODE_FOLLOWPED
		&& TheCamera.Cams[TheCamera.ActiveCam].DirectionWasLooking == LOOKING_BEHIND;
}

static bool
IsLookingWhileSprinting(CPlayerPed *player)
{
	return player->m_nMoveState == PEDMOVE_SPRINT && player->bIsLooking;
}

static void
LookBehindOrStopLooking(CPlayerPed *player, CPad *padUsed)
{
	if (padUsed) {
		if (WasLookingBehind()) {

			LookWhereCameraLooks(player);
		}
	}
	if (IsLookingWhileSprinting(player)) {
		player->ClearLookFlag();
		player->SetLookTimer(250);
	}
}

static bool
IsNotRunning(CPlayerPed *player)
{
	return player->m_nMoveState != PEDMOVE_RUN && player->m_nMoveState != PEDMOVE_SPRINT;
}

static void
RestoreEnergy(CPlayerPed *player)
{
	if (IsNotRunning(player))
		player->RestoreSprintEnergy(1.0f);
	else if (player->m_nMoveState == PEDMOVE_RUN)
		player->RestoreSprintEnergy(0.3f);
}

static void
MoveRollingDoor(CPlayerPed *player, CAnimBlendAssociation *rollDoorAssoc)
{
	if (rollDoorAssoc)
		player->m_pMyVehicle->ProcessOpenDoor(CAR_DOOR_LF, ANIM_STD_CAR_CLOSE_DOOR_ROLLING_LHS, rollDoorAssoc->currentTime);
}

static bool
IsDriverDoorOpen(CPlayerPed *player)
{
	return player->m_pMyVehicle->IsCar() && ((CAutomobile*)player->m_pMyVehicle)->Damage.GetDoorStatus(DOOR_FRONT_LEFT) == DOOR_STATUS_SWINGING;
}

static CAnimBlendAssociation*
StartRollingDoor(CPlayerPed *player)
{
	CAnimBlendAssociation *rollDoorAssoc;
	if (player->m_pMyVehicle->bLowVehicle)
		rollDoorAssoc = CAnimManager::AddAnimation(player->GetClump(), ASSOCGRP_STD, ANIM_STD_CAR_CLOSE_DOOR_ROLLING_LO_LHS);
	else
		rollDoorAssoc = CAnimManager::AddAnimation(player->GetClump(), ASSOCGRP_STD, ANIM_STD_CAR_CLOSE_DOOR_ROLLING_LHS);
	return rollDoorAssoc;
}

static void
DriveOffOrCloseDoor(CPlayerPed *player, CPad *padUsed, CAnimBlendAssociation *rollDoorAssoc)
{
	// These comparisons are wrong, they return uint16
	if (IsDrivingAway(padUsed)) {
		MoveRollingDoor(player, rollDoorAssoc);

	} else {
		player->m_pMyVehicle->m_nGettingOutFlags |= CAR_DOOR_FLAG_LF;
		rollDoorAssoc = StartRollingDoor(player);

		rollDoorAssoc->SetFinishCallback(CPed::PedAnimDoorCloseRollingCB, player);
	}
}

static void
CloseOpenDoor(CPlayerPed *player, CPad *padUsed)
{
	CAnimBlendAssociation *rollDoorAssoc = RpAnimBlendClumpGetAssociation(player->GetClump(), ANIM_STD_CAR_CLOSE_DOOR_ROLLING_LHS);

	if (IsDoorBusy(player, rollDoorAssoc) || (rollDoorAssoc = RpAnimBlendClumpGetAssociation(player->GetClump(), ANIM_STD_CAR_CLOSE_DOOR_ROLLING_LO_LHS))) {
		MoveRollingDoor(player, rollDoorAssoc);

	} else {
		DriveOffOrCloseDoor(player, padUsed, rollDoorAssoc);
	}
}

static void
CloseDriverDoor(CPlayerPed *player, CPad *padUsed)
{
	if (IsDriverDoorOpen(player)) {
		CloseOpenDoor(player, padUsed);
	}
}

void
CPlayerPed::ProcessControl(void)
{
	UpdateEvading(this);

	LookForBoatNearby(this);
	CPed::ProcessControl();
	if (bWasPostponed)
		return;

	CPad *padUsed = CPad::GetPad(0);
	m_pWanted->Update();
	CEntity::PruneReferences();

	RestoreEnergy(this);

	if (IsOutOfAction(this))
		return;
	if (IsStayingInCar(this)) {
		CloseDriverDoor(this, padUsed);
		return;
	}
	StandStillOrLand(this, padUsed);
	PlaySoundOfWeaponWithoutZoom(this, padUsed);

	if (!ActByState(this, padUsed))
		return;
	UpdateWeapon(this, padUsed);
	ProcessAnimGroups();
	LookBehindOrStopLooking(this, padUsed);

	CheckHowLongPlayerStandsStill(this);

#ifdef VC_PED_PORTS
	if (bDontAllowWeaponChange && FindPlayerPed() == this) {
		if (!CPad::GetPad(0)->GetTarget())
			bDontAllowWeaponChange = false;
	}
#endif

#ifdef PED_SKIN
	MoveBonesWhileHidden(this);
#endif
}
