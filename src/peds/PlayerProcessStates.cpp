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

void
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

void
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

void
UpdateWeapon(CPlayerPed *player, CPad *padUsed)
{
	if (padUsed && player->IsPedShootable()) {
		player->ProcessWeaponSwitch(padUsed);
		player->GetWeapon()->Update(player->m_audioEntityId);
	}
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

void
UpdateEvading(CPlayerPed *player)
{
	if (player->m_nEvadeAmount != 0)
		--player->m_nEvadeAmount;

	if (player->m_nEvadeAmount == 0)
		player->m_pEvadingFrom = nil;
}

void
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

bool
IsStayingInCar(CPlayerPed *player)
{
	return player->m_nPedState == PED_DRIVING && player->m_objective != OBJECTIVE_LEAVE_CAR;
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

bool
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

static bool
ActOnTheWay(CPlayerPed *player, CPad *padUsed)
{
	switch (player->m_nPedState) {
		case PED_SEEK_ENTITY:
			player->m_vecSeekPos = player->m_pSeekTarget->GetPosition();

			// fall through
		case PED_SEEK_POS:
			WalkToSeekPos(player);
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
		default:
			break;
	}
	return true;
}

static bool
ActInFight(CPlayerPed *player, CPad *padUsed)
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
		default:
			return ActOnTheWay(player, padUsed);
	}
	return true;
}

bool
ActByState(CPlayerPed *player, CPad *padUsed)
{
	switch (player->m_nPedState) {
		case PED_SNIPER_MODE:
			ControlFirstPersonWeapon(player, padUsed);
			break;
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
			return ActInFight(player, padUsed);
	}
	return true;
}

#ifdef PED_SKIN
void
MoveBonesWhileHidden(CPlayerPed *player)
{
	if (!player->bIsVisible && IsClumpSkinned(player->GetClump()))
		player->UpdateRpHAnim();
}
#endif
