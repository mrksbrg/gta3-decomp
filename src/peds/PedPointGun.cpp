#include "common.h"
#include "main.h"
#include "RpAnimBlend.h"
#include "AnimBlendClumpData.h"
#include "AnimBlendAssociation.h"
#include "Camera.h"
#include "CarCtrl.h"
#include "Darkel.h"
#include "DMAudio.h"
#include "FileMgr.h"
#include "General.h"
#include "Object.h"
#include "Pad.h"
#include "Particle.h"
#include "Ped.h"
#include "PlayerPed.h"
#include "Stats.h"
#include "TempColModels.h"
#include "VisibilityPlugins.h"
#include "Vehicle.h"
#include "Automobile.h"
#include "WaterLevel.h"
#include "World.h"

static bool
HasEnded(CAnimBlendAssociation *animAssoc)
{
	return !animAssoc || animAssoc->blendDelta < 0.0f;
}

static bool
IsDuckingOrGettingDown(CPed *ped)
{
	return ped->bIsDucking || ped->m_nWaitState == WAITSTATE_PLAYANIM_DUCK;
}

static void
SetAimingState(CPed *ped)
{
	if (ped->m_nPedState != PED_ATTACK)
		ped->SetStoredState();

	ped->SetPedState(PED_AIM_GUN);
	ped->bIsPointingGunAt = true;
}

void
CPed::SetPointGunAt(CEntity *to)
{
	if (to) {
		SetLookFlag(to, true);
		SetAimFlag(to);
#ifdef VC_PED_PORTS
		SetLookTimer(INT32_MAX);
#endif
	}

	if (m_nPedState == PED_AIM_GUN || IsDuckingOrGettingDown(this))
		return;

	SetAimingState(this);
	CWeaponInfo *curWeapon = CWeaponInfo::GetWeaponInfo(GetWeapon()->m_eWeaponType);
	SetMoveState(PEDMOVE_NONE);

	CAnimBlendAssociation *aimAssoc;

	if (bCrouchWhenShooting)
		aimAssoc = RpAnimBlendClumpGetAssociation(GetClump(), curWeapon->m_Anim2ToPlay);
	else
		aimAssoc = RpAnimBlendClumpGetAssociation(GetClump(), curWeapon->m_AnimToPlay);

	if (HasEnded(aimAssoc)) {
		if (bCrouchWhenShooting)
			aimAssoc = CAnimManager::BlendAnimation(GetClump(), ASSOCGRP_STD, curWeapon->m_Anim2ToPlay, 4.0f);
		else
			aimAssoc = CAnimManager::AddAnimation(GetClump(), ASSOCGRP_STD, curWeapon->m_AnimToPlay);

		aimAssoc->blendAmount = 0.0f;
		aimAssoc->blendDelta = 8.0f;
	}
	if (to)
		Say(SOUND_PED_ATTACK);
}

static void
AimWithArmIfPossible(CPed *ped, CWeaponInfo *weaponInfo)
{
	if (weaponInfo->IsFlagSet(WEAPONFLAG_CANAIM_WITHARM))
		ped->m_pedIK.m_flags |= CPedIK::AIMS_WITH_ARM;
	else
		ped->m_pedIK.m_flags &= ~CPedIK::AIMS_WITH_ARM;
}

void
CPed::PointGunAt(void)
{
	CWeaponInfo *weaponInfo = CWeaponInfo::GetWeaponInfo(GetWeapon()->m_eWeaponType);
	CAnimBlendAssociation *weaponAssoc = RpAnimBlendClumpGetAssociation(GetClump(), weaponInfo->m_AnimToPlay);
	if (HasEnded(weaponAssoc))
		weaponAssoc = RpAnimBlendClumpGetAssociation(GetClump(), weaponInfo->m_Anim2ToPlay);

	if (weaponAssoc && weaponAssoc->currentTime > weaponInfo->m_fAnimLoopStart) {
		weaponAssoc->SetCurrentTime(weaponInfo->m_fAnimLoopStart);
		weaponAssoc->flags &= ~ASSOC_RUNNING;

		AimWithArmIfPossible(this, weaponInfo);
	}
}

static void
FadeOutAimAnim(CPed *ped)
{
	CAnimBlendAssociation *animAssoc;
	CWeaponInfo *weaponInfo;

	weaponInfo = CWeaponInfo::GetWeaponInfo(ped->GetWeapon()->m_eWeaponType);
	animAssoc = RpAnimBlendClumpGetAssociation(ped->GetClump(), weaponInfo->m_AnimToPlay);
	if (HasEnded(animAssoc)) {
		animAssoc = RpAnimBlendClumpGetAssociation(ped->GetClump(), weaponInfo->m_Anim2ToPlay);
	}
	if (animAssoc) {
		animAssoc->flags |= ASSOC_DELETEFADEDOUT;
		animAssoc->blendDelta = -4.0f;
	}
}

void
CPed::ClearPointGunAt(void)
{

	ClearLookFlag();
	ClearAimFlag();
	bIsPointingGunAt = false;
#ifndef VC_PED_PORTS
	if (m_nPedState == PED_AIM_GUN) {
		RestorePreviousState();
#else
	if (m_nPedState == PED_AIM_GUN || m_nPedState == PED_ATTACK) {
		SetPedState(PED_IDLE);
		RestorePreviousState();
	}
#endif
		FadeOutAimAnim(this);
#ifndef VC_PED_PORTS
	}
#endif
}

#ifdef VC_PED_PORTS
static bool
IsPlayerAimingInFirstPerson(CPed *ped)
{
	return FindPlayerPed() == ped && (TheCamera.PlayerWeaponMode.Mode == CCam::MODE_SNIPER ||
		TheCamera.PlayerWeaponMode.Mode == CCam::MODE_M16_1STPERSON || TheCamera.PlayerWeaponMode.Mode == CCam::MODE_ROCKETLAUNCHER);
}
#endif

void
CPed::ClearAttack(void)
{
	if (m_nPedState != PED_ATTACK || IsDuckingOrGettingDown(this))
		return;

#ifdef VC_PED_PORTS
	// VC uses CCamera::Using1stPersonWeaponMode
	if (IsPlayerAimingInFirstPerson(this)) {
		SetPointGunAt(nil);
	} else
#endif
	if (bIsPointingGunAt) {
		if (m_pLookTarget)
			SetPointGunAt(m_pLookTarget);
		else
			ClearPointGunAt();
	} else if (m_objective != OBJECTIVE_NONE) {
		SetIdle();
	} else {
		RestorePreviousState();
	}
}

static void
FadeOutAttackAnim(CPed *ped, CAnimBlendAssociation *weaponAssoc)
{
	weaponAssoc->blendDelta = -8.0f;
	weaponAssoc->flags &= ~ASSOC_RUNNING;
	weaponAssoc->flags |= ASSOC_DELETEFADEDOUT;
	weaponAssoc->SetDeleteCallback(CPed::FinishedAttackCB, ped);
}

static bool
NeedsUnderarmThrow(CAnimBlendAssociation *weaponAssoc, CWeaponInfo *weapon)
{
	return !weaponAssoc && weapon->IsFlagSet(WEAPONFLAG_THROW);
}

static bool
CannotStopAttack(CPed *ped)
{
	return ped->m_nPedState != PED_ATTACK || ped->bIsDucking;
}

void
CPed::ClearAttackByRemovingAnim(void)
{
	if (CannotStopAttack(this))
		return;

	CWeaponInfo *weapon = CWeaponInfo::GetWeaponInfo(GetWeapon()->m_eWeaponType);
	CAnimBlendAssociation *weaponAssoc = RpAnimBlendClumpGetAssociation(GetClump(), weapon->m_AnimToPlay);
	if (!weaponAssoc) {
		weaponAssoc = RpAnimBlendClumpGetAssociation(GetClump(), weapon->m_Anim2ToPlay);

		if (NeedsUnderarmThrow(weaponAssoc, weapon))
			weaponAssoc = RpAnimBlendClumpGetAssociation(GetClump(), ANIM_STD_THROW_UNDER);

		if (!weaponAssoc) {
			ClearAttack();
			return;
		}
	}
	FadeOutAttackAnim(this, weaponAssoc);
}

static void
TakeNextGrenade(CPed *ped)
{
	CWeaponInfo *currentWeapon;

	if (ped->GetWeapon()->m_nAmmoTotal > 0) {
		currentWeapon = CWeaponInfo::GetWeaponInfo(ped->GetWeapon()->m_eWeaponType);
		ped->AddWeaponModel(currentWeapon->m_nModelId);
	}
}

static void
FadeOutPunch(CPed *ped, CAnimBlendAssociation *attackAssoc)
{
	attackAssoc->blendDelta = -8.0f;
	attackAssoc->flags |= ASSOC_DELETEFADEDOUT;
	ped->ClearAttack();
}

static bool
IsPlayerWithTarget(CPed *ped)
{
	// what?!
	return (!ped->IsPlayer() || ((CPlayerPed*)ped)->m_bHaveTargetSelected) && ped->IsPlayer();
}

static void
ThrowAfterRaisingArm(CPed *ped, CAnimBlendAssociation *attackAssoc)
{
	CAnimBlendAssociation *newAnim;

	if (IsPlayerWithTarget(ped)) {
		attackAssoc->blendDelta = -1000.0f;
		newAnim = CAnimManager::AddAnimation(ped->GetClump(), ASSOCGRP_STD, ANIM_STD_THROW_UNDER);
	} else {
		attackAssoc->blendDelta = -1000.0f;
		newAnim = CAnimManager::AddAnimation(ped->GetClump(), ASSOCGRP_STD, ANIM_STD_WEAPON_THROW);
	}

	newAnim->SetFinishCallback(CPed::FinishedAttackCB, ped);
}

void
CPed::FinishedAttackCB(CAnimBlendAssociation *attackAssoc, void *arg)
{
	CPed *ped = (CPed*)arg;

	if (attackAssoc) {
		switch (attackAssoc->animId) {
			case ANIM_STD_START_THROW:
				ThrowAfterRaisingArm(ped, attackAssoc);
				return;

			case ANIM_STD_PARTIAL_PUNCH:
				FadeOutPunch(ped, attackAssoc);
				return;

			case ANIM_STD_WEAPON_THROW:
			case ANIM_STD_THROW_UNDER:
				TakeNextGrenade(ped);
				break;
			default:
				break;
		}
	}
	
	if (!ped->bIsAttacking)
		ped->ClearAttack();
}

static float
FindTurnTo(CPed *ped, CPed *nearPed)
{
	float neededAngle = CGeneral::GetRadianAngleBetweenPoints(
		nearPed->GetPosition().x, nearPed->GetPosition().y,
		ped->GetPosition().x, ped->GetPosition().y);
	neededAngle = CGeneral::LimitRadianAngle(neededAngle);
	ped->m_fRotationCur = CGeneral::LimitRadianAngle(ped->m_fRotationCur);

	float neededTurn = Abs(neededAngle - ped->m_fRotationCur);

	if (neededTurn > PI)
		neededTurn = 2*PI - neededTurn;
	return neededTurn;
}

static bool
IsOutOfTheWay(CPed *nearPed)
{
	return nearPed->OnGroundOrGettingUp() || nearPed->m_nPedState == PED_DIVE_AWAY;
}

static bool
IsSomeoneElse(CPed *pedToVerify, CPed *nearPed)
{
	return pedToVerify && pedToVerify != nearPed;
}

static float
GetPointBlankDistance(CPed *ped)
{
	float pbDistance = 1.1f;
	if (ped->GetWeapon()->IsType2Handed())
		pbDistance = 1.6f;
	return pbDistance;
}

static uint8
GetPointBlankStatus(CPed *pedToVerify, CPed *nearPed)
{
	if (pedToVerify == nearPed)
		return POINT_BLANK_FOR_WANTED_PED;
	else
		return POINT_BLANK_FOR_SOMEONE_ELSE;
}

static bool
IsWithinReach(CPed *ped, CPed *pedToVerify, CPed *nearPed, float pbDistance)
{
	if (IsSomeoneElse(pedToVerify, nearPed))
		return false;

	CVector diff = nearPed->GetPosition() - ped->GetPosition();
	return diff.Magnitude() < pbDistance;
}

uint8
CPed::CheckForPointBlankPeds(CPed *pedToVerify)
{
	float pbDistance = GetPointBlankDistance(this);

	for (int i = 0; i < m_numNearPeds; i++)	{
		CPed *nearPed = m_nearPeds[i];

		if (!IsWithinReach(this, pedToVerify, nearPed, pbDistance))
			continue;

		float neededTurn = FindTurnTo(this, nearPed);

		if (IsOutOfTheWay(nearPed))
			return NO_POINT_BLANK_PED;

		if (!(neededTurn < CAN_SEE_ENTITY_ANGLE_THRESHOLD))
			continue;

		return GetPointBlankStatus(pedToVerify, nearPed);
	}
	return NO_POINT_BLANK_PED;
}
