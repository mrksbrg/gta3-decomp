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

static void
SetSpeedOfMoveState(CPlayerPed *player)
{
	switch (player->m_nMoveState) {
		case PEDMOVE_WALK:
			player->m_fMoveSpeed = 1.0f;
			break;
		case PEDMOVE_RUN:
			player->m_fMoveSpeed = 1.8f;
			break;
		case PEDMOVE_SPRINT:
			player->m_fMoveSpeed = 2.5f;
			break;
		default:
			player->m_fMoveSpeed = 0.0f;
			break;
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
							false, true, false, false, false, false);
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

static void
RunSpeedTimer(CPlayerPed *player)
{
	if (player->m_nSpeedTimer) {
		if (CTimer::GetTimeInMilliseconds() > player->m_nSpeedTimer)
			player->m_bSpeedTimerFlag = true;
	} else {
		player->m_nSpeedTimer = CTimer::GetTimeInMilliseconds() + 500;
	}
}

static void
StopSpeedTimer(CPlayerPed *player)
{
	player->m_nSpeedTimer = 0;
	player->m_bSpeedTimerFlag = false;
}

static void
CheckHowLongPlayerStandsStill(CPlayerPed *player)
{
	if (player->m_vecMoveSpeed.Magnitude2D() < 0.1f) {
		RunSpeedTimer(player);
	} else {
		StopSpeedTimer(player);
	}
}

static bool
FiresOutsideScope(CPlayerPed *player, CPad *padUsed)
{
	return padUsed && padUsed->WeaponJustDown() && player->m_nPedState != PED_SNIPER_MODE;
}

static void
PlaySoundOfWeaponWithoutZoom(CPlayerPed *player, CPad *padUsed)
{
	if (FiresOutsideScope(player, padUsed)) {

		// ...Really?
		eWeaponType playerWeapon = FindPlayerPed()->GetWeapon()->m_eWeaponType;
		if (playerWeapon == WEAPONTYPE_SNIPERRIFLE) {
			DMAudio.PlayFrontEndSound(SOUND_WEAPON_SNIPER_SHOT_NO_ZOOM, 0);
		} else if (playerWeapon == WEAPONTYPE_ROCKETLAUNCHER) {
			DMAudio.PlayFrontEndSound(SOUND_WEAPON_ROCKET_SHOT_NO_ZOOM, 0);
		}
	}
}

static void
ControlFirstPersonWeapon(CPlayerPed *player, CPad *padUsed)
{
	if (FindPlayerPed()->GetWeapon()->m_eWeaponType == WEAPONTYPE_M16) {
		if (padUsed)
			player->PlayerControlM16(padUsed);

	} else if (padUsed) {
		player->PlayerControlSniper(padUsed);
	}
}

static bool
GivesUpGettingIn(CPad *padUsed)
{
	return padUsed->GetTarget() || padUsed->GetLeftStickXJustDown() || padUsed->GetLeftStickYJustDown() ||
		padUsed->GetDPadUpJustDown() || padUsed->GetDPadDownJustDown() || padUsed->GetDPadLeftJustDown() ||
		padUsed->GetDPadRightJustDown();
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
WantsToEnterCar(CPlayerPed *player)
{
	return player->m_objective == OBJECTIVE_ENTER_CAR_AS_PASSENGER || player->m_objective == OBJECTIVE_ENTER_CAR_AS_DRIVER;
}

static void
StopGettingInOnRequest(CPlayerPed *player, CPad *padUsed)
{
	if (padUsed && !padUsed->ArePlayerControlsDisabled()) {
		if (GivesUpGettingIn(padUsed)) {

			player->RestorePreviousState();
			if (WantsToEnterCar(player)) {
				player->RestorePreviousObjective();
			}
		}
	}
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
CannotGetCloser(CPlayerPed *player)
{
	return player->bVehEnterDoorIsBlocked || player->bKindaStayInSamePlace;
}

static void
SetSpeedToVehicle(CPlayerPed *player)
{
	if (CannotGetCloser(player)) {
		player->m_fMoveSpeed = 0.0f;
	} else {
		player->m_fMoveSpeed = Min(2.0f, 2.0f * (player->m_vecSeekPos - player->GetPosition()).Magnitude2D());
	}
}

static void
UpdateWeapon(CPlayerPed *player, CPad *padUsed)
{
	if (padUsed && player->IsPedShootable()) {
		player->ProcessWeaponSwitch(padUsed);
		player->GetWeapon()->Update(player->m_audioEntityId);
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
WalkToSeekPos(CPlayerPed *player)
{
	SetSpeedOfMoveState(player);
	player->SetRealMoveAnim();
	if (player->Seek()) {
		player->RestorePreviousState();
		player->SetMoveState(PEDMOVE_STILL);
	}
}

static void
UpdateEvading(CPlayerPed *player)
{
	if (player->m_nEvadeAmount != 0)
		--player->m_nEvadeAmount;

	if (player->m_nEvadeAmount == 0)
		player->m_pEvadingFrom = nil;
}

static void
StandStillOrLand(CPlayerPed *player, CPad *padUsed)
{
	if (player->m_objective == OBJECTIVE_NONE)
		player->m_nMoveState = PEDMOVE_STILL;
	if (player->bIsLanding)
		player->RunningLand(padUsed);
}

static void
WalkToVehicle(CPlayerPed *player, CPad *padUsed)
{
	SetSpeedToVehicle(player);
	StopGettingInOnRequest(player, padUsed);
	if (padUsed && padUsed->GetSprint())
		player->m_nMoveState = PEDMOVE_SPRINT;
	player->SetRealMoveAnim();
}

static void
UseWeaponIfInControl(CPlayerPed *player, CPad *padUsed)
{
	if (player->IsPedInControl() && padUsed)
		player->ProcessPlayerWeapon(padUsed);
}

static bool
WasPulledOutOfCar(CPlayerPed *player)
{
	return player->m_nLastPedState == PED_DRAG_FROM_CAR && player->m_pVehicleAnim;
}

static void
BeDraggedWhenArrested(CPlayerPed *player)
{
	if (WasPulledOutOfCar(player))
		player->BeingDraggedFromCar();
}

static void
MoveRollingDoor(CPlayerPed *player, CAnimBlendAssociation *rollDoorAssoc)
{
	if (rollDoorAssoc)
		player->m_pMyVehicle->ProcessOpenDoor(CAR_DOOR_LF, ANIM_STD_CAR_CLOSE_DOOR_ROLLING_LHS, rollDoorAssoc->currentTime);
}

static bool
IsStayingInCar(CPlayerPed *player)
{
	return player->m_nPedState == PED_DRIVING && player->m_objective != OBJECTIVE_LEAVE_CAR;
}

static bool
IsDriverDoorOpen(CPlayerPed *player)
{
	return player->m_pMyVehicle->IsCar() && ((CAutomobile*)player->m_pMyVehicle)->Damage.GetDoorStatus(DOOR_FRONT_LEFT) == DOOR_STATUS_SWINGING;
}

static void
RunAroundIn1stPerson(CPlayerPed *player, CPad *padUsed)
{
	if (padUsed)
		player->PlayerControl1stPersonRunAround(padUsed);
}

static void
MoveOnFoot(CPlayerPed *player, CPad *padUsed)
{
	if (TheCamera.Cams[0].Using3rdPersonMouseCam()
#ifdef FREE_CAM
		&& !CCamera::bFreeCam
#endif
		) {
		RunAroundIn1stPerson(player, padUsed);

	} else if (player->m_nPedState == PED_FIGHT) {
		if (padUsed)
			player->PlayerControlFighter(padUsed);

	} else if (padUsed) {
		player->PlayerControlZelda(padUsed);
	}
}

static void
LieDying(CPlayerPed *player)
{
	player->ClearWeaponTarget();
	if (CTimer::GetTimeInMilliseconds() > player->m_bloodyFootprintCountOrDeathTime + 4000)
		player->SetDead();
}

static void
MoveAndAttackOnFoot(CPlayerPed *player, CPad *padUsed)
{
	if (!RpAnimBlendClumpGetFirstAssociation(player->GetClump(), ASSOC_BLOCK)) {
		MoveOnFoot(player, padUsed);
	}
	UseWeaponIfInControl(player, padUsed);
}

static void
JumpAsPlayer(CPlayerPed *player, CPad *padUsed)
{
	if (padUsed)
		player->PlayerControlZelda(padUsed);
}

static bool
IsOutOfAction(CPlayerPed *player)
{
	if (player->m_nPedState == PED_DEAD) {
		player->ClearWeaponTarget();
		return true;
	}
	if (player->m_nPedState == PED_DIE) {
		LieDying(player);
		return true;
	}
	return false;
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

static bool
ActByState(CPlayerPed *player, CPad *padUsed)
{
	switch (player->m_nPedState) {
		case PED_NONE:
		case PED_IDLE:
		case PED_FLEE_POS:
		case PED_FLEE_ENTITY:
		case PED_ATTACK:
		case PED_FIGHT:
		case PED_AIM_GUN:
			MoveAndAttackOnFoot(player, padUsed);
			break;
		case PED_SEEK_ENTITY:
			player->m_vecSeekPos = player->m_pSeekTarget->GetPosition();

			// fall through
		case PED_SEEK_POS:
			WalkToSeekPos(player);
			break;
		case PED_SNIPER_MODE:
			ControlFirstPersonWeapon(player, padUsed);
			break;
		case PED_SEEK_CAR:
		case PED_SEEK_IN_BOAT:
			WalkToVehicle(player, padUsed);
			break;
		case PED_JUMP:
			JumpAsPlayer(player, padUsed);
			if (player->bIsLanding)
				break;

			// This has been added later it seems
			return false;
		case PED_FALL:
		case PED_GETUP:
		case PED_ENTER_TRAIN:
		case PED_EXIT_TRAIN:
		case PED_CARJACK:
		case PED_DRAG_FROM_CAR:
		case PED_ENTER_CAR:
		case PED_STEAL_CAR:
		case PED_EXIT_CAR:
			player->ClearWeaponTarget();
			break;
		case PED_ARRESTED:
			BeDraggedWhenArrested(player);
			break;
		default:
			break;
	}
	return true;
}

#ifdef PED_SKIN
static void
MoveBonesWhileHidden(CPlayerPed *player)
{
	if (!player->bIsVisible && IsClumpSkinned(player->GetClump()))
		player->UpdateRpHAnim();
}
#endif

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
