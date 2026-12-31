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
#include "PedOnGround.h"

static bool
CanPunchWhileMoving(CPed *ped)
{
	return ped->m_nPedState != PED_FIGHT && ped->m_nMoveState != PEDMOVE_NONE && ped->m_nMoveState != PEDMOVE_STILL && !(ped->m_pedStats->m_flags & STAT_SHOPPING_BAGS);
}

static void
StartAttackState(CPed *ped, CWeaponInfo *curWeapon)
{
	if (!curWeapon->IsFlagSet(WEAPONFLAG_CANAIM))
		ped->m_pSeekTarget = nil;

	if (ped->m_nPedState != PED_AIM_GUN)
		ped->SetStoredState();

	ped->SetPedState(PED_ATTACK);
}

static bool
IsCameraOutside()
{
	return TheCamera.PlayerWeaponMode.Mode != CCam::MODE_M16_1STPERSON
		&& TheCamera.PlayerWeaponMode.Mode != CCam::MODE_M16_1STPERSON_RUNABOUT
		&& TheCamera.PlayerWeaponMode.Mode != CCam::MODE_SNIPER
		&& TheCamera.PlayerWeaponMode.Mode != CCam::MODE_SNIPER_RUNABOUT;
}

static bool
IsAimedWithoutScope(CPed *ped, CWeaponInfo *curWeapon)
{
	return (curWeapon->m_eWeaponFire == WEAPON_FIRE_INSTANT_HIT || ped->GetWeapon()->m_eWeaponType == WEAPONTYPE_FLAMETHROWER)
		&& IsCameraOutside();
}

static void
FadeOutAnim(CAnimBlendAssociation *animAssoc)
{
	if (animAssoc) {
		animAssoc->blendDelta = -1000.0f;
		animAssoc->flags |= ASSOC_DELETEFADEDOUT;
	}
}

static void
SeekVictim(CPed *ped, CEntity *victim)
{
	ped->m_pSeekTarget = victim;
	if (ped->m_pSeekTarget)
		ped->m_pSeekTarget->RegisterReference((CEntity **) &ped->m_pSeekTarget);
}

static bool
MayStopAttack(CPed *ped)
{
	return !ped->IsPlayer() || ped->m_nPedState != PED_ATTACK || ((CPlayerPed*)ped)->m_bHaveTargetSelected;
}

static void
AttackAfterReload(CPed *ped)
{
	if (MayStopAttack(ped))
		ped->bIsAttacking = false;
	else
		ped->bIsAttacking = true;
}

static void
RememberVictim(CPed *ped)
{
	ped->m_pLookTarget->RegisterReference((CEntity **) &ped->m_pLookTarget);
	ped->m_pSeekTarget->RegisterReference((CEntity **) &ped->m_pSeekTarget);
}

static void
LookAtVictim(CPed *ped, CEntity *victim)
{
	ped->m_pLookTarget = victim;
	if (victim) {
		RememberVictim(ped);
	}
}

static bool
CanAttackVictim(CPed *ped, CPed *victimPed)
{
	return ped->IsPlayer() || !victimPed || victimPed->IsPedInControl();
}

static void
RewindFinishedAnim(CAnimBlendAssociation *animAssoc)
{
	if (animAssoc->currentTime == animAssoc->hierarchy->totalLength)
		animAssoc->SetCurrentTime(0.0f);
}

static void
RunAttackAnim(CPed *ped, CAnimBlendAssociation *animAssoc)
{
	animAssoc->SetRun();
	RewindFinishedAnim(animAssoc);

	animAssoc->SetFinishCallback(CPed::FinishedAttackCB, ped);
}

static void
LookAt(CPed *ped, CEntity *victim)
{
	ped->SetLookFlag(victim, false);
	ped->SetLookTimer(100);
}

static void
WaitForVictimToGetUp(CPed *ped, CEntity *victim, CPed *victimPed)
{
	if (ped->GetWeapon()->m_eWeaponType == WEAPONTYPE_BASEBALLBAT && victimPed->m_nPedState == PED_GETUP)
		ped->SetWaitState(WAITSTATE_SURPRISE, nil);

	LookAt(ped, victim);
}

static bool
HasToWaitWithAttack(CPed *ped)
{
	return ped->m_attackTimer > CTimer::GetTimeInMilliseconds() || ped->m_nWaitState == WAITSTATE_SURPRISE;
}

static bool
IsPlayerAimingWithMouse(CPed *ped)
{
	return FindPlayerPed() == ped && TheCamera.Cams[0].Using3rdPersonMouseCam();
}

static bool
IsNpcWithGun(CPed *ped, CWeaponInfo *curWeapon)
{
	return curWeapon->m_eWeaponFire == WEAPON_FIRE_INSTANT_HIT && !ped->IsPlayer();
}

static bool
CanAttackStandingPed(CPed *ped)
{
	return ped->GetWeapon()->m_eWeaponType != WEAPONTYPE_BASEBALLBAT
		|| CheckForPedsOnGroundToAttack(ped, nil) < PED_ON_THE_FLOOR;
}

static void
FightAtPointBlank(CPed *ped, CPed *victimPed, uint8 pointBlankStatus)
{
	ped->ClearAimFlag();

	// This condition is pointless
	if (pointBlankStatus == POINT_BLANK_FOR_WANTED_PED || !victimPed)
		ped->StartFightAttack(200);
}

static bool
IsFacingWall(CPed *ped)
{
	CVector aimPos = ped->GetRight() * 0.1f + ped->GetForward() * 0.2f + ped->GetPosition();
	CEntity *obstacle = CWorld::TestSphereAgainstWorld(aimPos, 0.2f, nil, { true, false, false, true, false, false });
	return obstacle != nil;
}

static CPed *
GetVictimPed(CEntity *victim)
{
	CPed *victimPed = nil;
	if (victim && victim->IsPed())
		victimPed = (CPed*)victim;
	return victimPed;
}

static void
AimWithMouse(CPlayerPed *player)
{
	player->m_fFPSMoveHeading = TheCamera.Find3rdPersonQuickAimPitch();
}

static void
StartPunch(CPed *ped, CWeaponInfo *curWeapon)
{
	ped->SetPedState(PED_ATTACK);
	ped->bIsAttacking = false;
	CAnimBlendAssociation *animAssoc = CAnimManager::BlendAnimation(ped->GetClump(), ASSOCGRP_STD, curWeapon->m_AnimToPlay, 8.0f);
	RunAttackAnim(ped, animAssoc);
}

static void
PunchOrFight(CPed *ped, CWeaponInfo *curWeapon)
{
	if (ped->IsPlayer() ||
		(CanPunchWhileMoving(ped))) {

		if (ped->m_nPedState != PED_ATTACK) {
			StartPunch(ped, curWeapon);
		}
	} else {
		ped->StartFightAttack(CGeneral::GetRandomNumber() % 256);
	}
}

static void
AimAhead(CPed *ped)
{
	ped->SetAimFlag(ped->m_fRotationCur);

	if (IsPlayerAimingWithMouse(ped))
		AimWithMouse((CPlayerPed*)ped);
}

#ifdef FIX_BUGS
static bool
AimsFlamethrowerWithMouse(CPed *ped)
{
	return ped->GetWeapon()->m_eWeaponType == WEAPONTYPE_FLAMETHROWER && TheCamera.Cams[0].Using3rdPersonMouseCam() && ped == FindPlayerPed();
}
#endif

static void
AimAtLookTarget(CPed *ped)
{
	if (ped->m_pLookTarget) {
		ped->SetAimFlag(ped->m_pLookTarget);
#ifdef FREE_CAM
	} else if (ped != FindPlayerPed() || !((CPlayerPed*)ped)->m_bFreeAimActive) {
#else
	} else {
#endif
		AimAhead(ped);
	}
}

static bool
IsGroundInTheWay(CPed *ped, CEntity *victim, CWeaponInfo *curWeapon)
{
	if (IsNpcWithGun(ped, curWeapon)) {
		if (ped->GetWeapon()->HitsGround(ped, nil, victim))
			return true;
	}
	return false;
}

static bool
IsNotReadyToAttack(CPed *ped)
{
	if (HasToWaitWithAttack(ped))
		return true;

	if (RpAnimBlendClumpGetAssociation(ped->GetClump(), ANIM_STD_HGUN_RELOAD)) {
		ped->bIsAttacking = false;
		return true;
	}

	if (RpAnimBlendClumpGetAssociation(ped->GetClump(), ANIM_STD_AK_RELOAD)) {
		AttackAfterReload(ped);

		return true;
	}
	return false;
}

static float
GetAttackAnimDelta(CWeaponInfo *weapon)
{
	float animDelta = 8.0f;
	if (weapon->m_eWeaponFire == WEAPON_FIRE_MELEE)
		animDelta = 1000.0f;
	return animDelta;
}

static void
BlendAttackAnim(CPed *ped, CWeaponInfo *curWeapon, CAnimBlendAssociation *&animAssoc)
{
	if (ped->bCrouchWhenShooting) {
		animAssoc = CAnimManager::BlendAnimation(ped->GetClump(), ASSOCGRP_STD, ANIM_STD_RBLOCK_SHOOT, 4.0f);
	} else {
		float animDelta = GetAttackAnimDelta(curWeapon);

		if (CanAttackStandingPed(ped)) {
			animAssoc = CAnimManager::BlendAnimation(ped->GetClump(), ASSOCGRP_STD, curWeapon->m_AnimToPlay, animDelta);
		} else {
			animAssoc = CAnimManager::BlendAnimation(ped->GetClump(), ASSOCGRP_STD, curWeapon->m_Anim2ToPlay, animDelta);
		}
	}
}

static void
AttackVictim(CPed *ped, CPed *victimPed, CWeaponInfo *curWeapon, CAnimBlendAssociation *&animAssoc)
{
	if (ped->IsPlayer())
		CPad::GetPad(0)->ResetAverageWeapon();

	uint8 pointBlankStatus;
	if (IsAimedWithoutScope(ped, curWeapon)
		&& (pointBlankStatus = ped->CheckForPointBlankPeds(victimPed)) != NO_POINT_BLANK_PED) {
		FightAtPointBlank(ped, victimPed, pointBlankStatus);
	} else {
		StartAttackState(ped, curWeapon);
		ped->SetMoveState(PEDMOVE_NONE);
		BlendAttackAnim(ped, curWeapon, animAssoc);

		RunAttackAnim(ped, animAssoc);
	}
}

static bool
AimsAtVictim(CPed *ped, CEntity *victim, CWeaponInfo *curWeapon)
{
	if (curWeapon->IsFlagSet(WEAPONFLAG_CANAIM)) {
		if (IsFacingWall(ped))
			return false;

		LookAtVictim(ped, victim);

		AimAtLookTarget(ped);
	}
#ifdef FIX_BUGS
	// fix aiming for flamethrower while using PC controls
	else if (AimsFlamethrowerWithMouse(ped))
	{
		ped->SetAimFlag(ped->m_fRotationCur);
		((CPlayerPed*)ped)->m_fFPSMoveHeading = TheCamera.Find3rdPersonQuickAimPitch();
	}
#endif
	return true;
}

void
CPed::SetAttack(CEntity *victim)
{
	CPed *victimPed = GetVictimPed(victim);

	CAnimBlendAssociation *animAssoc = RpAnimBlendClumpGetAssociation(GetClump(), ANIM_STD_IDLE_BIGGUN);
	FadeOutAnim(animAssoc);

	if (IsNotReadyToAttack(this))
		return;

	CWeaponInfo *curWeapon = CWeaponInfo::GetWeaponInfo(GetWeapon()->m_eWeaponType);
	if (IsGroundInTheWay(this, victim, curWeapon))
		return;

	if (GetWeapon()->m_eWeaponType == WEAPONTYPE_UNARMED) {
		PunchOrFight(this, curWeapon);
		return;
	}

	SeekVictim(this, victim);

	if (!AimsAtVictim(this, victim, curWeapon))
		return;

	if (m_nPedState == PED_ATTACK) {
		bIsAttacking = true;
		return;
	}

	if (CanAttackVictim(this, victimPed)) {
		AttackVictim(this, victimPed, curWeapon, animAssoc);
		return;
	}

	WaitForVictimToGetUp(this, victim, victimPed);
}
