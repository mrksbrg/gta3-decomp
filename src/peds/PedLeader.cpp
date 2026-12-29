#include "common.h"
#include "harness.h"
#include "main.h"
#include "Particle.h"
#include "RpAnimBlend.h"
#include "Ped.h"
#include "Wanted.h"
#include "AnimBlendAssociation.h"
#include "DMAudio.h"
#include "General.h"
#include "HandlingMgr.h"
#include "Replay.h"
#include "Camera.h"
#include "PedPlacement.h"
#include "ZoneCull.h"
#include "Pad.h"
#include "Pickups.h"
#include "Train.h"
#include "PedRoutes.h"
#include "CopPed.h"
#include "Script.h"
#include "CarCtrl.h"
#include "WaterLevel.h"
#include "CarAI.h"
#include "Zones.h"
#include "Cranes.h"

static void
GoOnWithoutLeader(CPed *ped)
{
	if (ped->CharCreatedBy == MISSION_CHAR) {
		ped->SetIdle();
	} else {
		ped->SetWanderPath(CGeneral::GetRandomNumberInRange(0,8));
	}
}

void
CPed::ClearLeader(void)
{
	if (!m_leader)
		return;

	m_leader = nil;
	if (IsPedInControl()) {
		SetObjective(OBJECTIVE_NONE);
		GoOnWithoutLeader(this);
	} else if (m_objective != OBJECTIVE_NONE) {
		bClearObjective = true;
	}
}

static bool
IsLeaderDriving(CPed *ped)
{
	return ped->m_leader->bInVehicle && ped->m_leader->m_nPedState == PED_DRIVING;
}

static bool
IsLeaderDrivingAway(CPed *ped)
{
	return !ped->bInVehicle && IsLeaderDriving(ped);
}

static bool
HasToldToWait(CPed *ped)
{
	return ped->m_leader->IsPlayer() && ped->m_leader->m_objective == OBJECTIVE_WAIT_ON_FOOT;
}

static bool
CanKeepObjective(CPed *ped)
{
	return ped->m_leader->m_objective == OBJECTIVE_NONE || (HasToldToWait(ped))
		|| ped->m_objective == ped->m_leader->m_objective;
}

static bool
IsLeaderOnFoot(CPed *ped)
{
	return !ped->m_leader->bInVehicle || ped->m_leader->m_nPedState == PED_EXIT_CAR;
}

static bool
HasLeaderLeftCar(CPed *ped)
{
	return (IsLeaderOnFoot(ped)) && ped->m_objective != OBJECTIVE_WAIT_IN_CAR_THEN_GET_OUT;
}

static bool
IsOtherPed(CPed *ped, CEntity *lookTargetOfLeader)
{
	return lookTargetOfLeader->IsPed() && lookTargetOfLeader != ped;
}

static bool
CanLookAtTargetOfLeader(CPed *ped, CEntity *lookTargetOfLeader)
{
	return lookTargetOfLeader && ped->m_objective != OBJECTIVE_KILL_CHAR_ON_FOOT
		&& IsOtherPed(ped, lookTargetOfLeader);
}

static bool
IsGuardingPlayer(CPed *ped)
{
	return ped->m_nPedState == PED_IDLE && ped->m_leader->IsPlayer();
}

static bool
SeesThreat(CPed *ped)
{
	return ped->ScanForThreats() && ped->m_threatEntity;
}

static bool
CanShootAgain(CPed *ped)
{
	return ped->m_attackTimer < CTimer::GetTimeInMilliseconds() && !ped->GetWeapon()->IsTypeMelee();
}

static void
AttackThreatToLeader(CPed *ped)
{
	if (IsGuardingPlayer(ped)) {
		if (SeesThreat(ped)) {
			ped->m_pLookTarget = ped->m_threatEntity;
			ped->m_pLookTarget->RegisterReference((CEntity **) &ped->m_pLookTarget);
			ped->TurnBody();
			if (CanShootAgain(ped)) {
				ped->SetWeaponLockOnTarget(ped->m_threatEntity);
				ped->SetAttack(ped->m_threatEntity);
			}
		}
	}
}

static bool
IsNotEnteringCar(CPed *ped)
{
	return ped->m_objective != OBJECTIVE_ENTER_CAR_AS_PASSENGER && ped->m_objective != OBJECTIVE_ENTER_CAR_AS_DRIVER;
}

static bool
HasSeatInCarOfLeader(CPed *ped)
{
	return ped->m_leader->m_pMyVehicle->m_nNumPassengers < ped->m_leader->m_pMyVehicle->m_nNumMaxPassengers;
}

static void
EnterCarOfLeader(CPed *ped)
{
	if (IsNotEnteringCar(ped)) {
		if (HasSeatInCarOfLeader(ped))
			ped->SetObjective(OBJECTIVE_ENTER_CAR_AS_PASSENGER, ped->m_leader->m_pMyVehicle);
	}
}

static void
AttackTargetOfLeader(CPed *ped)
{
	CEntity *lookTargetOfLeader = ped->m_leader->m_pLookTarget;
	if (CanLookAtTargetOfLeader(ped, lookTargetOfLeader)) {

		ped->SetObjective(OBJECTIVE_KILL_CHAR_ON_FOOT, lookTargetOfLeader);
		ped->SetObjectiveTimer(8000);
		ped->SetLookFlag(ped->m_leader->m_pLookTarget, false);
		ped->SetLookTimer(500);
	}
}

static void
LeaveLeader(CPed *ped)
{
	if (ped->IsPedInControl()) {
		ped->SetObjective(OBJECTIVE_NONE);
		ped->SetIdle();
		ped->SetMoveState(PEDMOVE_STILL);
	}
	ped->SetLeader(nil);
}

static bool
MustGetOut(CPed *ped)
{
	return ped->m_objective != OBJECTIVE_WAIT_IN_CAR_THEN_GET_OUT && ped->m_objective != OBJECTIVE_LEAVE_CAR;
}

static bool
IsRandomProstitute(CPed *ped)
{
	return ped->m_nPedType == PEDTYPE_PROSTITUTE && ped->CharCreatedBy == RANDOM_CHAR;
}

static bool
IsInCarOfLeader(CPed *ped)
{
	return ped->m_pMyVehicle == ped->m_leader->m_pMyVehicle || ped->m_pMyVehicle == ped->m_leader->m_carInObjective;
}

static bool
CanLeaveCar(CPed *ped)
{
	return ped->m_pMyVehicle && ped->m_objective != OBJECTIVE_LEAVE_CAR;
}

static void
StopEnteringCar(CPed *ped)
{
	if (ped->m_objective == OBJECTIVE_ENTER_CAR_AS_PASSENGER) {
		ped->RestorePreviousObjective();
		ped->RestorePreviousState();
	}
}

static void
MeasureDistToLeader(CPed *ped, CVector &leaderDist)
{
	if (ped->m_leader->InVehicle())
		leaderDist = ped->m_leader->m_pMyVehicle->GetPosition() - ped->GetPosition();
	else
		leaderDist = ped->m_leader->GetPosition() - ped->GetPosition();
}

static void
CopyTargetOfLeader(CPed *ped)
{
	if (ped->m_leader->m_pedInObjective) {
		ped->SetObjective(ped->m_leader->m_objective, ped->m_leader->m_pedInObjective);
		ped->m_objectiveTimer = ped->m_leader->m_objectiveTimer;
	}
}

static void
LeaveCarWithLeader(CPed *ped)
{
	if (HasLeaderLeftCar(ped)) {

		switch (ped->m_leader->m_objective) {
			case OBJECTIVE_ENTER_CAR_AS_PASSENGER:
			case OBJECTIVE_ENTER_CAR_AS_DRIVER:
				if (IsInCarOfLeader(ped))
					break;

				// fall through
			default:
				if (CanLeaveCar(ped)) {
#ifdef VC_PED_PORTS
					ped->m_leaveCarTimer = CTimer::GetTimeInMilliseconds() + 250;
#endif
					ped->SetObjective(OBJECTIVE_LEAVE_CAR, ped->m_pMyVehicle);
				}

				break;
		}
	}
}

static void
WalkWithLeader(CPed *ped)
{
	if (ped->IsPedInControl() && ped->m_nPedState != PED_ATTACK) {
#ifndef VC_PED_PORTS
		ped->SetObjective(OBJECTIVE_GOTO_CHAR_ON_FOOT, ped->m_leader);
		ped->SetObjectiveTimer(0);
#else
		if (ped->m_leader->m_objective == OBJECTIVE_NONE && ped->m_objective == OBJECTIVE_NONE
			&& ped->m_leader->m_nPedState == PED_CHAT && ped->m_nPedState == PED_CHAT) {

			ped->SetObjective(OBJECTIVE_NONE);
		} else {
			ped->SetObjective(OBJECTIVE_GOTO_CHAR_ON_FOOT, ped->m_leader);
			ped->SetObjectiveTimer(0);
		}
#endif
	}
}

static void
CopyObjectiveOfLeader(CPed *ped)
{
	switch (ped->m_leader->m_objective) {
		case OBJECTIVE_WAIT_ON_FOOT:
		case OBJECTIVE_FLEE_ON_FOOT_TILL_SAFE:
		case OBJECTIVE_WAIT_IN_CAR:
		case OBJECTIVE_FOLLOW_ROUTE:
			ped->SetObjective(ped->m_leader->m_objective);
			ped->m_objectiveTimer = ped->m_leader->m_objectiveTimer;
			break;
		case OBJECTIVE_GUARD_SPOT:
			ped->SetObjective(OBJECTIVE_GUARD_SPOT, ped->m_leader->m_vecSeekPosEx);
			ped->m_objectiveTimer = ped->m_leader->m_objectiveTimer;
			break;
		default:
			ped->SetObjective(OBJECTIVE_GOTO_CHAR_ON_FOOT, ped->m_leader);
			ped->SetObjectiveTimer(0);
			break;
	}
}

static void
FollowLeaderToTarget(CPed *ped)
{
	switch (ped->m_leader->m_objective) {
		case OBJECTIVE_KILL_CHAR_ON_FOOT:
		case OBJECTIVE_KILL_CHAR_ANY_MEANS:
		case OBJECTIVE_GOTO_CHAR_ON_FOOT:
			CopyTargetOfLeader(ped);
			break;
		case OBJECTIVE_ENTER_CAR_AS_PASSENGER:
		case OBJECTIVE_ENTER_CAR_AS_DRIVER:
			if (ped->m_leader->m_carInObjective) {
				ped->SetObjective(OBJECTIVE_ENTER_CAR_AS_PASSENGER, ped->m_leader->m_carInObjective);
				return;
			}
			break;
		default:
			CopyObjectiveOfLeader(ped);
			break;
	}
}

static void
FollowObjectiveOfLeader(CPed *ped)
{
	switch (ped->m_leader->m_objective) {
		case OBJECTIVE_GUARD_ATTACK:
			return;
		case OBJECTIVE_HAIL_TAXI:
			ped->m_leader = nil;
			ped->SetObjective(OBJECTIVE_NONE);
			break;
		default:
			FollowLeaderToTarget(ped);
			break;
	}
}

static void
GetOutIfNeeded(CPed *ped)
{
	if (MustGetOut(ped))
		ped->SetObjective(OBJECTIVE_LEAVE_CAR, ped->m_pMyVehicle);
}

static bool
GetsOutOrLeavesLeader(CPed *ped)
{
	if (!ped->m_leader->bInVehicle) {
		if (ped->m_leader->m_objective != OBJECTIVE_ENTER_CAR_AS_DRIVER) {
			if (ped->bInVehicle) {
				GetOutIfNeeded(ped);

				return true;
			}
			StopEnteringCar(ped);
		}
		if (IsRandomProstitute(ped)) {
			ped->SetLeader(nil);
			return true;
		}
	}
	return false;
}

static void
SupportLeader(CPed *ped)
{
	if (ped->m_leader->m_nPedState == PED_ATTACK) {
		AttackTargetOfLeader(ped);
	} else {
		WalkWithLeader(ped);
		AttackThreatToLeader(ped);
	}
}

static bool
HasNoLeaderNearby(CPed *ped)
{
	if (!ped->m_leader)
		return true;

	CVector leaderDist;
	MeasureDistToLeader(ped, leaderDist);

	if (leaderDist.Magnitude() > 30.0f) {
		LeaveLeader(ped);
		return true;
	}
	return false;
}

static void
ActWithLeader(CPed *ped)
{
	if (IsLeaderDrivingAway(ped)) {
		EnterCarOfLeader(ped);
	} else if (CanKeepObjective(ped)) {
		SupportLeader(ped);
	} else {
		FollowObjectiveOfLeader(ped);
	}
}

void
CPed::UpdateFromLeader(void)
{
	if (CTimer::GetTimeInMilliseconds() <= m_objectiveTimer)
		return;

	if (HasNoLeaderNearby(this))
		return;

	if (IsPedInControl()) {
		if (m_nWaitState == WAITSTATE_PLAYANIM_TAXI)
			WarpPedToNearLeaderOffScreen();

		if (m_leader->m_nPedState == PED_DEAD) {
			SetLeader(nil);
			SetObjective(OBJECTIVE_FLEE_ON_FOOT_TILL_SAFE);
			return;
		}
		if (GetsOutOrLeavesLeader(this))
			return;
		ActWithLeader(this);
	} else if (bInVehicle) {
		LeaveCarWithLeader(this);
	}
}
