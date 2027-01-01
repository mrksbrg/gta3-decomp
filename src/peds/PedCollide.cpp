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

bool
CPed::PlacePedOnDryLand(void)
{
	float waterLevel = 0.0f;
	CEntity *foundEnt = nil;
	CColPoint foundCol;
	float foundColZ;

	CWaterLevel::GetWaterLevelNoWaves(GetPosition().x, GetPosition().y, GetPosition().z, &waterLevel);

	CVector potentialGround = GetPosition();
	potentialGround.z = waterLevel;

	if (!CWorld::TestSphereAgainstWorld(potentialGround, 5.0f, nil, { true, false, false, false, false, false }))
		return false;

	CVector potentialGroundDist = gaTempSphereColPoints[0].point - GetPosition();
	potentialGroundDist.z = 0.0f;
	potentialGroundDist.Normalise();

	CVector posToCheck = 0.5f * potentialGroundDist + gaTempSphereColPoints[0].point;
	posToCheck.z = 3.0f + waterLevel;

	if (CWorld::ProcessVerticalLine(posToCheck, waterLevel - 1.0f, { &foundCol, &foundEnt, true, true, false, true, false, false }, nil)) {
		foundColZ = foundCol.point.z;
		if (foundColZ >= waterLevel) {
			posToCheck.z = 0.8f + foundColZ;
			SetPosition(posToCheck);
			bIsStanding = true;
			bWasStanding = true;
			return true;
		}
	}

	posToCheck = 5.0f * potentialGroundDist + GetPosition();
	posToCheck.z = 3.0f + waterLevel;

	if (!CWorld::ProcessVerticalLine(posToCheck, waterLevel - 1.0f, { &foundCol, &foundEnt, true, true, false, true, false, false }, nil))
		return false;

	foundColZ = foundCol.point.z;
	if (foundColZ < waterLevel)
		return false;

	posToCheck.z = 0.8f + foundColZ;
	SetPosition(posToCheck);
	bIsStanding = true;
	bWasStanding = true;
	return true;
}

static void
LetNearestCrossFirst(CPed *ped, CPed *collideWith, float seekPosDist, int &waitTime)
{
	float heAndSeekPosDist = (collideWith->GetPosition() - ped->m_vecSeekPos).MagnitudeSqr2D();

	if (seekPosDist <= heAndSeekPosDist) {
		waitTime = 1000;
		collideWith->SetWaitState(WAITSTATE_CROSS_ROAD_LOOK, &waitTime);
		collideWith->m_nPedStateTimer = CTimer::GetTimeInMilliseconds() + waitTime;
	} else {
		waitTime = 500;
		ped->SetWaitState(WAITSTATE_CROSS_ROAD_LOOK, &waitTime);
		ped->m_nPedStateTimer = CTimer::GetTimeInMilliseconds() + waitTime;
	}
}

static bool
HasReasonToAvoidFight(CPed *ped, CPed *collideWith, bool weAreMissionChar)
{
	return ped->GetWeapon()->m_eWeaponType != WEAPONTYPE_UNARMED
		|| weAreMissionChar
		|| collideWith->m_nPedType == PEDTYPE_CIVFEMALE
		|| collideWith->m_nPedType == ped->m_nPedType
		|| collideWith->GetWeapon()->m_eWeaponType != WEAPONTYPE_UNARMED;
}

static bool
CanStepAway(CPed *ped, CPed *collideWith)
{
	return collideWith->m_nPedState != PED_STEP_AWAY
		&& ped->m_nPedState != PED_STEP_AWAY
		&& CTimer::GetTimeInMilliseconds() > ped->m_nPedStateTimer;
}

static bool
IsStandingOrSlow(CPed *collideWith)
{
	return (collideWith->IsPlayer() || collideWith->m_nMoveState == PEDMOVE_NONE || collideWith->m_nMoveState == PEDMOVE_STILL) &&
		(!collideWith->IsPlayer() || ((CPlayerPed*)collideWith)->m_fMoveSpeed <= 1.0f);
}

static bool
IsBraveEnough(CPed *ped, CPed *collideWith, bool weAreMissionChar)
{
	return weAreMissionChar || ped->m_pedStats->m_fear <= 100 - collideWith->m_pedStats->m_temper
		|| IsStandingOrSlow(collideWith);
}

static void
WalkAroundOrStepAside(CPed *ped, CPed *collideWith, bool weAreMissionChar)
{
	if (IsBraveEnough(ped, collideWith, weAreMissionChar)) {
		ped->SetDirectionToWalkAroundObject(collideWith);
		if (!weAreMissionChar)
			ped->Say(SOUND_PED_CHAT);
	} else {
		ped->SetEvasiveStep(collideWith, 2);
	}
}

static void
PushSideways(CPed *ped, CVector moveForce)
{
	moveForce.z += 0.1f;
	ped->ApplyMoveForce(moveForce);
}

static bool
IsNotRunning(CPed *ped)
{
	return ped->m_nMoveState != PEDMOVE_RUN && ped->m_nMoveState != PEDMOVE_SPRINT;
}

static AnimationId
PushToTheRight(CPed *ped, CPed *collideWith)
{
	AnimationId animToPlay;
	PushSideways(ped, ped->GetRight());
	if (IsNotRunning(collideWith))
		animToPlay = ANIM_STD_HIT_LEFT;
	else
		animToPlay = ANIM_STD_HITBYGUN_LEFT;
	return animToPlay;
}

static AnimationId
PushToTheLeft(CPed *ped, CPed *collideWith)
{
	AnimationId animToPlay;
	PushSideways(ped, ped->GetRight() * -1.0f);
	if (IsNotRunning(collideWith))
		animToPlay = ANIM_STD_HIT_RIGHT;
	else
		animToPlay = ANIM_STD_HITBYGUN_RIGHT;
	return animToPlay;
}

static AnimationId
PushPedAside(CPed *ped, CPed *collideWith, const CVector &posDiff, bool heLooksToUs)
{
	AnimationId animToPlay;
	// He looks us and we're not at his right side
	if (heLooksToUs && DotProduct(posDiff,collideWith->GetRight()) > 0.0f) {
		animToPlay = PushToTheRight(ped, collideWith);
	} else if (heLooksToUs) {
		animToPlay = PushToTheLeft(ped, collideWith);
	} else {
		if (IsNotRunning(collideWith))
			animToPlay = ANIM_STD_HIT_BACK;
		else
			animToPlay = ANIM_STD_HITBYGUN_BACK;
	}
	return animToPlay;
}

static bool
IsAfraidOfWalker(CPed *ped, CPed *collideWith, bool weAreMissionChar, bool heLooksToUs)
{
	return !weAreMissionChar && heLooksToUs && ped->m_pedStats->m_fear > 100 - collideWith->m_pedStats->m_temper;
}

static bool
MayDislikePed(CPed *ped, CPed *collideWith)
{
	return ped->m_nPedType != collideWith->m_nPedType || ped->m_nPedType == PEDTYPE_CIVMALE || ped->m_nPedType == PEDTYPE_CIVFEMALE;
}

static void
ReactWhileStanding(CPed *ped, CPed *collideWith, bool weAreMissionChar, bool heLooksToUs)
{
	int waitTime;
	if (MayDislikePed(ped, collideWith)) {

		if (IsAfraidOfWalker(ped, collideWith, weAreMissionChar, heLooksToUs)) {

			if (CGeneral::GetRandomNumber() & 1 && CTimer::GetTimeInMilliseconds() < ped->m_nPedStateTimer){
				ped->SetEvasiveStep(collideWith, 2);
				ped->m_nPedStateTimer = CTimer::GetTimeInMilliseconds() + 3000;
			} else if (collideWith->m_nMoveState > PEDMOVE_WALK) {
				waitTime = 2000;
				ped->SetWaitState(WAITSTATE_PLAYANIM_DUCK, &waitTime);
			}
		}
	} else if (heLooksToUs
		&& CanStepAway(ped, collideWith)) {

		ped->SetEvasiveStep(collideWith, 1);
		ped->m_nPedStateTimer = CTimer::GetTimeInMilliseconds() + 3000;
	}
}

static void
LookAtPed(CPed *ped, CPed *collideWith)
{
	ped->SetLookFlag(collideWith, true);
	ped->SetLookTimer(800);
}

static AnimationId
PushWeakPedToTheLeft(CPed *ped, bool heLooksToUs)
{
	AnimationId animToPlay;
	PushSideways(ped, ped->GetRight() * -1.0f);
	if (heLooksToUs)
		animToPlay = ANIM_STD_HIGHIMPACT_RIGHT;
	else
		animToPlay = ANIM_STD_SPINFORWARD_RIGHT;
	return animToPlay;
}

static AnimationId
PushWeakPed(CPed *ped, CPed *collideWith, const CVector &posDiff, bool heLooksToUs)
{
	AnimationId animToPlay;
	// We're at his right side
	if (DotProduct(posDiff, collideWith->GetRight()) <= 0.0f) {
		animToPlay = PushWeakPedToTheLeft(ped, heLooksToUs);
	} else {
		PushSideways(ped, ped->GetRight());
		if (heLooksToUs)
			animToPlay = ANIM_STD_HIGHIMPACT_LEFT;
		else
			animToPlay = ANIM_STD_SPINFORWARD_LEFT;
	}
	return animToPlay;
}

static void
TurnToFreeSide(CPed *ped, const CVector &posDiff)
{
	if (DotProduct(posDiff, ped->GetRight()) <= 0.0f)
		ped->m_fRotationCur -= ped->m_headingRate;
	else
		ped->m_fRotationCur += ped->m_headingRate;
}

static void
TurnAwayFromPed(CPed *ped, CPed *collideWith, const CVector &posDiff)
{
	if (collideWith->IsPlayer()) {
		// He's on our right side
		TurnToFreeSide(ped, posDiff);
	} else {
		// He's on our right side
		TurnToFreeSide(collideWith, posDiff);
	}
}

static void
StepOutOfWay(CPed *ped, CPed *collideWith)
{
	ped->SetEvasiveStep(collideWith, 1);
	ped->m_nPedStateTimer = CTimer::GetTimeInMilliseconds() + 3000;
}

static void
PunchWhoIsInTheWay(CPed *collideWith, const CVector &posDiff, bool heIsMissionChar)
{
	if (!heIsMissionChar) {
		CVector2D posDiff2D(posDiff);
		int direction = collideWith->GetLocalDirection(posDiff2D);
		collideWith->StartFightDefend(direction, HITLEVEL_HIGH, 5);
	}
}

static void
GoAroundPed(CPed *ped, CPed *collideWith)
{
	ped->SetDirectionToWalkAroundObject(collideWith);
	ped->Say(SOUND_PED_CHAT);
}

static void
AttackPedInWay(CPed *ped, CPed *collideWith)
{
	ped->TurnBody();
	ped->SetAttack(collideWith);
}

static bool
IsWalkingSomewhere(CPed *ped)
{
	return ped->m_nMoveState != PEDMOVE_NONE && ped->m_nMoveState != PEDMOVE_STILL;
}

static void
FleeFromPlayer(CPed *ped, CPed *collideWith)
{
	bool isRunning = ped->m_nMoveState == PEDMOVE_RUN || ped->m_nMoveState == PEDMOVE_SPRINT;
	ped->SetFindPathAndFlee(collideWith, 5000, !isRunning);
}

static void
HitWhileAttacking(CPed *ped)
{
	if (ped->m_nPedState == PED_ATTACK)
		DMAudio.PlayOneShot(ped->m_audioEntityId, SOUND_FIGHT_PUNCH_39, 0.0f);
}

static void
PushStrongPed(CPed *ped, CPed *collideWith, const CVector &posDiff, bool heLooksToUs)
{
	CAnimBlendAssociation *animAssoc;
	AnimationId animToPlay;

	animToPlay = PushPedAside(ped, collideWith, posDiff, heLooksToUs);

	if (collideWith->IsPedInControl() && CTimer::GetTimeInMilliseconds() > collideWith->m_nPedStateTimer) {
		animAssoc = CAnimManager::BlendAnimation(collideWith->GetClump(), ASSOCGRP_STD, animToPlay, 8.0f);
		animAssoc->flags |= ASSOC_FADEOUTWHENDONE;
		collideWith->m_nPedStateTimer = CTimer::GetTimeInMilliseconds() + 1000;
		HitWhileAttacking(ped);
	}
}

static bool
IsToldToGoToPed(CPed *ped)
{
	return ped->m_objective != OBJECTIVE_FOLLOW_CHAR_IN_FORMATION && ped->m_objective != OBJECTIVE_GOTO_CHAR_ON_FOOT;
}

static bool
IsPlayerOnPhone(CPed *ped)
{
	return ped->IsPlayer() && ped->m_nPedState == PED_MAKE_CALL;
}

static bool
WantsNoFight(CPed *ped, CPed *collideWith, bool weAreMissionChar)
{
	return ped->m_pedStats->m_temper <= ped->m_pedStats->m_fear
		|| HasReasonToAvoidFight(ped, collideWith, weAreMissionChar);
}

static void
GoAroundOrAttack(CPed *ped, CPed *collideWith, bool weAreMissionChar)
{
	if (WantsNoFight(ped, collideWith, weAreMissionChar)) {
		GoAroundPed(ped, collideWith);
	} else {
		AttackPedInWay(ped, collideWith);
#ifdef VC_PED_PORTS
		ped->m_fRotationCur = 0.3f + ped->m_fRotationCur;
		ped->m_fRotationDest = ped->m_fRotationCur;
#endif
	}
}

static void
KnockDownWeakPed(CPed *ped, CPed *collideWith, const CVector &posDiff, bool heLooksToUs)
{
	AnimationId animToPlay;
	animToPlay = PushWeakPed(ped, collideWith, posDiff, heLooksToUs);

	if (ped->m_nPedState == PED_ATTACK && collideWith->IsPedInControl())
		DMAudio.PlayOneShot(ped->m_audioEntityId, SOUND_FIGHT_PUNCH_39, 0.0f);

	collideWith->SetFall(3000, animToPlay, 0);
}

static bool
IsStandingStill(CPed *ped)
{
	return ped->m_nMoveState == PEDMOVE_NONE || ped->m_nMoveState == PEDMOVE_STILL;
}

static bool
GivesWayTo(CPed *collideWith, bool weAreMissionChar, bool heIsMissionChar)
{
	return heIsMissionChar || !weAreMissionChar && collideWith->m_nMoveState != PEDMOVE_STILL;
}

static void
MakeRoomIfSeen(CPed *ped, CPed *collideWith, bool heLooksToUs)
{
	if (heLooksToUs) {
		StepOutOfWay(ped, collideWith);
	}
}

static bool
IsSlowEnoughToGiveWay(CPed *ped)
{
	return !ped->IsPlayer() || ((CPlayerPed*)ped)->m_fMoveSpeed <= 1.8f;
}

static bool
CanLetOtherPass(CPed *ped, bool heIsMissionChar, bool weAreMissionChar)
{
	return ped->IsPlayer() || heIsMissionChar && weAreMissionChar || IsNotRunning(ped);
}

static bool
IsSentByMission(const CPed *ped, const bool &isMissionChar)
{
	return isMissionChar && (ped->m_nPedState == PED_SEEK_POS || ped->m_nPedState == PED_SEEK_ENTITY);
}

static bool
WalksByItself(CPed *collideWith)
{
	return collideWith->m_nMoveState != PEDMOVE_STILL
		&& (!collideWith->IsPlayer() || collideWith->IsPlayer() && CPad::GetPad(0)->ArePlayerControlsDisabled());
}

static void
PassOnMission(CPed *ped, CPed *collideWith, int &waitTime)
{
	if (WalksByItself(collideWith)) {
		float seekPosDist = (ped->GetPosition() - ped->m_vecSeekPos).MagnitudeSqr2D();
		LetNearestCrossFirst(ped, collideWith, seekPosDist, waitTime);
	} else if (collideWith->m_nMoveState == PEDMOVE_STILL) {
		ped->SetDirectionToWalkAroundObject(collideWith);
	}
}

static bool
TurnsAwayPeacefully(CPed *ped, CPed *collideWith)
{
	return collideWith->m_pedStats->m_fear <= 100 - ped->m_pedStats->m_temper
#ifdef VC_PED_PORTS
		|| collideWith->IsPlayer() || CTimer::GetTimeInMilliseconds() < ped->m_nPedStateTimer
#endif						
		;
}

static void
TurnAwayOrPunch(CPed *ped, CPed *collideWith, const CVector &posDiff, bool heIsMissionChar)
{
	if (ped->m_pedStats != collideWith->m_pedStats) {

		if (TurnsAwayPeacefully(ped, collideWith)) {

			TurnAwayFromPed(ped, collideWith, posDiff);
		} else {
			ped->SetLookFlag(collideWith, false);
			ped->TurnBody();
			CAnimBlendAssociation *animAssoc = CAnimManager::BlendAnimation(ped->GetClump(), ASSOCGRP_STD, ANIM_STD_PARTIAL_PUNCH, 8.0f);
			animAssoc->flags |= ASSOC_FADEOUTWHENDONE;
#ifdef VC_PED_PORTS
			ped->m_nPedStateTimer = CTimer::GetTimeInMilliseconds() + 2000;
#endif
			PunchWhoIsInTheWay(collideWith, posDiff, heIsMissionChar);
		}
	}
}

static bool
IsHardToKnockDown(CPed *ped, bool isMissionChar)
{
	return ped->m_pedStats->m_defendWeakness <= 1.5f || isMissionChar;
}

static bool
KeepsStanding(CPed *ped, CPed *collideWith, bool heIsMissionChar)
{
	return IsHardToKnockDown(collideWith, heIsMissionChar)
#ifdef VC_PED_PORTS
		|| ped->m_pedStats->m_defendWeakness <= collideWith->m_pedStats->m_defendWeakness
#endif
		;
}

static bool
LetsOtherPass(CPed *ped, CPed *collideWith, bool heIsMissionChar, bool weAreMissionChar)
{
	return CanLetOtherPass(ped, heIsMissionChar, weAreMissionChar)
#ifdef VC_PED_PORTS
		|| ped->m_objective == OBJECTIVE_FOLLOW_CHAR_IN_FORMATION && ped->m_pedInObjective == collideWith
		|| collideWith->m_objective == OBJECTIVE_FOLLOW_CHAR_IN_FORMATION && collideWith->m_pedInObjective == ped
#endif			
		;
}

#ifndef VC_PED_PORTS
static bool
HasReachedItsPed(CPed *ped, CPed *collideWith)
{
	return ped->m_pedInObjective && collideWith == ped->m_pedInObjective;
}
#endif

#ifdef VC_PED_PORTS
static bool
HasReachedItsPedOrRival(CPed *ped, CPed *collideWith)
{
	return ped->m_pedInObjective && (collideWith == ped->m_pedInObjective || collideWith->m_pedInObjective == ped->m_pedInObjective);
}
#endif

static void
PassOrStepAside(CPed *ped, CPed *collideWith, bool weAreMissionChar, int &waitTime)
{
	if (IsSentByMission(ped, weAreMissionChar)) {
		PassOnMission(ped, collideWith, waitTime);
	} else {
		WalkAroundOrStepAside(ped, collideWith, weAreMissionChar);
	}
}

static void
GiveWayOrGoAround(CPed *ped, CPed *collideWith, bool weAreMissionChar, bool heIsMissionChar)
{
	int waitTime = 0;

	if (CTimer::GetTimeInMilliseconds() > ped->m_nPedStateTimer) {

		if (GivesWayTo(collideWith, weAreMissionChar, heIsMissionChar)) {

			PassOrStepAside(ped, collideWith, weAreMissionChar, waitTime);
		} else {
			GoAroundOrAttack(ped, collideWith, weAreMissionChar);
			ped->m_nPedStateTimer = CTimer::GetTimeInMilliseconds() + CGeneral::GetRandomNumberInRange(250, 450);
		}
	}
}

// Two peds that bump into each other: who belongs to a mission, and who looks at the other one
struct PedMeeting
{
	bool weAreMissionChar;
	bool heIsMissionChar;
	bool weDontLookToHim;
	bool heLooksToUs;
};

static void
MakeRoomOrTurnAway(CPed *ped, CPed *collideWith, const CVector &posDiff, const PedMeeting &meeting)
{
#ifdef VC_PED_PORTS
	if (HasReachedItsPedOrRival(ped, collideWith) && CTimer::GetTimeInMilliseconds() > ped->m_nPedStateTimer) {
#else
	if (HasReachedItsPed(ped, collideWith) && CTimer::GetTimeInMilliseconds() > ped->m_nPedStateTimer) {
#endif
		MakeRoomIfSeen(ped, collideWith, meeting.heLooksToUs);
	} else if (meeting.weDontLookToHim && ped->IsPedInControl()) {

		TurnAwayOrPunch(ped, collideWith, posDiff, meeting.heIsMissionChar);
	}
}

static void
BumpWhileWalking(CPed *ped, CPed *collideWith, const CVector &posDiff, const PedMeeting &meeting)
{
	if (IsSlowEnoughToGiveWay(ped)
		&& LetsOtherPass(ped, collideWith, meeting.heIsMissionChar, meeting.weAreMissionChar)) {

		if (IsToldToGoToPed(ped)) {

			GiveWayOrGoAround(ped, collideWith, meeting.weAreMissionChar, meeting.heIsMissionChar);
		} else {
			MakeRoomOrTurnAway(ped, collideWith, posDiff, meeting);
		}
	} else if (KeepsStanding(ped, collideWith, meeting.heIsMissionChar)) {
		PushStrongPed(ped, collideWith, posDiff, meeting.heLooksToUs);
	} else {
		KnockDownWeakPed(ped, collideWith, posDiff, meeting.heLooksToUs);
	}
}

void
CPed::CollideWithPed(CPed *collideWith)
{
	bool weAreMissionChar = CharCreatedBy == MISSION_CHAR;
	bool heIsMissionChar = collideWith->CharCreatedBy == MISSION_CHAR;
	CVector posDiff = collideWith->GetPosition() - GetPosition();

	if (!weAreMissionChar && IsPlayerOnPhone(collideWith)) {
		FleeFromPlayer(this, collideWith);
		return;
	}

	bool weDontLookToHim = DotProduct(posDiff, GetForward()) > 0.0f;
	bool heLooksToUs = DotProduct(posDiff, collideWith->GetForward()) < 0.0f;

	if (IsWalkingSomewhere(this)) {

		BumpWhileWalking(this, collideWith, posDiff, { weAreMissionChar, heIsMissionChar, weDontLookToHim, heLooksToUs });
	} else {
		if (!IsPedInControl())
			return;

		if (IsStandingStill(collideWith))
			return;

		ReactWhileStanding(this, collideWith, weAreMissionChar, heLooksToUs);
	}

	if (IsPlayer()) {
		LookAtPed(this, collideWith);
	}
}
