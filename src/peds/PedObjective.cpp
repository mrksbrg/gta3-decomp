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
#include "PedObjectiveHelpers.h"

#ifdef VC_PED_PORTS
static eCarNodes
FindDoorOfPedInCar(CPed *ped)
{
	eCarNodes doorNode = CAR_DOOR_LF;
	if (ped->m_pMyVehicle->pDriver != ped) {
		if (ped->m_pMyVehicle->pPassengers[0] == ped) {
			doorNode = CAR_DOOR_RF;
		} else if (ped->m_pMyVehicle->pPassengers[1] == ped) {
			doorNode = CAR_DOOR_LR;
		} else if (ped->m_pMyVehicle->pPassengers[2] == ped) {
			doorNode = CAR_DOOR_RR;
		}
	}
	return doorNode;
}

static void
DragDeadPedOut(CPed *ped)
{
	eCarNodes doorNode = FindDoorOfPedInCar(ped);
	ped->SetBeingDraggedFromCar(ped->m_pMyVehicle, doorNode, false);
}

static void
DieInCar(CPed *ped)
{
	if (ped->m_pMyVehicle->IsBoat())
		ped->SetExitBoat(ped->m_pMyVehicle);
	else if (ped->m_pMyVehicle->bIsBus)
		ped->SetExitCar(ped->m_pMyVehicle, 0);
	else {
		DragDeadPedOut(ped);
	}
}
#endif

#ifdef VC_PED_PORTS
static bool
StaysInVehicle(CPed *ped)
{
	return ped->m_nPedState != PED_EXIT_CAR && ped->m_nPedState != PED_DRAG_FROM_CAR && ped->m_nPedState != PED_EXIT_TRAIN;
}

static bool
IsTimeToDieInCar(CPed *ped)
{
	return CTimer::GetTimeInMilliseconds() > ped->m_leaveCarTimer && ped->InVehicle() && StaysInVehicle(ped);
}

static void
DieInCarInTime(CPed *ped)
{
	if (IsTimeToDieInCar(ped))
		DieInCar(ped);
}
#endif

static void
FleeFromOwnCar(CPed *ped)
{
	ped->RestorePreviousObjective();
	ped->SetFlee(ped->m_pMyVehicle, 6000);
}

static bool
LeaveCarOrDieInIt(CPed *ped)
{
	switch (ped->m_objective) {
		case OBJECTIVE_FLEE_CAR:
			if (CanFleeFromCar(ped)) {
				FleeFromOwnCar(ped);
				break;
			}
			// fall through
		case OBJECTIVE_LEAVE_CAR:
			ped->LeaveCarWhenAllowed();
			break;
#ifdef VC_PED_PORTS
		case OBJECTIVE_LEAVE_CAR_AND_DIE:
		{
			DieInCarInTime(ped);
			break;
		}
#endif
	}
	return true;
}

static bool
GetAwayFromDanger(CPed *ped)
{
	switch (ped->m_objective) {
		case OBJECTIVE_FLEE_ON_FOOT_TILL_SAFE:
			FleeOnFoot(ped);
			break;
		case OBJECTIVE_FLEE_CHAR_ON_FOOT_TILL_SAFE:
		case OBJECTIVE_FLEE_CHAR_ON_FOOT_ALWAYS:
		{
			LeaveCarOrFlee(ped);
			break;
		}
		default:
			return LeaveCarOrDieInIt(ped);
	}
	return true;
}

static bool
UseVehicleOrTrain(CPed *ped, CVector &distWithTarget)
{
	switch (ped->m_objective) {
		case OBJECTIVE_DESTROY_CAR:
			ped->DestroyCar(distWithTarget);
			break;
		case OBJECTIVE_SOLICIT_VEHICLE:
			SolicitVehicle(ped);
			break;
		case OBJECTIVE_HAIL_TAXI:
			HailTaxi(ped);
			break;
		case OBJECTIVE_CATCH_TRAIN:
			ped->CatchTrain();
			break;
		case OBJECTIVE_BUY_ICE_CREAM:
			GoToIceCreamVan(ped);
			break;
		default:
			return GetAwayFromDanger(ped);
	}
	return true;
}

static bool
EnterOrStealCar(CPed *ped, CVector &distWithTarget)
{
	switch (ped->m_objective) {
		case OBJECTIVE_ENTER_CAR_AS_PASSENGER:
		{
			if (GivesUpRideOrWaits(ped))
				break;
			// fall through
		}
		case OBJECTIVE_ENTER_CAR_AS_DRIVER:
			return ped->EnterCarAsDriver(distWithTarget);
		case OBJECTIVE_STEAL_ANY_CAR:
			ped->StealAnyCar();
			break;
		default:
			return UseVehicleOrTrain(ped, distWithTarget);
	}
	return true;
}

static bool
AttackTarget(CPed *ped, CVector &distWithTarget)
{
	switch (ped->m_objective) {
		case OBJECTIVE_KILL_CHAR_ANY_MEANS:
		{
			if (HuntsByCarIfAnyTarget(ped, distWithTarget))
				break;
		}
		case OBJECTIVE_KILL_CHAR_ON_FOOT:
			return ped->KillOnFoot(distWithTarget);
		case OBJECTIVE_MUG_CHAR:
			return ped->MugVictim(distWithTarget);
		default:
			return EnterOrStealCar(ped, distWithTarget);
	}
	return true;
}

static void
MeasureWayToNextPoint(CPed *ped, CVector &distWithTarget)
{
	distWithTarget = ped->m_nextRoutePointPos - ped->GetPosition();
	distWithTarget.z = 0.0f;
}

static bool
WalkToTarget(CPed *ped, CVector &carOrOurPos, CVector &distWithTarget)
{
	switch (ped->m_objective) {
		case OBJECTIVE_GOTO_CHAR_ON_FOOT:
		{
			GoToCharIfAny(ped, distWithTarget);
			break;
		}
		case OBJECTIVE_FOLLOW_CHAR_IN_FORMATION:
		{
			WalkInFormation(ped, carOrOurPos, distWithTarget);
			break;
		}
		case OBJECTIVE_GOTO_AREA_ANY_MEANS:
		{
			MeasureWayToNextPoint(ped, distWithTarget);
			if (TravelsByCar(ped, distWithTarget))
				break;
			// fall through
		}
		case OBJECTIVE_GOTO_AREA_ON_FOOT:
		case OBJECTIVE_RUN_TO_AREA:
		{
			WalkToArea(ped, distWithTarget);

			break;
		}
		default:
			return AttackTarget(ped, distWithTarget);
	}
	return true;
}

static void
WaitOnFoot(CPed *ped)
{
	ped->SetIdle();
	ped->m_objective = OBJECTIVE_NONE;
	ped->SetMoveState(PEDMOVE_STILL);
}

static bool
WaitOrPatrol(CPed *ped, CVector &carOrOurPos, CVector &distWithTarget)
{
	switch (ped->m_objective) {
		case OBJECTIVE_WAIT_ON_FOOT:
			WaitOnFoot(ped);
			break;
		case OBJECTIVE_GUARD_SPOT:
			ped->StandGuardAtSpot(distWithTarget);
			break;
		case OBJECTIVE_WAIT_IN_CAR:
			ped->SetPedState(PED_DRIVING);
			break;
		case OBJECTIVE_WAIT_IN_CAR_THEN_GET_OUT:
			ped->SetPedState(PED_DRIVING);
			break;
		case OBJECTIVE_GUARD_ATTACK:
			ped->GuardAgainstIntruder(distWithTarget);
			break;
		case OBJECTIVE_FOLLOW_ROUTE:
			FollowRoute(ped);
			break;
		default:
			return WalkToTarget(ped, carOrOurPos, distWithTarget);
	}
	return true;
}

// The objectives that leave a ped nothing to do
struct tIdleObjective
{
	eObjective objective;
};

static const tIdleObjective aIdleObjectives[] = {
	{ OBJECTIVE_NONE },
	{ OBJECTIVE_GUARD_AREA },
	{ OBJECTIVE_FOLLOW_CAR_IN_CAR },
	{ OBJECTIVE_FIRE_AT_OBJECT_FROM_VEHICLE },
	{ OBJECTIVE_DESTROY_OBJECT },
	{ OBJECTIVE_GOTO_AREA_IN_CAR },
	{ OBJECTIVE_FOLLOW_CAR_ON_FOOT_WITH_OFFSET },
	{ OBJECTIVE_SET_LEADER },
};

static bool
HasNothingToDo(CPed *ped)
{
	for (const tIdleObjective &idle : aIdleObjectives) {
		if (idle.objective == ped->m_objective)
			return true;
	}
	return false;
}

static bool
PursueObjective(CPed *ped, CVector &carOrOurPos, CVector &distWithTarget)
{
	if (HasNothingToDo(ped))
		return true;

	return WaitOrPatrol(ped, carOrOurPos, distWithTarget);
}

void
CPed::ProcessObjective(void)
{
	ClearObjectiveInTime(this);
	UpdateFromLeader();

	CVector carOrOurPos;
	CVector distWithTarget;

	if (!CanProcessObjective(this))
		return;

	if (!FindOwnPosition(this, carOrOurPos))
		return;


	FindDistanceToTarget(this, carOrOurPos, distWithTarget);

	if (!PursueObjective(this, carOrOurPos, distWithTarget))
		return;
	EndObjectiveIfOver(this);
}
