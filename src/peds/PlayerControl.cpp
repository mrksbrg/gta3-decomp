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

#define PAD_MOVE_TO_GAME_WORLD_MOVE 60.0f

static bool
IsNotInFirstPersonWeaponMode(void)
{
	return TheCamera.PlayerWeaponMode.Mode != CCam::MODE_M16_1STPERSON
		&& TheCamera.PlayerWeaponMode.Mode != CCam::MODE_M16_1STPERSON_RUNABOUT
		&& TheCamera.PlayerWeaponMode.Mode != CCam::MODE_SNIPER
		&& TheCamera.PlayerWeaponMode.Mode != CCam::MODE_SNIPER_RUNABOUT
		&& TheCamera.PlayerWeaponMode.Mode != CCam::MODE_ROCKETLAUNCHER
		&& TheCamera.PlayerWeaponMode.Mode != CCam::MODE_ROCKETLAUNCHER_RUNABOUT;
}

static bool
IsNotFighting(PedState state)
{
	return state != PED_ATTACK && state != PED_AIM_GUN && state != PED_FIGHT;
}

static bool
IsAimingThroughScope()
{
	return TheCamera.PlayerWeaponMode.Mode == CCam::MODE_M16_1STPERSON || TheCamera.PlayerWeaponMode.Mode == CCam::MODE_SNIPER || TheCamera.PlayerWeaponMode.Mode == CCam::MODE_ROCKETLAUNCHER;
}

static bool
IsNotAimingThroughScope()
{
	return TheCamera.PlayerWeaponMode.Mode != CCam::MODE_M16_1STPERSON && TheCamera.PlayerWeaponMode.Mode != CCam::MODE_SNIPER && TheCamera.PlayerWeaponMode.Mode != CCam::MODE_ROCKETLAUNCHER;
}

static bool
IsWeaponToFallBackTo(CPlayerPed *player)
{
	return player->m_nSelectedWepSlot == WEAPONTYPE_BASEBALLBAT && player->HasWeapon(WEAPONTYPE_BASEBALLBAT) || player->GetWeapon(player->m_nSelectedWepSlot).m_nAmmoTotal > 0 && player->m_nSelectedWepSlot != WEAPONTYPE_MOLOTOV && player->m_nSelectedWepSlot != WEAPONTYPE_GRENADE;
}

static void
TakeSelectedWeapon(CPlayerPed *player)
{
	if (IsNotFighting(player->m_nPedState))
		player->MakeChangesForNewWeapon(player->m_nSelectedWepSlot);
}

static void
SkipToLastWeapon(CPlayerPed *player)
{
	if (player->m_nSelectedWepSlot < WEAPONTYPE_UNARMED)
		player->m_nSelectedWepSlot = WEAPONTYPE_DETONATOR;
}

static bool
SwitchesToNextWeapon(CPlayerPed *player, CPad *padUsed)
{
#ifdef VC_PED_PORTS
	return padUsed->CycleWeaponRightJustDown() && !player->m_pPointGunAt && !player->bDontAllowWeaponChange;
#else
	return padUsed->CycleWeaponRightJustDown() && !player->m_pPointGunAt;
#endif
}

static bool
SwitchesToPreviousWeapon(CPlayerPed *player, CPad *padUsed)
{
#ifdef VC_PED_PORTS
	return padUsed->CycleWeaponLeftJustDown() && !player->m_pPointGunAt && !player->bDontAllowWeaponChange;
#else
	return padUsed->CycleWeaponLeftJustDown() && !player->m_pPointGunAt;
#endif
}

static void
SelectNextWeapon(CPlayerPed *player)
{
	for (player->m_nSelectedWepSlot = player->m_currentWeapon + 1; player->m_nSelectedWepSlot < WEAPONTYPE_TOTAL_INVENTORY_WEAPONS; ++player->m_nSelectedWepSlot) {
		if (player->HasWeapon(player->m_nSelectedWepSlot) && player->GetWeapon(player->m_nSelectedWepSlot).HasWeaponAmmoToBeUsed()) {
			return;
		}
	}
	player->m_nSelectedWepSlot = WEAPONTYPE_UNARMED;
}

static void
SelectPreviousWeapon(CPlayerPed *player)
{
	for (player->m_nSelectedWepSlot = player->m_currentWeapon - 1; ; --player->m_nSelectedWepSlot) {
		SkipToLastWeapon(player);

		if (player->HasWeapon(player->m_nSelectedWepSlot) && player->GetWeapon(player->m_nSelectedWepSlot).HasWeaponAmmoToBeUsed()) {
			return;
		}
	}
}

static void
SelectWeaponToFallBackTo(CPlayerPed *player)
{
	for (player->m_nSelectedWepSlot = player->m_currentWeapon - 1; player->m_nSelectedWepSlot >= 0; --player->m_nSelectedWepSlot) {
		if (IsWeaponToFallBackTo(player)) {
			return;
		}
	}
	player->m_nSelectedWepSlot = WEAPONTYPE_UNARMED;
}

// I think R* also used goto in here.
void
CPlayerPed::ProcessWeaponSwitch(CPad *padUsed)
{
	if (CDarkel::FrenzyOnGoing())
		goto switchDetectDone;

	if (SwitchesToNextWeapon(this, padUsed)) {

		if (IsNotInFirstPersonWeaponMode()) {

			SelectNextWeapon(this);
		}
	} else if (SwitchesToPreviousWeapon(this, padUsed)) {
		if (IsNotAimingThroughScope()) {

			SelectPreviousWeapon(this);
		}
	// Out of ammo, switch to another weapon
	} else if (CWeaponInfo::GetWeaponInfo((eWeaponType)m_currentWeapon)->m_eWeaponFire != WEAPON_FIRE_MELEE) {
		if (GetWeapon(m_currentWeapon).m_nAmmoTotal <= 0) {
			if (IsAimingThroughScope())
				return;

			SelectWeaponToFallBackTo(this);
		}
	}

switchDetectDone:
	if (m_nSelectedWepSlot != m_currentWeapon) {
		TakeSelectedWeapon(this);
	}
}

static bool
HasToEvade(CPlayerPed *player)
{
	return player->m_nEvadeAmount != 0 && player->m_pEvadingFrom;
}

static void
Evade(CPlayerPed *player)
{
	player->SetEvasiveDive((CPhysical*)player->m_pEvadingFrom, 1);
	player->m_nEvadeAmount = 0;
	player->m_pEvadingFrom = nil;
}

static void
EvadeOrJump(CPlayerPed *player)
{
	if (HasToEvade(player)) {
		Evade(player);
	} else {
		player->SetJump();
	}
}

static bool
HasHeavyWeapon(CPlayerPed *player)
{
	return CWeaponInfo::GetWeaponInfo(player->GetWeapon()->m_eWeaponType)->IsFlagSet(WEAPONFLAG_HEAVY);
}

static bool
CanStartJump(CPlayerPed *player, CPad *padUsed)
{
	return !HasHeavyWeapon(player) && padUsed->JumpJustDown();
}

static void
JumpOrDive(CPlayerPed *player, CPad *padUsed)
{
	if (CanStartJump(player, padUsed)) {
		EvadeOrJump(player);
	}
}

static bool
StartsToSprint(CPad *padUsed, float padMove)
{
	return padUsed->GetSprint() && padMove > (1 * PAD_MOVE_TO_GAME_WORLD_MOVE);
}

void
CPlayerPed::PlayerControlFighter(CPad *padUsed)
{
	float leftRight = padUsed->GetPedWalkLeftRight();
	float upDown = padUsed->GetPedWalkUpDown();
	float padMove = CVector2D(leftRight, upDown).Magnitude();

	if (padMove > 0.0f) {
		m_fRotationDest = CGeneral::GetRadianAngleBetweenPoints(0.0f, 0.0f, -leftRight, upDown) - TheCamera.Orientation;
		m_takeAStepAfterAttack = padMove > (2 * PAD_MOVE_TO_GAME_WORLD_MOVE);
		if (StartsToSprint(padUsed, padMove))
			bIsAttacking = false;
	}

	JumpOrDive(this, padUsed);
}

static bool
CanJumpNow(CPlayerPed *player, CPad *padUsed)
{
	return !player->bIsInTheAir && !(HasHeavyWeapon(player))
		&& padUsed->JumpJustDown() && player->m_nPedState != PED_JUMP;
}

static bool
IsSprayWeapon(CPlayerPed *player)
{
	return player->GetWeapon()->m_eWeaponType == WEAPONTYPE_FLAMETHROWER || player->GetWeapon()->m_eWeaponType == WEAPONTYPE_COLT45
		|| player->GetWeapon()->m_eWeaponType == WEAPONTYPE_UZI;
}

static void
TurnWhileSpraying(CPlayerPed *player, bool doSmoothSpray, float leftRight, float neededTurn)
{
	if (doSmoothSpray) {
		if (IsSprayWeapon(player))
			player->m_fRotationDest = player->m_fRotationCur - leftRight / 128.0f * (PI / 80.0f) * CTimer::GetTimeStep();
		else
			player->m_fRotationDest = player->m_fRotationCur - leftRight / 128.0f * (PI / 128.0f) * CTimer::GetTimeStep();
	} else {
		player->m_fRotationDest = neededTurn;
	}
}

static bool
IsNotAtWall(CPlayerPed *player)
{
	return !player->bHitSomethingLastFrame || player->m_vecDamageNormal.z > 0.6f;
}

static bool
HardlyMoves(CPlayerPed *player)
{
	return player->m_fDistanceTravelled < CTimer::GetTimeStepInSeconds() && player->m_vecMoveSpeed.MagnitudeSqr() < 0.01f;
}

static bool
IsStuckInJump(CPlayerPed *player)
{
	return player->bUsesCollision && !player->bHitSteepSlope && (IsNotAtWall(player)) && HardlyMoves(player);
}

static bool
CanSprintNow(CPlayerPed *player, CPad *padUsed)
{
	return !HasHeavyWeapon(player) && padUsed->GetSprint();
}

static bool
WantsToMove(float padMoveInGameUnit, bool smoothSprayWithoutMove)
{
	return padMoveInGameUnit > 0.0f || smoothSprayWithoutMove;
}

static void
PushOutOfJump(CPlayerPed *player)
{
	float angleSin = Sin(player->m_fRotationCur); // originally sin(DEGTORAD(RADTODEG(m_fRotationCur))) o_O
	float angleCos = Cos(player->m_fRotationCur);
	player->ApplyMoveForce(-angleSin * 3.0f, 3.0f * angleCos, 0.05f);
}

static void
MoveInJump(CPlayerPed *player)
{
	if (player->bIsInTheAir) {
		if (IsStuckInJump(player)) {

			PushOutOfJump(player);
		}
	} else if (player->bIsLanding) {
		player->m_fMoveSpeed = 0.0f;
	}
}

static void
JumpNow(CPlayerPed *player)
{
	player->ClearAttack();
	player->ClearWeaponTarget();
	EvadeOrJump(player);
}

static void
SpeedUp(CPlayerPed *player, float padMoveInGameUnit)
{
	float maxAcc = 0.07f * CTimer::GetTimeStep();
	player->m_fMoveSpeed = Min(padMoveInGameUnit, player->m_fMoveSpeed + maxAcc);
}

#ifdef FREE_CAM
static bool
IsFreeMouseCam()
{
	return CCamera::bFreeCam && TheCamera.Cams[0].Using3rdPersonMouseCam();
}
#endif

static void
SprintOrJump(CPlayerPed *player, CPad *padUsed)
{
	if (player->m_nPedState == PED_JUMP) {
		MoveInJump(player);
	}

	if (CanSprintNow(player, padUsed)) {
		player->m_nMoveState = PEDMOVE_SPRINT;
	}
	if (player->m_nPedState != PED_FIGHT)
		player->SetRealMoveAnim();

	if (CanJumpNow(player, padUsed)) {
		JumpNow(player);
	}
}

void
CPlayerPed::PlayerControlZelda(CPad *padUsed)
{
	bool doSmoothSpray = DoWeaponSmoothSpray();
	float camOrientation = TheCamera.Orientation;
	float leftRight = padUsed->GetPedWalkLeftRight();
	float upDown = padUsed->GetPedWalkUpDown();
	float padMoveInGameUnit;
	bool smoothSprayWithoutMove = false;

	if (doSmoothSpray && upDown > 0.0f) {
		padMoveInGameUnit = 0.0f;
		smoothSprayWithoutMove = true;
	} else {
		padMoveInGameUnit = CVector2D(leftRight, upDown).Magnitude() / PAD_MOVE_TO_GAME_WORLD_MOVE;
	}

#ifdef FREE_CAM
	if(IsFreeMouseCam() && doSmoothSpray) {
		padMoveInGameUnit = 0.0f;
		smoothSprayWithoutMove = false;
	}
#endif

	if (WantsToMove(padMoveInGameUnit, smoothSprayWithoutMove)) {
		float padHeading = CGeneral::GetRadianAngleBetweenPoints(0.0f, 0.0f, -leftRight, upDown);
		float neededTurn = CGeneral::LimitRadianAngle(padHeading - camOrientation);
		TurnWhileSpraying(this, doSmoothSpray, leftRight, neededTurn);

		SpeedUp(this, padMoveInGameUnit);

	} else {
		m_fMoveSpeed = 0.0f;
	}

	SprintOrJump(this, padUsed);
}
