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
CPed::SetInvestigateEvent(eEventType event, CVector2D pos, const tInvestigation &investigation, float angle)
{
	if (!IsPedInControl() || CharCreatedBy == MISSION_CHAR)
		return;

	SetStoredState();
	bFindNewNodeAfterStateRestore = false;
	SetPedState(PED_INVESTIGATE);
	m_chatTimer = CTimer::GetTimeInMilliseconds() + investigation.time;
	m_eventType = event;
	m_eventOrThreat = pos;
	m_distanceToCountSeekDone = investigation.distanceToCountDone;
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
