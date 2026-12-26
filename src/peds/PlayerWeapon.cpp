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
CanSpray(eWeaponType weapon)
{
	return weapon == WEAPONTYPE_FLAMETHROWER || weapon == WEAPONTYPE_COLT45 || weapon == WEAPONTYPE_UZI || weapon == WEAPONTYPE_SHOTGUN || 
		weapon == WEAPONTYPE_AK47 || weapon == WEAPONTYPE_M16;
}

static bool
IsFacingFreely(CPlayerPed *player)
{
	return player->m_nPedState == PED_ATTACK && !player->m_pPointGunAt;
}

#ifdef FREE_CAM
static bool
IsAimedWithMouse(eWeaponType weapon)
{
	return CCamera::bFreeCam && TheCamera.Cams[0].Using3rdPersonMouseCam() && (weapon == WEAPONTYPE_COLT45 || weapon == WEAPONTYPE_UZI);
}
#endif

bool
CPlayerPed::DoWeaponSmoothSpray(void)
{
	if (IsFacingFreely(this)) {
		eWeaponType weapon = GetWeapon()->m_eWeaponType;
#ifdef FREE_CAM
		if(IsAimedWithMouse(weapon))
			return false;
#endif
		if (CanSpray(weapon) || weapon == WEAPONTYPE_HELICANNON)
			return true;
	}
	return false;
}

static bool
HasLostTarget(CPlayerPed *player)
{
	return player->m_bHasLockOnTarget && !player->m_pPointGunAt;
}

static void
StopAimingWithoutTarget(CPlayerPed *player)
{
	if (HasLostTarget(player)) {
		TheCamera.ClearPlayerWeaponMode();
		CWeaponEffects::ClearCrossHair();
		player->ClearPointGunAt();
	}
}

static void
CountAttackButton(CPlayerPed *player, CPad *padUsed)
{
	if (player->m_nPedState == PED_ATTACK) {
		if (padUsed->WeaponJustDown()) {
			player->m_bHaveTargetSelected = true;
		} else if (!player->m_bHaveTargetSelected) {
			player->m_fAttackButtonCounter += CTimer::GetTimeStepNonClipped();
		}
	} else {
		player->m_fAttackButtonCounter = 0.0f;
		player->m_bHaveTargetSelected = false;
	}
}

static void
SetFirstPersonCamera(CPlayerPed *player)
{
	if (player->GetWeapon()->m_eWeaponType == WEAPONTYPE_ROCKETLAUNCHER)
		TheCamera.SetNewPlayerWeaponMode(CCam::MODE_ROCKETLAUNCHER, 0, 0);
	else if (player->GetWeapon()->m_eWeaponType == WEAPONTYPE_SNIPERRIFLE)
		TheCamera.SetNewPlayerWeaponMode(CCam::MODE_SNIPER, 0, 0);
	else
		TheCamera.SetNewPlayerWeaponMode(CCam::MODE_M16_1STPERSON, 0, 0);
}

static void
ChangeTarget(CPlayerPed *player, CPad *padUsed)
{
	if (padUsed->ShiftTargetLeftJustDown())
		player->FindNextWeaponLockOnTarget(player->m_pPointGunAt, true);
	if (padUsed->ShiftTargetRightJustDown())
		player->FindNextWeaponLockOnTarget(player->m_pPointGunAt, false);
}

static void
FollowTarget(CPlayerPed *player, CPad *padUsed)
{
	if (player->m_pPointGunAt) {
		ChangeTarget(player, padUsed);
	}
	TheCamera.SetNewPlayerWeaponMode(CCam::MODE_SYPHON, 0, 0);
	TheCamera.UpdateAimingCoors(player->m_pPointGunAt->GetPosition());
}

static void
StopAttacking(CPlayerPed *player)
{
	player->m_pedIK.m_flags &= ~CPedIK::LOOKAROUND_HEAD_ONLY;
	if (player->m_nPedState == PED_ATTACK) {
		player->m_bHaveTargetSelected = true;
		player->bIsAttacking = false;
	}
}

static bool
CanUseSelectedWeapon(CPlayerPed *player)
{
	return player->m_nSelectedWepSlot == player->m_currentWeapon && player->m_nMoveState != PEDMOVE_SPRINT;
}

static bool
IsAimingInFirstPerson(CPlayerPed *player)
{
	return player->GetWeapon()->m_eWeaponType == WEAPONTYPE_ROCKETLAUNCHER || player->GetWeapon()->m_eWeaponType == WEAPONTYPE_SNIPERRIFLE
		|| TheCamera.PlayerWeaponMode.Mode == CCam::MODE_M16_1STPERSON;
}

static bool
IsFirstPersonWeapon(CPlayerPed *player)
{
	return player->GetWeapon()->m_eWeaponType == WEAPONTYPE_ROCKETLAUNCHER ||
		player->GetWeapon()->m_eWeaponType == WEAPONTYPE_SNIPERRIFLE || player->GetWeapon()->m_eWeaponType == WEAPONTYPE_M16;
}

static bool
IsAttackPressed(CPlayerPed *player, CPad *padUsed)
{
	return padUsed->GetWeapon() && player->m_nMoveState != PEDMOVE_SPRINT;
}

static bool
TurnsWhileAiming(CWeaponInfo *weaponInfo, CPad *padUsed)
{
	return (padUsed->GetTarget() && weaponInfo->IsFlagSet(WEAPONFLAG_CANAIM_WITHARM)) || padUsed->GetWeapon();
}

static bool
CanAimFreely(CWeaponInfo *weaponInfo)
{
	return weaponInfo->IsFlagSet(WEAPONFLAG_CANAIM) || weaponInfo->IsFlagSet(WEAPONFLAG_1ST_PERSON) || weaponInfo->IsFlagSet(WEAPONFLAG_EXPANDS);
}

static bool
IsNotPointingGun(CPlayerPed *player)
{
	return player->m_nPedState != PED_ATTACK && player->m_nPedState != PED_AIM_GUN;
}

static void
MarkTargetPos(CPlayerPed *player, CVector &markPos)
{
	if (player->bCanPointGunAtTarget) {
		CWeaponEffects::MarkTarget(markPos, { 64, 0, 0, 255, 0.8f });
	} else {
		CWeaponEffects::MarkTarget(markPos, { 64, 32, 0, 255, 0.8f });
	}
}

static void
LookWithCamera(CPlayerPed *player)
{
	player->m_fRotationCur = CGeneral::LimitRadianAngle(-TheCamera.Orientation);
	player->SetHeading(player->m_fRotationCur);
}

static bool
IsPedInVehicle(CPlayerPed *player)
{
	return player->m_pPointGunAt->IsPed() && ((CPed*)player->m_pPointGunAt)->bInVehicle;
}

static void
AttackWithoutTarget(CPlayerPed *player, CPad *padUsed)
{
	if (player->m_currentWeapon != WEAPONTYPE_UNARMED) {
		CountAttackButton(player, padUsed);
		player->SetAttack(nil);
	} else if (padUsed->WeaponJustDown()) {
		if (player->m_fMoveSpeed < 1.0f)
			player->StartFightAttack(padUsed->GetWeapon());
		else
			player->SetAttack(nil);
	}
}

#ifdef FREE_CAM
static bool
TurnsWithCamera(CPlayerPed *player)
{
	return CCamera::m_bUseMouse3rdPerson && CCamera::bFreeCam &&
		CanUseSelectedWeapon(player);
}

static void
RememberCamera(CPlayerPed *player)
{
	player->m_cachedCamSource = TheCamera.Cams[TheCamera.ActiveCam].Source;
	player->m_cachedCamFront = TheCamera.Cams[TheCamera.ActiveCam].Front;
	player->m_cachedCamUp = TheCamera.Cams[TheCamera.ActiveCam].Up;
}
#endif

static bool
IsAiming(CPlayerPed *player, CPad *padUsed)
{
	return padUsed->GetTarget() && CanUseSelectedWeapon(player);
}

static void
StandStill(CPlayerPed *player)
{
	player->m_fMoveSpeed = 0.0f;
	CAnimManager::BlendAnimation(player->GetClump(), ASSOCGRP_STD, ANIM_STD_IDLE, 1000.0f);
}

static void
MarkTarget(CPlayerPed *player)
{
	if (player->m_pPointGunAt) {
#ifndef VC_PED_PORTS
		CVector markPos = player->m_pPointGunAt->GetPosition();
#else
		CVector markPos;
		if (player->m_pPointGunAt->IsPed()) {
			((CPed*)player->m_pPointGunAt)->m_pedIK.GetComponentPosition(markPos, PED_MID);
		} else {
			markPos = player->m_pPointGunAt->GetPosition();
		}
#endif
		MarkTargetPos(player, markPos);
	}
	player->m_bHasLockOnTarget = player->m_pPointGunAt != nil;
}

#ifdef FREE_CAM
static bool
FightsWithFreeCam(CPlayerPed *player, CWeaponInfo *weaponInfo)
{
	return CCamera::bFreeCam && weaponInfo->m_eWeaponFire == WEAPON_FIRE_MELEE && player->m_fMoveSpeed < 1.0f;
}
#endif

static void
AttackWithSelectedWeapon(CPlayerPed *player, CPad *padUsed, CWeaponInfo *weaponInfo)
{
	if (player->m_nSelectedWepSlot == player->m_currentWeapon) {
		if (player->m_pPointGunAt) {
#ifdef FREE_CAM
			if (FightsWithFreeCam(player, weaponInfo))
				player->StartFightAttack(padUsed->GetWeapon());
			else
#endif
				player->SetAttack(player->m_pPointGunAt);
		} else {
			AttackWithoutTarget(player, padUsed);
		}
	}
}

static void
StartFirstPersonAim(CPlayerPed *player, CPad *padUsed)
{
	if (padUsed->TargetJustDown()) {
		player->SetStoredState();
		player->SetPedState(PED_SNIPER_MODE);
#ifdef FREE_CAM
		if (CCamera::bFreeCam && TheCamera.Cams[0].Using3rdPersonMouseCam()) {
			LookWithCamera(player);
		}
#endif
		SetFirstPersonCamera(player);

		StandStill(player);
	}
}

#ifdef FREE_CAM
static void
PointGunWithCamera(CPlayerPed *player, float limitedCam)
{
	player->SetAimFlag(limitedCam);
#ifdef VC_PED_PORTS
	player->SetLookTimer(INT32_MAX); // removing this makes head move for real, but I experinced some bugs.
#endif
	((CPlayerPed*)player)->m_fFPSMoveHeading = TheCamera.Find3rdPersonQuickAimPitch();
	if (IsNotPointingGun(player)) {
		// This is a seperate ped state just for pointing gun. Used for target button
		player->SetPointGunAt(nil);
	}
}
#endif

#ifdef FREE_CAM
static void
FinishTurnQuickly(CPlayerPed *player)
{
	player->m_fRotationCur = CGeneral::LimitRadianAngle(player->m_fRotationCur);
	float limitedRotDest = player->m_fRotationDest;

	if (player->m_fRotationCur - PI > player->m_fRotationDest) {
		limitedRotDest += 2 * PI;
	} else if (PI + player->m_fRotationCur < player->m_fRotationDest) {
		limitedRotDest -= 2 * PI;
	}

	player->m_fRotationCur += (limitedRotDest - player->m_fRotationCur) / 2;
}
#endif

static bool
AimsInFirstPerson(CPlayerPed *player, CPad *padUsed)
{
	if (!player->m_pFire) {
		if (IsFirstPersonWeapon(player)) {
			StartFirstPersonAim(player, padUsed);
			if (IsAimingInFirstPerson(player))
				return true;
		}
	}
	return false;
}

static void
AttackWhilePressed(CPlayerPed *player, CPad *padUsed, CWeaponInfo *weaponInfo)
{
	if (IsAttackPressed(player, padUsed)) {
		AttackWithSelectedWeapon(player, padUsed, weaponInfo);
	} else {
		StopAttacking(player);
	}
}

#ifdef FREE_CAM
static bool
LocksOnTarget(CWeaponInfo *weaponInfo)
{
	return (CCamera::bFreeCam && weaponInfo->m_eWeaponFire == WEAPON_FIRE_MELEE) || (weaponInfo->IsFlagSet(WEAPONFLAG_CANAIM) && !CCamera::m_bUseMouse3rdPerson);
}
#endif

#ifdef FREE_CAM
static bool
AimsWithMouse(void)
{
	return !CCamera::bFreeCam && CCamera::m_bUseMouse3rdPerson;
}
#endif

static void
LockOnWhenPressed(CPlayerPed *player, CPad *padUsed)
{
	if (padUsed->TargetJustDown())
		player->FindWeaponLockOnTarget();
}

#ifdef FREE_CAM
static void
KeepAimingWithArm(CPlayerPed *player, CPad *padUsed)
{
	if (!padUsed->GetWeapon() && (player->m_pedIK.m_flags & CPedIK::GUN_POINTED_SUCCESSFULLY) == 0) {
		float limitedCam = CGeneral::LimitRadianAngle(-TheCamera.Orientation);

		player->SetAimFlag(limitedCam);
		player->m_fFPSMoveHeading = TheCamera.Find3rdPersonQuickAimPitch();
		player->m_bFreeAimActive = true;
	}
}

static void
KeepOrStopPointingArm(CPlayerPed *player, CPad *padUsed, int8 &pointedGun)
{
	if (player->m_nPedState == PED_ATTACK) {
		KeepAimingWithArm(player, padUsed);
	} else {
		pointedGun = 0;
		player->ClearPointGunAt();
	}
}
#endif

static bool
CannotAimAtTarget(CPlayerPed *ped)
{
	return !ped->m_pPointGunAt
#ifdef FREE_CAM
		|| AimsWithMouse()
#else
		|| CCamera::m_bUseMouse3rdPerson
#endif
		|| IsPedInVehicle(ped);
}

static bool
KeepsTarget(CPlayerPed *ped, CPad *padUsed)
{
	// what??
	if (CannotAimAtTarget(ped)) {
		ped->ClearWeaponTarget();
		return false;
	}
	if (ped->DoesTargetHaveToBeBroken(ped->m_pPointGunAt->GetPosition(), ped->GetWeapon())) {
		ped->ClearWeaponTarget();
		return false;
	}
	FollowTarget(ped, padUsed);
	return true;
}

#ifdef FREE_CAM
static void
FinishTurnOfHeavyGun(CPlayerPed *ped, CPad *padUsed, CWeaponInfo *weaponInfo)
{
	// Anim. fix for shotgun, ak47 and m16 (we must finish rot. it quickly)
	if (weaponInfo->IsFlagSet(WEAPONFLAG_CANAIM) && padUsed->WeaponJustDown()) {
		FinishTurnQuickly(ped);
	}
}
#endif

#ifdef FREE_CAM
static void
PointArmWithCamera(CPlayerPed *ped, float limitedCam)
{
	ped->m_bFreeAimActive = true;
	ped->SetLookFlag(limitedCam, true);
	PointGunWithCamera(ped, limitedCam);
}
#endif

#ifdef FREE_CAM
static void
EndTurnAndPointing(CPlayerPed *ped, CPad *padUsed, int8 &changedHeadingRate, int8 &pointedGun)
{
	if (changedHeadingRate == 1) {
		changedHeadingRate = 0;
		ped->RestoreHeadingRate();
	}
	if (pointedGun == 1) {
		KeepOrStopPointingArm(ped, padUsed, pointedGun);
	}
}

// With what the player aims while the camera moves freely
struct FreeAim
{
	CPad *padUsed;
	CWeaponInfo *weaponInfo;
};

static void
TurnOrPointWithCamera(CPlayerPed *ped, const FreeAim &aim, int8 &changedHeadingRate, int8 &pointedGun)
{
	// Weapons except throwable and melee ones
	if (CanAimFreely(aim.weaponInfo)) {
		if (TurnsWhileAiming(aim.weaponInfo, aim.padUsed)) {
			float limitedCam = CGeneral::LimitRadianAngle(-TheCamera.Orientation);

			RememberCamera(ped);

			// On this one we can rotate arm.
			if (aim.weaponInfo->IsFlagSet(WEAPONFLAG_CANAIM_WITHARM)) {
				pointedGun = 2;
				PointArmWithCamera(ped, limitedCam);
			} else {
				ped->m_fRotationDest = limitedCam;
				changedHeadingRate = 2;
				ped->m_headingRate = 12.5f;

				FinishTurnOfHeavyGun(ped, aim.padUsed, aim.weaponInfo);
			}
		}
	}
}
#endif

static bool
KeepsOrLocksOnTarget(CPlayerPed *ped, CPad *padUsed, CWeaponInfo *weaponInfo)
{
	if (ped->m_pPointGunAt) {
		if (!KeepsTarget(ped, padUsed))
			return false;
	}
#ifdef FREE_CAM
	else if (LocksOnTarget(weaponInfo)) {
#else
	else if (weaponInfo->IsFlagSet(WEAPONFLAG_CANAIM) && !CCamera::m_bUseMouse3rdPerson) {
#endif
		LockOnWhenPressed(ped, padUsed);
	}
	return true;
}

void
CPlayerPed::ProcessPlayerWeapon(CPad *padUsed)
{
	CWeaponInfo *weaponInfo = CWeaponInfo::GetWeaponInfo(GetWeapon()->m_eWeaponType);
	StopAimingWithoutTarget(this);
	if (AimsInFirstPerson(this, padUsed))
		return;

	AttackWhilePressed(this, padUsed, weaponInfo);

#ifdef FREE_CAM
	static int8 changedHeadingRate = 0;
	static int8 pointedGun = 0;
	if (changedHeadingRate == 2) changedHeadingRate = 1;
	if (pointedGun == 2) pointedGun = 1;

	// Rotate player/arm when shooting. We don't have auto-rotation anymore
	if (TurnsWithCamera(this)) {

		TurnOrPointWithCamera(this, { padUsed, weaponInfo }, changedHeadingRate, pointedGun);
	}
	EndTurnAndPointing(this, padUsed, changedHeadingRate, pointedGun);
#endif

	if (IsAiming(this, padUsed)) {
		if (!KeepsOrLocksOnTarget(this, padUsed, weaponInfo))
			return;
	} else if (m_pPointGunAt) {
		ClearWeaponTarget();
	}

	MarkTarget(this);
}
