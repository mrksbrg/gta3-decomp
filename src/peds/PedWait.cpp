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

static bool
IsMovingOnFoot(CPed *ped)
{
	return ped->m_nMoveState == PEDMOVE_WALK || ped->m_nMoveState == PEDMOVE_RUN || ped->m_nMoveState == PEDMOVE_SPRINT;
}

static void
SetNormalAnimSpeed(CPed *ped, CAnimBlendAssociation *animAssoc)
{
	if (ped->CharCreatedBy == MISSION_CHAR)
		animAssoc->speed = 1.0f;
	else
		animAssoc->speed = 1.2f - ped->m_randomSeed * 0.4f / MYRAND_MAX;
}

static void
SetSpeedOfMoveAnim(CPed *ped, CAnimBlendAssociation *animAssoc)
{
	if (ped->m_leader) {
		CAnimBlendAssociation *walkAssoc = RpAnimBlendClumpGetAssociation(ped->m_leader->GetClump(), ANIM_STD_WALK);
		if (!walkAssoc)
			walkAssoc = RpAnimBlendClumpGetAssociation(ped->m_leader->GetClump(), ANIM_STD_RUN);

		if (!walkAssoc)
			walkAssoc = RpAnimBlendClumpGetAssociation(ped->m_leader->GetClump(), ANIM_STD_RUNFAST);

		if (walkAssoc) {
			animAssoc->speed = walkAssoc->speed;
		} else {
			SetNormalAnimSpeed(ped, animAssoc);
		}
	} else {
		SetNormalAnimSpeed(ped, animAssoc);
	}
}

static void
FadePartialAnims(CPed *ped)
{
	for (CAnimBlendAssociation *assoc = RpAnimBlendClumpGetFirstAssociation(ped->GetClump(), ASSOC_PARTIAL);
		assoc; assoc = RpAnimBlendGetNextAssociation(assoc, ASSOC_PARTIAL)) {

		if (!(assoc->flags & ASSOC_FADEOUTWHENDONE)) {
			assoc->blendDelta = -2.0f;
			assoc->flags |= ASSOC_DELETEFADEDOUT;
		}
	}

	ped->ClearAimFlag();
	ped->ClearLookFlag();
}

static void
BlendToIdle(CPed *ped, CAnimBlendAssociation *&animAssoc, AssocGroupId animGroupToUse, float delta)
{
	CAnimBlendAssociation *idleAssoc = RpAnimBlendClumpGetAssociation(ped->GetClump(), ANIM_STD_IDLE);
	if (!idleAssoc || idleAssoc->blendDelta <= 0.0f) {
		animAssoc->flags |= ASSOC_DELETEFADEDOUT;
		animAssoc = CAnimManager::BlendAnimation(ped->GetClump(), animGroupToUse, ANIM_STD_IDLE, delta);
	}
}

static bool
KeepsTiredAnim(CPed *ped, CAnimBlendAssociation *&animAssoc, AssocGroupId animGroupToUse)
{
	animAssoc = RpAnimBlendClumpGetAssociation(ped->GetClump(), ANIM_STD_IDLE_TIRED);
	if (animAssoc)
		if (ped->m_nWaitState == WAITSTATE_STUCK || ped->m_nWaitState == WAITSTATE_FINISH_FLEE)
			return true;

	if (animAssoc) {
		BlendToIdle(ped, animAssoc, animGroupToUse, 4.0f);
	}
	return false;
}

static AssocGroupId
GetGroupOfMoveAnim(CPed *ped)
{
	AssocGroupId animGroupToUse;
	if (ped->m_leader && ped->m_leader->IsPlayer())
		animGroupToUse = ASSOCGRP_PLAYER;
	else
		animGroupToUse = ped->m_animGroup;
	return animGroupToUse;
}

static void
StartMoveAnim(CPed *ped, CAnimBlendAssociation *&animAssoc, AssocGroupId animGroupToUse)
{
	switch (ped->m_nMoveState) {
		case PEDMOVE_STILL:
			animAssoc = CAnimManager::BlendAnimation(ped->GetClump(), animGroupToUse, ANIM_STD_IDLE, 4.0f);
			break;
		case PEDMOVE_WALK:
			animAssoc = CAnimManager::BlendAnimation(ped->GetClump(), animGroupToUse, ANIM_STD_WALK, 1.0f);
			break;
		case PEDMOVE_RUN:
			if (ped->m_nPedState == PED_FLEE_ENTITY) {
				animAssoc = CAnimManager::BlendAnimation(ped->GetClump(), animGroupToUse, ANIM_STD_RUN, 3.0f);
			} else {
				animAssoc = CAnimManager::BlendAnimation(ped->GetClump(), animGroupToUse, ANIM_STD_RUN, 1.0f);
			}
			break;
		case PEDMOVE_SPRINT:
			animAssoc = CAnimManager::BlendAnimation(ped->GetClump(), animGroupToUse, ANIM_STD_RUNFAST, 1.0f);
			break;
		default:
			break;
	}
}

static bool
IsInFight(CPed *ped, CAnimBlendAssociation *fightIdleAssoc)
{
	return fightIdleAssoc && ped->m_nPedState == PED_FIGHT;
}

static bool
KeepsFightAnim(CPed *ped, CAnimBlendAssociation *&animAssoc, AssocGroupId animGroupToUse)
{
	if (!animAssoc) {
		CAnimBlendAssociation *fightIdleAssoc = RpAnimBlendClumpGetAssociation(ped->GetClump(), ANIM_STD_FIGHT_IDLE);
		animAssoc = fightIdleAssoc;
		if (IsInFight(ped, fightIdleAssoc))
			return true;

		if (fightIdleAssoc) {
			BlendToIdle(ped, animAssoc, animGroupToUse, 8.0f);
		}
	}
	return false;
}

static void
ChangeMoveAnim(CPed *ped, CAnimBlendAssociation *&animAssoc, AssocGroupId animGroupToUse)
{
	ped->m_nStoredMoveState = ped->m_nMoveState;
	if (IsMovingOnFoot(ped)) {
		FadePartialAnims(ped);
	}

	StartMoveAnim(ped, animAssoc, animGroupToUse);

	if (animAssoc) {
		SetSpeedOfMoveAnim(ped, animAssoc);
	}
}

void
CPed::SetMoveAnim(void)
{
	if (m_nStoredMoveState == m_nMoveState || !IsPedInControl())
		return;

	if (m_nMoveState == PEDMOVE_NONE) {
		m_nStoredMoveState = PEDMOVE_NONE;
		return;
	}

	AssocGroupId animGroupToUse = GetGroupOfMoveAnim(this);

	CAnimBlendAssociation *animAssoc = RpAnimBlendClumpGetFirstAssociation(GetClump(), ASSOC_BLOCK);
	if (KeepsFightAnim(this, animAssoc, animGroupToUse))
		return;
	if (!animAssoc) {
		if (KeepsTiredAnim(this, animAssoc, animGroupToUse))
			return;
	}
	if (!animAssoc) {
		ChangeMoveAnim(this, animAssoc, animGroupToUse);
	}
}

void
CPed::StopNonPartialAnims(void)
{
	CAnimBlendAssociation *assoc;

	for (assoc = RpAnimBlendClumpGetFirstAssociation(GetClump()); assoc; assoc = RpAnimBlendGetNextAssociation(assoc)) {
		if (!assoc->IsPartial())
			assoc->flags &= ~ASSOC_RUNNING;
	}
}

void
CPed::RestartNonPartialAnims(void)
{
	CAnimBlendAssociation *assoc;

	for (assoc = RpAnimBlendClumpGetFirstAssociation(GetClump()); assoc; assoc = RpAnimBlendGetNextAssociation(assoc)) {
		if (!assoc->IsPartial())
			assoc->SetRun();
	}
}

static bool
IsBetweenPathNodesAcrossRoad(CPed *ped)
{
	return ped->m_pNextPathNode && ped->m_pLastPathNode &&
		ped->m_pNextPathNode != ped->m_pLastPathNode && ThePaths.TestCrossesRoad(ped->m_pNextPathNode, ped->m_pLastPathNode);
}

static bool
AreInDifferentGangs(CPed *ped, CPed *stranger)
{
	return (ped->IsGangMember() || stranger->IsGangMember()) && ped->m_nPedType != stranger->m_nPedType;
}

bool
CPed::WillChat(CPed *stranger)
{
	if (IsBetweenPathNodesAcrossRoad(this))
		return false;
	if (m_nSurfaceTouched == SURFACE_TARMAC)
		return false;
	if (stranger == this)
		return false;
	if (m_nPedType == stranger->m_nPedType)
		return true;
	if (m_nPedType == PEDTYPE_CRIMINAL)
		return false;
	if (AreInDifferentGangs(this, stranger))
		return false;
	return true;
}

void
CPed::PedGetupCB(CAnimBlendAssociation* animAssoc, void* arg)
{
	CPed* ped = (CPed*)arg;

	if (ped->m_nPedState == PED_GETUP)
		RpAnimBlendClumpSetBlendDeltas(ped->GetClump(), ASSOC_PARTIAL, -1000.0f);

	ped->bFallenDown = false;
	animAssoc->blendDelta = -1000.0f;
	if (ped->m_nPedState == PED_GETUP)
		ped->RestorePreviousState();

	if (ped->m_nPedState != PED_FLEE_POS && ped->m_nPedState != PED_FLEE_ENTITY)
		ped->SetMoveState(PEDMOVE_STILL);
	else
		ped->SetMoveState(PEDMOVE_RUN);

	ped->SetMoveAnim();
	ped->bGetUpAnimStarted = false;
}

void
CPed::PedLandCB(CAnimBlendAssociation* animAssoc, void* arg)
{
	CPed* ped = (CPed*)arg;

	animAssoc->blendDelta = -1000.0f;
	ped->bIsLanding = false;

	if (ped->m_nPedState == PED_JUMP)
		ped->RestorePreviousState();
}

void
CPed::PedStaggerCB(CAnimBlendAssociation* animAssoc, void* arg)
{
	/*
	CPed *ped = (CPed*)arg;

	if (ped->m_nPedState == PED_STAGGER)
		// nothing
	*/
}

static void
EndEvading(CPed *ped)
{
	if (ped->m_nPedState == PED_DIVE_AWAY || ped->m_nPedState == PED_STEP_AWAY)
		ped->RestorePreviousState();
}

static void
EndDive(CPed *ped, CAnimBlendAssociation *animAssoc)
{
	ped->bUpdateAnimHeading = true;
	ped->ClearLookFlag();
	if (ped->m_nPedState == PED_DIVE_AWAY)
	{
		ped->m_getUpTimer = CTimer::GetTimeInMilliseconds() + 1;
		ped->SetPedState(PED_FALL);
	}
	animAssoc->flags &= ~ASSOC_FADEOUTWHENDONE;
	animAssoc->flags |= ASSOC_DELETEFADEDOUT;
}

void
CPed::PedEvadeCB(CAnimBlendAssociation* animAssoc, void* arg)
{
	CPed* ped = (CPed*)arg;

	if (!animAssoc) {
		ped->ClearLookFlag();
		EndEvading(ped);
	
	} else if (animAssoc->animId == ANIM_STD_EVADE_DIVE) {
		EndDive(ped, animAssoc);

	} else if (animAssoc->flags & ASSOC_FADEOUTWHENDONE) {
		ped->ClearLookFlag();
		EndEvading(ped);

	} else if (ped->m_nPedState != PED_ARRESTED) {
		animAssoc->flags |= ASSOC_DELETEFADEDOUT;
		if (animAssoc->blendDelta >= 0.0f)
			animAssoc->blendDelta = -4.0f;

		ped->ClearLookFlag();
		EndEvading(ped);
	}
}

void
CPed::SetChat(CEntity *chatWith, uint32 time)
{
	if(m_nPedState != PED_CHAT)
		SetStoredState();

	SetPedState(PED_CHAT);
	SetMoveState(PEDMOVE_STILL);
#if defined VC_PED_PORTS || defined FIX_BUGS
	m_lookTimer = 0;
#endif
	SetLookFlag(chatWith, true);
	m_chatTimer = CTimer::GetTimeInMilliseconds() + time;
	m_lookTimer = CTimer::GetTimeInMilliseconds() + 3000;
}

void
CPed::ClearChat(void)
{
	CAnimBlendAssociation *animAssoc = RpAnimBlendClumpGetAssociation(GetClump(), ANIM_STD_CHAT);
	if (animAssoc) {
		animAssoc->blendDelta = -8.0f;
		animAssoc->flags |= ASSOC_DELETEFADEDOUT;
	}
	bIsTalking = false;
	ClearLookFlag();
	RestorePreviousState();
}

void
CPed::FinishedWaitCB(CAnimBlendAssociation *animAssoc, void *arg)
{
	CPed *ped = (CPed*)arg;

	ped->m_nWaitTimer = 0;
	ped->RestoreHeadingRate();
	ped->Wait();
}

void
CPed::RestoreHeadingRate(void)
{
	m_headingRate = m_pedStats->m_headingChangeRate;
}

void
CPed::RestoreHeadingRateCB(CAnimBlendAssociation *assoc, void *arg)
{
	((CPed*)arg)->m_headingRate = ((CPed*)arg)->m_pedStats->m_headingChangeRate;
}
