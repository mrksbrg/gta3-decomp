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
#include "PedFightMoves.h"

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

struct FightSkills {
	bool hasShoppingBags;
	bool punchOnly;
	bool canKick;
	bool canKneeHead;
	bool canRoundhouse;
};

// How a ped goes on in a fight, and the ped on the ground that it may kick
struct NextAttack
{
	int move;
	bool goForward;
	bool canAffectMultiplePeople;
	float nextAngle;
	bool kickGround;
	float angleForGroundKick;
	CPed *pedOnGround;
};

// A ped nearby, how far away it is, and how far one has to turn to face it
struct NearVictim
{
	CPed *ped;
	float dist;
	float neededTurn;
};

static void
ChooseKick(const FightSkills &skills, NextAttack &attack)
{
	attack.move = FIGHTMOVE_KICK;
	if (skills.hasShoppingBags) {
		attack.move = FIGHTMOVE_ROUNDHOUSE;
	} else if (skills.canRoundhouse && CGeneral::GetRandomNumber() & 1) {
		attack.move = FIGHTMOVE_ROUNDHOUSE;
	}
}

static void
FightWithShoppingBags(float fightingPedDist, NextAttack &attack)
{
	if (fightingPedDist >= 1.7f)
		attack.move = FIGHTMOVE_SHUFFLE_F;
	else
		attack.move = FIGHTMOVE_ROUNDHOUSE;
}

static void
FightWithFistsOnly(float fightingPedDist, NextAttack &attack)
{
	if (fightingPedDist >= 1.3f)
		attack.move = FIGHTMOVE_SHUFFLE_F;
	else
		attack.move = FIGHTMOVE_PUNCHJAB;
}

static void
ChooseKickOrStep(float fightingPedDist, const FightSkills &skills, NextAttack &attack)
{
	if (fightingPedDist < 1.7f && skills.canKick) {
		attack.move = FIGHTMOVE_KICK;
		if (skills.canRoundhouse && CGeneral::GetRandomNumber() & 1)
			attack.move = FIGHTMOVE_ROUNDHOUSE;

	} else if (fightingPedDist < 2.0f && skills.canKick) {
		attack.move += 5; // Makes it 9 or 10

	} else {
		attack.move = FIGHTMOVE_SHUFFLE_F;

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

static bool
IsInReach(const NearVictim &victim, float maxDistance, float maxTurn)
{
	return victim.dist < maxDistance && victim.neededTurn < maxTurn;
}

static void
ChooseMoveByDistance(float fightingPedDist, const FightSkills &skills, NextAttack &attack)
{
	if (fightingPedDist >= 1.3f) {

		ChooseKickOrStep(fightingPedDist, skills, attack);
	} else {
		attack.move += 2; // Makes it 6 or 7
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
GoForwardToPed(const NearVictim &victim, NextAttack &attack)
{
	if (IsFewStepsAway(victim.dist)
		&& victim.neededTurn < DEGTORAD(30.0f)) {
		attack.goForward = true;
	}
}

static void
HurtPedOnGround(CPed *nearPed, NextAttack &attack)
{
	if (!nearPed->IsPedHeadAbovePos(-0.3f)) {
		attack.canAffectMultiplePeople = false;
		attack.move = FIGHTMOVE_GROUNDKICK;
	}
}

static void
ChooseMoveNextToPed(const FightSkills &skills, NextAttack &attack)
{
	attack.move += 2; // Makes it 6 or 7
	if (skills.punchOnly)
		attack.move = FIGHTMOVE_PUNCHJAB;
}

static bool
FindsOwnVictim(CPed *ped)
{
	return ped->IsPlayer() || !ped->m_pedInObjective;
}

static bool
IsReachableByKick(const NearVictim &victim, const FightSkills &skills)
{
	return IsInReach(victim, 1.7f, DEGTORAD(35.0f))
		&& (skills.canKick || skills.hasShoppingBags);
}

static void
StartChosenMove(CPed *ped, int nextFightMove)
{
	if (nextFightMove != FIGHTMOVE_IDLE) {
		StartFightMove(ped, nextFightMove);
	}
	ped->m_fightState = FIGHTSTATE_NO_MOVE;
}

static void
TurnAtOnce(CPed *ped, float nextAngle)
{
	ped->m_fRotationDest = nextAngle;
	ped->m_fRotationCur = ped->m_fRotationDest;
}

static void
FightPedOnGround(CPed *ped, float fightingPedDist, NextAttack &attack)
{
	if (IsSafeOnGround(ped, fightingPedDist)) {
		attack.move = FIGHTMOVE_IDLE;
	} else {
		attack.move = FIGHTMOVE_GROUNDKICK;
	}
}

static void
StepOrPunch(NextAttack &attack)
{
	if (attack.goForward) {
		attack.move = FIGHTMOVE_SHUFFLE_F;
	} else {
		attack.move = FIGHTMOVE_STDPUNCH;
	}
}

static bool
CannotFightNextToPed(const NearVictim &victim, const FightSkills &skills)
{
	return victim.dist >= 1.3f || victim.neededTurn >= DEGTORAD(55.0f) || skills.hasShoppingBags;
}

static bool
CannotHurtPedOnGround(const NearVictim &victim, const FightSkills &skills)
{
	return !CGame::nastyGame
		|| victim.dist >= 1.3f
		|| victim.neededTurn >= DEGTORAD(55.0f)
		|| skills.punchOnly;
}

static void
ChooseMoveAgainstTarget(CPed *ped, const FightSkills &skills, NextAttack &attack)
{
	float nextAngle;

	float fightingPedDist = (ped->m_pedInObjective->GetPosition() - ped->GetPosition()).Magnitude();
	if (skills.hasShoppingBags) {
		FightWithShoppingBags(fightingPedDist, attack);

	} else if (skills.punchOnly) {
		FightWithFistsOnly(fightingPedDist, attack);

	} else if (fightingPedDist >= 3.0f) {
		attack.move = FIGHTMOVE_STDPUNCH;

	} else {
		nextAngle = GetAngleTo(ped, ped->m_pedInObjective);
		TurnAtOnce(ped, nextAngle);
		if (!ped->m_pedInObjective->OnGroundOrGettingUp()) {

			if (fightingPedDist >= 0.8f || !skills.canKneeHead) {

				ChooseMoveByDistance(fightingPedDist, skills, attack);
			}
		} else {
			FightPedOnGround(ped, fightingPedDist, attack);
		}
	}
}

static void
AttackSeveralPeds(CPed *ped, NextAttack &attack)
{
	if (attack.kickGround && ped->IsPlayer()) {
		ped->m_fRotationDest = attack.angleForGroundKick;
		attack.move = FIGHTMOVE_GROUNDKICK;
		KickOnGround(ped, attack.pedOnGround, attack.angleForGroundKick);
	} else {
		StepOrPunch(attack);
	}
}

static void
AttackStandingPed(const NearVictim &victim, const FightSkills &skills, NextAttack &attack)
{
	if (IsInReach(victim, 0.8f, DEGTORAD(75.0f)) && skills.canKneeHead) {
		attack.canAffectMultiplePeople = false;
	} else if (CannotFightNextToPed(victim, skills)) {

		if (IsReachableByKick(victim, skills)) {

			ChooseKick(skills, attack);
			attack.canAffectMultiplePeople = false;
		} else if (IsInReach(victim, 2.0f, DEGTORAD(30.0f)) && skills.canKick) {
			attack.canAffectMultiplePeople = false;
			attack.move = FIGHTMOVE_LONGKICK;
		} else if (victim.neededTurn < DEGTORAD(30.0f)) {
			attack.goForward = true;
		}
	} else {
		ChooseMoveNextToPed(skills, attack);

		attack.canAffectMultiplePeople = false;
	}
}

static void
AttackNearPed(const NearVictim &victim, const FightSkills &skills, NextAttack &attack)
{
	if (!victim.ped->OnGroundOrGettingUp()) {

		AttackStandingPed(victim, skills, attack);
	} else if (CannotHurtPedOnGround(victim, skills)) {

		GoForwardToPed(victim, attack);

	} else if (victim.ped->m_nPedState != PED_DEAD || attack.pedOnGround) {
		HurtPedOnGround(victim.ped, attack);

	} else {
		attack.pedOnGround = victim.ped;
		attack.kickGround = true;
		attack.angleForGroundKick = attack.nextAngle;
	}
}

static void
AttackNearPeds(CPed *ped, const FightSkills &skills, NextAttack &attack)
{
	for (int i = 0; i < ped->m_numNearPeds; i++) {

		CPed *nearPed = ped->m_nearPeds[i];
		float nearPedDist = (nearPed->GetPosition() - ped->GetPosition()).Magnitude();
		if (nearPedDist < 3.0f) {
			attack.nextAngle = GetAngleTo(ped, nearPed);
			ped->m_fRotationCur = CGeneral::LimitRadianAngle(ped->m_fRotationCur);

			float neededTurn = GetNeededTurn(ped, attack.nextAngle);

			AttackNearPed({ nearPed, nearPedDist, neededTurn }, skills, attack);
		}

		if (!attack.canAffectMultiplePeople) {
			FaceVictim(ped, nearPed, attack.nextAngle);
			break;
		}
	}
}

static void
AttackWithNextMove(CPed *ped)
{
	bool hasShoppingBags, punchOnly, canKick, canKneeHead, canRoundhouse;
	NextAttack attack = { FIGHTMOVE_IDLE, false, true, ped->m_fRotationCur, false, 0.0f, nil };

	ped->Say(SOUND_PED_ATTACK);

	if (ped->IsPlayer()) {
		canRoundhouse = false;
		punchOnly = false;
		canKick = true;
		attack.move = (ped->m_fightButtonPressure > 190 ? FIGHTMOVE_HEADBUTT : FIGHTMOVE_KNEE);
		hasShoppingBags = false;
		canKneeHead = true;
		nPlayerInComboMove = 0;
	} else {
		attack.move = (ped->m_fightButtonPressure > 120 ? FIGHTMOVE_HEADBUTT : FIGHTMOVE_KNEE);
		uint16 pedFeatures = ped->m_pedStats->m_flags;
		punchOnly = pedFeatures & STAT_PUNCH_ONLY;
		canRoundhouse = pedFeatures & STAT_CAN_ROUNDHOUSE;
		canKneeHead = pedFeatures & STAT_CAN_KNEE_HEAD;
		canKick = pedFeatures & STAT_CAN_KICK;
		hasShoppingBags = pedFeatures & STAT_SHOPPING_BAGS;
	}

	// Attack isn't scripted, find the victim
	if (FindsOwnVictim(ped)) {

		AttackNearPeds(ped, { hasShoppingBags, punchOnly, canKick, canKneeHead, canRoundhouse }, attack);
	} else {
		// Because we're in a scripted fight with some particular ped.
		attack.canAffectMultiplePeople = false;

		ChooseMoveAgainstTarget(ped, { hasShoppingBags, punchOnly, canKick, canKneeHead, canRoundhouse }, attack);
	}

	if (attack.canAffectMultiplePeople) {
		AttackSeveralPeds(ped, attack);
	}

	StartChosenMove(ped, attack.move);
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
