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

static void
StartLookingAtEvent(CPed *ped)
{
	if (ped->m_eventType >= EVENT_ICECREAM)
		ped->m_lookTimer = 0;
	else
		CAnimManager::BlendAnimation(ped->GetClump(), ASSOCGRP_STD, ANIM_STD_HANDSCOWER, 4.0f);
}

void
CPed::SetInvestigateEvent(eEventType event, CVector2D pos, float distanceToCountDone, uint16 time, float angle)
{
	if (!IsPedInControl() || CharCreatedBy == MISSION_CHAR)
		return;

	SetStoredState();
	bFindNewNodeAfterStateRestore = false;
	SetPedState(PED_INVESTIGATE);
	m_chatTimer = CTimer::GetTimeInMilliseconds() + time;
	m_eventType = event;
	m_eventOrThreat = pos;
	m_distanceToCountSeekDone = distanceToCountDone;
	m_fAngleToEvent = angle;

	StartLookingAtEvent(this);

}

static void
FadeOutAnim(CAnimBlendAssociation *animAssoc)
{
	if (animAssoc) {
		animAssoc->blendDelta = -8.0f;
		animAssoc->flags |= ASSOC_DELETEFADEDOUT;
	}
}

static void
TurnAround(CPed *ped)
{
	if (ped->m_eventType < EVENT_ASSAULT_NASTYWEAPON)
		ped->SetWaitState(WAITSTATE_TURN180, nil);

	ped->m_chatTimer = 0;
}

static void
FinishInvestigating(CPed *ped)
{
	if (ped->m_chatTimer) {
		TurnAround(ped);
	} else {
		ped->ClearInvestigateEvent();
	}
}

static void
ChooseIdleAnim(AnimationId &animToPlay)
{
	if (CGeneral::GetRandomNumber() & 1)
		animToPlay = ANIM_STD_IDLE_HBHB;
	else
		animToPlay = ANIM_STD_XPRESS_SCRATCH;
}

static bool
IsDoneInvestigating(CPed *ped)
{
	if (ped->m_nWaitState == WAITSTATE_TURN180)
		return true;

	if (CTimer::GetTimeInMilliseconds() > ped->m_chatTimer) {

		FinishInvestigating(ped);
		return true;
	}
	return false;
}

static CAnimBlendAssociation*
FindIdleAnim(CPed *ped)
{
	CAnimBlendAssociation *animAssoc = RpAnimBlendClumpGetAssociation(ped->GetClump(), ANIM_STD_IDLE);
	if (!animAssoc)
		animAssoc = RpAnimBlendClumpGetAssociation(ped->GetClump(), ANIM_STD_IDLE_HBHB);

	if (!animAssoc)
		animAssoc = RpAnimBlendClumpGetAssociation(ped->GetClump(), ANIM_STD_XPRESS_SCRATCH);
	return animAssoc;
}

static void
LookLongerAtEvent(CPed *ped, CAnimBlendAssociation *animAssoc)
{
	animAssoc->blendDelta = -8.0f;
	animAssoc->flags |= ASSOC_DELETEFADEDOUT;
	if (ped->m_pEventEntity)
		ped->SetLookFlag(ped->m_pEventEntity, true);

	ped->SetLookTimer(CGeneral::GetRandomNumberInRange(1500, 4000));
}

static void
LookAtDeadPed(CPed *ped, CAnimBlendAssociation *animAssoc)
{
	if (animAssoc) {
		LookLongerAtEvent(ped, animAssoc);

	} else if (CGeneral::GetRandomNumber() & 3) {
		ped->ClearLookFlag();
		CAnimManager::BlendAnimation(ped->GetClump(), ASSOCGRP_STD, ANIM_STD_ROADCROSS, 4.0f);

		ped->SetLookTimer(CGeneral::GetRandomNumberInRange(1000, 2500));
		ped->Say(SOUND_PED_CHAT_EVENT);

	} else {
		ped->ClearInvestigateEvent();
	}
}

static bool
StopsBehindOthers(CPed *ped)
{
	for (int i = 0; i < ped->m_numNearPeds; i++) {
		if ((ped->m_eventOrThreat - ped->m_nearPeds[i]->GetPosition()).MagnitudeSqr() < sq(0.4f)) {
			ped->SetMoveState(PEDMOVE_STILL);
			return true;
		}
	}
	return false;
}

static bool
WalksToEvent(CPed *ped, float distSqr)
{
	if (ped->m_eventType <= EVENT_EXPLOSION || ped->m_eventType >= EVENT_SHOPSTALL) {
		ped->SetMoveState(PEDMOVE_WALK);
		return true;
	}
	if (distSqr > sq(1.2f)) {
		ped->SetMoveState(PEDMOVE_WALK);
		return true;
	}
	return false;
}

static bool
RunsToEvent(CPed *ped, float distSqr)
{
	if (ped->m_eventType < EVENT_ICECREAM) {
		if (sq(5.0f + ped->m_distanceToCountSeekDone) < distSqr) {
			ped->SetMoveState(PEDMOVE_RUN);
			return true;
		}
	}
	return false;
}

static void
StandStillOrMoveHands(CPed *ped)
{
	AnimationId animToPlay;
	AssocGroupId animGroup;

	if (CGeneral::GetRandomNumber() & 1) {
		animToPlay = ANIM_STD_IDLE;
		animGroup = ped->m_animGroup;
	} else {
		animToPlay = ANIM_STD_IDLE_HBHB;
		animGroup = ASSOCGRP_STD;
	}

	CAnimManager::BlendAnimation(ped->GetClump(), animGroup, animToPlay, 4.0f);
	ped->SetLookTimer(CGeneral::GetRandomNumberInRange(1000, 2500));
}

static void
ChooseStallAnim(CPed *ped, AnimationId &animToPlay)
{
	if (ped->m_eventType == EVENT_ICECREAM)
		animToPlay = ANIM_STD_CHAT;
	else
		animToPlay = ANIM_STD_XPRESS_SCRATCH;
}

static void
SeekEvent(CPed *ped)
{
	ped->m_vecSeekPos.x = ped->m_eventOrThreat.x;
	ped->m_vecSeekPos.y = ped->m_eventOrThreat.y;
	ped->m_vecSeekPos.z = ped->GetPosition().z;
	ped->Seek();
}

static void
GoToEvent(CPed *ped, float distSqr)
{
	SeekEvent(ped);

	if (RunsToEvent(ped, distSqr))
		return;
	if (WalksToEvent(ped, distSqr))
		return;

	if (StopsBehindOthers(ped))
		return;

	ped->SetMoveState(PEDMOVE_WALK);
}

static void
WatchDeadPed(CPed *ped)
{
	CAnimBlendAssociation *animAssoc;

	if (CTimer::GetTimeInMilliseconds() > ped->m_lookTimer) {
		animAssoc = RpAnimBlendClumpGetAssociation(ped->GetClump(), ANIM_STD_ROADCROSS);

		LookAtDeadPed(ped, animAssoc);
	}
}

static void
ChooseAnimAfterMovingHands(CPed *ped, AnimationId &animToPlay, AssocGroupId &animGroup)
{
	if (CGeneral::GetRandomNumber() & 1) {
		animToPlay = ANIM_STD_IDLE;
		animGroup = ped->m_animGroup;
	} else {
		animToPlay = ANIM_STD_XPRESS_SCRATCH;
		animGroup = ASSOCGRP_STD;
	}
}

static bool
CanTakePhoto(CPed *ped)
{
	return ped->bHasACamera && CTimer::GetTimeInMilliseconds() > ped->m_lookTimer;
}

static bool
IsHoldingUpCamera(CAnimBlendAssociation *animAssoc)
{
	return animAssoc && animAssoc->animId == ANIM_STD_IDLE_CAM;
}

static bool
IsMovingHands(CAnimBlendAssociation *animAssoc)
{
	return animAssoc && animAssoc->animId == ANIM_STD_IDLE_HBHB;
}

static void
TakePhotoOfFire(CPed *ped)
{
	CAnimBlendAssociation *animAssoc;

	animAssoc = RpAnimBlendClumpGetAssociation(ped->GetClump(), ANIM_STD_IDLE_CAM);
	if (!animAssoc)
		animAssoc = RpAnimBlendClumpGetAssociation(ped->GetClump(), ANIM_STD_IDLE);

	if (IsHoldingUpCamera(animAssoc)) {
		CAnimManager::BlendAnimation(ped->GetClump(), ped->m_animGroup, ANIM_STD_IDLE, 4.0f);
		ped->SetLookTimer(CGeneral::GetRandomNumberInRange(1000, 2500));

	} else if (CGeneral::GetRandomNumber() & 3) {
		CAnimManager::BlendAnimation(ped->GetClump(), ASSOCGRP_STD, ANIM_STD_IDLE_CAM, 4.0f);
		ped->SetLookTimer(CGeneral::GetRandomNumberInRange(2500, 5000));
		ped->Say(SOUND_PED_CHAT_EVENT);

	} else {
		ped->m_chatTimer = 0;
	}
}

static void
ActAtStall(CPed *ped)
{
	CAnimBlendAssociation *animAssoc;
	AnimationId animToPlay;

	animAssoc = RpAnimBlendClumpGetAssociation(ped->GetClump(), ANIM_STD_ROADCROSS);

	if (animAssoc) {
		animAssoc->blendDelta = -8.0f;
		animAssoc->flags |= ASSOC_DELETEFADEDOUT;
		ChooseStallAnim(ped, animToPlay);
		CAnimManager::BlendAnimation(ped->GetClump(), ASSOCGRP_STD, animToPlay,4.0f);
		ped->SetLookTimer(CGeneral::GetRandomNumberInRange(2000, 5000));

	} else {
		animAssoc = RpAnimBlendClumpGetAssociation(ped->GetClump(), ANIM_STD_CHAT);
		if (animAssoc) {
			FadeOutAnim(animAssoc);
			ped->ClearInvestigateEvent();
		} else {
			animAssoc = RpAnimBlendClumpGetAssociation(ped->GetClump(), ANIM_STD_XPRESS_SCRATCH);
			FadeOutAnim(animAssoc);
			ped->ClearInvestigateEvent();
		}
	}
}

static void
LookAtStall(CPed *ped)
{
	ped->m_fRotationDest = ped->m_fAngleToEvent;
	if (CTimer::GetTimeInMilliseconds() > ped->m_lookTimer) {

		if (ped->m_lookTimer) {
			ActAtStall(ped);
		} else {
			CAnimManager::BlendAnimation(ped->GetClump(), ASSOCGRP_STD, ANIM_STD_ROADCROSS, 4.0f);
			ped->SetLookTimer(CGeneral::GetRandomNumberInRange(1000, 2500));
		}
	}
}

static void
WatchFire(CPed *ped)
{
	if (CanTakePhoto(ped)) {
		TakePhotoOfFire(ped);
	} else if (CTimer::GetTimeInMilliseconds() > ped->m_lookTimer) {
		CAnimBlendAssociation *animAssoc = FindIdleAnim(ped);
		AnimationId animToPlay;
		AssocGroupId animGroup;

		if (animAssoc && animAssoc->animId == ANIM_STD_IDLE) {
			ChooseIdleAnim(animToPlay);

			CAnimManager::BlendAnimation(ped->GetClump(), ASSOCGRP_STD, animToPlay, 4.0f);
			ped->SetLookTimer(CGeneral::GetRandomNumberInRange(1500, 4000));

		} else if (IsMovingHands(animAssoc)) {
			animAssoc->blendDelta = -8.0f;
			animAssoc->flags |= ASSOC_DELETEFADEDOUT;
			ChooseAnimAfterMovingHands(ped, animToPlay, animGroup);

			CAnimManager::BlendAnimation(ped->GetClump(), animGroup, animToPlay, 4.0f);
			ped->SetLookTimer(CGeneral::GetRandomNumberInRange(1000, 2500));

		} else {
			StandStillOrMoveHands(ped);
		}
		ped->Say(SOUND_PED_CHAT_EVENT);
	}
}

void
CPed::InvestigateEvent(void)
{
	if (IsDoneInvestigating(this))
		return;

	CVector2D vecDist = m_eventOrThreat - GetPosition();
	float distSqr = vecDist.MagnitudeSqr();
	if (sq(m_distanceToCountSeekDone) >= distSqr) {

		m_fRotationDest = CGeneral::GetRadianAngleBetweenPoints(vecDist.x, vecDist.y, 0.0f, 0.0f);
		SetMoveState(PEDMOVE_STILL);

		switch (m_eventType) {
			case EVENT_DEAD_PED:
			case EVENT_HIT_AND_RUN:
			case EVENT_HIT_AND_RUN_COP:

				WatchDeadPed(this);
				break;
			case EVENT_FIRE:
			case EVENT_EXPLOSION:

				WatchFire(this);
				break;
			case EVENT_ICECREAM:
			case EVENT_SHOPSTALL:

				LookAtStall(this);
				break;
			default:
				return;
		}
	} else {
		GoToEvent(this, distSqr);
	}
}

static CAnimBlendAssociation*
FindInvestigatingAnim(CPed *ped)
{
	CAnimBlendAssociation *animAssoc = RpAnimBlendClumpGetAssociation(ped->GetClump(), ANIM_STD_ROADCROSS);
	if (!animAssoc)
		animAssoc = RpAnimBlendClumpGetAssociation(ped->GetClump(), ANIM_STD_XPRESS_SCRATCH);
	if (!animAssoc)
		animAssoc = RpAnimBlendClumpGetAssociation(ped->GetClump(), ANIM_STD_IDLE_HBHB);
	if (!animAssoc)
		animAssoc = RpAnimBlendClumpGetAssociation(ped->GetClump(), ANIM_STD_CHAT);
	return animAssoc;
}

static void
WalkOn(CPed *ped)
{
	if(ped->m_nMoveState == PEDMOVE_NONE || ped->m_nMoveState == PEDMOVE_STILL)
		ped->SetMoveState(PEDMOVE_WALK);
}

void
CPed::ClearInvestigateEvent(void)
{
	CAnimBlendAssociation *animAssoc = FindInvestigatingAnim(this);
	FadeOutAnim(animAssoc);
	if (m_eventType > EVENT_EXPLOSION)
		m_chatTimer = CTimer::GetTimeInMilliseconds() + 15000;

	bGonnaInvestigateEvent = false;
	m_pEventEntity = nil;
	ClearLookFlag();
	RestorePreviousState();
	WalkOn(this);
}
