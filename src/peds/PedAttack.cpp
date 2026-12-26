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

static void
GetFirePosOfBat(CPed *ped, CWeaponInfo *ourWeapon, CAnimBlendAssociation *weaponAnimAssoc, CVector &firePos)
{
	if (weaponAnimAssoc->animId == ourWeapon->m_Anim2ToPlay)
		firePos.z = 0.7f * ourWeapon->m_fRadius - 1.0f;

	firePos = ped->GetMatrix() * firePos;
}

static void
GetFirePos(CPed *ped, CWeaponInfo *ourWeapon, CAnimBlendAssociation *weaponAnimAssoc, CVector &firePos)
{
	firePos = ourWeapon->m_vecFireOffset;
	if (ped->GetWeapon()->m_eWeaponType == WEAPONTYPE_BASEBALLBAT) {
		GetFirePosOfBat(ped, ourWeapon, weaponAnimAssoc, firePos);
	} else if (ped->GetWeapon()->m_eWeaponType != WEAPONTYPE_UNARMED) {
		ped->TransformToNode(firePos, weaponAnimAssoc->animId == ANIM_STD_KICKGROUND ? PED_FOOTR : PED_HANDR);
	} else {
		firePos = ped->GetMatrix() * firePos;
	}
}

static void
PlayEcho(CPed *ped)
{
	switch (ped->GetWeapon()->m_eWeaponType) {
		case WEAPONTYPE_UZI:
			DMAudio.PlayOneShot(ped->m_audioEntityId, SOUND_WEAPON_UZI_BULLET_ECHO, 0.0f);
			break;
		case WEAPONTYPE_AK47:
			DMAudio.PlayOneShot(ped->m_audioEntityId, SOUND_WEAPON_AK47_BULLET_ECHO, 0.0f);
			break;
		case WEAPONTYPE_M16:
			DMAudio.PlayOneShot(ped->m_audioEntityId, SOUND_WEAPON_M16_BULLET_ECHO, 0.0f);
			break;
		default:
			break;
	}
}

static void
HitWithMeleeWeapon(CPed *ped, CAnimBlendAssociation *weaponAnimAssoc)
{
	if (weaponAnimAssoc->animId == ANIM_STD_WEAPON_BAT_V || weaponAnimAssoc->animId == ANIM_STD_WEAPON_BAT_H) {
		DMAudio.PlayOneShot(ped->m_audioEntityId, SOUND_WEAPON_BAT_ATTACK, 1.0f);
	} else if (weaponAnimAssoc->animId == ANIM_STD_PARTIAL_PUNCH) {
		DMAudio.PlayOneShot(ped->m_audioEntityId, SOUND_FIGHT_PUNCH_39, 0.0f);
	}

	weaponAnimAssoc->speed = 0.5f;

	if (ped->bIsAttacking || CTimer::GetTimeInMilliseconds() < ped->m_shootTimer) {
		weaponAnimAssoc->callbackType = 0;
	}
}

static bool
IsMomentOfPumping(CAnimBlendAssociation *weaponAnimAssoc, float weaponAnimTime)
{
	return weaponAnimTime > 1.0f && weaponAnimTime - weaponAnimAssoc->timeStep <= 1.0f && weaponAnimAssoc->IsRunning();
}

static void
DropShell(CPed *ped, CVector &firePos)
{
	ped->TransformToNode(firePos, PED_HANDR);

	CVector gunshellPos(
		firePos.x - 0.6f * ped->GetForward().x,
		firePos.y - 0.6f * ped->GetForward().y,
		firePos.z - 0.15f * ped->GetUp().z
	);

	CVector2D gunshellRot(
		ped->GetRight().x,
		ped->GetRight().y
	);

	gunshellRot.Normalise();
	ped->GetWeapon()->AddGunshell(ped, gunshellPos, gunshellRot, 0.025f);
}

static void
EjectShotgunShell(CPed *ped, CWeaponInfo *ourWeapon, CAnimBlendAssociation *weaponAnimAssoc)
{
	float weaponAnimTime;
	CVector firePos;

	weaponAnimTime = weaponAnimAssoc->currentTime;
	firePos = ourWeapon->m_vecFireOffset;

	if (IsMomentOfPumping(weaponAnimAssoc, weaponAnimTime)) {
		DropShell(ped, firePos);
	}
}

static void
ChooseReloadAnim(int32 weaponAnim, AnimationId &reloadAnim)
{
	if (weaponAnim == ANIM_STD_WEAPON_HGUN_BODY)
		reloadAnim = ANIM_STD_HGUN_RELOAD;
	else if (weaponAnim == ANIM_STD_WEAPON_AK_BODY)
		reloadAnim = ANIM_STD_AK_RELOAD;
}

static bool
CanStartAttackAnim(CPed *ped, CWeaponInfo *ourWeapon)
{
	return ourWeapon->m_eWeaponFire != WEAPON_FIRE_PROJECTILE || !ped->IsPlayer() || ((CPlayerPed*)ped)->m_bHaveTargetSelected;
}

static bool
CanAttackStandingPed(CPed *ped, CWeaponInfo *ourWeapon)
{
	return !CGame::nastyGame || ourWeapon->m_eWeaponFire != WEAPON_FIRE_MELEE || CheckForPedsOnGroundToAttack(ped, nil) < PED_ON_THE_FLOOR;
}

static void
ForgetAttackButton(CPlayerPed *player)
{
	player->m_fAttackButtonCounter = 0.0f;
	player->m_bHaveTargetSelected = false;
}

static void
StartAttackAnim(CPed *ped, CAnimBlendAssociation *weaponAnimAssoc)
{
	weaponAnimAssoc->SetFinishCallback(CPed::FinishedAttackCB, ped);
	weaponAnimAssoc->SetRun();

	if (weaponAnimAssoc->currentTime == weaponAnimAssoc->hierarchy->totalLength)
		weaponAnimAssoc->SetCurrentTime(0.0f);

	if (ped->IsPlayer()) {
		ForgetAttackButton((CPlayerPed*)ped);
	}
}

static void
ChooseArmForAiming(CPed *ped, CWeaponInfo *ourWeapon)
{
	if (ourWeapon->IsFlagSet(WEAPONFLAG_CANAIM_WITHARM))
		ped->m_pedIK.m_flags |= CPedIK::AIMS_WITH_ARM;
	else
		ped->m_pedIK.m_flags &= ~CPedIK::AIMS_WITH_ARM;
}

static void
RaiseArmWhenAiming(CPed *ped, CAnimBlendAssociation *weaponAnimAssoc, float &weaponAnimTime, CWeaponInfo *ourWeapon)
{
	float animStart;

	animStart = ourWeapon->m_fAnimLoopStart;
	weaponAnimTime = weaponAnimAssoc->currentTime;
	if (weaponAnimTime > animStart && weaponAnimTime - weaponAnimAssoc->timeStep <= animStart) {
		ChooseArmForAiming(ped, ourWeapon);
	}
}

static bool
IsNotMomentOfFiring(CAnimBlendAssociation *weaponAnimAssoc, float weaponAnimTime, float delayBetweenAnimAndFire)
{
	return weaponAnimTime <= delayBetweenAnimAndFire || weaponAnimTime - weaponAnimAssoc->timeStep > delayBetweenAnimAndFire || !weaponAnimAssoc->IsRunning();
}

static bool
HasRunOutOfAmmo(CPed *ped, CWeaponInfo *ourWeapon)
{
	return !ped->GetWeapon()->m_nAmmoTotal && ourWeapon->m_eWeaponFire != WEAPON_FIRE_MELEE && FindPlayerPed() != ped;
}

static void
FireAndDropEmptyWeapon(CPed *ped, CWeaponInfo *ourWeapon, CVector &firePos)
{
	ped->GetWeapon()->Fire(ped, &firePos);

	if (ped->GetWeapon()->m_eWeaponType == WEAPONTYPE_MOLOTOV || ped->GetWeapon()->m_eWeaponType == WEAPONTYPE_GRENADE) {
		ped->RemoveWeaponModel(ourWeapon->m_nModelId);
	}
	if (HasRunOutOfAmmo(ped, ourWeapon)) {
		ped->SelectGunIfArmed();
	}
}

static bool
IsAtEndOfAttackAnim(CAnimBlendAssociation *weaponAnimAssoc, float weaponAnimTime, float animLoopEnd, CWeaponInfo *ourWeapon)
{
	return weaponAnimTime > animLoopEnd || !weaponAnimAssoc->IsRunning() && ourWeapon->m_eWeaponFire != WEAPON_FIRE_PROJECTILE;
}

static bool
KeepsAttacking(CPed *ped, CAnimBlendAssociation *weaponAnimAssoc, float weaponAnimTime, float animLoopEnd)
{
	return weaponAnimTime - 2.0f * weaponAnimAssoc->timeStep <= animLoopEnd
		&& (ped->bIsAttacking || CTimer::GetTimeInMilliseconds() < ped->m_shootTimer)
		&& ped->GetWeapon()->m_eWeaponState != WEAPONSTATE_RELOADING;
}

static void
FadeOutAttack(CAnimBlendAssociation *weaponAnimAssoc)
{
	weaponAnimAssoc->flags |= ASSOC_DELETEFADEDOUT;
	weaponAnimAssoc->flags &= ~ASSOC_RUNNING;
	weaponAnimAssoc->blendDelta = -4.0f;
}

static void
FinishShooting(CPed *ped, CAnimBlendAssociation *weaponAnimAssoc, CWeaponInfo *ourWeapon)
{
	ped->ClearAimFlag();

	// Echoes of bullets, at the end of the attack. (Bug: doesn't play while reloading)
	if (weaponAnimAssoc->currentTime - weaponAnimAssoc->timeStep <= ourWeapon->m_fAnimLoopEnd) {
		PlayEcho(ped);
	}

	// Fun fact: removing this part leds to reloading flamethrower
	if (ped->GetWeapon()->m_eWeaponType == WEAPONTYPE_FLAMETHROWER && weaponAnimAssoc->IsRunning()) {
		FadeOutAttack(weaponAnimAssoc);
	}
}

static void
StartOrFinishAttack(CPed *ped, CWeaponInfo *ourWeapon, bool attackShouldContinue)
{
	CAnimBlendAssociation *weaponAnimAssoc;

	if (attackShouldContinue) {
		if (CanStartAttackAnim(ped, ourWeapon)) {
			if (CanAttackStandingPed(ped, ourWeapon)) {
				weaponAnimAssoc = CAnimManager::BlendAnimation(ped->GetClump(), ASSOCGRP_STD, ourWeapon->m_AnimToPlay, 8.0f);
			}
			else {
				weaponAnimAssoc = CAnimManager::BlendAnimation(ped->GetClump(), ASSOCGRP_STD, ourWeapon->m_Anim2ToPlay, 8.0f);
			}

			StartAttackAnim(ped, weaponAnimAssoc);
		}
	} else
		CPed::FinishedAttackCB(nil, ped);
}

static void
FindLongThrowAnim(CPed *ped, CAnimBlendAssociation *&weaponAnimAssoc, float &delayBetweenAnimAndFire)
{
	weaponAnimAssoc = RpAnimBlendClumpGetAssociation(ped->GetClump(), ANIM_STD_THROW_UNDER);
	delayBetweenAnimAndFire = 0.2f;
}

static void
FindSecondAttackAnim(CPed *ped, CWeaponInfo *ourWeapon, CAnimBlendAssociation *&weaponAnimAssoc, float &delayBetweenAnimAndFire)
{
	weaponAnimAssoc = RpAnimBlendClumpGetAssociation(ped->GetClump(), ourWeapon->m_Anim2ToPlay);
	delayBetweenAnimAndFire = ourWeapon->m_fAnim2FrameFire;

	// Long throw granade, molotov
	if (!weaponAnimAssoc && ourWeapon->IsFlagSet(WEAPONFLAG_THROW)) {
		FindLongThrowAnim(ped, weaponAnimAssoc, delayBetweenAnimAndFire);
	}
}

static void
StartReloading(CPed *ped, AnimationId reloadAnim)
{
	CAnimManager::BlendAnimation(ped->GetClump(), ASSOCGRP_STD, reloadAnim, 8.0f);
	ped->ClearLookFlag();
	ped->ClearAimFlag();
	ped->bIsAttacking = false;
	ped->bIsPointingGunAt = false;
	ped->m_shootTimer = CTimer::GetTimeInMilliseconds();
}

static void
AimFreely(CPlayerPed *player)
{
	float limitedCam = CGeneral::LimitRadianAngle(-TheCamera.Orientation);
	player->SetLookFlag(limitedCam, true);
	player->SetAimFlag(limitedCam);
	player->SetLookTimer(INT32_MAX);
	player->SetPointGunAt(nil);
	player->m_fFPSMoveHeading = TheCamera.Find3rdPersonQuickAimPitch();
}

static void
StopWhileReloading(CPed *ped)
{
	if (!ped->IsPlayer() || ((CPlayerPed*)ped)->m_bHaveTargetSelected)
		ped->ClearAttack();
}

static void
RestoreAnimSpeed(CAnimBlendAssociation *weaponAnimAssoc)
{
	if (weaponAnimAssoc->speed < 1.0f)
		weaponAnimAssoc->speed = 1.0f;
}

static float
GetAnimLoopEnd(CAnimBlendAssociation *weaponAnimAssoc, CWeaponInfo *ourWeapon)
{
	float animLoopEnd;

	animLoopEnd = ourWeapon->m_fAnimLoopEnd;
	if (ourWeapon->m_eWeaponFire == WEAPON_FIRE_MELEE && weaponAnimAssoc->animId == ourWeapon->m_Anim2ToPlay)
		animLoopEnd = 3.4f/6.0f;
	return animLoopEnd;
}

static bool
MustLoadGun(CPed *ped, AnimationId reloadAnim)
{
	return ped->GetWeapon()->m_eWeaponState == WEAPONSTATE_RELOADING && reloadAnim != ANIM_STD_NUM /* && !reloadAnimAssoc*/;
}

static void
FindReloadAnim(CPed *ped, AnimationId reloadAnim, CAnimBlendAssociation *&reloadAnimAssoc)
{
	if (reloadAnim != ANIM_STD_NUM)
		reloadAnimAssoc = RpAnimBlendClumpGetAssociation(ped->GetClump(), reloadAnim);
}

static bool
KeepsStanding(CPed *ped, CWeaponInfo *ourWeapon)
{
	return ourWeapon->m_eWeaponFire != WEAPON_FIRE_MELEE || CheckForPedsOnGroundToAttack(ped, nil) < PED_ON_THE_FLOOR;
}

static bool
IsFirstAttackAnim(int32 weaponAnim, CWeaponInfo *ourWeapon)
{
	return weaponAnim != ourWeapon->m_Anim2ToPlay || weaponAnim == ANIM_STD_RBLOCK_SHOOT;
}

static bool
DucksOrReloads(CPed *ped, CAnimBlendAssociation *reloadAnimAssoc)
{
	if (ped->bIsDucking)
		return true;

	if (reloadAnimAssoc) {
		StopWhileReloading(ped);

		return true;
	}
	return false;
}

static bool
ReloadsAfterShot(CPed *ped, AnimationId reloadAnim, CAnimBlendAssociation *weaponAnimAssoc)
{
	if (ped->GetWeapon()->m_eWeaponState != WEAPONSTATE_MELEE_MADECONTACT) {
		// If reloading just began, start the animation
		// Last condition will always return true, even IDA hides it
		if (MustLoadGun(ped, reloadAnim)) {
			StartReloading(ped, reloadAnim);
			return true;
		}
	} else {
		HitWithMeleeWeapon(ped, weaponAnimAssoc);
	}
	return false;
}

#ifdef FREE_CAM
static bool
IsAimingFreely(CPed *ped)
{
	return ped->IsPlayer() && ((CPlayerPed*)ped)->m_bFreeAimActive && ped->GetWeapon()->m_eWeaponState != WEAPONSTATE_RELOADING;
}
#endif

#ifdef VC_PED_PORTS
static bool
KeepsAimingAtTarget(CPed *ped)
{
	return ped->IsPlayer() && ped->m_pPointGunAt && ped->bIsAimingGun && ped->GetWeapon()->m_eWeaponState != WEAPONSTATE_RELOADING;
}
#endif

static void
KeepAttackingDuringShot(CPed *ped, bool &attackShouldContinue)
{
	if (CTimer::GetTimeInMilliseconds() < ped->m_shootTimer)
		attackShouldContinue = true;
}

static void
EjectShellOfShotgun(CPed *ped, CWeaponInfo *ourWeapon, CAnimBlendAssociation *weaponAnimAssoc)
{
	if (ped->GetWeapon()->m_eWeaponType == WEAPONTYPE_SHOTGUN) {
		EjectShotgunShell(ped, ourWeapon, weaponAnimAssoc);
	}
}

static void
StopAttackAfterFiring(CAnimBlendAssociation *weaponAnimAssoc, float delayBetweenAnimAndFire, bool &attackShouldContinue)
{
	if (weaponAnimAssoc->currentTime > delayBetweenAnimAndFire)
		attackShouldContinue = false;
}

static void
RepeatSecondAttackAnim(CPed *ped, CAnimBlendAssociation *weaponAnimAssoc, CWeaponInfo *ourWeapon, int32 weaponAnim)
{
	if (weaponAnim == ourWeapon->m_Anim2ToPlay)
		weaponAnimAssoc->SetCurrentTime(0.1f);
	else
		CAnimManager::BlendAnimation(ped->GetClump(), ASSOCGRP_STD, ourWeapon->m_Anim2ToPlay, 8.0f);
}

static void
RepeatAttackAnim(CPed *ped, CAnimBlendAssociation *weaponAnimAssoc, CWeaponInfo *ourWeapon)
{
	int32 weaponAnim = weaponAnimAssoc->animId;
	if (KeepsStanding(ped, ourWeapon)) {
		if (IsFirstAttackAnim(weaponAnim, ourWeapon)) {
			weaponAnimAssoc->Start(ourWeapon->m_fAnimLoopStart);
		} else {
			CAnimManager::BlendAnimation(ped->GetClump(), ASSOCGRP_STD, ourWeapon->m_AnimToPlay, 8.0f);
		}
	} else {
		RepeatSecondAttackAnim(ped, weaponAnimAssoc, ourWeapon, weaponAnim);
	}
}

#ifdef VC_PED_PORTS
static bool
BreaksOffAttack(CPed *ped, CAnimBlendAssociation *weaponAnimAssoc, bool attackShouldContinue)
{
	if (ped->IsPlayer()) {
		if (CPad::GetPad(0)->GetSprint()) {
			// animBreakout is a member of WeaponInfo in VC, so it's me that added the below line.
			float animBreakOut = ((ped->GetWeapon()->m_eWeaponType == WEAPONTYPE_FLAMETHROWER || ped->GetWeapon()->m_eWeaponType == WEAPONTYPE_UZI || ped->GetWeapon()->m_eWeaponType == WEAPONTYPE_SHOTGUN) ? 25 / 30.0f : 99 / 30.0f);
			if (!attackShouldContinue && weaponAnimAssoc->currentTime > animBreakOut) {
				weaponAnimAssoc->blendDelta = -4.0f;
				CPed::FinishedAttackCB(nil, ped);
				return true;
			}
		}
	}
	return false;
}
#endif

static void
RepeatOrFinishAttack(CPed *ped, CAnimBlendAssociation *weaponAnimAssoc, CWeaponInfo *ourWeapon)
{
	float weaponAnimTime;
	float animLoopEnd;

	animLoopEnd = GetAnimLoopEnd(weaponAnimAssoc, ourWeapon);

	weaponAnimTime = weaponAnimAssoc->currentTime;

	// Anim loop end, either start the loop again or finish the attack
	if (IsAtEndOfAttackAnim(weaponAnimAssoc, weaponAnimTime, animLoopEnd, ourWeapon)) {

		if (KeepsAttacking(ped, weaponAnimAssoc, weaponAnimTime, animLoopEnd)) {

			RepeatAttackAnim(ped, weaponAnimAssoc, ourWeapon);
#ifdef VC_PED_PORTS
		} else if (KeepsAimingAtTarget(ped)) {
			weaponAnimAssoc->SetCurrentTime(ourWeapon->m_fAnimLoopEnd);
			weaponAnimAssoc->flags &= ~ASSOC_RUNNING;
			ped->SetPointGunAt(ped->m_pPointGunAt);
#endif
#ifdef FREE_CAM
		} else if (IsAimingFreely(ped)) {
			AimFreely((CPlayerPed*)ped);
#endif
		} else {
			FinishShooting(ped, weaponAnimAssoc, ourWeapon);
		}
	}
}

// When a ped fires, and which animation follows
struct ShotMoment
{
	CWeaponInfo *ourWeapon;
	AnimationId reloadAnim;
	float weaponAnimTime;
	float delayBetweenAnimAndFire;
};

static bool
FiresAndReloads(CPed *ped, CAnimBlendAssociation *weaponAnimAssoc, const ShotMoment &shot, bool &attackShouldContinue)
{
	CVector firePos;
	if (IsNotMomentOfFiring(weaponAnimAssoc, shot.weaponAnimTime, shot.delayBetweenAnimAndFire)) {
		RestoreAnimSpeed(weaponAnimAssoc);

	} else {
		GetFirePos(ped, shot.ourWeapon, weaponAnimAssoc, firePos);
			
		FireAndDropEmptyWeapon(ped, shot.ourWeapon, firePos);

		if (ReloadsAfterShot(ped, shot.reloadAnim, weaponAnimAssoc))
			return true;

		attackShouldContinue = false;
	}
	return false;
}

void
CPed::Attack(void)
{
	CAnimBlendAssociation *weaponAnimAssoc;
	int32 weaponAnim;
	float weaponAnimTime;
	CWeaponInfo *ourWeapon;
	bool attackShouldContinue;
	AnimationId reloadAnim;
	CAnimBlendAssociation *reloadAnimAssoc;
	float delayBetweenAnimAndFire;

	ourWeapon = CWeaponInfo::GetWeaponInfo(GetWeapon()->m_eWeaponType);
	weaponAnimAssoc = RpAnimBlendClumpGetAssociation(GetClump(), ourWeapon->m_AnimToPlay);
	attackShouldContinue = bIsAttacking;
	reloadAnimAssoc = nil;
	reloadAnim = ANIM_STD_NUM;
	delayBetweenAnimAndFire = ourWeapon->m_fAnimFrameFire;
	weaponAnim = ourWeapon->m_AnimToPlay;

	ChooseReloadAnim(weaponAnim, reloadAnim);

	FindReloadAnim(this, reloadAnim, reloadAnimAssoc);

	if (DucksOrReloads(this, reloadAnimAssoc))
		return;

	KeepAttackingDuringShot(this, attackShouldContinue);

	if (!weaponAnimAssoc) {
		FindSecondAttackAnim(this, ourWeapon, weaponAnimAssoc, delayBetweenAnimAndFire);

		if (!weaponAnimAssoc) {
			StartOrFinishAttack(this, ourWeapon, attackShouldContinue);

			return;
		}
	}

	RaiseArmWhenAiming(this, weaponAnimAssoc, weaponAnimTime, ourWeapon);

	if (FiresAndReloads(this, weaponAnimAssoc, { ourWeapon, reloadAnim, weaponAnimTime, delayBetweenAnimAndFire }, attackShouldContinue))
		return;


	EjectShellOfShotgun(this, ourWeapon, weaponAnimAssoc);
#ifdef VC_PED_PORTS
	if (BreaksOffAttack(this, weaponAnimAssoc, attackShouldContinue))
		return;
#endif
	RepeatOrFinishAttack(this, weaponAnimAssoc, ourWeapon);
	StopAttackAfterFiring(weaponAnimAssoc, delayBetweenAnimAndFire, attackShouldContinue);

	bIsAttacking = attackShouldContinue;
}
