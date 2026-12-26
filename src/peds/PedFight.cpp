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

uint16 nPlayerInComboMove;

RpClump *flyingClumpTemp;

// This is beta fistfite.dat array. Not used anymore since they're being fetched from fistfite.dat.
FightMove tFightMoves[NUM_FIGHTMOVES] = {
	{ANIM_STD_NUM, 0.0f, 0.0f, 0.0f, 0.0f, HITLEVEL_NULL, 0, 0},
	{ANIM_STD_PUNCH, 0.2f, 8.0f / 30.0f, 0.0f, 0.3f, HITLEVEL_HIGH, 1, 0},
	{ANIM_STD_FIGHT_IDLE, 0.0f, 0.0f, 0.0f, 0.0f, HITLEVEL_NULL, 0, 0},
	{ANIM_STD_FIGHT_SHUFFLE_F, 0.0f, 0.0f, 0.0f, 0.0f, HITLEVEL_NULL, 0, 0},
	{ANIM_STD_FIGHT_KNEE, 4.0f / 30.0f, 0.2f, 0.0f, 0.6f, HITLEVEL_LOW, 2, 0},
	{ANIM_STD_FIGHT_HEAD, 4.0f / 30.0f, 0.2f, 0.0f, 0.7f, HITLEVEL_HIGH, 3, 0},
	{ANIM_STD_FIGHT_PUNCH, 4.0f / 30.0f, 7.0f / 30.0f, 10.0f / 30.0f, 0.4f, HITLEVEL_HIGH, 1, 0},
	{ANIM_STD_FIGHT_LHOOK, 8.0f / 30.0f, 10.0f / 30.0f, 0.0f, 0.4f, HITLEVEL_HIGH, 3, 0},
	{ANIM_STD_FIGHT_KICK, 8.0f / 30.0f, 10.0f / 30.0f, 0.0f, 0.5, HITLEVEL_MEDIUM, 2, 0},
	{ANIM_STD_FIGHT_LONGKICK, 8.0f / 30.0f, 10.0f / 30.0f, 0.0f, 0.5, HITLEVEL_MEDIUM, 4, 0},
	{ANIM_STD_FIGHT_ROUNDHOUSE, 8.0f / 30.0f, 10.0f / 30.0f, 0.0f, 0.6f, HITLEVEL_MEDIUM, 4, 0},
	{ANIM_STD_FIGHT_BODYBLOW, 5.0f / 30.0f, 7.0f / 30.0f, 0.0f, 0.35f, HITLEVEL_LOW, 2, 0},
	{ANIM_STD_KICKGROUND, 10.0f / 30.0f, 14.0f / 30.0f, 0.0f, 0.4f, HITLEVEL_GROUND, 1, 0},
	{ANIM_STD_HIT_FRONT, 0.0f, 0.0f, 0.0f, 0.0f, HITLEVEL_NULL, 0, 0},
	{ANIM_STD_HIT_BACK, 0.0f, 0.0f, 0.0f, 0.0f, HITLEVEL_NULL, 0, 0},
	{ANIM_STD_HIT_RIGHT, 0.0f, 0.0f, 0.0f, 0.0f, HITLEVEL_NULL, 0, 0},
	{ANIM_STD_HIT_LEFT, 0.0f, 0.0f, 0.0f, 0.0f, HITLEVEL_NULL, 0, 0},
	{ANIM_STD_HIT_BODYBLOW, 0.0f, 0.0f, 0.0f, 0.0f, HITLEVEL_NULL, 0, 0},
	{ANIM_STD_HIT_CHEST, 0.0f, 0.0f, 0.0f, 0.0f, HITLEVEL_NULL, 0, 0},
	{ANIM_STD_HIT_HEAD, 0.0f, 0.0f, 0.0f, 0.0f, HITLEVEL_NULL, 0, 0},
	{ANIM_STD_HIT_WALK, 0.0f, 0.0f, 0.0f, 0.0f, HITLEVEL_NULL, 0, 0},
	{ANIM_STD_HIT_FLOOR, 0.0f, 0.0f, 0.0f, 0.0f, HITLEVEL_NULL, 0, 0},
	{ANIM_STD_HIT_BEHIND, 0.0f, 0.0f, 0.0f, 0.0f, HITLEVEL_NULL, 0, 0},
	{ANIM_STD_FIGHT_2IDLE, 0.0f, 0.0f, 0.0f, 0.0f, HITLEVEL_NULL, 0, 0},
};

static void
RestartFinishedMove(CPed *ped, CAnimBlendAssociation *animAssoc)
{
	if (ped->m_fightState == FIGHTSTATE_MOVE_FINISHED && animAssoc->currentTime != 0.0f) {
		animAssoc->SetCurrentTime(0.0f);
		animAssoc->SetRun();
	}
}

static void
StartFightMove(CPed *ped, int nextFightMove)
{
	CAnimBlendAssociation *animAssoc;

	ped->m_curFightMove = nextFightMove;
	animAssoc = CAnimManager::BlendAnimation(ped->GetClump(), ASSOCGRP_STD, tFightMoves[ped->m_curFightMove].animId, 4.0f);

	animAssoc->SetFinishCallback(CPed::FinishFightMoveCB, ped);
	RestartFinishedMove(ped, animAssoc);
	ped->m_fightButtonPressure = 0;
}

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
FaceVictim(CPed *ped, CPed *nearPed, float nextAngle)
{
	ped->m_fRotationDest = nextAngle;
	if (ped->IsPlayer()) {
		ped->m_fRotationCur = ped->m_fRotationDest;
		ped->m_lookTimer = 0;
		ped->SetLookFlag(nearPed, true);
		ped->SetLookTimer(1500);
	}
}

static void
KickOnGround(CPed *ped, CPed *pedOnGround, float angleForGroundKick)
{
	ped->m_fRotationCur = ped->m_fRotationDest;
	ped->m_lookTimer = 0;
	ped->SetLookFlag(pedOnGround, true);
	ped->SetLookTimer(1500);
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

static void
ChooseKick(bool hasShoppingBags, bool canRoundhouse, int &nextFightMove)
{
	nextFightMove = FIGHTMOVE_KICK;
	if (hasShoppingBags) {
		nextFightMove = FIGHTMOVE_ROUNDHOUSE;
	} else if (canRoundhouse && CGeneral::GetRandomNumber() & 1) {
		nextFightMove = FIGHTMOVE_ROUNDHOUSE;
	}
}

static void
FightWithShoppingBags(float fightingPedDist, int &nextFightMove)
{
	if (fightingPedDist >= 1.7f)
		nextFightMove = FIGHTMOVE_SHUFFLE_F;
	else
		nextFightMove = FIGHTMOVE_ROUNDHOUSE;
}

static void
FightWithFistsOnly(float fightingPedDist, int &nextFightMove)
{
	if (fightingPedDist >= 1.3f)
		nextFightMove = FIGHTMOVE_SHUFFLE_F;
	else
		nextFightMove = FIGHTMOVE_PUNCHJAB;
}

static void
ChooseKickOrStep(float fightingPedDist, bool canKick, bool canRoundhouse, int &nextFightMove)
{
	if (fightingPedDist < 1.7f && canKick) {
		nextFightMove = FIGHTMOVE_KICK;
		if (canRoundhouse && CGeneral::GetRandomNumber() & 1)
			nextFightMove = FIGHTMOVE_ROUNDHOUSE;

	} else if (fightingPedDist < 2.0f && canKick) {
		nextFightMove += 5; // Makes it 9 or 10

	} else {
		nextFightMove = FIGHTMOVE_SHUFFLE_F;

	}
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

static float
GetNeededTurn(CPed *ped, float nextAngle)
{
	float neededTurn = Abs(nextAngle - ped->m_fRotationCur);
	if (neededTurn > PI)
		neededTurn = TWOPI - neededTurn;
	return neededTurn;
}

static float
GetAngleTo(CPed *ped, CPed *victim)
{
	float angleToFace = CGeneral::GetRadianAngleBetweenPoints(
		victim->GetPosition().x, victim->GetPosition().y,
		ped->GetPosition().x, ped->GetPosition().y);

	return CGeneral::LimitRadianAngle(angleToFace);
}

static void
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

static void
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

static bool
IsInReach(float distance, float neededTurn, float maxDistance, float maxTurn)
{
	return distance < maxDistance && neededTurn < maxTurn;
}

static void
ChooseMoveByDistance(float fightingPedDist, bool canKick, bool canRoundhouse, int &nextFightMove)
{
	if (fightingPedDist >= 1.3f) {

		ChooseKickOrStep(fightingPedDist, canKick, canRoundhouse, nextFightMove);
	} else {
		nextFightMove += 2; // Makes it 6 or 7
	}
}

static bool
IsSafeOnGround(CPed *ped, float distance)
{
	return !CGame::nastyGame
		|| distance >= 1.3f
		|| ped->m_pedInObjective->IsPlayer()
		|| ped->m_pedInObjective->m_nPedState != PED_DEAD && ped->m_pedInObjective->IsPedHeadAbovePos(-0.3f);
}

static bool
IsFewStepsAway(float distance)
{
	return distance > 0.8f && distance < 3.0f;
}

static void
GoForwardToPed(float nearPedDist, float neededTurn, bool &goForward)
{
	if (IsFewStepsAway(nearPedDist)
		&& neededTurn < DEGTORAD(30.0f)) {
		goForward = true;
	}
}

static void
HurtPedOnGround(CPed *nearPed, bool &canAffectMultiplePeople, int &nextFightMove)
{
	if (!nearPed->IsPedHeadAbovePos(-0.3f)) {
		canAffectMultiplePeople = false;
		nextFightMove = FIGHTMOVE_GROUNDKICK;
	}
}

static void
ChooseMoveNextToPed(bool punchOnly, int &nextFightMove)
{
	nextFightMove += 2; // Makes it 6 or 7
	if (punchOnly)
		nextFightMove = FIGHTMOVE_PUNCHJAB;
}

static bool
FindsOwnVictim(CPed *ped)
{
	return ped->IsPlayer() || !ped->m_pedInObjective;
}

static bool
IsReachableByKick(float nearPedDist, float neededTurn, bool canKick, bool hasShoppingBags)
{
	return IsInReach(nearPedDist, neededTurn, 1.7f, DEGTORAD(35.0f))
		&& (canKick || hasShoppingBags);
}

static void
StartChosenMove(CPed *ped, int nextFightMove)
{
	if (nextFightMove != FIGHTMOVE_IDLE) {
		StartFightMove(ped, nextFightMove);
	}
	ped->m_fightState = FIGHTSTATE_NO_MOVE;
}

static bool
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

static bool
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
TurnAtOnce(CPed *ped, float nextAngle)
{
	ped->m_fRotationDest = nextAngle;
	ped->m_fRotationCur = ped->m_fRotationDest;
}

static void
FightPedOnGround(CPed *ped, float fightingPedDist, int &nextFightMove)
{
	if (IsSafeOnGround(ped, fightingPedDist)) {
		nextFightMove = FIGHTMOVE_IDLE;
	} else {
		nextFightMove = FIGHTMOVE_GROUNDKICK;
	}
}

static void
StepOrPunch(bool goForward, int &nextFightMove)
{
	if (goForward) {
		nextFightMove = FIGHTMOVE_SHUFFLE_F;
	} else {
		nextFightMove = FIGHTMOVE_STDPUNCH;
	}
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

static bool
CannotFightNextToPed(float nearPedDist, float neededTurn, bool hasShoppingBags)
{
	return nearPedDist >= 1.3f || neededTurn >= DEGTORAD(55.0f) || hasShoppingBags;
}

static bool
CannotHurtPedOnGround(float nearPedDist, float neededTurn, bool punchOnly)
{
	return !CGame::nastyGame
		|| nearPedDist >= 1.3f
		|| neededTurn >= DEGTORAD(55.0f)
		|| punchOnly;
}

struct FightSkills {
	bool hasShoppingBags;
	bool punchOnly;
	bool canKick;
	bool canKneeHead;
	bool canRoundhouse;
};

static void
ChooseMoveAgainstTarget(CPed *ped, const FightSkills &skills, int &nextFightMove)
{
	float nextAngle;

	float fightingPedDist = (ped->m_pedInObjective->GetPosition() - ped->GetPosition()).Magnitude();
	if (skills.hasShoppingBags) {
		FightWithShoppingBags(fightingPedDist, nextFightMove);

	} else if (skills.punchOnly) {
		FightWithFistsOnly(fightingPedDist, nextFightMove);

	} else if (fightingPedDist >= 3.0f) {
		nextFightMove = FIGHTMOVE_STDPUNCH;

	} else {
		nextAngle = GetAngleTo(ped, ped->m_pedInObjective);
		TurnAtOnce(ped, nextAngle);
		if (!ped->m_pedInObjective->OnGroundOrGettingUp()) {

			if (fightingPedDist >= 0.8f || !skills.canKneeHead) {

				ChooseMoveByDistance(fightingPedDist, skills.canKick, skills.canRoundhouse, nextFightMove);
			}
		} else {
			FightPedOnGround(ped, fightingPedDist, nextFightMove);
		}
	}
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

// Whether, where to and at whom a ped kicks on the ground
struct GroundKick
{
	bool kickGround;
	float angle;
	CPed *pedOnGround;
};

static void
AttackSeveralPeds(CPed *ped, const GroundKick &kick, bool goForward, int &nextFightMove)
{
	if (kick.kickGround && ped->IsPlayer()) {
		ped->m_fRotationDest = kick.angle;
		nextFightMove = FIGHTMOVE_GROUNDKICK;
		KickOnGround(ped, kick.pedOnGround, kick.angle);
	} else {
		StepOrPunch(goForward, nextFightMove);
	}
}

static void
AttackWithNextMove(CPed *ped)
{
	bool hasShoppingBags, punchOnly, canKick, canKneeHead, canRoundhouse;
	float nextAngle;
	bool goForward = false;
	int nextFightMove;
	bool canAffectMultiplePeople = true;
	nextAngle = ped->m_fRotationCur;
	bool kickGround = false;
	float angleForGroundKick = 0.0f;
	CPed *pedOnGround = nil;

	ped->Say(SOUND_PED_ATTACK);

	if (ped->IsPlayer()) {
		canRoundhouse = false;
		punchOnly = false;
		canKick = true;
		nextFightMove = (ped->m_fightButtonPressure > 190 ? FIGHTMOVE_HEADBUTT : FIGHTMOVE_KNEE);
		hasShoppingBags = false;
		canKneeHead = true;
		nPlayerInComboMove = 0;
	} else {
		nextFightMove = (ped->m_fightButtonPressure > 120 ? FIGHTMOVE_HEADBUTT : FIGHTMOVE_KNEE);
		uint16 pedFeatures = ped->m_pedStats->m_flags;
		punchOnly = pedFeatures & STAT_PUNCH_ONLY;
		canRoundhouse = pedFeatures & STAT_CAN_ROUNDHOUSE;
		canKneeHead = pedFeatures & STAT_CAN_KNEE_HEAD;
		canKick = pedFeatures & STAT_CAN_KICK;
		hasShoppingBags = pedFeatures & STAT_SHOPPING_BAGS;
	}

	// Attack isn't scripted, find the victim
	if (FindsOwnVictim(ped)) {

		for (int i = 0; i < ped->m_numNearPeds; i++) {

			CPed *nearPed = ped->m_nearPeds[i];
			float nearPedDist = (nearPed->GetPosition() - ped->GetPosition()).Magnitude();
			if (nearPedDist < 3.0f) {
				nextAngle = GetAngleTo(ped, nearPed);
				ped->m_fRotationCur = CGeneral::LimitRadianAngle(ped->m_fRotationCur);

				float neededTurn = GetNeededTurn(ped, nextAngle);

				if (!nearPed->OnGroundOrGettingUp()) {

					if (IsInReach(nearPedDist, neededTurn, 0.8f, DEGTORAD(75.0f)) && canKneeHead) {
						canAffectMultiplePeople = false;
					} else if (CannotFightNextToPed(nearPedDist, neededTurn, hasShoppingBags)) {

						if (IsReachableByKick(nearPedDist, neededTurn, canKick, hasShoppingBags)) {

							ChooseKick(hasShoppingBags, canRoundhouse, nextFightMove);
							canAffectMultiplePeople = false;
						} else if (IsInReach(nearPedDist, neededTurn, 2.0f, DEGTORAD(30.0f)) && canKick) {
							canAffectMultiplePeople = false;
							nextFightMove = FIGHTMOVE_LONGKICK;
						} else if (neededTurn < DEGTORAD(30.0f)) {
							goForward = true;
						}
					} else {
						ChooseMoveNextToPed(punchOnly, nextFightMove);

						canAffectMultiplePeople = false;
					}
				} else if (CannotHurtPedOnGround(nearPedDist, neededTurn, punchOnly)) {

					GoForwardToPed(nearPedDist, neededTurn, goForward);

				} else if (nearPed->m_nPedState != PED_DEAD || pedOnGround) {
					HurtPedOnGround(nearPed, canAffectMultiplePeople, nextFightMove);

				} else {
					pedOnGround = nearPed;
					kickGround = true;
					angleForGroundKick = nextAngle;
				}
			}

			if (!canAffectMultiplePeople) {
				FaceVictim(ped, nearPed, nextAngle);
				break;
			}
		}
	} else {
		// Because we're in a scripted fight with some particular ped.
		canAffectMultiplePeople = false;

		ChooseMoveAgainstTarget(ped, { hasShoppingBags, punchOnly, canKick, canKneeHead, canRoundhouse }, nextFightMove);
	}

	if (canAffectMultiplePeople) {
		AttackSeveralPeds(ped, { kickGround, angleForGroundKick, pedOnGround }, goForward, nextFightMove);
	}

	StartChosenMove(ped, nextFightMove);
}

static bool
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

static void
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

void
CPed::Fight(void)
{
	CAnimBlendAssociation *currentAssoc;

	if (!FindCurrentMove(this, currentAssoc))
		return;


	if (IsPlayerNotAttacking(this)) {
		StopFightOfPlayer(this, currentAssoc);

	} else if (currentAssoc && m_fightState > FIGHTSTATE_MOVE_FINISHED) {
		float animTime = currentAssoc->currentTime;
		FightMove &curMove = tFightMoves[m_curFightMove];
		if (StrikesDuringMove(this, animTime, curMove))
			return;

		ContinueMove(this, currentAssoc, animTime, curMove);
	} else if (GetWeapon()->m_eWeaponType != WEAPONTYPE_UNARMED) {
		EndFight(ENDFIGHT_FAST);

	} else if (m_fightButtonPressure != 0) {
		AttackWithNextMove(this);
	} else {
		StepOrWait(this);
	}
}
