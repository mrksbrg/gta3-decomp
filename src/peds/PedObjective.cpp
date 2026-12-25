#include "common.h"

#include "main.h"
#include "RpAnimBlend.h"
#include "Ped.h"
#include "AnimBlendAssociation.h"
#include "General.h"
#include "ZoneCull.h"
#include "Pad.h"
#include "Pickups.h"
#include "PedRoutes.h"
#include "CopPed.h"
#include "CarCtrl.h"
#include "CarAI.h"
#include "Zones.h"
#include "Automobile.h"
#include "HandlingMgr.h"
#include "DMAudio.h"
#include "Wanted.h"
#include "PlayerPed.h"
#include "World.h"

static bool
ShouldLeavePlayerAlone(CPed *ped, CPlayerPed *player)
{
	return ped->m_nPedType == PEDTYPE_COP && player->m_pWanted->m_bIgnoredByCops
		|| player->m_pWanted->m_bIgnoredByEveryone
		|| ped->m_pedInObjective->bIsInWater
		|| ped->m_pedInObjective->m_nPedState == PED_ARRESTED;
}

static bool
ShouldFleeFromPlayersCops(CPed *ped)
{
	return ped->m_pedInObjective->IsPlayer() && ped->m_nPedType != PEDTYPE_COP
		&& ped->CharCreatedBy != MISSION_CHAR && FindPlayerPed()->m_pWanted->m_CurrentCops;
}

static bool
IsCarOfTargetOutOfReach(CPed *ped, CVehicle *vehOfTarget)
{
	return vehOfTarget->bIsInWater || vehOfTarget->GetStatus() == STATUS_PLAYER_DISABLED
		|| ped->m_pedInObjective->IsPlayer() && CPad::GetPad(0)->ArePlayerControlsDisabled();
}

static bool
CanShootAtCar(CPed *ped, CWeaponInfo *wepInfo, float wepRange, float distWithTargetSc)
{
	return ped->m_attackTimer < CTimer::GetTimeInMilliseconds() && wepInfo->m_eWeaponFire != WEAPON_FIRE_MELEE
		&& distWithTargetSc < wepRange && distWithTargetSc > 3.0f;
}

static bool
IsCopNextToPlayer(CPed *ped, float distWithTargetSc)
{
	return ped->m_nPedType == PEDTYPE_COP && distWithTargetSc < 1.5f && ped->m_pedInObjective->IsPlayer();
}

static bool
CanFollowTarget(CPed *ped, bool killPlayerInNoPoliceZone)
{
	return !ped->bKindaStayInSamePlace && !ped->bStopAndShoot && ped->m_nPedState != PED_ATTACK && !killPlayerInNoPoliceZone;
}

static bool
ShouldGetCloserToTarget(CPed *ped, float wepRange, float distWithTargetSc)
{
	return distWithTargetSc > wepRange
		|| ped->m_pedInObjective->m_getUpTimer > CTimer::GetTimeInMilliseconds()
		|| ped->m_pedInObjective->m_nPedState == PED_ARRESTED
		|| ped->m_pedInObjective->EnteringCar() && distWithTargetSc < 3.0f
		|| distWithTargetSc > ped->m_distanceToCountSeekDone && !ped->CanSeeEntity(ped->m_pedInObjective);
}

static bool
CanAttackTarget(CPed *ped, float wepRange, float distWithTargetSc)
{
	return ped->m_attackTimer < CTimer::GetTimeInMilliseconds()
		&& distWithTargetSc < wepRange && ped->m_pedInObjective->m_nPedState != PED_GETUP && ped->m_pedInObjective->m_nPedState != PED_DRAG_FROM_CAR;
}

static bool
CanStartSeekingTarget(CPed *ped, bool killPlayerInNoPoliceZone)
{
	return ped->m_nPedState != PED_SEEK_ENTITY && ped->m_nPedState != PED_SEEK_POS
		&& !ped->bStopAndShoot && !killPlayerInNoPoliceZone && !ped->bKindaStayInSamePlace;
}

static bool
IsTooCloseForGun(CWeaponInfo *wepInfo, float wepRange, float distWithTargetSc)
{
	return distWithTargetSc < 2.5f && wepRange > 5.0f
		&& wepInfo->m_eWeaponFire != WEAPON_FIRE_MELEE;
}

static bool
IsCopInGunfight(CPed *ped)
{
	return ped->m_nPedType == PEDTYPE_COP && !ped->m_pedInObjective->GetWeapon()->IsTypeMelee() && !ped->GetWeapon()->IsTypeMelee();
}

static bool
CanWalkToCar(CPed *ped, bool killPlayerInNoPoliceZone)
{
	return ped->m_nPedState != PED_ATTACK && !ped->bKindaStayInSamePlace && !killPlayerInNoPoliceZone;
}

static bool
IsObjectiveOver(CPed *ped)
{
	return ped->bObjectiveCompleted
		|| ped->m_objectiveTimer > 0 && CTimer::GetTimeInMilliseconds() > ped->m_objectiveTimer;
}

static bool
CanProcessObjective(CPed *ped)
{
	return ped->m_objective != OBJECTIVE_NONE && (ped->IsPedInControl() || ped->m_nPedState == PED_DRIVING);
}

static bool
CanFleeFromCar(CPed *ped)
{
	return !ped->bInVehicle && ped->m_nPedState != PED_FLEE_ENTITY && ped->m_pMyVehicle;
}

static bool
NeedsGunForSpeedingPlayer(CPed *ped)
{
	return ped->m_pedInObjective->IsPlayer()
		&& FindPlayerPed()->m_bSpeedTimerFlag
		&& (ped->IsGangMember() || ped->m_nPedType == PEDTYPE_COP)
		&& ped->GetWeapon()->m_eWeaponType == WEAPONTYPE_UNARMED;
}

static bool
IsBetterCarToTake(CPed *ped, CVehicle *nearVeh, const CVector &vehDistVec, float closestVehDist)
{
	return vehDistVec.Magnitude() < closestVehDist && ped->m_pedInObjective->m_pMyVehicle != nearVeh
		&& nearVeh->CanPedOpenLocks(ped);
}

static bool
IsThreat(CPed *ped, uint32 threatType)
{
	return threatType == PED_FLAG_GUN || (threatType == PED_FLAG_EXPLOSION && ped->m_threatEntity) || ped->m_threatEntity;
}

static bool
IsVictimOutOfReach(CPed *ped)
{
	return ped->m_pedInObjective->IsPlayer() || ped->m_pedInObjective->bInVehicle || ped->m_pedInObjective->m_fHealth <= 0.0f;
}

static bool
IsVictimFleeing(CPed *ped)
{
	return ped->m_pedInObjective->m_nPedState == PED_FLEE_ENTITY && ped->m_fleeFrom == ped
		|| ped->m_pedInObjective->m_objective == OBJECTIVE_FLEE_CHAR_ON_FOOT_TILL_SAFE && ped->m_pedInObjective->m_pedInObjective == ped;
}

static bool
IsReloadAlmostDone(CAnimBlendAssociation *reloadAssoc)
{
	return reloadAssoc &&
		(!reloadAssoc->IsRunning() || reloadAssoc->currentTime / reloadAssoc->hierarchy->totalLength > 0.8f);
}

static bool
CanFireAtTarget(CPed *ped, CWeaponInfo *wepInfo, float distWithTargetSc, float wepRange)
{
	return ped->m_attackTimer < CTimer::GetTimeInMilliseconds() && wepInfo->m_eWeaponFire != WEAPON_FIRE_MELEE
		&& distWithTargetSc < wepRange;
}

static bool
MustKeepLongDistance(CPed *ped)
{
	return ped->GetWeapon()->m_eWeaponType > WEAPONTYPE_COLT45
		|| ped->m_fleeFrom && ped->m_fleeFrom->IsObject();
}

static bool
IsEmptyCarOffScreen(CPed *ped)
{
	return !ped->m_carInObjective->pDriver && !ped->m_carInObjective->GetIsOnScreen() && !ped->GetIsOnScreen();
}

static bool
CanReachTargetOnFoot(CPed *ped, bool targetHasVeh)
{
	return !targetHasVeh
		|| targetHasVeh && ped->m_pedInObjective->m_pMyVehicle->CanPedExitCar();
}

static bool
IsLeaderMoving(CPed *ped)
{
	return ped->m_leader && ped->m_leader->m_nMoveState != PEDMOVE_STILL
		&& ped->m_leader->m_nMoveState != PEDMOVE_NONE;
}

static bool
MustLeaveCarToWalk(CPed *ped)
{
	return (ped->m_objective == OBJECTIVE_GOTO_AREA_ON_FOOT || ped->m_objective == OBJECTIVE_RUN_TO_AREA)
		&& ped->InVehicle();
}

static bool
LeavesPlayerToCops(CPed *ped)
{
	return ped->m_pedInObjective->IsPlayer() && ped->CharCreatedBy != MISSION_CHAR
		&& ped->m_nPedType != PEDTYPE_COP && FindPlayerPed()->m_pWanted->m_CurrentCops != 0
		&& !ped->bKindaStayInSamePlace;
}

static void
FindDistanceToTarget(CPed *ped, const CVector &carOrOurPos, CVector &distWithTarget)
{
	CVector targetCarOrHisPos;

	if (ped->m_pedInObjective) {
		if (ped->m_pedInObjective->InVehicle() && ped->m_pedInObjective->m_nPedState != PED_DRAG_FROM_CAR) {
			targetCarOrHisPos = ped->m_pedInObjective->m_pMyVehicle->GetPosition();
		} else {
			targetCarOrHisPos = ped->m_pedInObjective->GetPosition();
		}
		distWithTarget = targetCarOrHisPos - carOrOurPos;
	} else if (ped->m_carInObjective) {
		targetCarOrHisPos = ped->m_carInObjective->GetPosition();
		distWithTarget = targetCarOrHisPos - carOrOurPos;
	}
}

static void
ChooseDistanceBehindObstacle(CPed *ped, float &maxDistToKeep)
{
	if (ped->bObstacleShowedUpDuringKillObjective) {
		if (ped->m_nPedType == PEDTYPE_COP) {
			if (MustKeepLongDistance(ped)) {
				maxDistToKeep = 6.0f;
			} else if (ped->m_fleeFrom && ped->m_fleeFrom->IsVehicle()) {
				maxDistToKeep = 4.0f;
			} else {
				maxDistToKeep = 2.0f;
			}
		} else {
			maxDistToKeep = 2.0f;
		}
	}
}

static void
SeekCarOrBoat(CPed *ped)
{
	if (!ped->m_carInObjective->IsBoat() || ped->m_nPedState == PED_SEEK_IN_BOAT) {
		if (ped->m_nPedState != PED_SEEK_CAR)
			ped->SetSeekCar(ped->m_carInObjective, 0);
	} else {
		ped->SetSeekBoatPosition(ped->m_carInObjective);
	}
	if (ped->m_nMoveState == PEDMOVE_STILL && !ped->bVehEnterDoorIsBlocked)
		ped->SetMoveState(PEDMOVE_RUN);
}

static void
MatchSpeedOfLeader(CPed *ped, float distWithTargetSc)
{
	if (IsLeaderMoving(ped)) {
		if (ped->m_leader->IsPlayer()) {
			if (distWithTargetSc >= 3.0f && FindPlayerPed()->m_fMoveSpeed >= 1.3f)
				ped->SetMoveState(PEDMOVE_RUN);
			else
				ped->SetMoveState(PEDMOVE_WALK);
		} else {
			ped->SetMoveState(ped->m_leader->m_nMoveState);
		}
	} else if (distWithTargetSc <= 3.0f) {
		ped->SetMoveState(PEDMOVE_WALK);
	} else {
		ped->SetMoveState(PEDMOVE_RUN);
	}
}

static void
EndObjective(CPed *ped)
{
	ped->RestorePreviousObjective();
	if (ped->m_objectiveTimer > CTimer::GetTimeInMilliseconds() || !ped->m_objectiveTimer)
		ped->m_objectiveTimer = CTimer::GetTimeInMilliseconds() - 1;

	if (ped->CharCreatedBy != RANDOM_CHAR || ped->bInVehicle) {
		if (ped->IsPedInControl())
			ped->RestorePreviousState();
	} else {
		ped->SetWanderPath(CGeneral::GetRandomNumber() & 7);
	}
	ped->ClearAimFlag();
	ped->ClearLookFlag();
}

static void
StartToRamPlayer(CPed *ped)
{
	if (ped->m_pMyVehicle->pDriver == ped
		&& !ped->m_pMyVehicle->m_nGettingInFlags) {
		ped->m_pMyVehicle->SetStatus(STATUS_PHYSICS);
		ped->m_pMyVehicle->AutoPilot.m_nPrevRouteNode = 0;
		if (ped->m_nPedType == PEDTYPE_COP) {
			ped->m_pMyVehicle->AutoPilot.m_nCruiseSpeed = (FindPlayerPed()->m_pWanted->GetWantedLevel() * 0.1f + 0.6f) * (GAME_SPEED_TO_CARAI_SPEED * ped->m_pMyVehicle->pHandling->Transmission.fMaxCruiseVelocity);
			ped->m_pMyVehicle->AutoPilot.m_nCarMission = CCarAI::FindPoliceCarMissionForWantedLevel();
		} else {
			ped->m_pMyVehicle->AutoPilot.m_nCruiseSpeed = GAME_SPEED_TO_CARAI_SPEED * ped->m_pMyVehicle->pHandling->Transmission.fMaxCruiseVelocity * 0.8f;
			ped->m_pMyVehicle->AutoPilot.m_nCarMission = MISSION_RAMPLAYER_FARAWAY;
		}
		ped->m_pMyVehicle->AutoPilot.m_nDrivingStyle = DRIVINGSTYLE_AVOID_CARS;
	}
}

static void
SeekPedOverPathNodes(CPed *ped, CVector &bestCoords)
{
	ped->m_vecSeekPos = ped->m_pedInObjective->GetPosition();

	if (!ped->m_pNextPathNode)
		ped->FindBestCoordsFromNodes(ped->m_vecSeekPos, &bestCoords);

	if (ped->m_pNextPathNode)
		ped->m_vecSeekPos = ped->m_pNextPathNode->GetPosition();
}

static void
SetRangeOfUnarmedAttack(CPed *ped, float &wepRange)
{
	if (ped->m_nPedState == PED_FIGHT) {
		if (!ped->IsPlayer() && !(ped->m_pedStats->m_flags & STAT_CAN_KICK))
			wepRange = 2.0f;
	} else {
		wepRange = 1.3f;
	}
}

static void
WalkAlongside(CPed *ped, const CVector &posToGo, const CVector &distWithTarget)
{
	ped->SetSeek(posToGo, 1.0f);
	if (distWithTarget.Magnitude() <= 3.0f) {
		ped->SetSeek(posToGo, 1.0f);
		if (ped->m_pedInObjective->m_nMoveState != PEDMOVE_STILL)
			ped->SetMoveState(ped->m_pedInObjective->m_nMoveState);
	} else {
		ped->SetSeek(posToGo, 1.0f);
		ped->SetMoveState(PEDMOVE_RUN);
	}
}

static void
FindFreePassengerDoor(CPed *ped, bool &foundSeat)
{
	if (ped->m_carInObjective->pPassengers[0] || ped->m_carInObjective->m_nGettingInFlags & CAR_DOOR_FLAG_RF) {
		if (ped->m_carInObjective->pPassengers[1] || ped->m_carInObjective->m_nGettingInFlags & CAR_DOOR_FLAG_LR) {
			if (ped->m_carInObjective->pPassengers[2] || ped->m_carInObjective->m_nGettingInFlags & CAR_DOOR_FLAG_RR) {
				foundSeat = false;
			} else {
				ped->m_vehDoor = CAR_DOOR_RR;
				foundSeat = true;
			}
		} else {
			ped->m_vehDoor = CAR_DOOR_LR;
			foundSeat = true;
		}
	} else {
		ped->m_vehDoor = CAR_DOOR_RF;
		foundSeat = true;
	}
}

static void
FindDirectionToTarget(CPed *ped, const CVector &ourHead, CVector &target)
{
	if (ped->m_pedInObjective->IsPed())
		ped->m_pedInObjective->m_pedIK.GetComponentPosition(target, PED_MID);
	else
		target = ped->m_pedInObjective->GetPosition();

	target -= ourHead;
}

static void
SeekRoutePointOverPathNodes(CPed *ped, CVector &bestCoords)
{
	ped->m_vecSeekPos = ped->m_nextRoutePointPos;

	if (!ped->m_pNextPathNode)
		ped->FindBestCoordsFromNodes(ped->m_vecSeekPos, &bestCoords);

	if (ped->m_pNextPathNode)
		ped->m_vecSeekPos = ped->m_pNextPathNode->GetPosition();
}

static void
LookAtObjective(CPed *ped, CVector &distWithTarget)
{
	distWithTarget = ped->m_vecSeekPosEx - ped->GetPosition();
	if (ped->m_pedInObjective) {
		ped->SetLookFlag(ped->m_pedInObjective, true);
		ped->m_pLookTarget = ped->m_pedInObjective;
		ped->m_pLookTarget->RegisterReference((CEntity **) &ped->m_pLookTarget);
		ped->TurnBody();
	}
}

static void
PlaceStolenCar(CPed *ped, CAutomobile *newVeh)
{
	newVeh->m_nDoorLock = CARLOCK_UNLOCKED;
	CWorld::Add(newVeh);
	ped->m_pMyVehicle = newVeh;
	if (ped->m_pMyVehicle) {
		ped->m_pMyVehicle->RegisterReference((CEntity **) &ped->m_pMyVehicle);
		ped->m_pMyVehicle->AutoPilot.m_nCruiseSpeed = 0;
		ped->SetObjective(OBJECTIVE_ENTER_CAR_AS_DRIVER, ped->m_pMyVehicle);
	}
}

static void
RunAfterLeader(CPed *ped, float distWithTargetSc)
{
	if (distWithTargetSc >= 5.0f) {
		if (ped->m_leader && ped->m_leader->m_nMoveState == PEDMOVE_SPRINT)
			ped->SetMoveState(PEDMOVE_SPRINT);
		else
			ped->SetMoveState(PEDMOVE_RUN);
	} else {
		MatchSpeedOfLeader(ped, distWithTargetSc);
	}
}

static void
FleeFromVictim(CPed *ped, CPed *victim)
{
	if (victim->m_objective != OBJECTIVE_KILL_CHAR_ON_FOOT
		|| victim->m_pedInObjective != ped) {
		ped->SetFindPathAndFlee(victim, 15000, true);
		ped->m_nLastPedState = PED_WANDER_PATH;
	} else {
		ped->SetObjective(OBJECTIVE_FLEE_CHAR_ON_FOOT_TILL_SAFE, victim);
		ped->SetMoveState(PEDMOVE_SPRINT);
		ped->m_nLastPedState = PED_WANDER_PATH;
	}
}

static void
PutGunAway(CPed *ped)
{
	eWeaponType weaponType = ped->GetWeapon()->m_eWeaponType;
	if (weaponType != WEAPONTYPE_UNARMED && weaponType != WEAPONTYPE_BASEBALLBAT)
		ped->SetCurrentWeapon(WEAPONTYPE_UNARMED);
}

static void
EndObjectiveIfOver(CPed *ped)
{
	if (IsObjectiveOver(ped)) {
		EndObjective(ped);
	}
}

static void
StayCloseToPed(CPed *ped, float distWithTargetSc, float safeDistance)
{
	if (distWithTargetSc <= safeDistance) {
		ped->bScriptObjectiveCompleted = true;
		if (ped->m_nPedState != PED_ATTACK) {
			ped->SetIdle();
			ped->m_pLookTarget = ped->m_pedInObjective;
			ped->m_pLookTarget->RegisterReference((CEntity **) &ped->m_pLookTarget);
			ped->TurnBody();
		}
		if (distWithTargetSc > 2.0f)
			ped->SetMoveState(ped->m_pedInObjective->m_nMoveState);
		else
			ped->SetMoveState(PEDMOVE_STILL);
	} else {
		ped->SetSeek(ped->m_pedInObjective, safeDistance);
		RunAfterLeader(ped, distWithTargetSc);
	}
}

static void
FleeOnFoot(CPed *ped)
{
	if (ped->InVehicle()) {
		ped->SetObjective(OBJECTIVE_LEAVE_CAR, ped->m_pMyVehicle);
		ped->bFleeAfterExitingCar = true;
	} else if (ped->m_nPedState != PED_FLEE_POS) {
		CVector2D fleePos = ped->GetPosition();
		ped->SetFlee(fleePos, 10000);
		ped->bUsePedNodeSeek = true;
		ped->m_pNextPathNode = nil;
	}
}

static float
GetDistanceToKeep(CPed *ped, float &wepRange)
{
	float maxDistToKeep;
	if (ped->GetWeapon()->m_eWeaponType != WEAPONTYPE_UNARMED) {
		maxDistToKeep = wepRange / 3.0f;
	} else {
		SetRangeOfUnarmedAttack(ped, wepRange);
		maxDistToKeep = wepRange;
	}
	if (ped->m_pedInObjective->m_getUpTimer > CTimer::GetTimeInMilliseconds() && maxDistToKeep < 2.5f) {
		maxDistToKeep = 2.5f;
	}
	return maxDistToKeep;
}

static void
ShootAtCarOfTarget(CPed *ped, CVehicle *vehOfTarget, CWeaponInfo *wepInfo, float distWithTargetSc)
{
	// I hope so
	CVector ourHead = ped->GetMatrix() * CVector(0.5f, 0.0f, 0.6f);
	CVector maxShotPos = vehOfTarget->GetPosition() - ourHead;
	maxShotPos *= wepInfo->m_fRange / maxShotPos.Magnitude();
	maxShotPos += ourHead;

	CColPoint foundCol;
	CEntity *foundEnt;

	CWorld::bIncludeDeadPeds = true;
	CWorld::ProcessLineOfSight(ourHead, maxShotPos, foundCol, foundEnt, true, true, true, true, false, true, false);
	CWorld::bIncludeDeadPeds = false;
	if (foundEnt == vehOfTarget) {
		ped->SetAttack(vehOfTarget);
		ped->SetWeaponLockOnTarget(vehOfTarget);
		ped->SetShootTimer(CGeneral::GetRandomNumberInRange(500, 2000));
		if (distWithTargetSc <= ped->m_distanceToCountSeekDone) {
			ped->SetAttackTimer(CGeneral::GetRandomNumberInRange(200, 500));
			ped->SetMoveState(PEDMOVE_STILL);
		} else {
			ped->SetAttackTimer(CGeneral::GetRandomNumberInRange(2000, 5000));
		}
	}
}

static void
GetCloserToTarget(CPed *ped, float maxDistToKeep)
{
	if (ped->bUsePedNodeSeek) {
		CVector bestCoords(0.0f, 0.0f, 0.0f);
		SeekPedOverPathNodes(ped, bestCoords);

		ped->SetSeek(ped->m_vecSeekPos, ped->m_distanceToCountSeekDone);
	} else {
		ped->SetSeek(ped->m_pedInObjective, maxDistToKeep);
	}
}

static void
TakeGunForSpeedingPlayer(CPed *ped)
{
	if (NeedsGunForSpeedingPlayer(ped)) {
		ped->GiveWeapon(WEAPONTYPE_COLT45, 1000);
		ped->SetCurrentWeapon(WEAPONTYPE_COLT45);
	}
}

static void
HitTarget(CPed *ped)
{
	ped->SetMoveState(PEDMOVE_STILL);
	ped->SetAttack(ped->m_pedInObjective);
	ped->m_fRotationDest = CGeneral::GetRadianAngleBetweenPoints(
		ped->m_pedInObjective->GetPosition().x, ped->m_pedInObjective->GetPosition().y,
		ped->GetPosition().x, ped->GetPosition().y);
	ped->SetShootTimer(CGeneral::GetRandomNumberInRange(0.0f, 500.0f));
	ped->SetAttackTimer(CGeneral::GetRandomNumberInRange(0.0f, 1500.0f));
	ped->bObstacleShowedUpDuringKillObjective = false;
}

static CEntity *
FindEntityInLineOfFire(CPed *ped, CWeaponInfo *wepInfo)
{
	CVector target;
	CVector ourHead = ped->GetMatrix() * CVector(0.5f, 0.0f, 0.6f);
	FindDirectionToTarget(ped, ourHead, target);
	target *= wepInfo->m_fRange / target.Magnitude();
	target += ourHead;

	CColPoint foundCol;
	CEntity *foundEnt = nil;

	CWorld::bIncludeDeadPeds = true;
	CWorld::ProcessLineOfSight(ourHead, target, foundCol, foundEnt, true, true, true, true, false, true, false);
	CWorld::bIncludeDeadPeds = false;
	return foundEnt;
}

static void
ShootAtTarget(CPed *ped, float distWithTargetSc, float maxDistToKeep)
{
	ped->SetAttack(ped->m_pedInObjective);
	ped->SetWeaponLockOnTarget(ped->m_pedInObjective);
	ped->SetShootTimer(CGeneral::GetRandomNumberInRange(500.0f, 2000.0f));

	int time;
	if (distWithTargetSc <= maxDistToKeep)
		time = CGeneral::GetRandomNumberInRange(100.0f, 500.0f);
	else
		time = CGeneral::GetRandomNumberInRange(1500.0f, 3000.0f);

	ped->SetAttackTimer(time);
	ped->bObstacleShowedUpDuringKillObjective = false;
}

static void
StopToAim(CPed *ped)
{
	if (ped->m_nPedState != PED_AIM_GUN && !ped->bDuckAndCover) {
		ped->m_attackTimer = CTimer::GetTimeInMilliseconds();
		ped->SetIdle();
	}
}

static void
FollowTarget(CPed *ped, float maxDistToKeep, bool killPlayerInNoPoliceZone)
{
	if (CanStartSeekingTarget(ped, killPlayerInNoPoliceZone)) {
		ped->Say(SOUND_PED_ATTACK);
		ped->SetSeek(ped->m_pedInObjective, maxDistToKeep);
		ped->bIsRunning = true;
	}
}

static void
AimOrFollowTarget(CPed *ped, float distWithTargetSc, float maxDistToKeep, bool killPlayerInNoPoliceZone)
{
	if (distWithTargetSc <= maxDistToKeep) {
		ped->SetMoveState(PEDMOVE_STILL);
		ped->bIsPointingGunAt = true;
		StopToAim(ped);
	} else {
		FollowTarget(ped, maxDistToKeep, killPlayerInNoPoliceZone);
	}
}

static void
FleeFromChar(CPed *ped)
{
	int time;
	if (ped->m_objective == OBJECTIVE_FLEE_CHAR_ON_FOOT_ALWAYS)
		time = 0;
	else
		time = 6000;

	ped->SetFindPathAndFlee(ped->m_pedInObjective, time);
}

static void
RideWithFriend(CPed *ped)
{
	if (ped->m_carInObjective->pDriver->m_nPedType == ped->m_nPedType) {
		ped->SetObjective(OBJECTIVE_ENTER_CAR_AS_PASSENGER, ped->m_carInObjective);
		ped->m_carInObjective->bIsBeingCarJacked = false;
	}
}

static void
GoToRoutePoint(CPed *ped, CVector &distWithTarget)
{
	distWithTarget = ped->m_nextRoutePointPos - ped->GetPosition();
	distWithTarget.z = 0.0f;
	if (sq(ped->m_distanceToCountSeekDone) >= distWithTarget.MagnitudeSqr()) {
		ped->bObjectiveCompleted = true;
		ped->bScriptObjectiveCompleted = true;
		ped->SetMoveState(PEDMOVE_STILL);
	} else if (CTimer::GetTimeInMilliseconds() > ped->m_nPedStateTimer || ped->m_nPedState != PED_SEEK_POS) {
		if (ped->bUsePedNodeSeek) {
			CVector bestCoords(0.0f, 0.0f, 0.0f);
			SeekRoutePointOverPathNodes(ped, bestCoords);
		}
		ped->SetSeek(ped->m_vecSeekPos, ped->m_distanceToCountSeekDone);
	}
}

static void
AttackOrApproachIntruder(CPed *ped, float distWithTargetSc)
{
	if (ped->m_nPedState != PED_SEEK_ENTITY && distWithTargetSc >= 2.0f) {
		ped->SetSeek(ped->m_pedInObjective, 1.0f);
	} else {
		ped->SetAttack(ped->m_pedInObjective);
		ped->SetShootTimer(CGeneral::GetRandomNumberInRange(500.0f, 1500.0f));
	}
	ped->SetAttackTimer(1000);
}

static void
FollowRoute(CPed *ped)
{
	if (ped->HaveReachedNextPointOnRoute(1.0f)) {
		int nextPoint = ped->GetNextPointOnRoute();
		ped->m_nextRoutePointPos = CRouteNode::GetPointPosition(nextPoint);
	} else {
		ped->SetSeek(ped->m_nextRoutePointPos, 0.8f);
	}
}

static void
SeekOrLeaveSolicitedCar(CPed *ped)
{
	if (ped->m_objectiveTimer <= CTimer::GetTimeInMilliseconds()) {
		if (!ped->bInVehicle) {
			ped->SetObjective(OBJECTIVE_NONE);
			ped->SetWanderPath(CGeneral::GetRandomNumber() & 7);
			ped->m_objectiveTimer = CTimer::GetTimeInMilliseconds() + 10000;
			if (ped->IsPedInControl())
				ped->m_pMyVehicle = nil;
		}
	} else {
		if (ped->m_nPedState != PED_FLEE_ENTITY && ped->m_nPedState != PED_SOLICIT)
			ped->SetSeekCar(ped->m_carInObjective, 0);
	}
}

static void
SolicitVehicle(CPed *ped)
{
	if (ped->m_carInObjective) {
		SeekOrLeaveSolicitedCar(ped);
	} else {
		ped->RestorePreviousObjective();
		ped->RestorePreviousState();
		if (ped->IsPedInControl())
			ped->m_pMyVehicle = nil;
	}
}

static void
HailTaxi(CPed *ped)
{
	if (!RpAnimBlendClumpGetAssociation(ped->GetClump(), ANIM_STD_HAILTAXI) && CTimer::GetTimeInMilliseconds() > ped->m_nWaitTimer) {
		ped->Say(SOUND_PED_TAXI_WAIT);
		CAnimManager::BlendAnimation(ped->GetClump(), ASSOCGRP_STD, ANIM_STD_HAILTAXI, 4.0f);
		ped->m_nWaitTimer = CTimer::GetTimeInMilliseconds() + 2000;
	}
}

static void
RememberClosestCar(CPed *ped, CVehicle *nearVeh, CVehicle *&carToSteal, float &closestCarDist)
{
	if (nearVeh->CanPedOpenLocks(ped)) {
		CVector vehDistVec = ped->GetPosition() - nearVeh->GetPosition();
		float vehDist = vehDistVec.Magnitude();
		if (vehDist < closestCarDist) {
			carToSteal = nearVeh;
			closestCarDist = vehDist;
		}
	}
}

static void
StealNearestCar(CPed *ped)
{
	CVehicle *carToSteal = nil;
	float closestCarDist = ENTER_CAR_MAX_DIST;
	CVector pos = ped->GetPosition();
	int16 lastVehicle;
	CEntity *vehicles[8];

	// NB: This should've been ENTER_CAR_MAX_DIST actually, and is fixed in VC.
	CWorld::FindObjectsInRange(pos, CHECK_NEARBY_THINGS_MAX_DIST, true, &lastVehicle, 6, vehicles, false, true, false, false, false);
	for(int i = 0; i < lastVehicle; i++) {
		CVehicle *nearVeh = (CVehicle*)vehicles[i];
		if (nearVeh->VehicleCreatedBy != MISSION_VEHICLE) {
			if (nearVeh->m_vecMoveSpeed.Magnitude() <= 0.1f) {
				RememberClosestCar(ped, nearVeh, carToSteal, closestCarDist);
			}
		}
	}
	if (carToSteal) {
		ped->SetObjective(OBJECTIVE_ENTER_CAR_AS_DRIVER, carToSteal);
		ped->m_carJackTimer = CTimer::GetTimeInMilliseconds() + 5000;
	} else {
		ped->RestorePreviousObjective();
		ped->RestorePreviousState();
	}
}

static void
RobVictim(CPed *ped, const CVector &distWithTarget)
{
	CAnimBlendAssociation *punchAssoc = CAnimManager::BlendAnimation(ped->GetClump(), ASSOCGRP_STD, ANIM_STD_PARTIAL_PUNCH, 8.0f);
	punchAssoc->flags |= ASSOC_DELETEFADEDOUT;
	punchAssoc->flags |= ASSOC_FADEOUTWHENDONE;
	CVector2D offset(distWithTarget.x, distWithTarget.y);
	int dir = ped->m_pedInObjective->GetLocalDirection(offset);
	ped->m_pedInObjective->StartFightDefend(dir, HITLEVEL_HIGH, 5);
	ped->m_pedInObjective->ReactToAttack(ped);
	ped->m_pedInObjective->Say(SOUND_PED_ROBBED);
	ped->Say(SOUND_PED_MUGGING);
	ped->bRichFromMugging = true;

	// VC FIX: ClearObjective() clears m_pedInObjective in VC (also same with VC_PED_PORTS), so get it before call
	CPed *victim = ped->m_pedInObjective;
	ped->ClearObjective();
	FleeFromVictim(ped, victim);
}

static void
ThreatenVictim(CPed *ped)
{
	PutGunAway(ped);

	CAnimBlendAssociation *newReloadAssoc = CAnimManager::BlendAnimation(ped->GetClump(), ASSOCGRP_STD, ANIM_STD_AK_RELOAD, 8.0f);
	newReloadAssoc->flags |= ASSOC_DELETEFADEDOUT;
	newReloadAssoc->flags |= ASSOC_FADEOUTWHENDONE;
}

static void
WalkToVictim(CPed *ped)
{
	ped->SetSeek(ped->m_pedInObjective, 1.0f);
	CAnimBlendAssociation *walkAssoc = RpAnimBlendClumpGetAssociation(ped->GetClump(), ANIM_STD_WALK);

	if (walkAssoc)
		walkAssoc->speed = 1.3f;
}

static bool
CanClearObjective(CPed *ped)
{
	return ped->bClearObjective && (ped->IsPedInControl() || ped->m_nPedState == PED_DRIVING);
}

static void
LeaveVehicle(CPed *ped)
{
	if (ped->m_pMyVehicle->IsTrain())
		ped->SetExitTrain(ped->m_pMyVehicle);
#ifdef VC_PED_PORTS
	else if (ped->m_pMyVehicle->IsBoat())
		ped->SetExitBoat(ped->m_pMyVehicle);
#endif
	else
		ped->SetExitCar(ped->m_pMyVehicle, 0);
}

static void
DuckDown(CPed *ped, CAnimBlendAssociation *duckAnim)
{
	if (!duckAnim || duckAnim->blendDelta < 0.0f) {
		CAnimManager::BlendAnimation(ped->GetClump(), ASSOCGRP_STD, ANIM_STD_DUCK_DOWN, 4.0f);
		ped->bIsDucking = true;
	}
}

void
CPed::StandGuardAtSpot(CVector &distWithTarget)
{
	LookAtObjective(this, distWithTarget);
	float distWithTargetSc = distWithTarget.Magnitude();
	if (2.0f * m_distanceToCountSeekDoneEx >= distWithTargetSc) {
		if (m_pedInObjective) {
			if (distWithTargetSc <= m_distanceToCountSeekDoneEx)
				SetIdle();
			else
				SetSeek(m_vecSeekPosEx, m_distanceToCountSeekDoneEx);
		} else if (CTimer::GetTimeInMilliseconds() > m_lookTimer) {
			int threatType = ScanForThreats();
			SetLookTimer(CGeneral::GetRandomNumberInRange(500, 1500));

			// Second condition is pointless and isn't there in Mobile.
			if (IsThreat(this, threatType)) {
				if (m_threatEntity->IsPed())
					SetObjective(OBJECTIVE_KILL_CHAR_ON_FOOT, m_threatEntity);
			}
		}
	} else {
		SetSeek(m_vecSeekPosEx, m_distanceToCountSeekDoneEx);
	}
}

void
CPed::GuardAgainstIntruder(const CVector &distWithTarget)
{
	if (m_pedInObjective) {
		SetLookFlag(m_pedInObjective, true);
		m_pLookTarget = m_pedInObjective;
		m_pLookTarget->RegisterReference((CEntity **) &m_pLookTarget);
		m_lookTimer = m_attackTimer;
		TurnBody();
		float distWithTargetSc = distWithTarget.Magnitude();
		if (distWithTargetSc >= 20.0f) {
			RestorePreviousObjective();
		} else if (m_attackTimer < CTimer::GetTimeInMilliseconds()) {
			AttackOrApproachIntruder(this, distWithTargetSc);
		}
	} else {
		RestorePreviousObjective();
	}
}

void
CPed::ProcessObjective(void)
{
	if (CanClearObjective(this)) {
		ClearObjective();
		bClearObjective = false;
	}
	UpdateFromLeader();

	CVector carOrOurPos;
	CVector distWithTarget;

	if (!CanProcessObjective(this))
		return;

	if (bInVehicle) {
		if (!m_pMyVehicle) {
			bInVehicle = false;
			return;
		}
		carOrOurPos = m_pMyVehicle->GetPosition();
	} else {
		carOrOurPos = GetPosition();
	}

	FindDistanceToTarget(this, carOrOurPos, distWithTarget);

	switch (m_objective) {
		case OBJECTIVE_NONE:
		case OBJECTIVE_GUARD_AREA:
		case OBJECTIVE_FOLLOW_CAR_IN_CAR:
		case OBJECTIVE_FIRE_AT_OBJECT_FROM_VEHICLE:
		case OBJECTIVE_DESTROY_OBJECT:
		case OBJECTIVE_GOTO_AREA_IN_CAR:
		case OBJECTIVE_FOLLOW_CAR_ON_FOOT_WITH_OFFSET:
		case OBJECTIVE_SET_LEADER:
			break;
		case OBJECTIVE_WAIT_ON_FOOT:
			SetIdle();
			m_objective = OBJECTIVE_NONE;
			SetMoveState(PEDMOVE_STILL);
			break;
		case OBJECTIVE_FLEE_ON_FOOT_TILL_SAFE:
			FleeOnFoot(this);
			break;
		case OBJECTIVE_GUARD_SPOT:
			StandGuardAtSpot(distWithTarget);
			break;
		case OBJECTIVE_WAIT_IN_CAR:
			SetPedState(PED_DRIVING);
			break;
		case OBJECTIVE_WAIT_IN_CAR_THEN_GET_OUT:
			SetPedState(PED_DRIVING);
			break;
		case OBJECTIVE_KILL_CHAR_ANY_MEANS:
		{
			if (m_pedInObjective) {
				if (LeavesPlayerToCops(this)) {

					SetObjective(OBJECTIVE_FLEE_ON_FOOT_TILL_SAFE);
					break;
				}
				if (InVehicle()) {
					if (distWithTarget.Magnitude() >= 20.0f
						|| m_pMyVehicle->m_vecMoveSpeed.MagnitudeSqr() >= sq(0.02f)) {
						StartToRamPlayer(this);
					} else {
						bool targetHasVeh = m_pedInObjective->bInVehicle;
						if (CanReachTargetOnFoot(this, targetHasVeh)) {
							m_pMyVehicle->AutoPilot.m_nCruiseSpeed = 0;
							m_pMyVehicle->AutoPilot.m_nCarMission = MISSION_NONE;
							SetObjective(OBJECTIVE_LEAVE_CAR, m_pMyVehicle);
						}
					}
					break;
				}
				if (distWithTarget.Magnitude() > 30.0f && !bKindaStayInSamePlace) {
					if (m_pMyVehicle) {
						m_pMyVehicle->AutoPilot.m_nCruiseSpeed = 0;
						SetObjective(OBJECTIVE_ENTER_CAR_AS_DRIVER, m_pMyVehicle);
					} else {
						float closestVehDist = 60.0f;
						int16 lastVehicle;
						CEntity* vehicles[8];
						CWorld::FindObjectsInRange(GetPosition(), 25.0f, true, &lastVehicle, 6, vehicles, false, true, false, false, false);
						CVehicle *foundVeh = nil;
						for(int i = 0; i < lastVehicle; i++) {
							CVehicle *nearVeh = (CVehicle*)vehicles[i];
							/*
							Not used.
							CVector vehSpeed = nearVeh->GetSpeed();
							CVector ourSpeed = GetSpeed();
							*/
							CVector vehDistVec = nearVeh->GetPosition() - GetPosition();
							if (IsBetterCarToTake(this, nearVeh, vehDistVec, closestVehDist)) {

								foundVeh = nearVeh;
								closestVehDist = vehDistVec.Magnitude();
							}
						}
						m_pMyVehicle = foundVeh;
						if (m_pMyVehicle) {
							m_pMyVehicle->RegisterReference((CEntity **) &m_pMyVehicle);
							m_pMyVehicle->AutoPilot.m_nCruiseSpeed = 0;
							SetObjective(OBJECTIVE_ENTER_CAR_AS_DRIVER, m_pMyVehicle);
						} else if (!GetIsOnScreen()) {
							CVector ourPos = GetPosition();
							int closestNode = ThePaths.FindNodeClosestToCoors(ourPos, PATH_CAR, 20.0f);
							if (closestNode >= 0) {
								int16 colliding;
								CWorld::FindObjectsKindaColliding(
									ThePaths.m_pathNodes[closestNode].GetPosition(), 10.0f, true, &colliding, 2, nil, false, true, true, false, false);
								if (!colliding) {
									CZoneInfo zoneInfo;
									int chosenCarClass;
									CTheZones::GetZoneInfoForTimeOfDay(&ourPos, &zoneInfo);
									int chosenModel = CCarCtrl::ChooseModel(&zoneInfo, &ourPos, &chosenCarClass);
									CAutomobile *newVeh = new CAutomobile(chosenModel, RANDOM_VEHICLE);
									if (newVeh) {
									    newVeh->GetMatrix().GetPosition() = ThePaths.m_pathNodes[closestNode].GetPosition();
									    newVeh->GetMatrix().GetPosition().z += 4.0f;
										newVeh->SetHeading(DEGTORAD(200.0f));
										newVeh->SetStatus(STATUS_ABANDONED);
										PlaceStolenCar(this, newVeh);
									}
								}
							}
						}
					}
					break;
				}
			} else {
				ClearLookFlag();
				bObjectiveCompleted = true;
			}
		}
		case OBJECTIVE_KILL_CHAR_ON_FOOT:
		{
			bool killPlayerInNoPoliceZone = false;
			if (m_objective == OBJECTIVE_KILL_CHAR_ON_FOOT && InVehicle()) {
				SetObjective(OBJECTIVE_LEAVE_CAR, m_pMyVehicle);
				break;
			}
			if (!m_pedInObjective || m_pedInObjective->DyingOrDead()) {
				ClearLookFlag();
				bObjectiveCompleted = true;
				SetMoveAnim();
				break;
			}
			if (m_pedInObjective->IsPlayer() && CCullZones::NoPolice())
				killPlayerInNoPoliceZone = true;

			if (!bNotAllowedToDuck || killPlayerInNoPoliceZone) {
				if (IsCopInGunfight(this))
					bNotAllowedToDuck = true;
			} else {
				if (!m_pedInObjective->bInVehicle) {
					if (m_pedInObjective->GetWeapon()->IsTypeMelee() || GetWeapon()->IsTypeMelee()) {
						bNotAllowedToDuck = false;
						bCrouchWhenShooting = false;
					} else if (DuckAndCover()) {
						break;
					}
				} else {
					bNotAllowedToDuck = false;
					bCrouchWhenShooting = false;
				}
			}
			if (m_leaveCarTimer > CTimer::GetTimeInMilliseconds() && !bKindaStayInSamePlace) {
				SetMoveState(PEDMOVE_STILL);
				break;
			}
			if (m_pedInObjective->IsPlayer()) {
				CPlayerPed *player = FindPlayerPed();
				if (ShouldLeavePlayerAlone(this, player)) {

					if (m_nPedState != PED_ARREST_PLAYER)
						SetIdle();

					break;
				}
			}
			CWeaponInfo *wepInfo = CWeaponInfo::GetWeaponInfo(GetWeapon()->m_eWeaponType);
			float wepRange = wepInfo->m_fRange;
			float maxDistToKeep;
			maxDistToKeep = GetDistanceToKeep(this, wepRange);
			if (ShouldFleeFromPlayersCops(this)) {
				SetObjective(OBJECTIVE_FLEE_ON_FOOT_TILL_SAFE);
				break;
			}
			if (m_pedInObjective->m_fHealth <= 0.0f) {
				bObjectiveCompleted = true;
				bScriptObjectiveCompleted = true;
				SetMoveAnim();
				break;
			}
			float distWithTargetSc = distWithTarget.Magnitude();
			if (m_pedInObjective->bInVehicle && m_pedInObjective->m_nPedState != PED_DRAG_FROM_CAR) {
				CVehicle *vehOfTarget = m_pedInObjective->m_pMyVehicle;
				if (IsCarOfTargetOutOfReach(this, vehOfTarget)) {
					SetIdle();
					return;
				}
				SetLookFlag(vehOfTarget, false);
				if (m_nPedState != PED_CARJACK) {
					if (m_pedInObjective->m_nPedState != PED_ARRESTED) {
						if (CanShootAtCar(this, wepInfo, wepRange, distWithTargetSc)) {

							ShootAtCarOfTarget(this, vehOfTarget, wepInfo, distWithTargetSc);
						} else if (CanWalkToCar(this, killPlayerInNoPoliceZone)) {
							if (vehOfTarget) {
								if (m_nPedType == PEDTYPE_COP || vehOfTarget->bIsBus) {
									GoToNearestDoor(vehOfTarget);
								} else {
									m_vehDoor = 0;
									if (m_pedInObjective == vehOfTarget->pDriver || vehOfTarget->bIsBus) {
										m_vehDoor = CAR_DOOR_LF;
									} else if (m_pedInObjective == vehOfTarget->pPassengers[0]) {
										m_vehDoor = CAR_DOOR_RF;
									} else if (m_pedInObjective == vehOfTarget->pPassengers[1]) {
										m_vehDoor = CAR_DOOR_LR;
									} else if (m_pedInObjective == vehOfTarget->pPassengers[2]) {
										m_vehDoor = CAR_DOOR_RR;
									}
									// Unused
									// GetPositionToOpenCarDoor(vehOfTarget, m_vehDoor);
									SetSeekCar(vehOfTarget, m_vehDoor);
									SetMoveState(PEDMOVE_RUN);
								}
							}
						}
					}
				}
				SetMoveAnim();
				break;
			}
			if (m_nMoveState == PEDMOVE_STILL && IsPedInControl()) {
				SetLookFlag(m_pedInObjective, false);
				TurnBody();
			}
			if (IsCopNextToPlayer(this, distWithTargetSc)) {
				if (m_pedInObjective->m_getUpTimer > CTimer::GetTimeInMilliseconds()
					|| m_pedInObjective->m_nPedState == PED_DRAG_FROM_CAR) {

					((CCopPed*)this)->SetArrestPlayer(m_pedInObjective);
					return;
				}
			}
			if (CanFollowTarget(this, killPlayerInNoPoliceZone)) {
				if (ShouldGetCloserToTarget(this, wepRange, distWithTargetSc)) {

					if (m_pedInObjective->EnteringCar())
						maxDistToKeep = 2.0f;

					GetCloserToTarget(this, maxDistToKeep);
					bCrouchWhenShooting = false;
					if (m_pedInObjective->m_pCurrentPhysSurface && distWithTargetSc < 5.0f) {
						if (wepRange <= 5.0f) {
							TakeGunForSpeedingPlayer(this);
						} else {
							bStopAndShoot = true;
						}
						SetMoveState(PEDMOVE_STILL);
						SetMoveAnim();
						break;
					}
					bStopAndShoot = false;
					SetMoveAnim();
					break;
				}
			}
			if (CanAttackTarget(this, wepRange, distWithTargetSc)) {
				if (bIsDucking) {
					CAnimBlendAssociation *duckAnim = RpAnimBlendClumpGetAssociation(GetClump(), ANIM_STD_DUCK_DOWN);
					if (duckAnim) {
						duckAnim->blendDelta = -2.0f;
						break;
					}
					bIsDucking = false;
				} else if (wepRange <= 5.0f) {
					HitTarget(this);

				} else {
					CEntity *foundEnt = FindEntityInLineOfFire(this, wepInfo);
					if (foundEnt == m_pedInObjective) {
						ShootAtTarget(this, distWithTargetSc, maxDistToKeep);

					} else {
						if (foundEnt) {
							if (foundEnt->IsPed()) {
								SetAttackTimer(CGeneral::GetRandomNumberInRange(500.0f, 1000.0f));
								bObstacleShowedUpDuringKillObjective = false;
							} else {
								if (foundEnt->IsObject()) {
									SetAttackTimer(CGeneral::GetRandomNumberInRange(200.0f, 400.0f));
									bObstacleShowedUpDuringKillObjective = true;
								} else if (foundEnt->IsVehicle()) {
									SetAttackTimer(CGeneral::GetRandomNumberInRange(400.0f, 600.0f));
									bObstacleShowedUpDuringKillObjective = true;
								} else {
									SetAttackTimer(CGeneral::GetRandomNumberInRange(700.0f, 1200.0f));
									bObstacleShowedUpDuringKillObjective = true;
								}
							}

							m_fleeFrom = foundEnt;
							m_fleeFrom->RegisterReference((CEntity**) &m_fleeFrom);
						}
						SetPointGunAt(m_pedInObjective);
					}
				}
			} else {
				if (!m_pedInObjective->m_pCurrentPhysSurface)
					bStopAndShoot = false;

				if (m_nPedState != PED_ATTACK && m_nPedState != PED_FIGHT) {

					// This is weird...
					if (bNotAllowedToDuck && bKindaStayInSamePlace) {
						if (!bIsDucking) {
							CAnimBlendAssociation* duckAnim = RpAnimBlendClumpGetAssociation(GetClump(), ANIM_STD_DUCK_DOWN);
							DuckDown(this, duckAnim);
							break;
						} else {
							CAnimBlendAssociation* duckAnim = RpAnimBlendClumpGetAssociation(GetClump(), ANIM_STD_DUCK_DOWN);
							if (!duckAnim || duckAnim->blendDelta < 0.0f) {
								bIsDucking = false;
							} else {
								break;
							}
						}
					}
					ChooseDistanceBehindObstacle(this, maxDistToKeep);
					AimOrFollowTarget(this, distWithTargetSc, maxDistToKeep, killPlayerInNoPoliceZone);
				}
			}

			if (IsTooCloseForGun(wepInfo, wepRange, distWithTargetSc)) {

				SetAttack(m_pedInObjective);
				if (m_attackTimer < CTimer::GetTimeInMilliseconds()) {
					int time = CGeneral::GetRandomNumberInRange(500.0f, 1000.0f);
					SetAttackTimer(time);
					SetShootTimer(time - 500);
				}
				SetMoveState(PEDMOVE_STILL);
			}
			if (CTimer::GetTimeInMilliseconds() > m_nPedStateTimer)
				m_fRotationDest = CGeneral::GetRadianAngleBetweenPoints(m_pedInObjective->GetPosition().x, m_pedInObjective->GetPosition().y, GetPosition().x, GetPosition().y);
			
			SetMoveAnim();
			break;
		}
		case OBJECTIVE_FLEE_CHAR_ON_FOOT_TILL_SAFE:
		case OBJECTIVE_FLEE_CHAR_ON_FOOT_ALWAYS:
		{
			if (InVehicle()) {
				if (m_nPedState == PED_DRIVING)
					SetObjective(OBJECTIVE_LEAVE_CAR, m_pMyVehicle);
			} else if (m_nPedState != PED_FLEE_ENTITY) {
				FleeFromChar(this);
			}
			break;
		}
		case OBJECTIVE_GOTO_CHAR_ON_FOOT:
		{
			if (m_pedInObjective) {
				float safeDistance = 2.0f;
				if (m_pedInObjective->bInVehicle)
					safeDistance = 3.0f;

				float distWithTargetSc = distWithTarget.Magnitude();
				if (m_nPedStateTimer < CTimer::GetTimeInMilliseconds()) {
					StayCloseToPed(this, distWithTargetSc, safeDistance);
				}
			} else {
				SetObjective(OBJECTIVE_NONE);
			}
			break;
		}
		case OBJECTIVE_FOLLOW_CHAR_IN_FORMATION:
		{
			if (m_pedInObjective) {
				CVector posToGo = GetFormationPosition();
				distWithTarget = posToGo - carOrOurPos;
				WalkAlongside(this, posToGo, distWithTarget);
			} else {
				SetObjective(OBJECTIVE_NONE);
			}
			break;
		}
		case OBJECTIVE_ENTER_CAR_AS_PASSENGER:
		{
			if (m_carInObjective) {
				if (!bInVehicle && m_carInObjective->m_nNumPassengers >= m_carInObjective->m_nNumMaxPassengers) {
					RestorePreviousObjective();
					RestorePreviousState();
					if (IsPedInControl())
						m_pMyVehicle = nil;

					break;
				}

				if (m_prevObjective == OBJECTIVE_HAIL_TAXI && !((CAutomobile*)m_carInObjective)->bTaxiLight) {
					RestorePreviousObjective();
					ClearObjective();
					SetWanderPath(CGeneral::GetRandomNumber() & 7);
					bIsRunning = false;
					break;
				}
				if (m_objectiveTimer && m_objectiveTimer < CTimer::GetTimeInMilliseconds()) {
					if (!EnteringCar()) {
						bool foundSeat = false;
						FindFreePassengerDoor(this, foundSeat);
						for (int i = 2; i < m_carInObjective->m_nNumMaxPassengers; ++i) {
							if (!m_carInObjective->pPassengers[i] && !(m_carInObjective->m_nGettingInFlags & CAR_DOOR_FLAG_RF)) {
								m_vehDoor = CAR_DOOR_RF;
								foundSeat = true;
							}
						}
						if (foundSeat) {
							SetPosition(GetPositionToOpenCarDoor(m_carInObjective, m_vehDoor));
							SetEnterCar(m_carInObjective, m_vehDoor);
						}
					}
					m_objectiveTimer = 0;
				}
			}
			// fall through
		}
		case OBJECTIVE_ENTER_CAR_AS_DRIVER:
		{
			if (!m_carInObjective || bInVehicle) {
#ifdef VC_PED_PORTS
				if (bInVehicle && m_pMyVehicle != m_carInObjective) {
					SetExitCar(m_pMyVehicle, 0);
				} else
#endif
				{
					bObjectiveCompleted = true;
					bScriptObjectiveCompleted = true;
					RestorePreviousState();
				}
			} else {
				if (m_leaveCarTimer > CTimer::GetTimeInMilliseconds()) {
					SetMoveState(PEDMOVE_STILL);
					break;
				}
				if (IsPedInControl()) {
					if (m_prevObjective == OBJECTIVE_KILL_CHAR_ANY_MEANS) {
						if (distWithTarget.Magnitude() < 20.0f) {
							RestorePreviousObjective();
							RestorePreviousState();
							return;
						}
						if (m_objective == OBJECTIVE_ENTER_CAR_AS_DRIVER) {
							if (m_carInObjective->pDriver
#ifdef VC_PED_PORTS
								&& !IsPlayer()
#endif
								) {
								if (m_carInObjective->pDriver->m_objective == OBJECTIVE_KILL_CHAR_ANY_MEANS && m_carInObjective->pDriver != m_pedInObjective) {
									SetObjective(OBJECTIVE_ENTER_CAR_AS_PASSENGER, m_carInObjective);
									m_carInObjective->bIsBeingCarJacked = false;
								}
							}
						}
					} else if (m_objective != OBJECTIVE_ENTER_CAR_AS_PASSENGER) {
						if (m_carInObjective->pDriver
#ifdef VC_PED_PORTS
							&& (CharCreatedBy != MISSION_CHAR || m_carInObjective->pDriver->CharCreatedBy != RANDOM_CHAR)
#endif
							) {
							RideWithFriend(this);
						}
					}
					if (m_carInObjective->IsUpsideDown() && m_carInObjective->m_vehType != VEHICLE_TYPE_BIKE) {
						RestorePreviousObjective();
						RestorePreviousState();
						return;
					}
					SeekCarOrBoat(this);

					if (m_carInObjective && m_carInObjective->m_fHealth > 0.0f) {
						distWithTarget = m_carInObjective->GetPosition() - GetPosition();
						if (!bInVehicle) {
							if (nEnterCarRangeMultiplier * ENTER_CAR_MAX_DIST < distWithTarget.Magnitude()) {
								if (IsEmptyCarOffScreen(this))
									WarpPedToNearEntityOffScreen(m_carInObjective);

								if (CharCreatedBy != MISSION_CHAR || m_prevObjective == OBJECTIVE_KILL_CHAR_ANY_MEANS
#ifdef VC_PED_PORTS
									|| IsPlayer() && !CPad::GetPad(0)->ArePlayerControlsDisabled()
#endif
									) {
									RestorePreviousObjective();
									RestorePreviousState();
									if (IsPedInControl())
										m_pMyVehicle = nil;
								} else {
									SetIdle();
									SetMoveState(PEDMOVE_STILL);
								}
							}
						}
					} else if (!bInVehicle) {
						RestorePreviousObjective();
						RestorePreviousState();
						if (IsPedInControl())
							m_pMyVehicle = nil;
					}
				}
			}
			break;
		}
		case OBJECTIVE_DESTROY_CAR:
		{
			if (!m_carInObjective) {
				ClearLookFlag();
				bObjectiveCompleted = true;
				break;
			}
			float distWithTargetSc = distWithTarget.Magnitude();
			CWeaponInfo *wepInfo = CWeaponInfo::GetWeaponInfo(GetWeapon()->m_eWeaponType);
			float wepRange = wepInfo->m_fRange;
			m_pLookTarget = m_carInObjective;
			m_pLookTarget->RegisterReference((CEntity **) &m_pLookTarget);

			m_pSeekTarget = m_carInObjective;
			m_pSeekTarget->RegisterReference((CEntity**) &m_pSeekTarget);

			TurnBody();
			if (m_carInObjective->m_fHealth <= 0.0f) {
				ClearLookFlag();
				bScriptObjectiveCompleted = true;
				break;
			}

			if (CanFireAtTarget(this, wepInfo, distWithTargetSc, wepRange)) {

				// I hope so
				CVector ourHead = GetMatrix() * CVector(0.5f, 0.0f, 0.6f);
				CVector maxShotPos = m_carInObjective->GetPosition() - ourHead;
				maxShotPos *= wepInfo->m_fRange / maxShotPos.Magnitude();
				maxShotPos += ourHead;

				CColPoint foundCol;
				CEntity *foundEnt;

				CWorld::bIncludeDeadPeds = true;
				CWorld::ProcessLineOfSight(ourHead, maxShotPos, foundCol, foundEnt, true, true, true, true, false, true, false);
				CWorld::bIncludeDeadPeds = false;
				if (foundEnt == m_carInObjective) {
					SetAttack(m_carInObjective);
					SetWeaponLockOnTarget(m_carInObjective);
					SetShootTimer(CGeneral::GetRandomNumberInRange(500, 2000));
					if (distWithTargetSc > 10.0f && !bKindaStayInSamePlace) {
						SetAttackTimer(CGeneral::GetRandomNumberInRange(2000, 5000));
					} else {
						SetAttackTimer(CGeneral::GetRandomNumberInRange(50, 300));
						SetMoveState(PEDMOVE_STILL);
					}
				}
			} else if (m_nPedState != PED_ATTACK && !bKindaStayInSamePlace) {

				float safeDistance;
				if (wepRange <= 5.0f)
					safeDistance = 3.0f;
				else
					safeDistance = wepRange * 0.25f;

				SetSeek(m_carInObjective, safeDistance);
				SetMoveState(PEDMOVE_RUN);
			}
			SetLookFlag(m_carInObjective, false);
			TurnBody();
			break;
		}
		case OBJECTIVE_GOTO_AREA_ANY_MEANS:
		{
			distWithTarget = m_nextRoutePointPos - GetPosition();
			distWithTarget.z = 0.0f;
			if (InVehicle()) {
				CCarAI::GetCarToGoToCoors(m_pMyVehicle, &m_nextRoutePointPos);
				CCarCtrl::RegisterVehicleOfInterest(m_pMyVehicle);
				if (distWithTarget.MagnitudeSqr() < sq(20.0f)) {
					m_pMyVehicle->AutoPilot.m_nCruiseSpeed = 0;
					ForceStoredObjective(OBJECTIVE_GOTO_AREA_ANY_MEANS);
					SetObjective(OBJECTIVE_LEAVE_CAR, m_pMyVehicle);
				}
				break;
			}
			if (distWithTarget.Magnitude() > 30.0f) {
				if (m_pMyVehicle) {
					m_pMyVehicle->AutoPilot.m_nCruiseSpeed = 0;
				} else {
					float closestVehDist = SQR(60.0f);
					int16 lastVehicle;
					CEntity* vehicles[8];
					CWorld::FindObjectsInRange(GetPosition(), 25.0f, true, &lastVehicle, 6, vehicles, false, true, false, false, false);
					CVehicle* foundVeh = nil;
					for (int i = 0; i < lastVehicle; i++) {
						CVehicle* nearVeh = (CVehicle*)vehicles[i];
						/*
						Not used.
						CVector vehSpeed = nearVeh->GetSpeed();
						CVector ourSpeed = GetSpeed();
						*/
						CVector vehDistVec = nearVeh->GetPosition() - GetPosition();
						if (vehDistVec.MagnitudeSqr() < closestVehDist
							&& m_pedInObjective->m_pMyVehicle != nearVeh)
						{
							foundVeh = nearVeh;
							closestVehDist = vehDistVec.MagnitudeSqr();
						}
					}
					m_pMyVehicle = foundVeh;
					if (m_pMyVehicle) {
						m_pMyVehicle->RegisterReference((CEntity **) &m_pMyVehicle);
						m_pMyVehicle->AutoPilot.m_nCruiseSpeed = 0;
						SetObjective(OBJECTIVE_ENTER_CAR_AS_DRIVER, m_pMyVehicle);
					}
				}
				break;
			}
			// fall through
		}
		case OBJECTIVE_GOTO_AREA_ON_FOOT:
		case OBJECTIVE_RUN_TO_AREA:
		{
			if (MustLeaveCarToWalk(this)) {
				SetObjective(OBJECTIVE_LEAVE_CAR, m_pMyVehicle);
			} else {
				GoToRoutePoint(this, distWithTarget);
			}

			break;
		}
		case OBJECTIVE_GUARD_ATTACK:
			GuardAgainstIntruder(distWithTarget);
			break;
		case OBJECTIVE_FOLLOW_ROUTE:
			FollowRoute(this);
			break;
		case OBJECTIVE_SOLICIT_VEHICLE:
			SolicitVehicle(this);
			break;
		case OBJECTIVE_HAIL_TAXI:
			HailTaxi(this);
			break;
		case OBJECTIVE_CATCH_TRAIN:
		{
			if (m_carInObjective) {
				SetObjective(OBJECTIVE_ENTER_CAR_AS_PASSENGER, m_carInObjective);
			} else {
				CVehicle* trainToEnter = nil;
				float closestCarDist = CHECK_NEARBY_THINGS_MAX_DIST;
				CVector pos = GetPosition();
				int16 lastVehicle;
				CEntity* vehicles[8];

				CWorld::FindObjectsInRange(pos, 10.0f, true, &lastVehicle, 6, vehicles, false, true, false, false, false);
				for (int i = 0; i < lastVehicle; i++) {
					CVehicle* nearVeh = (CVehicle*)vehicles[i];
					if (nearVeh->IsTrain()) {
						CVector vehDistVec = GetPosition() - nearVeh->GetPosition();
						float vehDist = vehDistVec.Magnitude();
						if (vehDist < closestCarDist && m_pedInObjective->m_pMyVehicle != nearVeh)
						{
							trainToEnter = nearVeh;
							closestCarDist = vehDist;
						}
					}
				}
				if (trainToEnter) {
					m_carInObjective = trainToEnter;
					m_carInObjective->RegisterReference((CEntity **) &m_carInObjective);
				}
			}
			break;
		}
		case OBJECTIVE_BUY_ICE_CREAM:
			if (m_carInObjective) {
				if (m_nPedState != PED_FLEE_ENTITY && m_nPedState != PED_BUY_ICECREAM)
					SetSeekCar(m_carInObjective, 0);
			} else {
				RestorePreviousObjective();
				RestorePreviousState();
				if (IsPedInControl())
					m_pMyVehicle = nil;
			}
			break;
		case OBJECTIVE_STEAL_ANY_CAR:
		{
			if (bInVehicle) {
				bScriptObjectiveCompleted = true;
				RestorePreviousObjective();
			} else if (m_carJackTimer < CTimer::GetTimeInMilliseconds()) {
				StealNearestCar(this);
			}
			break;
		}
		case OBJECTIVE_MUG_CHAR:
		{
			if (m_pedInObjective) {
				if (IsVictimOutOfReach(this)) {
					ClearObjective();
					return;
				}
				if (m_pedInObjective->m_nMoveState > PEDMOVE_WALK) {
					ClearObjective();
					return;
				}
				if (m_pedInObjective->m_objective == OBJECTIVE_KILL_CHAR_ON_FOOT && m_pedInObjective->m_pedInObjective == this) {
					SetObjective(OBJECTIVE_FLEE_CHAR_ON_FOOT_TILL_SAFE, m_pedInObjective);
					SetMoveState(PEDMOVE_SPRINT);
					return;
				}
				if (IsVictimFleeing(this)) {
					ClearObjective();
					SetFindPathAndFlee(m_pedInObjective, 15000, true);
					return;
				}
				float distWithTargetScSqr = distWithTarget.MagnitudeSqr();
				if (distWithTargetScSqr <= sq(10.0f)) {
					if (distWithTargetScSqr <= sq(1.4f)) {
						CAnimBlendAssociation *reloadAssoc = RpAnimBlendClumpGetAssociation(GetClump(), ANIM_STD_AK_RELOAD);
						m_fRotationDest = CGeneral::GetRadianAngleBetweenPoints(
							m_pedInObjective->GetPosition().x, m_pedInObjective->GetPosition().y,
							GetPosition().x, GetPosition().y);

						if (reloadAssoc || !m_pedInObjective->IsPedShootable()) {
							if (IsReloadAlmostDone(reloadAssoc)) {
								RobVictim(this, distWithTarget);
							}
						} else {
							ThreatenVictim(this);
						}
					} else {
						WalkToVictim(this);
					}
				} else {
					ClearObjective();
					SetWanderPath(CGeneral::GetRandomNumber() & 7);
				}
			} else {
#ifdef VC_PED_PORTS
				m_objective = OBJECTIVE_NONE;
#endif
				ClearObjective();
			}
			break;
		}
		case OBJECTIVE_FLEE_CAR:
			if (CanFleeFromCar(this)) {
				RestorePreviousObjective();
				SetFlee(m_pMyVehicle, 6000);
				break;
			}
			// fall through
		case OBJECTIVE_LEAVE_CAR:
			if (CTimer::GetTimeInMilliseconds() > m_leaveCarTimer) {
				if (InVehicle()
#ifdef VC_PED_PORTS
					&& (FindPlayerPed() != this || !CPad::GetPad(0)->GetAccelerate()
						|| bBusJacked)
#endif
					) {
					if (m_nPedState != PED_EXIT_CAR && m_nPedState != PED_DRAG_FROM_CAR && m_nPedState != PED_EXIT_TRAIN
						&& (m_nPedType != PEDTYPE_COP
#ifdef VC_PED_PORTS
							|| m_pMyVehicle->IsBoat()
#endif
							|| m_pMyVehicle->m_vecMoveSpeed.MagnitudeSqr2D() < sq(0.005f))) {
						LeaveVehicle(this);
					}
				} else {
					RestorePreviousObjective();
				}
			}
			break;
#ifdef VC_PED_PORTS
		case OBJECTIVE_LEAVE_CAR_AND_DIE:
		{
			if (CTimer::GetTimeInMilliseconds() > m_leaveCarTimer) {
				if (InVehicle()) {
					if (m_nPedState != PED_EXIT_CAR && m_nPedState != PED_DRAG_FROM_CAR && m_nPedState != PED_EXIT_TRAIN) {
						if (m_pMyVehicle->IsBoat())
							SetExitBoat(m_pMyVehicle);
						else if (m_pMyVehicle->bIsBus)
							SetExitCar(m_pMyVehicle, 0);
						else {
							eCarNodes doorNode = CAR_DOOR_LF;
							if (m_pMyVehicle->pDriver != this) {
								if (m_pMyVehicle->pPassengers[0] == this) {
									doorNode = CAR_DOOR_RF;
								} else if (m_pMyVehicle->pPassengers[1] == this) {
									doorNode = CAR_DOOR_LR;
								} else if (m_pMyVehicle->pPassengers[2] == this) {
									doorNode = CAR_DOOR_RR;
								}
							}
							SetBeingDraggedFromCar(m_pMyVehicle, doorNode, false);
						}
					}
				}
			}
			break;
		}
#endif
	}
	EndObjectiveIfOver(this);
}
