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

void
CPed::UpdateFromLeader(void)
{
	if (CTimer::GetTimeInMilliseconds() <= m_objectiveTimer)
		return;

	if (!m_leader)
		return;

	CVector leaderDist;
	MeasureDistToLeader(this, leaderDist);

	if (leaderDist.Magnitude() > 30.0f) {
		LeaveLeader(this);
		return;
	}

	if (IsPedInControl()) {
		if (m_nWaitState == WAITSTATE_PLAYANIM_TAXI)
			WarpPedToNearLeaderOffScreen();

		if (m_leader->m_nPedState == PED_DEAD) {
			SetLeader(nil);
			SetObjective(OBJECTIVE_FLEE_ON_FOOT_TILL_SAFE);
			return;
		}
		if (!m_leader->bInVehicle) {
			if (m_leader->m_objective != OBJECTIVE_ENTER_CAR_AS_DRIVER) {
				if (bInVehicle) {
					if (MustGetOut(this))
						SetObjective(OBJECTIVE_LEAVE_CAR, m_pMyVehicle);

					return;
				}
				StopEnteringCar(this);
			}
			if (IsRandomProstitute(this)) {
				SetLeader(nil);
				return;
			}
		}
		if (IsLeaderDrivingAway(this)) {
			EnterCarOfLeader(this);
		} else if (CanKeepObjective(this)) {

			if (m_leader->m_nPedState == PED_ATTACK) {
				AttackTargetOfLeader(this);
			} else {
				if (IsPedInControl() && m_nPedState != PED_ATTACK) {
#ifndef VC_PED_PORTS
					SetObjective(OBJECTIVE_GOTO_CHAR_ON_FOOT, m_leader);
					SetObjectiveTimer(0);
#else
					if (m_leader->m_objective == OBJECTIVE_NONE && m_objective == OBJECTIVE_NONE
						&& m_leader->m_nPedState == PED_CHAT && m_nPedState == PED_CHAT) {

						SetObjective(OBJECTIVE_NONE);
					} else {
						SetObjective(OBJECTIVE_GOTO_CHAR_ON_FOOT, m_leader);
						SetObjectiveTimer(0);
					}
#endif
				}
				AttackThreatToLeader(this);
			}
		} else {
			switch (m_leader->m_objective) {
				case OBJECTIVE_WAIT_ON_FOOT:
				case OBJECTIVE_FLEE_ON_FOOT_TILL_SAFE:
				case OBJECTIVE_WAIT_IN_CAR:
				case OBJECTIVE_FOLLOW_ROUTE:
					SetObjective(m_leader->m_objective);
					m_objectiveTimer = m_leader->m_objectiveTimer;
					break;
				case OBJECTIVE_GUARD_SPOT:
					SetObjective(OBJECTIVE_GUARD_SPOT, m_leader->m_vecSeekPosEx);
					m_objectiveTimer = m_leader->m_objectiveTimer;
					break;
				case OBJECTIVE_KILL_CHAR_ON_FOOT:
				case OBJECTIVE_KILL_CHAR_ANY_MEANS:
				case OBJECTIVE_GOTO_CHAR_ON_FOOT:
					CopyTargetOfLeader(this);
					break;
				case OBJECTIVE_ENTER_CAR_AS_PASSENGER:
				case OBJECTIVE_ENTER_CAR_AS_DRIVER:
					if (m_leader->m_carInObjective) {
						SetObjective(OBJECTIVE_ENTER_CAR_AS_PASSENGER, m_leader->m_carInObjective);
						return;
					}
					break;
				case OBJECTIVE_GUARD_ATTACK:
					return;
				case OBJECTIVE_HAIL_TAXI:
					m_leader = nil;
					SetObjective(OBJECTIVE_NONE);
					break;
				default:
					SetObjective(OBJECTIVE_GOTO_CHAR_ON_FOOT, m_leader);
					SetObjectiveTimer(0);
					break;
			}
		}
	} else if (bInVehicle) {
		if (HasLeaderLeftCar(this)) {

			switch (m_leader->m_objective) {
				case OBJECTIVE_ENTER_CAR_AS_PASSENGER:
				case OBJECTIVE_ENTER_CAR_AS_DRIVER:
					if (IsInCarOfLeader(this))
						break;

					// fall through
				default:
					if (CanLeaveCar(this)) {
#ifdef VC_PED_PORTS
						m_leaveCarTimer = CTimer::GetTimeInMilliseconds() + 250;
#endif
						SetObjective(OBJECTIVE_LEAVE_CAR, m_pMyVehicle);
					}

					break;
			}
		}
	}
}

void
CPed::SetFormation(eFormation type)
{
	// FIX: Formations in GetFormationPosition were in range 1-8, whereas in here it's 0-7.
	//      To not change the behaviour, range in here tweaked by 1 with the use of enum.

	switch (m_pedFormation) {
		case FORMATION_REAR:
		case FORMATION_REAR_LEFT:
		case FORMATION_REAR_RIGHT:
		case FORMATION_FRONT_LEFT:
		case FORMATION_FRONT_RIGHT:
		case FORMATION_LEFT:
		case FORMATION_RIGHT:
		case FORMATION_FRONT:
			break;
		default:
			Error("Unknown formation type, PedAI.cpp");
			break;
	}
	m_pedFormation = type;
}

static void
ChooseFormationOffset(CPed *ped, CVector &formationOffset)
{
	switch (ped->m_pedFormation) {
		case FORMATION_REAR:
			formationOffset = CVector(0.0f, -1.5f, 0.0f);
			break;
		case FORMATION_REAR_LEFT:
			formationOffset = CVector(-1.5f, -1.5f, 0.0f);
			break;
		case FORMATION_REAR_RIGHT:
			formationOffset = CVector(1.5f, -1.5f, 0.0f);
			break;
		case FORMATION_FRONT_LEFT:
			formationOffset = CVector(-1.5f, 1.5f, 0.0f);
			break;
		case FORMATION_FRONT_RIGHT:
			formationOffset = CVector(1.5f, 1.5f, 0.0f);
			break;
		case FORMATION_LEFT:
			formationOffset = CVector(-1.5f, 0.0f, 0.0f);
			break;
		case FORMATION_RIGHT:
			formationOffset = CVector(1.5f, 0.0f, 0.0f);
			break;
		case FORMATION_FRONT:
			formationOffset = CVector(0.0f, 1.5f, 0.0f);
			break;
		default:
			formationOffset = CVector(0.0f, 0.0f, 0.0f);
			break;
	}
}

CVector
CPed::GetFormationPosition(void)
{
	if (m_pedInObjective->m_nPedState == PED_DEAD) {
		if (!m_pedInObjective->m_pedInObjective) {
			m_pedInObjective = nil;
			return GetPosition();
		}
		m_pedInObjective = m_pedInObjective->m_pedInObjective;
	}

	CVector formationOffset;
	ChooseFormationOffset(this, formationOffset);
	return formationOffset + m_pedInObjective->GetPosition();
}

static bool
CanAppearAt(CPed *ped, const CVector &appropriatePos, const CVector &warpToPos)
{
	return !TheCamera.IsSphereVisible(appropriatePos, 0.6f)
		&& CWorld::GetIsLineOfSightClear(appropriatePos, warpToPos, true, true, false, true, false, false, false)
		&& !CWorld::TestSphereAgainstWorld(appropriatePos, 0.6f, ped, true, true, false, true, false, false);
}

static bool
MustStayHere(CPed *ped)
{
	return ped->GetIsOnScreen() || ped->m_leaveCarTimer > CTimer::GetTimeInMilliseconds();
}

static bool
IsAtOtherLevel(const CVector &zCorrectedPos, const CVector &warpToPos, const CVector &appropriatePos)
{
	return Abs(zCorrectedPos.z - warpToPos.z) >= 3.0f && Abs(zCorrectedPos.z - appropriatePos.z) >= 3.0f;
}

bool
CPed::WarpPedToNearLeaderOffScreen(void)
{
	bool teleported = false;
	if (MustStayHere(this))
		return false;

	CVector warpToPos = m_leader->GetPosition();
	CVector distVec = warpToPos - GetPosition();
	float halfOfDist = distVec.Magnitude() * 0.5f;
	CVector halfNormalizedDist = distVec / halfOfDist;

	CVector appropriatePos = GetPosition();
	CVector zCorrectedPos = appropriatePos;
	int tryCount = Min(10, halfOfDist);
	for (int i = 0; i < tryCount; ++i) {
		appropriatePos += halfNormalizedDist;
		CPedPlacement::FindZCoorForPed(&zCorrectedPos);

		if (IsAtOtherLevel(zCorrectedPos, warpToPos, appropriatePos))
			continue;

		appropriatePos.z = zCorrectedPos.z;
		if (CanAppearAt(this, appropriatePos, warpToPos)) {
			teleported = true;
			Teleport(appropriatePos);
		}
	}
	m_leaveCarTimer = CTimer::GetTimeInMilliseconds() + 3000;
	return teleported;
}

bool
CPed::WarpPedToNearEntityOffScreen(CEntity *warpTo)
{
	bool teleported = false;
	if (MustStayHere(this))
		return false;

	CVector warpToPos = warpTo->GetPosition();
	CVector distVec = warpToPos - GetPosition();
	float halfOfDist = distVec.Magnitude() * 0.5f;
	CVector halfNormalizedDist = distVec / halfOfDist;

	CVector appropriatePos = GetPosition();
	CVector zCorrectedPos = appropriatePos;
	int tryCount = Min(10, halfOfDist);
	for (int i = 0; i < tryCount; ++i) {
		appropriatePos += halfNormalizedDist;
		CPedPlacement::FindZCoorForPed(&zCorrectedPos);

		if (IsAtOtherLevel(zCorrectedPos, warpToPos, appropriatePos))
			continue;

		appropriatePos.z = zCorrectedPos.z;
		if (CanAppearAt(this, appropriatePos, warpToPos)) {
			teleported = true;
			Teleport(appropriatePos);
		}
	}
	m_leaveCarTimer = CTimer::GetTimeInMilliseconds() + 3000;
	return teleported;
}
