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

extern uint16 nPlayerInComboMove;
extern FightMove tFightMoves[NUM_FIGHTMOVES];

static void
ChooseFirstPunch(CPed *ped)
{
	if (ped->m_pedStats->m_flags & STAT_SHOPPING_BAGS) {
		ped->m_curFightMove = FIGHTMOVE_ROUNDHOUSE;
	} else {
		ped->m_curFightMove = FIGHTMOVE_STDPUNCH;
	}
}

static void
ChooseFirstMove(CPed *ped, CPed *&pedOnGround)
{
	if (ped->IsPlayer() && CheckForPedsOnGroundToAttack(ped, &pedOnGround) > PED_IN_FRONT_OF_ATTACKER) {
		ped->m_curFightMove = FIGHTMOVE_GROUNDKICK;
	} else {
		ChooseFirstPunch(ped);
	}
}

static void
StopWaiting(CPed *ped)
{
	if (ped->m_nWaitState != WAITSTATE_FALSE) {
		ped->m_nWaitState = WAITSTATE_FALSE;
		ped->RestoreHeadingRate();
	}
}

static void
StartFightState(CPed *ped)
{
	if (ped->m_nPedState != PED_AIM_GUN)
		ped->SetStoredState();

	StopWaiting(ped);

	ped->SetPedState(PED_FIGHT);
}

static void
FadeOutAtOnce(CAnimBlendAssociation *animAssoc)
{
	animAssoc->flags |= ASSOC_DELETEFADEDOUT;
	animAssoc->blendDelta = -1000.0f;
}

static void
StandReadyToFight(CPed *ped)
{
	ped->SetMoveState(PEDMOVE_NONE);
	ped->m_nStoredMoveState = PEDMOVE_NONE;

	CAnimManager::AddAnimation(ped->GetClump(), ASSOCGRP_STD, ANIM_STD_FIGHT_IDLE)->blendAmount = 1.0f;
}

static void
FacePedOnGround(CPed *ped, CPed *pedOnGround)
{
	ped->m_fRotationDest = CGeneral::GetRadianAngleBetweenPoints(
		pedOnGround->GetPosition().x, pedOnGround->GetPosition().y,
		ped->GetPosition().x, ped->GetPosition().y);

	ped->m_fRotationDest = CGeneral::LimitRadianAngle(ped->m_fRotationDest);
	ped->m_fRotationCur = ped->m_fRotationDest;
	ped->m_lookTimer = 0;
	ped->SetLookFlag(pedOnGround, true);
	ped->SetLookTimer(1500);
}

static void
StartCombo(CPed *ped)
{
	ped->bIsAttacking = true;

	if (ped->IsPlayer())
		nPlayerInComboMove = 0;
}

static CAnimBlendAssociation*
FindRunStop(CPed *ped)
{
	CAnimBlendAssociation *animAssoc = RpAnimBlendClumpGetAssociation(ped->GetClump(), ANIM_STD_RUNSTOP1);
	if (!animAssoc)
		animAssoc = RpAnimBlendClumpGetAssociation(ped->GetClump(), ANIM_STD_RUNSTOP2);
	return animAssoc;
}

void
CPed::StartFightAttack(uint8 buttonPressure)
{
	if (!IsPedInControl() || m_attackTimer > CTimer::GetTimeInMilliseconds())
		return;

	if (m_nPedState == PED_FIGHT) {
		m_fightButtonPressure = buttonPressure;
		return;
	}

	StartFightState(this);
	m_fightButtonPressure = 0;
	RpAnimBlendClumpRemoveAssociations(GetClump(), ASSOC_REPEAT);
	CAnimBlendAssociation *animAssoc = RpAnimBlendClumpGetAssociation(GetClump(), ANIM_STD_STARTWALK);

	if (animAssoc) {
		FadeOutAtOnce(animAssoc);
	}

	animAssoc = FindRunStop(this);

	if (animAssoc) {
		FadeOutAtOnce(animAssoc);
		RestoreHeadingRate();
	}

	StandReadyToFight(this);

	CPed *pedOnGround = nil;
	ChooseFirstMove(this, pedOnGround);

	if (pedOnGround && IsPlayer()) {
		FacePedOnGround(this, pedOnGround);
	}
	animAssoc = CAnimManager::BlendAnimation(GetClump(), ASSOCGRP_STD, tFightMoves[m_curFightMove].animId, 4.0f);
	animAssoc->SetFinishCallback(FinishFightMoveCB, this);
	m_fightState = FIGHTSTATE_NO_MOVE;
	m_takeAStepAfterAttack = false;
	StartCombo(this);
}
