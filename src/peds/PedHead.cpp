#include "common.h"
#include "main.h"
#include "Pools.h"
#include "Particle.h"
#include "RpAnimBlend.h"
#include "Bones.h"
#include "Ped.h"
#include "AnimBlendAssociation.h"
#include "Fire.h"
#include "DMAudio.h"
#include "General.h"
#include "VisibilityPlugins.h"
#include "HandlingMgr.h"
#include "Replay.h"
#include "Radar.h"
#include "PedPlacement.h"
#include "Shadows.h"
#include "Weather.h"
#include "ZoneCull.h"
#include "Population.h"
#include "Pad.h"
#include "Phones.h"
#include "TrafficLights.h"
#include "CopPed.h"
#include "Script.h"
#include "CarCtrl.h"
#include "Garages.h"
#include "WaterLevel.h"
#include "Timecycle.h"
#include "ParticleObject.h"
#include "Floater.h"
#include "Range2D.h"
#include "Wanted.h"
#include "SaveBuf.h"

static void
StartLooking(CPed *ped, bool keepTryingToLook)
{
	ped->m_lookTimer = 0;
	ped->bKeepTryingToLook = keepTryingToLook;
	if (ped->m_nPedState != PED_DRIVING) {
		ped->m_pedIK.m_flags &= ~CPedIK::LOOKAROUND_HEAD_ONLY;
	}
}

void
CPed::SetLookFlag(float direction, bool keepTryingToLook)
{
	if (m_lookTimer < CTimer::GetTimeInMilliseconds()) {
		bIsLooking = true;
		bIsRestoringLook = false;
		m_pLookTarget = nil;
		m_fLookDirection = direction;
		StartLooking(this, keepTryingToLook);
	}
}

void
CPed::SetLookFlag(CEntity *target, bool keepTryingToLook)
{
	if (m_lookTimer < CTimer::GetTimeInMilliseconds()) {
		bIsLooking = true;
		bIsRestoringLook = false;
		m_pLookTarget = target;
		m_pLookTarget->RegisterReference((CEntity**)&m_pLookTarget);
		m_fLookDirection = 999999.0f;
		StartLooking(this, keepTryingToLook);
	}
}

void
CPed::ClearLookFlag(void) {
	if (bIsLooking) {
		bIsLooking = false;
		bIsRestoringLook = true;
		bShakeFist = false;

		m_pedIK.m_flags &= ~CPedIK::LOOKAROUND_HEAD_ONLY;
		if (IsPlayer())
			m_lookTimer = CTimer::GetTimeInMilliseconds() + 2000;
		else
			m_lookTimer = CTimer::GetTimeInMilliseconds() + 4000;

		if (m_nPedState == PED_LOOK_HEADING || m_nPedState == PED_LOOK_ENTITY) {
			ClearLook();
		}
	}
}

void
FinishFuckUCB(CAnimBlendAssociation *animAssoc, void *arg)
{
	CPed *ped = (CPed*)arg;

	if (animAssoc->animId == ANIM_STD_PARTIAL_FUCKU && ped->GetWeapon()->m_eWeaponType == WEAPONTYPE_UNARMED)
			ped->RemoveWeaponModel(0);
}

static bool
IsLookingAtCop(CPed *ped)
{
	return ped->m_pLookTarget->GetModelIndex() == MI_POLICE
						|| ped->m_pLookTarget->IsPed() && ((CPed*)ped->m_pLookTarget)->m_nPedType == PEDTYPE_COP;
}

static bool
CanMakeGesture(CPed *ped)
{
	return ped->bShakeFist && !ped->bIsAimingGun && !ped->bIsRestoringGun;
}

static void
LookInDirection(CPed *ped)
{
	if (999999.0f == ped->m_fLookDirection) {
		ped->ClearLookFlag();
	} else if (!ped->m_pedIK.LookInDirection(ped->m_fLookDirection, 0.0f)) {
		if (!ped->bKeepTryingToLook)
			ped->ClearLookFlag();
	}
}

static void
ChoosePlayerGesture(CPed *ped, AnimationId &animToPlay)
{
	if (ped->m_pLookTarget->IsPed()) {

		if (ped->m_pedStats->m_temper >= 49 && ((CPed*)ped->m_pLookTarget)->m_nPedType != PEDTYPE_COP) {

			// FIX: Unreachable and meaningless condition
#ifndef FIX_BUGS
			if (ped->m_pedStats->m_temper < 47)
#endif
				animToPlay = ANIM_STD_PARTIAL_PUNCH;
		} else {
			animToPlay = ANIM_STD_PARTIAL_FUCKU;
		}
	} else if (ped->m_pedStats->m_temper > 49 || ped->m_pLookTarget->GetModelIndex() == MI_POLICE) {
		animToPlay = ANIM_STD_PARTIAL_FUCKU;
	}
}

static void
PlayAngryGesture(CPed *ped, AnimationId animToPlay)
{
	CAnimBlendAssociation *newAssoc = CAnimManager::BlendAnimation(ped->GetClump(), ASSOCGRP_STD, animToPlay, 4.0f);

	if (newAssoc) {
		newAssoc->flags |= ASSOC_FADEOUTWHENDONE;
		newAssoc->flags |= ASSOC_DELETEFADEDOUT;
		if (newAssoc->animId == ANIM_STD_PARTIAL_FUCKU)
			newAssoc->SetDeleteCallback(FinishFuckUCB, ped);
	}
}

static bool
IsPlayerAnnoyedEnough(CPed *ped, bool lookingToCop)
{
	return ped->IsPlayer() && (ped->m_pedStats->m_temper >= 52 || lookingToCop);
}

static void
ShowFingers(CPed *ped)
{
	bool lookingToCop = false;
	if (IsLookingAtCop(ped)) {

		lookingToCop = true;
	}

	if (IsPlayerAnnoyedEnough(ped, lookingToCop)) {
		ped->AddWeaponModel(MI_FINGERS);
		((CPlayerPed*)ped)->AnnoyPlayerPed(true);

	} else if ((CGeneral::GetRandomNumber() & 3) == 0) {
		ped->AddWeaponModel(MI_FINGERS);
	}
}

static void
ShowMiddleFinger(CPed *ped)
{
	if (!ped->bShakeFist && ped->GetWeapon()->m_eWeaponType == WEAPONTYPE_UNARMED) {

		CAnimBlendAssociation *fuckUAssoc = RpAnimBlendClumpGetAssociation(ped->GetClump(), ANIM_STD_PARTIAL_FUCKU);
		if (fuckUAssoc) {

			float animTime = fuckUAssoc->currentTime;
			if (animTime > 4.0f / 30.0f && animTime - fuckUAssoc->timeStep > 4.0f / 30.0f) {

				ShowFingers(ped);
			}
		}
	}
}

static void
CheckHandForGesture(CPed *ped, bool &notRocketLauncher)
{
	bool notTwoHanded = false;

	if (!ped->GetWeapon()->IsType2Handed())
		notTwoHanded = true;

	if (notTwoHanded && ped->GetWeapon()->m_eWeaponType != WEAPONTYPE_ROCKETLAUNCHER)
		notRocketLauncher = true;
}

static void
MakeAngryGesture(CPed *ped)
{
	bool notRocketLauncher = false;
	AnimationId animToPlay = ANIM_STD_NUM;

	CheckHandForGesture(ped, notRocketLauncher);

	if (ped->IsPlayer() && notRocketLauncher) {

		ChoosePlayerGesture(ped, animToPlay);
	} else if (notRocketLauncher && (CGeneral::GetRandomNumber() & 1)) {
		animToPlay = ANIM_STD_PARTIAL_FUCKU;
	}

	if (animToPlay != ANIM_STD_NUM) {
		PlayAngryGesture(ped, animToPlay);
	}
}

static CVector
GetPositionOfLookTarget(CPed *ped)
{
	CVector lookPos;
	if (ped->m_pLookTarget->IsPed()) {
		((CPed*)ped->m_pLookTarget)->m_pedIK.GetComponentPosition(lookPos, PED_MID);
	} else {
		lookPos = ped->m_pLookTarget->GetPosition();
	}
	return lookPos;
}

static void
UpdateLookFlags(CPed *ped)
{
	if (ped->m_lookTimer && CTimer::GetTimeInMilliseconds() > ped->m_lookTimer) {
		ped->ClearLookFlag();
	} else if (ped->m_nPedState == PED_DRIVING) {
		ped->m_pedIK.m_flags |= CPedIK::LOOKAROUND_HEAD_ONLY;
	}
}

void
CPed::MoveHeadToLook(void)
{
	CVector lookPos;

	UpdateLookFlags(this);

	if (!m_pLookTarget) {
		LookInDirection(this);
		return;
	}

	ShowMiddleFinger(this);

	lookPos = GetPositionOfLookTarget(this);

	if (!m_pedIK.LookAtPosition(lookPos)) {
		if (!bKeepTryingToLook) {
			ClearLookFlag();
		}
		return;
	}

	if (!CanMakeGesture(this))
		return;

	if (m_lookTimer - CTimer::GetTimeInMilliseconds() >= 1000)
		return;

	MakeAngryGesture(this);
	bShakeFist = false;
}

void
CPed::RestoreHeadPosition(void)
{
	if (m_pedIK.RestoreLookAt()) {
		bIsRestoringLook = false;
	}
}
