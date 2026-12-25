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

extern uint16 nPlayerInComboMove;
extern FightMove tFightMoves[NUM_FIGHTMOVES];

static bool
IsInReachOfKick(float angleDiff, float distance)
{
	return (distance < 0.8f && angleDiff < DEGTORAD(75.0f))
		|| (distance < 1.3f && angleDiff < DEGTORAD(55.0f))
		|| (distance < 1.7f && angleDiff < DEGTORAD(35.0f))
		|| (distance < 2.0f && angleDiff < DEGTORAD(30.0f));
}

static void
GetAngleFromAttackerTo(CPed *attacker, CPed *currentPed, float &angleDiff)
{
	float angleToFace;

	angleToFace = CGeneral::GetRadianAngleBetweenPoints(
		currentPed->GetPosition().x, currentPed->GetPosition().y,
		attacker->GetPosition().x, attacker->GetPosition().y);

	angleToFace = CGeneral::LimitRadianAngle(angleToFace);
	attacker->m_fRotationCur = CGeneral::LimitRadianAngle(attacker->m_fRotationCur);

	angleDiff = Abs(angleToFace - attacker->m_fRotationCur);

	if (angleDiff > PI)
		angleDiff = 2 * PI - angleDiff;
}

static void
RememberFirst(bool &found, CPed *&firstPed, CPed *currentPed)
{
	found = 1;
	if (!firstPed)
		firstPed = currentPed;
}

static bool
LiesInReach(float angleDiff, float distance)
{
	return distance < 2.0f && angleDiff < DEGTORAD(65.0f);
}

static void
RememberPedInFront(CPed *currentPed, float angleDiff, bool &foundBelow, CPed *&pedBelow)
{
	if (angleDiff < DEGTORAD(75.0f)) {
		RememberFirst(foundBelow, pedBelow, currentPed);
	}
}

static PedOnGroundState
CheckForPedsOnGroundToAttack(CPed *attacker, CPed **pedOnGround)
{
	PedOnGroundState stateToReturn;
	CPed *currentPed = nil;
	PedState currentPedState;
	CPed *pedOnTheFloor = nil;
	CPed *deadPed = nil;
	CPed *pedBelow = nil;
	bool foundDead = false;
	bool foundOnTheFloor = false;
	bool foundBelow = false;
	float angleDiff;
	float distance;

	if (!CGame::nastyGame)
		return NO_PED;

	for (int currentPedId = 0; currentPedId < attacker->m_numNearPeds; currentPedId++) {

		currentPed = attacker->m_nearPeds[currentPedId];

		CVector posDifference = currentPed->GetPosition() - attacker->GetPosition();
		distance = posDifference.Magnitude();

		if (!(distance < 2.0f))
			continue;

		GetAngleFromAttackerTo(attacker, currentPed, angleDiff);

		currentPedState = currentPed->m_nPedState;

		if (currentPed->OnGroundOrGettingUp()) {
			if (LiesInReach(angleDiff, distance)) {
				if (currentPedState == PED_DEAD) {
					RememberFirst(foundDead, deadPed, currentPed);
				} else if (!currentPed->IsPedHeadAbovePos(-0.6f)) {
					RememberFirst(foundOnTheFloor, pedOnTheFloor, currentPed);
				}
			}
		} else if (IsInReachOfKick(angleDiff, distance)) {

			// Either this condition or below one was probably returning 4 early in development. See Fight().
			foundBelow = 1;
			pedBelow = currentPed;
			break;
		} else {
			RememberPedInFront(currentPed, angleDiff, foundBelow, pedBelow);
		}
	}

	if (foundOnTheFloor) {
		currentPed = pedOnTheFloor;
		stateToReturn = PED_ON_THE_FLOOR;
	} else if (foundDead) {
		currentPed = deadPed;
		stateToReturn = PED_DEAD_ON_THE_FLOOR;
	} else if (foundBelow) {
		currentPed = pedBelow;
		stateToReturn = PED_IN_FRONT_OF_ATTACKER;
	} else {
		currentPed = nil;
		stateToReturn = NO_PED;
	}

	if (pedOnGround)
		*pedOnGround = currentPed;

	return stateToReturn;
}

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
