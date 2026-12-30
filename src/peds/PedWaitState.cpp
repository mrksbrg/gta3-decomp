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
StopTalkingSometimes(CPed *ped)
{
	if (CGeneral::GetRandomNumber() < 512) {
		CAnimBlendAssociation *chatAssoc = RpAnimBlendClumpGetAssociation(ped->GetClump(), ANIM_STD_CHAT);
		if (chatAssoc) {
			chatAssoc->blendDelta = -4.0f;
			chatAssoc->flags |= ASSOC_DELETEFADEDOUT;
		}
		ped->bIsTalking = false;
	} else
		ped->Say(SOUND_PED_CHAT);
}

static void
TalkToPartner(CPed *ped)
{
	if (ped->bIsTalking) {
		StopTalkingSometimes(ped);

	} else {

		if (CGeneral::GetRandomNumber() < 20 && !RpAnimBlendClumpGetFirstAssociation(ped->GetClump(), ASSOC_IDLE)) {
			CAnimManager::BlendAnimation(ped->GetClump(), ASSOCGRP_STD, ANIM_STD_XPRESS_SCRATCH, 4.0f);
		}
		if (!ped->bIsTalking && !RpAnimBlendClumpGetFirstAssociation(ped->GetClump(), ASSOC_IDLE)) {
			CAnimBlendAssociation *chatAssoc = CAnimManager::BlendAnimation(ped->GetClump(), ASSOCGRP_STD, ANIM_STD_CHAT, 4.0f);
			float chatTime = CGeneral::GetRandomNumberInRange(0.0f, 3.0f);
			chatAssoc->SetCurrentTime(chatTime);

			ped->bIsTalking = true;
			ped->Say(SOUND_PED_CHAT);
		}
	}
}

static void
ReactToFightOfPartner(CPed *ped, CPed *partner)
{
	if (partner->m_pedInObjective) {
		if (partner->m_objective == OBJECTIVE_KILL_CHAR_ON_FOOT ||
			partner->m_objective == OBJECTIVE_FLEE_CHAR_ON_FOOT_TILL_SAFE)
			ped->ReactToAttack(partner->m_pedInObjective);
	}
}

void
CPed::Chat(void)
{
	// We're already looking to our partner
	if (bIsLooking && TurnBody())
		ClearLookFlag();

	if (!m_pLookTarget || !m_pLookTarget->IsPed()) {
		ClearChat();
		return;
	}

	CPed *partner = (CPed*) m_pLookTarget;

	if (partner->m_nPedState != PED_CHAT) {
		ClearChat();
		ReactToFightOfPartner(this, partner);
		return;
	}
	TalkToPartner(this);
	if (m_chatTimer && CTimer::GetTimeInMilliseconds() > m_chatTimer) {
		ClearChat();
		m_chatTimer = CTimer::GetTimeInMilliseconds() + 30000;
	}
}

static bool
IsRandomPassengerSeekingCar(CPed *ped)
{
	return ped->m_objective == OBJECTIVE_ENTER_CAR_AS_PASSENGER && ped->CharCreatedBy == RANDOM_CHAR && ped->m_nPedState == PED_SEEK_CAR;
}

static void
GiveUpCarToSeek(CPed *ped)
{
	if (IsRandomPassengerSeekingCar(ped)) {
		ped->ClearObjective();
		ped->RestorePreviousState();
		ped->m_carJackTimer = CTimer::GetTimeInMilliseconds() + 30000;
	}
}

static void
SetWaitTimer(CPed *ped, void *time)
{
	if (time)
		ped->m_nWaitTimer = CTimer::GetTimeInMilliseconds() + *(int*)time;
	else
		ped->m_nWaitTimer = CTimer::GetTimeInMilliseconds() + 3000;
}

static void
StandStillWithAnim(CPed *ped, uint32 waitTime, AnimationId animId)
{
	ped->SetMoveState(PEDMOVE_STILL);
	ped->SetMoveAnim();
	ped->m_headingRate = 0.0f;
	ped->m_nWaitTimer = CTimer::GetTimeInMilliseconds() + waitTime;
	CAnimBlendAssociation *animAssoc = CAnimManager::BlendAnimation(ped->GetClump(), ASSOCGRP_STD, animId, 4.0f);
#ifdef FIX_BUGS
	animAssoc->SetFinishCallback(CPed::RestoreHeadingRateCB, ped);
#endif
}

static void
StartLookingAtRoad(CPed *ped, void *time)
{
	CAnimManager::BlendAnimation(ped->GetClump(), ASSOCGRP_STD, ANIM_STD_ROADCROSS, 8.0f);

	if (time)
		ped->m_nWaitTimer = CTimer::GetTimeInMilliseconds() + *(int*)time;
	else
		ped->m_nWaitTimer = CTimer::GetTimeInMilliseconds() + CGeneral::GetRandomNumberInRange(2000,5000);
}

static void
StartWaitingAtWall(CPed *ped)
{
	ped->m_headingRate = 2.0f;
	ped->m_nWaitTimer = CTimer::GetTimeInMilliseconds() + 5000;
	CAnimBlendAssociation *animAssoc = CAnimManager::BlendAnimation(ped->GetClump(), ASSOCGRP_STD, ANIM_STD_HIT_WALL, 16.0f);
	animAssoc->flags |= ASSOC_DELETEFADEDOUT;
	animAssoc->flags |= ASSOC_FADEOUTWHENDONE;
	animAssoc->SetDeleteCallback(CPed::FinishedWaitCB, ped);

	GiveUpCarToSeek(ped);
}

static void
StartToTurnAround(CPed *ped)
{
	ped->m_headingRate = 0.0f;
	ped->m_nWaitTimer = CTimer::GetTimeInMilliseconds() + 5000;
	CAnimBlendAssociation *animAssoc = CAnimManager::BlendAnimation(ped->GetClump(), ASSOCGRP_STD, ANIM_STD_TURN180, 4.0f);
	animAssoc->SetFinishCallback(CPed::FinishedWaitCB, ped);
	animAssoc->SetDeleteCallback(CPed::RestoreHeadingRateCB, ped);
}

static void
StartThreatenedAnim(CPed *ped, AnimationId waitAnim, void *time)
{
	ped->m_headingRate = 0.0f;
	SetWaitTimer(ped, time);

	CAnimBlendAssociation *animAssoc = CAnimManager::BlendAnimation(ped->GetClump(), ASSOCGRP_STD, waitAnim, 4.0f);
	animAssoc->SetDeleteCallback(CPed::FinishedWaitCB, ped);
}

static void
StartWaitAnim(CPed *ped, AnimationId waitAnim, void *time)
{
	SetWaitTimer(ped, time);

	CAnimBlendAssociation *animAssoc = CAnimManager::BlendAnimation(ped->GetClump(), ASSOCGRP_STD, waitAnim, 4.0f);
	animAssoc->flags &= ~ASSOC_FADEOUTWHENDONE;
	animAssoc->flags |= ASSOC_DELETEFADEDOUT;
	animAssoc->SetDeleteCallback(CPed::FinishedWaitCB, ped);
}

static void
StartSurprise(CPed *ped)
{
	ped->m_headingRate = 0.0f;
	ped->m_nWaitTimer = CTimer::GetTimeInMilliseconds() + 2000;
	CAnimBlendAssociation *animAssoc = CAnimManager::BlendAnimation(ped->GetClump(), ASSOCGRP_STD, ANIM_STD_HIT_WALL, 4.0f);
	animAssoc->SetFinishCallback(CPed::FinishedWaitCB, ped);
}

static void
StartDoublingBack(CPed *ped)
{
	ped->m_headingRate = 0.0f;
	ped->m_nWaitTimer = CTimer::GetTimeInMilliseconds() + 3500;
	CAnimBlendAssociation *animAssoc = CAnimManager::BlendAnimation(ped->GetClump(), ASSOCGRP_STD, ANIM_STD_IDLE_HBHB, 4.0f);
#ifdef FIX_BUGS
	animAssoc->SetFinishCallback(CPed::RestoreHeadingRateCB, ped);
#endif
}

static void
StartWaitingForLights(CPed *ped)
{
	ped->m_nWaitTimer = CTimer::GetTimeInMilliseconds() + 500;
	ped->SetMoveState(PEDMOVE_STILL);
}

static void
StartWaitingToCross(CPed *ped)
{
	ped->m_nWaitTimer = CTimer::GetTimeInMilliseconds() + 1000;
	CAnimManager::BlendAnimation(ped->GetClump(), ASSOCGRP_STD, ANIM_STD_IDLE_HBHB, 4.0f);
}

static void
StartBeingStuck(CPed *ped)
{
	StandStillWithAnim(ped, 5000, ANIM_STD_IDLE_TIRED);

	GiveUpCarToSeek(ped);
}

static void
EndWaitState(CPed *ped)
{
	ped->m_nWaitState = WAITSTATE_FALSE;
	ped->RestoreHeadingRate();
}

static void
TakeAnimIfNone(AnimationId &anim, AnimationId otherwise)
{
	if (anim == ANIM_STD_NUM)
		anim = otherwise;
}

static bool
StartWaitingWithAnim(CPed *ped, eWaitState state, AnimationId &waitAnim, void *time)
{
	switch (state) {
		case WAITSTATE_PLAYANIM_COWER:
			waitAnim = ANIM_STD_HANDSCOWER;
		case WAITSTATE_PLAYANIM_HANDSUP:
			TakeAnimIfNone(waitAnim, ANIM_STD_HANDSUP);
		case WAITSTATE_PLAYANIM_HANDSCOWER:
			TakeAnimIfNone(waitAnim, ANIM_STD_HANDSCOWER);
			StartThreatenedAnim(ped, waitAnim, time);
			break;
		case WAITSTATE_PLAYANIM_DUCK:
			waitAnim = ANIM_STD_DUCK_DOWN;
		case WAITSTATE_PLAYANIM_TAXI:
			TakeAnimIfNone(waitAnim, ANIM_STD_HAILTAXI);
		case WAITSTATE_PLAYANIM_CHAT:
			TakeAnimIfNone(waitAnim, ANIM_STD_CHAT);
			StartWaitAnim(ped, waitAnim, time);
			break;
		default:
			EndWaitState(ped);
			return false;
	}
	return true;
}

static bool
StartWaitingStill(CPed *ped, eWaitState state, AnimationId &waitAnim, void *time)
{
	switch (state) {
		case WAITSTATE_LOOK_ABOUT:
			StandStillWithAnim(ped, 5000, ANIM_STD_IDLE_HBHB);

			break;
		case WAITSTATE_FINISH_FLEE:
			StandStillWithAnim(ped, 2500, ANIM_STD_IDLE_TIRED);
			break;
		default:
			return StartWaitingWithAnim(ped, state, waitAnim, time);
	}
	return true;
}

static bool
StartWaitingInPlace(CPed *ped, eWaitState state, AnimationId &waitAnim, void *time)
{
	switch (state) {
		case WAITSTATE_CROSS_ROAD_LOOK:
			StartLookingAtRoad(ped, time);

			break;
		case WAITSTATE_DOUBLEBACK:
			StartDoublingBack(ped);
			break;
		case WAITSTATE_HITWALL:
			StartWaitingAtWall(ped);
			break;
		case WAITSTATE_TURN180:
			StartToTurnAround(ped);
			break;
		case WAITSTATE_SURPRISE:
			StartSurprise(ped);
			break;
		case WAITSTATE_STUCK:
			StartBeingStuck(ped);
			break;
		default:
			return StartWaitingStill(ped, state, waitAnim, time);
	}
	return true;
}

static bool
StartWaiting(CPed *ped, eWaitState state, AnimationId &waitAnim, void *time)
{
	switch (state) {
		case WAITSTATE_TRAFFIC_LIGHTS:
			StartWaitingForLights(ped);
			break;
		case WAITSTATE_CROSS_ROAD:
			StartWaitingToCross(ped);
			break;
		case WAITSTATE_LOOK_PED:
		case WAITSTATE_LOOK_SHOP:
		case WAITSTATE_LOOK_ACCIDENT:
		case WAITSTATE_FACEOFF_GANG:
			break;
		default:
			return StartWaitingInPlace(ped, state, waitAnim, time);
	}
	return true;
}

void
CPed::SetWaitState(eWaitState state, void *time)
{
	AnimationId waitAnim = ANIM_STD_NUM;
	if (!IsPedInControl())
		return;

	if (state != m_nWaitState)
		FinishedWaitCB(nil, this);

	if (!StartWaiting(this, state, waitAnim, time))
		return;
	m_nWaitState = state;
}

static void
FleeFromLookTarget(CPed *ped)
{
	ped->SetObjective(OBJECTIVE_FLEE_CHAR_ON_FOOT_TILL_SAFE, ped->m_pLookTarget);
	if (ped->m_nPedState == PED_FLEE_ENTITY || ped->m_nPedState == PED_FLEE_POS) {
		ped->bUsePedNodeSeek = true;
		ped->m_pNextPathNode = nil;
	}
}

static void
BeAfraidOfLookTarget(CPed *ped)
{
#ifdef VC_PED_PORTS
	if(ped->m_pedStats->m_flags & STAT_GUN_PANIC) {
#endif
	FleeFromLookTarget(ped);
	if (ped->m_nMoveState != PEDMOVE_RUN)
		ped->SetMoveState(PEDMOVE_WALK);

	if (ped->m_nPedType != PEDTYPE_COP) {
		ped->ProcessObjective();
		ped->SetMoveState(PEDMOVE_WALK);
	}
#ifdef VC_PED_PORTS
	} else {
		ped->SetObjective(OBJECTIVE_NONE);
		ped->SetWanderPath(CGeneral::GetRandomNumberInRange(0.0f, 8.0f));
	}
#endif
}

static void
ReactToLookTarget(CPed *ped, CPed *pedWeLook)
{
	if (ped->m_nPedState == PED_FLEE_ENTITY || ped->m_nPedState == PED_ATTACK)
		return;

	if (ped->m_pedStats->m_fear <= 100 - pedWeLook->m_pedStats->m_temper) {

		if (ped->GetWeapon()->IsTypeMelee()) {
			BeAfraidOfLookTarget(ped);
		} else {
			ped->SetObjective(OBJECTIVE_KILL_CHAR_ON_FOOT, ped->m_pLookTarget);
			ped->SetObjectiveTimer(20000);
		}
	} else {
		FleeFromLookTarget(ped);
		ped->SetMoveState(PEDMOVE_RUN);
		ped->Say(SOUND_PED_FLEE_RUN);
	}
}

static AnimationId
GetRandomStuckAnim(void)
{
	AnimationId animToPlay;

	switch (CGeneral::GetRandomNumber() & 3) {
		case 0:
			animToPlay = ANIM_STD_ROADCROSS;
			break;
		case 1:
			animToPlay = ANIM_STD_IDLE_TIRED;
			break;
		case 2:
			animToPlay = ANIM_STD_XPRESS_SCRATCH;
			break;
		case 3:
			animToPlay = ANIM_STD_TURN180;
			break;
		default:
			break;
	}
	return animToPlay;
}

static bool
IsStillThreatened(CPed *ped)
{
	return (!ped->m_pLookTarget || !ped->m_pLookTarget->IsPed() || ((CPed*)ped->m_pLookTarget)->m_pPointGunAt)
		&& ped->m_nPedState != PED_FLEE_ENTITY
		&& ped->m_nPedState != PED_ATTACK
		&& CTimer::GetTimeInMilliseconds() <= ped->m_nWaitTimer;
}

static void
WaitForTrafficLights(CPed *ped)
{
	if (CTimer::GetTimeInMilliseconds() > ped->m_nWaitTimer) {
		if (CTrafficLights::LightForPeds() == PED_LIGHTS_WALK) {
			ped->m_nWaitState = WAITSTATE_FALSE;
			ped->SetMoveState(PEDMOVE_WALK);
		}
	}
}

static void
WaitToGoBack(CPed *ped)
{
	if (CTimer::GetTimeInMilliseconds() <= ped->m_nWaitTimer) {
		uint32 timeLeft = ped->m_nWaitTimer - CTimer::GetTimeInMilliseconds();
		if (timeLeft < 2500 && timeLeft > 2000) {
			ped->m_nWaitTimer -= 500;
			CAnimManager::BlendAnimation(ped->GetClump(), ASSOCGRP_STD, ANIM_STD_XPRESS_SCRATCH, 4.0f);
		}
	} else {
		ped->m_nWaitState = WAITSTATE_FALSE;
		ped->SetMoveState(PEDMOVE_WALK);
	}
}

static void
WaitAtWall(CPed *ped)
{
	if (CTimer::GetTimeInMilliseconds() <= ped->m_nWaitTimer) {
		if (ped->m_collidingThingTimer > CTimer::GetTimeInMilliseconds()) {
			ped->m_collidingThingTimer = CTimer::GetTimeInMilliseconds() + 2500;
		}
	} else {
		ped->m_nWaitState = WAITSTATE_FALSE;
	}
}

static void
WaitToTurnAround(CPed *ped)
{
	if (CTimer::GetTimeInMilliseconds() > ped->m_nWaitTimer) {
		ped->m_nWaitState = WAITSTATE_FALSE;
		ped->SetMoveState(PEDMOVE_WALK);
		ped->m_fRotationCur = ped->m_fRotationCur + PI;
		if (ped->m_nPedState == PED_INVESTIGATE)
			ped->ClearInvestigateEvent();
	}

	if (ped->m_collidingThingTimer > CTimer::GetTimeInMilliseconds()) {
		ped->m_collidingThingTimer = CTimer::GetTimeInMilliseconds() + 2500;
	}
}

static void
WaitInSurprise(CPed *ped)
{
	if (CTimer::GetTimeInMilliseconds() > ped->m_nWaitTimer) {
		if (RpAnimBlendClumpGetAssociation(ped->GetClump(), ANIM_STD_HIT_WALL)) {
			CAnimBlendAssociation *animAssoc = CAnimManager::BlendAnimation(ped->GetClump(), ASSOCGRP_STD, ANIM_STD_XPRESS_SCRATCH, 4.0f);
			animAssoc->SetFinishCallback(CPed::FinishedWaitCB, ped);
			ped->m_nWaitTimer = CTimer::GetTimeInMilliseconds() + 5000;
		} else {
			ped->m_nWaitState = WAITSTATE_FALSE;
		}
	}
}

static void
WaitAfterFleeing(CPed *ped)
{
	CAnimBlendAssociation *animAssoc = RpAnimBlendClumpGetAssociation(ped->GetClump(), ANIM_STD_IDLE_TIRED);
	if (animAssoc) {
		if (CTimer::GetTimeInMilliseconds() > ped->m_nWaitTimer) {
			animAssoc->flags |= ASSOC_DELETEFADEDOUT;
			CAnimManager::BlendAnimation(ped->GetClump(), ped->m_animGroup, ANIM_STD_IDLE, 4.0f);
			int timer = 2000;
			ped->m_nWaitState = WAITSTATE_FALSE;
			ped->SetWaitState(WAITSTATE_CROSS_ROAD_LOOK, &timer);
		}
	} else {
		ped->m_nWaitState = WAITSTATE_FALSE;
	}
}

static void
WaitToCrossRoad(CPed *ped)
{
	if (CTimer::GetTimeInMilliseconds() > ped->m_nWaitTimer) {
		if (CGeneral::GetRandomNumber() & 1 || !ped->m_nWaitTimer)
			ped->m_nWaitState = WAITSTATE_FALSE;
		else
			ped->SetWaitState(WAITSTATE_CROSS_ROAD_LOOK, nil);

		CAnimBlendAssociation *animAssoc = RpAnimBlendClumpGetAssociation(ped->GetClump(), ANIM_STD_IDLE_HBHB);
		if (animAssoc) {
			animAssoc->blendDelta = -8.0f;
			animAssoc->flags |= ASSOC_DELETEFADEDOUT;
		}
	}
}

static void
LookUntilTimeIsUp(CPed *ped, AnimationId animId)
{
	if (CTimer::GetTimeInMilliseconds() > ped->m_nWaitTimer) {
		ped->m_nWaitState = WAITSTATE_FALSE;
		CAnimBlendAssociation *animAssoc = RpAnimBlendClumpGetAssociation(ped->GetClump(), animId);
		if (animAssoc) {
			animAssoc->blendDelta = -8.0f;
			animAssoc->flags |= ASSOC_DELETEFADEDOUT;
		}
	}
}

static void
EndWaitWithAnim(CPed *ped, AnimationId mustHaveAnim)
{
	CAnimBlendAssociation *animAssoc = RpAnimBlendClumpGetAssociation(ped->GetClump(), mustHaveAnim);
	if (animAssoc) {
		animAssoc->blendDelta = -4.0f;
		animAssoc->flags |= ASSOC_DELETEFADEDOUT;
	}
	ped->m_nWaitState = WAITSTATE_FALSE;
}

static void
EndBeingThreatened(CPed *ped, CPed *pedWeLook, AnimationId mustHaveAnim)
{
	ped->m_nWaitState = WAITSTATE_FALSE;
	ped->m_nWaitTimer = 0;
	if (ped->m_pLookTarget && ped->m_pLookTarget->IsPed()) {

		ReactToLookTarget(ped, pedWeLook);
	}
	CAnimBlendAssociation *animAssoc = RpAnimBlendClumpGetAssociation(ped->GetClump(), mustHaveAnim);
	if (animAssoc) {
		animAssoc->blendDelta = -4.0f;
		animAssoc->flags |= ASSOC_DELETEFADEDOUT;
	}
}

static void
WaitWhileThreatened(CPed *ped, AnimationId mustHaveAnim)
{
	CAnimBlendAssociation *animAssoc;
	CPed *pedWeLook;

	animAssoc = RpAnimBlendClumpGetAssociation(ped->GetClump(), mustHaveAnim);
	pedWeLook = (CPed*) ped->m_pLookTarget;

	if (IsStillThreatened(ped)
		&& animAssoc) {

		ped->TurnBody();
	} else {
		EndBeingThreatened(ped, pedWeLook, mustHaveAnim);
	}
}

#ifdef VC_PED_PORTS
static void
LookAtTaxi(CPed *ped)
{
	if (ped->m_pedInObjective) {
		if (ped->m_objective == OBJECTIVE_GOTO_CHAR_ON_FOOT || ped->m_objective == OBJECTIVE_KILL_CHAR_ON_FOOT) {
			
			// VC also calls CleanUpOldReference here for old LookTarget.
			ped->m_pLookTarget = ped->m_pedInObjective;
			ped->m_pLookTarget->RegisterReference((CEntity **) &ped->m_pLookTarget);
			ped->TurnBody();
		}
	}
}
#endif

static void
PlayRandomStuckAnim(CPed *ped)
{
	AnimationId animToPlay;

	animToPlay = GetRandomStuckAnim();

	CAnimBlendAssociation *animAssoc = CAnimManager::BlendAnimation(ped->GetClump(), ASSOCGRP_STD, animToPlay, 4.0f);

	if (animToPlay == ANIM_STD_TURN180)
		animAssoc->SetFinishCallback(CPed::FinishedWaitCB, ped);

	ped->m_nWaitTimer = CTimer::GetTimeInMilliseconds() + CGeneral::GetRandomNumberInRange(1500, 5000);
}

static CAnimBlendAssociation*
FindStuckAnim(CPed *ped)
{
	CAnimBlendAssociation *animAssoc = RpAnimBlendClumpGetAssociation(ped->GetClump(), ANIM_STD_IDLE_TIRED);

	if (!animAssoc)
		animAssoc = RpAnimBlendClumpGetAssociation(ped->GetClump(), ANIM_STD_TURN180);
	if (!animAssoc)
		animAssoc = RpAnimBlendClumpGetAssociation(ped->GetClump(), ANIM_STD_XPRESS_SCRATCH);
	if (!animAssoc)
		animAssoc = RpAnimBlendClumpGetAssociation(ped->GetClump(), ANIM_STD_ROADCROSS);
	return animAssoc;
}

static void
EndStuckAnim(CPed *ped, CAnimBlendAssociation *animAssoc)
{
	if (animAssoc->IsPartial()) {
		animAssoc->blendDelta = -8.0f;
		animAssoc->flags |= ASSOC_DELETEFADEDOUT;
	} else {
		animAssoc->flags |= ASSOC_DELETEFADEDOUT;
		CAnimManager::BlendAnimation(ped->GetClump(), ped->m_animGroup, ANIM_STD_IDLE, 4.0f);
	}
}

// returns true when the ped has turned around
static bool
WaitWhileStuck(CPed *ped)
{
	CAnimBlendAssociation *animAssoc;

	if (CTimer::GetTimeInMilliseconds() <= ped->m_nWaitTimer)
		return false;

	animAssoc = FindStuckAnim(ped);

	if (animAssoc) {
		EndStuckAnim(ped, animAssoc);

		if (animAssoc->animId == ANIM_STD_TURN180) {
			ped->m_fRotationCur = CGeneral::LimitRadianAngle(PI + ped->m_fRotationCur);
			ped->m_nWaitState = WAITSTATE_FALSE;
			ped->SetMoveState(PEDMOVE_WALK);
			ped->m_nStoredMoveState = PEDMOVE_NONE;
			ped->m_panicCounter = 0;
			return true;
		}
	}

	PlayRandomStuckAnim(ped);
	return false;
}

static void
WaitWithAnim(CPed *ped, AnimationId mustHaveAnim)
{
	switch (ped->m_nWaitState) {
		case WAITSTATE_PLAYANIM_COWER:
			mustHaveAnim = ANIM_STD_HANDSCOWER;

		case WAITSTATE_PLAYANIM_DUCK:
			TakeAnimIfNone(mustHaveAnim, ANIM_STD_DUCK_DOWN);

		case WAITSTATE_PLAYANIM_TAXI:
			TakeAnimIfNone(mustHaveAnim, ANIM_STD_HAILTAXI);

		case WAITSTATE_PLAYANIM_CHAT:
			TakeAnimIfNone(mustHaveAnim, ANIM_STD_CHAT);

			if (CTimer::GetTimeInMilliseconds() > ped->m_nWaitTimer) {
				EndWaitWithAnim(ped, mustHaveAnim);
			}
#ifdef VC_PED_PORTS
			else if (ped->m_nWaitState == WAITSTATE_PLAYANIM_TAXI) {
				LookAtTaxi(ped);
			}
#endif
			break;

		default:
			break;
	}
}

static void
WaitWithHandsUp(CPed *ped, AnimationId mustHaveAnim)
{
	switch (ped->m_nWaitState) {
		case WAITSTATE_PLAYANIM_HANDSUP:
			mustHaveAnim = ANIM_STD_HANDSUP;
			
		case WAITSTATE_PLAYANIM_HANDSCOWER:
			TakeAnimIfNone(mustHaveAnim, ANIM_STD_HANDSCOWER);

			WaitWhileThreatened(ped, mustHaveAnim);
			break;
		case WAITSTATE_FINISH_FLEE:
			WaitAfterFleeing(ped);
			break;
		default:
			WaitWithAnim(ped, mustHaveAnim);
			break;
	}
}

static void
WaitWhileLooking(CPed *ped, AnimationId mustHaveAnim)
{
	switch (ped->m_nWaitState) {
		case WAITSTATE_CROSS_ROAD_LOOK:
			LookUntilTimeIsUp(ped, ANIM_STD_ROADCROSS);
			break;

		case WAITSTATE_DOUBLEBACK:
			WaitToGoBack(ped);
			break;

		case WAITSTATE_HITWALL:
			WaitAtWall(ped);
			break;

		case WAITSTATE_TURN180:
			WaitToTurnAround(ped);
			break;

		case WAITSTATE_SURPRISE:
			WaitInSurprise(ped);
			break;

		case WAITSTATE_LOOK_ABOUT:
			LookUntilTimeIsUp(ped, ANIM_STD_IDLE_HBHB);
			break;

		default:
			WaitWithHandsUp(ped, mustHaveAnim);
			break;
	}
}

void
CPed::Wait(void)
{
	AnimationId mustHaveAnim = ANIM_STD_NUM;
	if (DyingOrDead()) {
		EndWaitState(this);
		return;
	}

	switch (m_nWaitState) {

		case WAITSTATE_TRAFFIC_LIGHTS:
			WaitForTrafficLights(this);
			break;

		case WAITSTATE_CROSS_ROAD:
			WaitToCrossRoad(this);
			break;

		case WAITSTATE_STUCK:
			if (WaitWhileStuck(this))
				return;
			break;

		default:
			WaitWhileLooking(this, mustHaveAnim);
			break;
	}

	if(!m_nWaitState)
		RestoreHeadingRate();
}
