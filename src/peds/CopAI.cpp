#include "common.h"
#include "World.h"
#include "PlayerPed.h"
#include "CopPed.h"
#include "Wanted.h"
#include "RpAnimBlend.h"
#include "AnimBlendAssociation.h"
#include "General.h"
#include "ZoneCull.h"
#include "RoadBlocks.h"
#include "CarCtrl.h"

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
CheckForOtherCop(CPed *nearPed, bool &anotherCopChasesHim)
{
	if (nearPed->m_nPedState == PED_FLEE_ENTITY) {
		if (IsFleeingFromCop(nearPed)) {
			anotherCopChasesHim = true;
		}
	}
}
#endif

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
					CheckForOtherCop(nearPed, anotherCopChasesHim);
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
ShootOrWatchRoadblock(CCopPed *cop, CPhysical *playerOrHisVeh, float weaponRange)
{
	if (cop->m_attackTimer >= CTimer::GetTimeInMilliseconds()) {
		WatchRoadblock(cop, playerOrHisVeh);
	} else {
		if (cop->m_fDistanceToTarget < weaponRange) {
			ShootFromRoadblock(cop, playerOrHisVeh);
		}
		cop->SetMoveState(PEDMOVE_STILL);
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
		ShootOrWatchRoadblock(cop, playerOrHisVeh, weaponRange);
	}
}

static void
PatrolAfterPursuit(CCopPed *cop)
{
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

static void
GoOnPatrol(CCopPed *cop)
{
	if (!cop->m_bIsDisabledCop || cop->m_bZoneDisabled) {
		if (cop->m_nPedState != PED_AIM_GUN) {
			PatrolAfterPursuit(cop);
		}
	} else {
		GoBackToDuty(cop);
	}
}

static void
ChaseWantedPlayer(CCopPed *cop, CWanted *wanted, int wantedLevel, CPhysical *playerOrHisVeh)
{
	if (!cop->m_bIsDisabledCop) {
		TakePartInPursuit(cop, wanted, wantedLevel);
		return;
	}
	StandAtRoadblock(cop, playerOrHisVeh);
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
		ChaseWantedPlayer(this, wanted, wantedLevel, playerOrHisVeh);
	} else {
		GoOnPatrol(this);
	}
}
