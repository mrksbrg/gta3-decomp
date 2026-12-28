#include "common.h"

#include "World.h"
#include "PlayerPed.h"
#include "CopPed.h"
#include "Wanted.h"
#include "DMAudio.h"
#include "ModelIndices.h"
#include "Vehicle.h"
#include "RpAnimBlend.h"
#include "AnimBlendAssociation.h"
#include "General.h"
#include "ZoneCull.h"
#include "PathFind.h"
#include "RoadBlocks.h"
#include "CarCtrl.h"
#include "Renderer.h"
#include "Camera.h"

CCopPed::CCopPed(eCopType copType) : CPed(PEDTYPE_COP)
{
	m_nCopType = copType;
	switch (copType) {
	case COP_STREET:
		SetModelIndex(MI_COP);
		GiveWeapon(WEAPONTYPE_COLT45, 1000);
		m_currentWeapon = WEAPONTYPE_UNARMED;
		m_fArmour = 0.0f;
		m_wepSkills = 208; /* TODO: what is this? seems unused */
		m_wepAccuracy = 60;
		break;
	case COP_FBI:
		SetModelIndex(MI_FBI);
		GiveWeapon(WEAPONTYPE_COLT45, 1000);
		GiveWeapon(WEAPONTYPE_AK47, 1000);
		SetCurrentWeapon(WEAPONTYPE_AK47);
		m_fArmour = 100.0f;
		m_wepSkills = 176; /* TODO: what is this? seems unused */
		m_wepAccuracy = 76;
		break;
	case COP_SWAT:
		SetModelIndex(MI_SWAT);
		GiveWeapon(WEAPONTYPE_COLT45, 1000);
		GiveWeapon(WEAPONTYPE_UZI, 1000);
		SetCurrentWeapon(WEAPONTYPE_UZI);
		m_fArmour = 50.0f;
		m_wepSkills = 32; /* TODO: what is this? seems unused */
		m_wepAccuracy = 68;
		break;
	case COP_ARMY:
		SetModelIndex(MI_ARMY);
		GiveWeapon(WEAPONTYPE_COLT45, 1000);
		GiveWeapon(WEAPONTYPE_M16, 1000);
		GiveWeapon(WEAPONTYPE_GRENADE, 10);
		SetCurrentWeapon(WEAPONTYPE_M16);
		m_fArmour = 100.0f;
		m_wepSkills = 32; /* TODO: what is this? seems unused */
		m_wepAccuracy = 84;
		break;
	default:
		break;
	}
	m_bIsInPursuit = false;
	field_1350 = 1;
	m_bIsDisabledCop = false;
	m_fAbseilPos = 0.0f;
	m_attackTimer = 0;
	m_bBeatingSuspect = false;
	m_bStopAndShootDisabledZone = false;
	m_bZoneDisabled = false;
	field_1364 = -1;
	SetWeaponLockOnTarget(nil);

	// VC also initializes in here, but as nil
#ifdef FIX_BUGS
	m_nRoadblockNode = -1;
#endif
}

CCopPed::~CCopPed()
{
	ClearPursuit();
}

static bool
CanBeArrested(CPed *player)
{
	return player->m_nPedState != PED_DIE && player->m_nPedState != PED_DEAD && player->m_nPedState != PED_ARRESTED;
}

static void
SayArrest(CCopPed *cop)
{
	switch (cop->m_nCopType) {
		case COP_FBI:
			cop->Say(SOUND_PED_ARREST_FBI);
			break;
		case COP_SWAT:
			cop->Say(SOUND_PED_ARREST_SWAT);
			break;
		default:
			cop->Say(SOUND_PED_ARREST_COP);
			break;
	}
}

// Parameter should always be CPlayerPed, but it seems they considered making civilians arrestable at some point
void
CCopPed::SetArrestPlayer(CPed *player)
{
	if (!IsPedInControl() || !player)
		return;

	SayArrest(this);
	if (player->EnteringCar()) {
		if (CTimer::GetTimeInMilliseconds() > m_nPedStateTimer)
			return;

		// why?
		player->bGonnaKillTheCarJacker = true;

		// Genius
		FindPlayerPed()->m_bCanBeDamaged = false;
		((CPlayerPed*)player)->m_pArrestingCop = this;
		this->RegisterReference((CEntity**) &((CPlayerPed*)player)->m_pArrestingCop);

	} else if (CanBeArrested(player)) {
		player->m_nLastPedState = player->m_nPedState;
		player->SetPedState(PED_ARRESTED);

		FindPlayerPed()->m_bCanBeDamaged = false;
		((CPlayerPed*)player)->m_pArrestingCop = this;
		this->RegisterReference((CEntity**) &((CPlayerPed*)player)->m_pArrestingCop);
	}

	SetPedState(PED_ARREST_PLAYER);
	SetObjective(OBJECTIVE_NONE);
	m_prevObjective = OBJECTIVE_NONE;
	bIsPointingGunAt = false;
	m_pSeekTarget = player;
	m_pSeekTarget->RegisterReference((CEntity**) &m_pSeekTarget);
	SetCurrentWeapon(WEAPONTYPE_COLT45);
	if (player->InVehicle()) {
		player->m_pMyVehicle->m_nNumGettingIn = 0;
		player->m_pMyVehicle->m_nGettingInFlags = 0;
		player->m_pMyVehicle->bIsHandbrakeOn = true;
		player->m_pMyVehicle->SetStatus(STATUS_PLAYER_DISABLED);
	}
	if (GetWeapon()->m_eWeaponType == WEAPONTYPE_UNARMED)
		SetCurrentWeapon(WEAPONTYPE_COLT45);
}

static void
ReturnFromPursuit(CCopPed *cop, CWanted *wanted)
{
	if (!cop->m_pMyVehicle || wanted->GetWantedLevel() != 0)  {
		if (cop->m_pMyVehicle && (cop->m_pMyVehicle->GetPosition() - cop->GetPosition()).MagnitudeSqr() < sq(5.0f)) {
			cop->m_nLastPedState = PED_IDLE;
			cop->SetSeek((CEntity*)cop->m_pMyVehicle, 2.5f);
		} else {
			cop->m_nLastPedState = PED_WANDER_PATH;
			cop->SetFindPathAndFlee(FindPlayerPed()->GetPosition(), 10000, true);
		}
	} else {
		cop->SetObjective(OBJECTIVE_ENTER_CAR_AS_DRIVER, cop->m_pMyVehicle);
	}
}

static void
LeavePursuitList(CCopPed *cop, CWanted *wanted)
{
	int ourCopId = 0;
	bool foundMyself = false;
	int biggestCopId = 0;
	for (int i = 0; i < Max(wanted->m_MaxCops, wanted->m_CurrentCops); ++i)  {
		if (!foundMyself && wanted->m_pCops[i] == cop) {
			wanted->m_pCops[i] = nil;
			--wanted->m_CurrentCops;
			foundMyself = true;
			ourCopId = i;
			biggestCopId = i;
		} else {
			if (wanted->m_pCops[i])
				biggestCopId = i;
		}
	}
	if (foundMyself && biggestCopId > ourCopId) {
		wanted->m_pCops[ourCopId] = wanted->m_pCops[biggestCopId];
		wanted->m_pCops[biggestCopId] = nil;
	}
}

void
CCopPed::ClearPursuit(void)
{
	CPlayerPed *player = FindPlayerPed();
	if (!player)
		return;

	CWanted *wanted = player->m_pWanted;
	if (!m_bIsInPursuit)
		return;

	m_bIsInPursuit = false;
	LeavePursuitList(this, wanted);
	m_objective = OBJECTIVE_NONE;
	m_prevObjective = OBJECTIVE_NONE;
	m_nLastPedState = PED_NONE;
	bIsRunning = false;
	bNotAllowedToDuck = false;
	bKindaStayInSamePlace = false;
	m_bStopAndShootDisabledZone = false;
	m_bZoneDisabled = false;
	ClearObjective();
	if (IsPedInControl()) {
		ReturnFromPursuit(this, wanted);
	}
}

// TODO: I don't know why they needed that parameter.
void
CCopPed::SetPursuit(bool ignoreCopLimit)
{
	CWanted *wanted = FindPlayerPed()->m_pWanted;
	if (m_bIsInPursuit || !IsPedInControl())
		return;

	if (wanted->m_CurrentCops < wanted->m_MaxCops || ignoreCopLimit) {
		for (int i = 0; i < wanted->m_MaxCops; ++i) {
			if (!wanted->m_pCops[i]) {
				m_bIsInPursuit = true;
				++wanted->m_CurrentCops;
				wanted->m_pCops[i] = this;
				break;
			}
		}
		if (m_bIsInPursuit) {
			ClearObjective();
			m_prevObjective = OBJECTIVE_NONE;
			SetObjective(OBJECTIVE_KILL_CHAR_ON_FOOT, FindPlayerPed());
			SetObjectiveTimer(0);
			bNotAllowedToDuck = true;
			bIsRunning = true;
			m_bStopAndShootDisabledZone = false;
		}
	}
}

static bool
HasSuspectGivenUp(CPed *suspect)
{
	return suspect && (suspect->m_nPedState == PED_ARRESTED || suspect->DyingOrDead() || suspect->EnteringCar());
}

static bool
IsInSameVehicle(CPed *suspect, CPed *cop)
{
	return suspect->bInVehicle && cop->m_pMyVehicle && suspect->m_pMyVehicle == cop->m_pMyVehicle;
}

static void
AimAtSuspect(CCopPed *cop, CPed *suspect)
{
	CAnimBlendAssociation *arrestAssoc = RpAnimBlendClumpGetAssociation(cop->GetClump(), ANIM_STD_ARREST);
	if (!arrestAssoc || arrestAssoc->blendDelta < 0.0f)
		CAnimManager::BlendAnimation(cop->GetClump(), ASSOCGRP_STD, ANIM_STD_ARREST, 4.0f);

	CVector suspMidPos;
	suspect->m_pedIK.GetComponentPosition(suspMidPos, PED_MID);
	cop->m_fRotationDest = CGeneral::GetRadianAngleBetweenPoints(suspMidPos.x, suspMidPos.y,
		cop->GetPosition().x, cop->GetPosition().y);

	cop->m_fRotationCur = cop->m_fRotationDest;
	cop->SetOrientation(0.0f, 0.0f, cop->m_fRotationCur);
}

void
CCopPed::ArrestPlayer(void)
{
	m_pVehicleAnim = nil;
	CPed *suspect = (CPed*)m_pSeekTarget;
	if (suspect) {
		if (suspect->CanSetPedState())
			suspect->SetPedState(PED_ARRESTED);

		if (IsInSameVehicle(suspect, this)) {

			// BUG? I will never understand why they used LINE_UP_TO_CAR_2...
			LineUpPedWithCar(LINE_UP_TO_CAR_2);
		}

		if (HasSuspectGivenUp(suspect)) {

			AimAtSuspect(this, suspect);
		} else {
			ClearPursuit();
		}
	} else {
		ClearPursuit();
	}
}

static void
CheckForCarAlarm(CCopPed *cop, CVehicle *playerVeh)
{
	if (playerVeh->IsAlarmOn()) {
		if ((playerVeh->GetPosition() - cop->GetPosition()).MagnitudeSqr() < sq(20.0f))
			FindPlayerPed()->SetWantedLevelNoDrop(1);
	}
}

static bool
IsGettingIntoCar(CCopPed *cop)
{
	return (cop->m_objective == OBJECTIVE_ENTER_CAR_AS_DRIVER || cop->m_objective == OBJECTIVE_ENTER_CAR_AS_PASSENGER);
}

static void
CheckForStolenPoliceCar(CCopPed *cop)
{
	CPlayerPed *player = FindPlayerPed();
	if (IsGettingIntoCar(cop)
		&& player->m_pWanted->GetWantedLevel() == 0) {

		if (player->m_pMyVehicle
#ifdef FIX_BUGS
			&& cop->m_pMyVehicle == player->m_pMyVehicle
#endif
			&& player->m_pMyVehicle->bIsLawEnforcer)
			player->SetWantedLevelNoDrop(1);
	}
}

void
CCopPed::ScanForCrimes(void)
{
	CVehicle *playerVeh = FindPlayerVehicle();

	// Look for car alarms
	if (playerVeh && playerVeh->IsCar()) {
		CheckForCarAlarm(this, playerVeh);
	}

	// Look for stolen cop cars
	if (!m_bIsInPursuit) {
		CheckForStolenPoliceCar(this);
	}
}

static void
ShootFromRoadblock(CCopPed *cop, CPhysical *playerOrHisVeh)
{
	CWeaponInfo *weaponInfo = CWeaponInfo::GetWeaponInfo(cop->GetWeapon()->m_eWeaponType);
	CVector gunPos = weaponInfo->m_vecFireOffset;
	cop->TransformToNode(gunPos, PED_HANDR);

	CColPoint foundCol;
	CEntity *foundEnt;
	if (!CWorld::ProcessLineOfSight(gunPos, playerOrHisVeh->GetPosition(), foundCol, foundEnt,
		false, true, false, false, true, false, false)
		|| foundEnt && foundEnt == playerOrHisVeh) {
		cop->SetWeaponLockOnTarget(playerOrHisVeh);
		cop->SetAttack(playerOrHisVeh);
		cop->SetShootTimer(CGeneral::GetRandomNumberInRange(500, 1000));
	}
	cop->SetAttackTimer(CGeneral::GetRandomNumberInRange(200, 300));
}

static void
LeaveRoadblockForTarget(CCopPed *cop, CPhysical *playerOrHisVeh, const CVector &targetDist)
{
	CAnimBlendAssociation* crouchShootAssoc = RpAnimBlendClumpGetAssociation(cop->GetClump(), ANIM_STD_RBLOCK_SHOOT);
	if (crouchShootAssoc)
		crouchShootAssoc->blendDelta = -1000.0f;

	// Target is coming onto us
	if (DotProduct(playerOrHisVeh->m_vecMoveSpeed, targetDist) > 0.0f) {
		cop->m_bIsDisabledCop = false;
		cop->bKindaStayInSamePlace = false;
		cop->bNotAllowedToDuck = false;
		cop->bDuckAndCover = false;
		cop->SetPursuit(false);
		cop->SetObjective(OBJECTIVE_KILL_CHAR_ANY_MEANS, FindPlayerPed());
	}
}

static void
LeaveDisabledZone(CCopPed *cop)
{
	cop->m_bZoneDisabled = false;
	cop->m_bIsDisabledCop = false;
	cop->m_bStopAndShootDisabledZone = false;
	cop->bKindaStayInSamePlace = false;
	cop->bCrouchWhenShooting = false;
	cop->bDuckAndCover = false;
	cop->ClearPursuit();
}

static void
GetIntoPoliceCar(CCopPed *cop)
{
	if (cop->m_pMyVehicle->pDriver) {
		if (cop->m_pMyVehicle->pDriver->m_nPedType == PEDTYPE_COP) {
			if (cop->m_objective != OBJECTIVE_ENTER_CAR_AS_PASSENGER)
				cop->SetObjective(OBJECTIVE_ENTER_CAR_AS_PASSENGER, cop->m_pMyVehicle);
		} else if (cop->m_pMyVehicle->pDriver->IsPlayer()) {
			FindPlayerPed()->SetWantedLevelNoDrop(1);
		}
	} else if (cop->m_objective != OBJECTIVE_ENTER_CAR_AS_DRIVER) {
		cop->SetObjective(OBJECTIVE_ENTER_CAR_AS_DRIVER, cop->m_pMyVehicle);
	}
}

static void
GoBackToPoliceCar(CCopPed *cop)
{
	if (cop->m_pMyVehicle->IsLawEnforcementVehicle()) {
		GetIntoPoliceCar(cop);
	} else {
		cop->m_pMyVehicle = nil;
		cop->ClearObjective();
		cop->SetWanderPath(CGeneral::GetRandomNumber() & 7);
	}
}

static void
EnterDisabledZone(CCopPed *cop)
{
	cop->m_bZoneDisabled = true;
	cop->m_bIsDisabledCop = true;
#ifdef FIX_BUGS
	cop->m_nRoadblockNode = -1;
#else
	cop->m_nRoadblockNode = 0;
#endif
	cop->bKindaStayInSamePlace = true;
	cop->bIsRunning = false;
	cop->bNotAllowedToDuck = false;
	cop->bCrouchWhenShooting = false;
	cop->SetIdle();
	cop->ClearObjective();
	cop->ClearPursuit();
	cop->m_prevObjective = OBJECTIVE_NONE;
	cop->m_nLastPedState = PED_NONE;
	cop->SetAttackTimer(0);

	// Safe distance for disabled zone? Or to just make game easier?
	if (cop->m_fDistanceToTarget > 15.0f)
		cop->m_bStopAndShootDisabledZone = true;
}

static void
GoBackToDuty(CCopPed *cop)
{
	if (cop->m_bIsInPursuit && cop->m_nPedState != PED_AIM_GUN)
		cop->ClearPursuit();

	cop->m_bIsDisabledCop = false;
	cop->bKindaStayInSamePlace = false;
	cop->bNotAllowedToDuck = false;
	cop->bCrouchWhenShooting = false;
	cop->bIsDucking = false;
	cop->bDuckAndCover = false;
	if (cop->m_pMyVehicle)
		cop->SetObjective(OBJECTIVE_ENTER_CAR_AS_DRIVER, cop->m_pMyVehicle);
}

static void
LetFastPlayerGo(CCopPed *cop, CWanted *wanted)
{
	if (cop->m_bBeatingSuspect) {
		--wanted->m_CopsBeatingSuspect;
		cop->m_bBeatingSuspect = false;
	}
	if (cop->m_fDistanceToTarget * FindPlayerSpeed().Magnitude() > 4.0f)
		cop->ClearPursuit();
}

static void
GuardRoadblock(CCopPed *cop, CPhysical *playerOrHisVeh)
{
	// VC checks for != nil compared to buggy behaviour of III. I check for != -1 here.
#ifdef VC_PED_PORTS
	float dotProd;
	if (cop->m_nRoadblockNode != -1) {
		CTreadable *roadBlockRoad = ThePaths.m_mapObjects[CRoadBlocks::RoadBlockObjects[cop->m_nRoadblockNode]];
		dotProd = DotProduct2D(playerOrHisVeh->GetPosition() - roadBlockRoad->GetPosition(), cop->GetPosition() - roadBlockRoad->GetPosition());
	} else
		dotProd = -1.0f;

	if(dotProd >= 0.0f) {
#else
	
#ifndef FIX_BUGS
	float copRoadDotProd, targetRoadDotProd;
#else
	float copRoadDotProd = 1.0f, targetRoadDotProd = 1.0f;
	if (cop->m_nRoadblockNode != -1)
#endif
	{
		CTreadable* roadBlockRoad = ThePaths.m_mapObjects[CRoadBlocks::RoadBlockObjects[cop->m_nRoadblockNode]];
		CVector2D roadFwd = roadBlockRoad->GetForward();
		copRoadDotProd = DotProduct2D(cop->GetPosition() - roadBlockRoad->GetPosition(), roadFwd);
		targetRoadDotProd = DotProduct2D(playerOrHisVeh->GetPosition() - roadBlockRoad->GetPosition(), roadFwd);
	}
	// Roadblock may be towards road's fwd or opposite, so check both
	if ((copRoadDotProd >= 0.0f || targetRoadDotProd >= 0.0f)
		&& (copRoadDotProd <= 0.0f || targetRoadDotProd <= 0.0f)) {
#endif
		cop->bIsPointingGunAt = true;
	} else {
		cop->m_bIsDisabledCop = false;
		cop->bKindaStayInSamePlace = false;
		cop->bNotAllowedToDuck = false;
		cop->bCrouchWhenShooting = false;
		cop->bIsDucking = false;
		cop->bDuckAndCover = false;
		cop->SetPursuit(false);
	}
}

static bool
IsNearStoppedPlayer(CCopPed *cop)
{
	return cop->m_fDistanceToTarget < 5.0f
		&& (!FindPlayerVehicle() || FindPlayerVehicle()->m_vecMoveSpeed.MagnitudeSqr() < sq(1.f/200.f));
}

static bool
IsFreeToWatchRoadblock(CCopPed *cop)
{
	return cop->m_nPedState != PED_ATTACK && cop->m_nPedState != PED_FIGHT && !cop->m_bZoneDisabled;
}

static void
WatchRoadblock(CCopPed *cop, CPhysical *playerOrHisVeh)
{
	if (IsFreeToWatchRoadblock(cop)) {
		CVector targetDist = playerOrHisVeh->GetPosition() - cop->GetPosition();
		if (cop->m_fDistanceToTarget > 30.0f) {
			LeaveRoadblockForTarget(cop, playerOrHisVeh, targetDist);
		} else if (IsNearStoppedPlayer(cop)) {
			cop->m_bIsDisabledCop = false;
			cop->bKindaStayInSamePlace = false;
			cop->bNotAllowedToDuck = false;
			cop->bDuckAndCover = false;
		} else {
			GuardRoadblock(cop, playerOrHisVeh);
		}
	}
}

static bool
NeedsNoGun(CCopPed *cop, int wantedLevel)
{
	return wantedLevel == 1 && cop->GetWeapon()->m_eWeaponType != WEAPONTYPE_UNARMED && !FindPlayerPed()->m_pCurrentPhysSurface;
}

static void
ChooseWeaponForChase(CCopPed *cop, int wantedLevel)
{
	if (wantedLevel > 1 && cop->GetWeapon()->m_eWeaponType == WEAPONTYPE_UNARMED)
		cop->SetCurrentWeapon(WEAPONTYPE_COLT45);
	else if (NeedsNoGun(cop, wantedLevel)) {
		// i.e. if player is on top of car, cop will still use colt45.
		cop->SetCurrentWeapon(WEAPONTYPE_UNARMED);
	}

}

static void
SendFarthestCopAway(CCopPed *cop, CCopPed *copFarthestToTarget, float copFarthestToTargetDist, bool tooMany)
{
	if (copFarthestToTarget && tooMany) {
		if (copFarthestToTarget == cop && cop->m_fDistanceToTarget > 10.0f) {
			cop->ClearPursuit();
		} else if(copFarthestToTargetDist > 10.0f)
			copFarthestToTarget->ClearPursuit();
	}
}

static bool
IsNearEnoughForPursuit(CCopPed *cop, CCopPed *copFarthestToTarget, float copFarthestToTargetDist)
{
	return cop->m_fDistanceToTarget <= 10.0f || copFarthestToTarget && cop->m_fDistanceToTarget < copFarthestToTargetDist;
}

static void
TakePlaceOfFarthestCop(CCopPed *cop, CCopPed *copFarthestToTarget, float copFarthestToTargetDist)
{
	if (IsNearEnoughForPursuit(cop, copFarthestToTarget, copFarthestToTargetDist)) {
		if (copFarthestToTarget && copFarthestToTargetDist > 10.0f)
			copFarthestToTarget->ClearPursuit();

		cop->SetPursuit(true);
	}
}

static void
FindFarthestCop(CWanted *wanted, int numCops, CCopPed *&copFarthestToTarget, float &copFarthestToTargetDist)
{
	for (int i = 0; i < numCops; i++) {
		CCopPed *cop = wanted->m_pCops[i];
		if (cop && cop->m_fDistanceToTarget > copFarthestToTargetDist) {
			copFarthestToTargetDist = cop->m_fDistanceToTarget;
			copFarthestToTarget = wanted->m_pCops[i];
		}
	}
}

static bool
IsChasingIntoForbiddenZone(CCopPed *cop)
{
	return CCullZones::NoPolice() && cop->m_bIsInPursuit && !cop->m_bIsDisabledCop;
}

static void
EnterOrLeaveDisabledZone(CCopPed *cop)
{
	if (IsChasingIntoForbiddenZone(cop)) {
		if (cop->bHitSomethingLastFrame) {
			EnterDisabledZone(cop);
		}
	} else if (cop->m_bZoneDisabled && !CCullZones::NoPolice()) {
		LeaveDisabledZone(cop);
	}
}

static bool
IsCriminalInControl(CPed *nearPed)
{
	return (nearPed->m_nPedType == PEDTYPE_CRIMINAL || nearPed->IsGangMember())
		&& nearPed->IsPedInControl();
}

static bool
IsFleeingFromCop(CPed *nearPed)
{
	return nearPed->m_fleeFrom && nearPed->m_fleeFrom->IsPed() &&
		((CPed*)nearPed->m_fleeFrom)->m_nPedType == PEDTYPE_COP;
}

#ifdef VC_PED_PORTS
static void
ChaseNearCriminal(CCopPed *cop)
{
	if (cop->m_objective != OBJECTIVE_KILL_CHAR_ON_FOOT && cop->CharCreatedBy == RANDOM_CHAR) {
		for (int i = 0; i < cop->m_numNearPeds; i++) {
			CPed *nearPed = cop->m_nearPeds[i];
			if (nearPed->CharCreatedBy == RANDOM_CHAR) {
				if (IsCriminalInControl(nearPed)) {

					bool anotherCopChasesHim = false;
					if (nearPed->m_nPedState == PED_FLEE_ENTITY) {
						if (IsFleeingFromCop(nearPed)) {
							anotherCopChasesHim = true;
						}
					}
					if (!anotherCopChasesHim) {
						cop->SetObjective(OBJECTIVE_KILL_CHAR_ON_FOOT, nearPed);
						nearPed->SetObjective(OBJECTIVE_FLEE_CHAR_ON_FOOT_TILL_SAFE, cop);
						nearPed->bBeingChasedByPolice = true;
						return;
					}
				}
			}
		}
	}
}
#endif

static void
JoinCrowdedPursuit(CCopPed *cop, CWanted *wanted)
{
	CCopPed *copFarthestToTarget = nil;
	float copFarthestToTargetDist = cop->m_fDistanceToTarget;

	int oldCopNum = wanted->m_CurrentCops;
	int maxCops = wanted->m_MaxCops;
				
	FindFarthestCop(wanted, Max(maxCops, oldCopNum), copFarthestToTarget, copFarthestToTargetDist);

	if (cop->m_bIsInPursuit) {
		SendFarthestCopAway(cop, copFarthestToTarget, copFarthestToTargetDist, oldCopNum > maxCops);
	} else {
		if (oldCopNum < maxCops) {
			cop->SetPursuit(true);
		} else {
			TakePlaceOfFarthestCop(cop, copFarthestToTarget, copFarthestToTargetDist);
		}
	}
}

static void
TakePartInPursuit(CCopPed *cop, CWanted *wanted, int wantedLevel)
{
	if (!cop->m_bIsInPursuit || wanted->m_CurrentCops > wanted->m_MaxCops) {
		JoinCrowdedPursuit(cop, wanted);
	} else
		cop->SetPursuit(false);

	if (!cop->m_bIsInPursuit)
		return;

	ChooseWeaponForChase(cop, wantedLevel);
	if (FindPlayerVehicle()) {
		LetFastPlayerGo(cop, wanted);
	}
}

static void
StandAtRoadblock(CCopPed *cop, CPhysical *playerOrHisVeh)
{
	float weaponRange = CWeaponInfo::GetWeaponInfo(cop->GetWeapon()->m_eWeaponType)->m_fRange;
	cop->SetLookFlag(playerOrHisVeh, true);
	cop->TurnBody();
	cop->SetCurrentWeapon(WEAPONTYPE_COLT45);
	if (!cop->bIsDucking) {
		if (cop->m_attackTimer >= CTimer::GetTimeInMilliseconds()) {
			WatchRoadblock(cop, playerOrHisVeh);
		} else {
			if (cop->m_fDistanceToTarget < weaponRange) {
				ShootFromRoadblock(cop, playerOrHisVeh);
			}
			cop->SetMoveState(PEDMOVE_STILL);
		}
	}
}

static void
GoOnPatrol(CCopPed *cop)
{
	if (!cop->m_bIsDisabledCop || cop->m_bZoneDisabled) {
		if (cop->m_nPedState != PED_AIM_GUN) {
			if (cop->m_bIsInPursuit)
				cop->ClearPursuit();

			if (cop->IsPedInControl()) {
				// Entering the vehicle
				if (cop->m_pMyVehicle && !cop->bInVehicle) {
					GoBackToPoliceCar(cop);
				}
#ifdef VC_PED_PORTS
				else {
					ChaseNearCriminal(cop);
				}
#endif
			}
		}
	} else {
		GoBackToDuty(cop);
	}
}

void
CCopPed::CopAI(void)
{
	CWanted *wanted = FindPlayerPed()->m_pWanted;
	int wantedLevel = wanted->GetWantedLevel();
	CPhysical *playerOrHisVeh = FindPlayerVehicle() ? (CPhysical*)FindPlayerVehicle() : (CPhysical*)FindPlayerPed();

	if (wanted->m_bIgnoredByEveryone || wanted->m_bIgnoredByCops) {
		if (m_nPedState != PED_ARREST_PLAYER)
			ClearPursuit();

		return;
	}
	EnterOrLeaveDisabledZone(this);
	if (wantedLevel > 0) {
		if (!m_bIsDisabledCop) {
			TakePartInPursuit(this, wanted, wantedLevel);
			return;
		}
		StandAtRoadblock(this, playerOrHisVeh);
	} else {
		GoOnPatrol(this);
	}
}

static void
SayPursuit(CCopPed *cop)
{
	switch (cop->m_nCopType) {
		case COP_FBI:
			cop->Say(SOUND_PED_PURSUIT_FBI);
			break;
		case COP_SWAT:
			cop->Say(SOUND_PED_PURSUIT_SWAT);
			break;
		case COP_ARMY:
			cop->Say(SOUND_PED_PURSUIT_ARMY);
			break;
		default:
			cop->Say(SOUND_PED_PURSUIT_COP);
			break;
	}
}

static bool
IsReadyToPatrol(CCopPed *cop)
{
	return cop->m_pMyVehicle->pDriver == cop && cop->m_pMyVehicle->AutoPilot.m_nCarMission == MISSION_NONE &&
		cop->CanPedDriveOff() && cop->m_pMyVehicle->VehicleCreatedBy != MISSION_VEHICLE;
}

static void
DriveOffOnPatrol(CCopPed *cop)
{
	if (IsReadyToPatrol(cop)) {

		CCarCtrl::JoinCarWithRoadSystem(cop->m_pMyVehicle);
		cop->m_pMyVehicle->AutoPilot.m_nCarMission = MISSION_CRUISE;
		cop->m_pMyVehicle->AutoPilot.m_nDrivingStyle = DRIVINGSTYLE_STOP_FOR_CARS;
		cop->m_pMyVehicle->AutoPilot.m_nCruiseSpeed = 17;
	}
}

static bool
CanArrestNearPlayer(CCopPed *cop, CPlayerPed *player)
{
	return player->m_nPedState == PED_ARRESTED || player->m_nPedState == PED_ENTER_CAR ||
		(player->m_nPedState == PED_CARJACK && cop->m_fDistanceToTarget < 1.3f);
}

static bool
IsCloseToChasedPlayer(CCopPed *cop, CPlayerPed *player)
{
	return cop->m_objective == OBJECTIVE_KILL_CHAR_ON_FOOT && cop->m_fDistanceToTarget < 2.5f && player;
}

static void
ArrestOrGiveUp(CCopPed *cop, CPlayerPed *player)
{
	if (IsCloseToChasedPlayer(cop, player)) {
		if (CanArrestNearPlayer(cop, player)) {
			cop->SetArrestPlayer(player);
		} else
			cop->RestorePreviousState();
	} else {
		cop->RestorePreviousState();
	}
}

static bool
RemoveIfNotSeen(CCopPed *cop)
{
	bool dontShoot = false;
	if (cop->GetIsOnScreen() && CRenderer::IsEntityCullZoneVisible(cop)) {
		if (((CTimer::GetFrameCounter() + cop->m_randomSeed) & 0x1F) == 17) {
			CEntity *foundBuilding = nil;
			CColPoint foundCol;
			CVector lookPos = cop->GetPosition() + CVector(0.0f, 0.0f, 0.7f);
			CVector camPos = TheCamera.GetGameCamPosition();
			CWorld::ProcessLineOfSight(camPos, lookPos, foundCol, foundBuilding,
				true, false, false, false, false, false, false);

			// He's at least 15.0 far, in disabled zone, collided into somewhere (that's why m_bStopAndShootDisabledZone set),
			// and now has building on front of him. He's stupid, we don't need him.
			if (foundBuilding) {
				cop->FlagToDestroyWhenNextProcessed();
				dontShoot = true;
			}
		}
	} else {
		cop->FlagToDestroyWhenNextProcessed();
		dontShoot = true;
	}
	return dontShoot;
}

static void
FollowSeekEntity(CCopPed *cop, CPlayerPed *player)
{
	if (!cop->m_pSeekTarget) {
		cop->RestorePreviousState();
	} else {
		cop->m_vecSeekPos = cop->m_pSeekTarget->GetPosition();
		if (cop->Seek()) {
			ArrestOrGiveUp(cop, player);

		}
	}
}

static bool
IsPlaceAtOtherHeight(CCopPed *cop)
{
	return 1.5f + cop->GetPosition().z <= cop->m_vecSeekPos.z || cop->GetPosition().z - 0.3f >= cop->m_vecSeekPos.z;
}

static bool
CanPullOutOfCar(CVehicle *playerVeh)
{
	return playerVeh && playerVeh->CanPedEnterCar() && playerVeh->m_nNumGettingIn == 0;
}

static bool
IsStillGettingIntoCar(CVehicle *playerVeh, CPlayerPed *player)
{
	return !playerVeh && player && player->EnteringCar();
}

static void
ArriveAtPlayer(CCopPed *cop, CPlayerPed *player)
{
	CVehicle *playerVeh = FindPlayerVehicle();
	if (IsStillGettingIntoCar(playerVeh, player)) {
		cop->SetArrestPlayer(player);
	} else if (IsPlaceAtOtherHeight(cop)) {
		cop->SetMoveState(PEDMOVE_STILL);
	} else if (CanPullOutOfCar(playerVeh)) {
		cop->SetCarJack(playerVeh);
	}
}

static bool
IsCarBeingEntered(CPlayerPed *player)
{
	return player->m_pMyVehicle && player->m_pMyVehicle->m_nNumGettingIn != 0;
}

static void
FollowSeekPosition(CCopPed *cop, CPlayerPed *player)
{
	if (player->m_nPedState == PED_ARRESTED) {
		cop->SetIdle();
		cop->SetLookFlag(player, false);
		cop->SetLookTimer(1000);
		cop->RestorePreviousObjective();
	} else {
		if (IsCarBeingEntered(player)) {
			// This is 1.3f when arresting in car without seeking first (in above)
#if defined(VC_PED_PORTS) || defined(FIX_BUGS)
			cop->m_distanceToCountSeekDone = 1.3f;
#else
			cop->m_distanceToCountSeekDone = 2.0f;
#endif
		}

		if (cop->bDuckAndCover) {
#if GTA_VERSION < GTA3_PC_11 && !defined(VC_PED_PORTS)
			if (!cop->bNotAllowedToDuck && cop->Seek()) {
				cop->SetMoveState(PEDMOVE_STILL);
				cop->SetMoveAnim();
				cop->SetPointGunAt(cop->m_pedInObjective);
			}
#endif
		} else if (cop->Seek()) {
			ArriveAtPlayer(cop, player);
		}
	}
}

static bool
IsPlayerStillFree(CPlayerPed *player)
{
	return player->m_nPedState != PED_ARRESTED && !player->DyingOrDead();
}

static bool
CanPullPlayerFromCar(CCopPed *cop, CPlayerPed *player)
{
	return cop->m_objective == OBJECTIVE_KILL_CHAR_ON_FOOT &&
		player && player->EnteringCar() && cop->m_fDistanceToTarget < 1.3f;
}

static void
FollowSeekTarget(CCopPed *cop, CPlayerPed *player)
{
	if (cop->m_nPedState == PED_SEEK_POS) {
		FollowSeekPosition(cop, player);
	} else if (cop->m_nPedState == PED_SEEK_ENTITY) {
		FollowSeekEntity(cop, player);
	}
}

static bool
IsOnOtherIsland(CCopPed *cop)
{
	return cop->m_nZoneLevel > LEVEL_GENERIC && cop->m_nZoneLevel != CCollision::ms_collisionInMemory;
}

static void
ArrestOrFollowPlayer(CCopPed *cop, CPlayerPed *player)
{
	if (cop->m_nPedState == PED_IDLE || cop->m_nPedState == PED_ATTACK) {
		if (CanPullPlayerFromCar(cop, player)) {
			cop->SetArrestPlayer(player);
		}
	} else {
		FollowSeekTarget(cop, player);
	}
}

void
CCopPed::ProcessControl(void)
{
	if (IsOnOtherIsland(this))
		return;

	CPed::ProcessControl();
	if (bWasPostponed)
		return;

	if (m_nPedState == PED_DEAD) {
		ClearPursuit();
		m_objective = OBJECTIVE_NONE;
		return;
	}
	if (m_nPedState == PED_DIE)
		return;

	if (m_nPedState == PED_ARREST_PLAYER) {
		ArrestPlayer();
		return;
	}
	GetWeapon()->Update(m_audioEntityId);
	if (m_moved.Magnitude() > 0.0f)
		Avoid();

	CPhysical *playerOrHisVeh = FindPlayerVehicle() ? (CPhysical*)FindPlayerVehicle() : (CPhysical*)FindPlayerPed();
	CPlayerPed *player = FindPlayerPed();

	m_fDistanceToTarget = (playerOrHisVeh->GetPosition() - GetPosition()).Magnitude();
	if (player->m_nPedState == PED_ARRESTED || player->DyingOrDead()) {
		if (m_fDistanceToTarget < 5.0f) {
			SetArrestPlayer(player);
			return;
		}
		if (IsPedInControl())
			SetIdle();
	}
	if (m_bIsInPursuit) {
		if (IsPlayerStillFree(player)) {
			SayPursuit(this);
		}
	}

	if (IsPedInControl()) {
		CopAI();
		/* switch (m_nCopType)
		{
			case COP_FBI:
				CopAI();
				break;
			case COP_SWAT:
				CopAI();
				break;
			case COP_ARMY:
				CopAI();
				break;
			default:
				CopAI();
				break;
		} */
	} else if (InVehicle()) {
		DriveOffOnPatrol(this);
	}
	if (IsPedInControl() || m_nPedState == PED_DRIVING)
		ScanForCrimes();

	// They may have used goto to jump here in case of PED_ATTACK.
	ArrestOrFollowPlayer(this, player);
	if (!m_bStopAndShootDisabledZone)
		return;

	bool dontShoot = RemoveIfNotSeen(this);

	if (!dontShoot) {
		bStopAndShoot = true;
		bKindaStayInSamePlace = true;
		bIsPointingGunAt = true;
		SetAttack(m_pedInObjective);
	}
}
