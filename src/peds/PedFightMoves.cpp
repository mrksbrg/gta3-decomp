#include "common.h"

#include "RpAnimBlend.h"
#include "AnimBlendAssociation.h"
#include "PlayerPed.h"
#include "PedOnGround.h"
#include "PedFightMoves.h"

extern uint16 nPlayerInComboMove;
extern FightMove tFightMoves[NUM_FIGHTMOVES];

static void
WaitForNextMove(CPed *ped)
{
	ped->m_curFightMove = FIGHTMOVE_IDLE;
	if (ped->IsPlayer())
		ped->m_nWaitTimer = CTimer::GetTimeInMilliseconds() + 500;
	else
		ped->m_nWaitTimer = CTimer::GetTimeInMilliseconds() + 2000;
}

static void
SetSpeedAfterStrike(CPed *ped, CAnimBlendAssociation *currentAssoc)
{
	if (ped->IsPlayer())
		currentAssoc->speed = 1.0f;
	else
		currentAssoc->speed = 0.8f;
}

static void
SetSpeedOfMoveWithoutHit(CPed *ped, CAnimBlendAssociation *currentAssoc)
{
	if (ped->IsPlayer())
		currentAssoc->speed = 1.3f;
	else
		currentAssoc->speed = 0.8f;
}

static bool
IsMoveUnderWay(CPed *ped, float animTime, FightMove &curMove)
{
	return curMove.startFireTime > 0.0f && ped->m_curFightMove != FIGHTMOVE_SHUFFLE_F && animTime > curMove.startFireTime;
}

static bool
WantsNextComboMove(CPed *ped, const FightMove &curMove, float animTime)
{
	return curMove.comboFollowOnTime > 0.0f && ped->m_fightButtonPressure != 0 && animTime > curMove.comboFollowOnTime;
}

static void
JoinComboMove(CPed *ped, CAnimBlendAssociation *animAssoc)
{
	animAssoc->SetFinishCallback(CPed::FinishFightMoveCB, ped);
	animAssoc->SetCurrentTime(0.1f * animAssoc->hierarchy->totalLength);
	ped->m_fightButtonPressure = 0;
	nPlayerInComboMove = 1;
}

static void
ContinueCombo(CPed *ped, float animTime, FightMove &curMove)
{
	CAnimBlendAssociation *animAssoc;

	if (ped->IsPlayer() && !nPlayerInComboMove) {
		if (WantsNextComboMove(ped, curMove, animTime)) {

			// Notice that it increases fight move index, because we're in combo!
			animAssoc = CAnimManager::BlendAnimation(ped->GetClump(), ASSOCGRP_STD, tFightMoves[++ped->m_curFightMove].animId, 8.0f);
			JoinComboMove(ped, animAssoc);
		}
	}
}

static void
StopFightAnim(CAnimBlendAssociation *currentAssoc)
{
	if (currentAssoc) {
		currentAssoc->blendDelta = -1000.0f;
		currentAssoc->flags |= ASSOC_DELETEFADEDOUT;
		currentAssoc->flags &= ~ASSOC_RUNNING;
	}
}

static void
ReachForward(CPed *ped, CVector &touchingNodePos)
{
	if (ped->m_curFightMove == FIGHTMOVE_PUNCHJAB) {
		touchingNodePos += 0.1f * ped->GetForward();
	} else if (ped->m_curFightMove == FIGHTMOVE_PUNCHHOOK) {
		touchingNodePos += 0.22f * ped->GetForward();
	}
}

void
StopFightOfPlayer(CPed *ped, CAnimBlendAssociation *currentAssoc)
{
	StopFightAnim(currentAssoc);
	if (ped->m_takeAStepAfterAttack)
		ped->EndFight(ENDFIGHT_WITH_A_STEP);
	else
		ped->EndFight(ENDFIGHT_FAST);
}

static void
CheckIdleFight(CPed *ped)
{
	if (CTimer::GetTimeInMilliseconds() > ped->m_nWaitTimer) {
		ped->EndFight(ENDFIGHT_NORMAL);
	}
}

static void
ContinueStrike(CPed *ped, CAnimBlendAssociation *currentAssoc, float animTime, FightMove &curMove)
{
	if (animTime > curMove.endFireTime) {
		SetSpeedAfterStrike(ped, currentAssoc);
	}

	ContinueCombo(ped, animTime, curMove);
}

void
ContinueMove(CPed *ped, CAnimBlendAssociation *currentAssoc, float animTime, FightMove &curMove)
{
	if (curMove.hitLevel != HITLEVEL_NULL) {
		ContinueStrike(ped, currentAssoc, animTime, curMove);
	} else {
		if (IsMoveUnderWay(ped, animTime, curMove)) {
			SetSpeedOfMoveWithoutHit(ped, currentAssoc);
		}
	}
}

bool
IsPlayerNotAttacking(CPed *ped)
{
	return !ped->bIsAttacking && ped->IsPlayer();
}

static bool
IsStriking(CPed *ped, float animTime, FightMove &curMove)
{
	return curMove.hitLevel != HITLEVEL_NULL && animTime > curMove.startFireTime && animTime <= curMove.endFireTime && ped->m_fightState >= FIGHTSTATE_NO_MOVE;
}

static bool
ShouldStepAfterAttack(CPed *ped)
{
	return ped->m_takeAStepAfterAttack && ped->m_curFightMove != FIGHTMOVE_SHUFFLE_F;
}

static void
FindTouchingNode(CPed *ped, CVector &touchingNodePos)
{
	switch (ped->m_curFightMove) {
		case FIGHTMOVE_STDPUNCH:
		case FIGHTMOVE_PUNCHHOOK:
		case FIGHTMOVE_BODYBLOW:
			ped->TransformToNode(touchingNodePos, PED_HANDR);
			break;
		case FIGHTMOVE_IDLE:
		case FIGHTMOVE_SHUFFLE_F:
			break;
		case FIGHTMOVE_KNEE:
			ped->TransformToNode(touchingNodePos, PED_LOWERLEGR);
			break;
		case FIGHTMOVE_HEADBUTT:
			ped->TransformToNode(touchingNodePos, PED_HEAD);
			break;
		case FIGHTMOVE_PUNCHJAB:
			ped->TransformToNode(touchingNodePos, PED_HANDL);
			break;
		case FIGHTMOVE_KICK:
		case FIGHTMOVE_LONGKICK:
		case FIGHTMOVE_ROUNDHOUSE:
		case FIGHTMOVE_GROUNDKICK:
			ped->TransformToNode(touchingNodePos, PED_FOOTR);
			break;
	}
}

bool
StrikesDuringMove(CPed *ped, float animTime, FightMove &curMove)
{
	if (IsStriking(ped, animTime, curMove)) {

		CVector touchingNodePos(0.0f, 0.0f, 0.0f);

		FindTouchingNode(ped, touchingNodePos);

		ReachForward(ped, touchingNodePos);
		ped->FightStrike(touchingNodePos);
		ped->m_fightButtonPressure = 0;
		return true;
	}
	return false;
}

static void
LeaveFight(CPed *ped)
{
	ped->m_curFightMove = FIGHTMOVE_NULL;
	ped->RestorePreviousState();
}

static void
RestartStep(CAnimBlendAssociation *animAssoc)
{
	animAssoc->SetCurrentTime(0.0f);
	animAssoc->blendDelta = 4.0f;
	animAssoc->SetRun();
}

static void
ForgetAttack(CPed *ped)
{
	ped->m_fightState = FIGHTSTATE_NO_MOVE;
	ped->m_fightButtonPressure = 0;
	ped->m_takeAStepAfterAttack = false;
}

static void
StepAfterAttack(CPed *ped)
{
	ped->m_curFightMove = FIGHTMOVE_SHUFFLE_F;
	CAnimBlendAssociation *animAssoc = RpAnimBlendClumpGetAssociation(ped->GetClump(), tFightMoves[ped->m_curFightMove].animId);

	if (animAssoc) {
		RestartStep(animAssoc);
	} else {
		animAssoc = CAnimManager::BlendAnimation(ped->GetClump(), ASSOCGRP_STD, tFightMoves[ped->m_curFightMove].animId, 32.0f);
	}
	animAssoc->SetFinishCallback(CPed::FinishFightMoveCB, ped);
	ForgetAttack(ped);
}

bool
FindCurrentMove(CPed *ped, CAnimBlendAssociation *&currentAssoc)
{
	switch (ped->m_curFightMove) {
		case FIGHTMOVE_NULL:
			return false;
		case FIGHTMOVE_IDLE2NORM:
			LeaveFight(ped);

			// FIX: Uninitialized
			currentAssoc = nil;
			break;
		case FIGHTMOVE_IDLE:
			currentAssoc = nil;
			break;
		default:
			currentAssoc = RpAnimBlendClumpGetAssociation(ped->GetClump(), tFightMoves[ped->m_curFightMove].animId);
			break;
	}	return true;
}

void
StepOrWait(CPed *ped)
{
	if (ShouldStepAfterAttack(ped)
#ifndef FIX_BUGS
		&& CheckForPedsOnGroundToAttack(ped, nil) == 4) {
#else
		&& CheckForPedsOnGroundToAttack(ped, nil) == PED_IN_FRONT_OF_ATTACKER) {
#endif
		StepAfterAttack(ped);

	} else if (ped->m_takeAStepAfterAttack) {
		ped->EndFight(ENDFIGHT_FAST);

	} else if (ped->m_curFightMove == FIGHTMOVE_IDLE) {
		CheckIdleFight(ped);

	} else {
		WaitForNextMove(ped);
	}
}
