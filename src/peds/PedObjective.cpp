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
static void
DieInCar(CPed *ped)
{
	if (ped->m_pMyVehicle->IsBoat())
		ped->SetExitBoat(ped->m_pMyVehicle);
	else if (ped->m_pMyVehicle->bIsBus)
		ped->SetExitCar(ped->m_pMyVehicle, 0);
	else {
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
		ped->SetBeingDraggedFromCar(ped->m_pMyVehicle, doorNode, false);
	}
}
#endif

#ifdef VC_PED_PORTS
static bool
StaysInVehicle(CPed *ped)
{
	return ped->m_nPedState != PED_EXIT_CAR && ped->m_nPedState != PED_DRAG_FROM_CAR && ped->m_nPedState != PED_EXIT_TRAIN;
}

static void
DieInCarInTime(CPed *ped)
{
	if (CTimer::GetTimeInMilliseconds() > ped->m_leaveCarTimer) {
		if (ped->InVehicle()) {
			if (StaysInVehicle(ped)) {
				DieInCar(ped);
			}
		}
	}
}
#endif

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
			if (HuntsByCarIfAnyTarget(this, distWithTarget))
				break;
		}
		case OBJECTIVE_KILL_CHAR_ON_FOOT:
			if (!KillOnFoot(distWithTarget))
				return;
			break;
		case OBJECTIVE_FLEE_CHAR_ON_FOOT_TILL_SAFE:
		case OBJECTIVE_FLEE_CHAR_ON_FOOT_ALWAYS:
		{
			LeaveCarOrFlee(this);
			break;
		}
		case OBJECTIVE_GOTO_CHAR_ON_FOOT:
		{
			GoToCharIfAny(this, distWithTarget);
			break;
		}
		case OBJECTIVE_FOLLOW_CHAR_IN_FORMATION:
		{
			WalkInFormation(this, carOrOurPos, distWithTarget);
			break;
		}
		case OBJECTIVE_ENTER_CAR_AS_PASSENGER:
		{
			if (GivesUpRideOrWaits(this))
				break;
			// fall through
		}
		case OBJECTIVE_ENTER_CAR_AS_DRIVER:
			if (!EnterCarAsDriver(distWithTarget))
				return;
			break;
		case OBJECTIVE_DESTROY_CAR:
			DestroyCar(distWithTarget);
			break;
		case OBJECTIVE_GOTO_AREA_ANY_MEANS:
		{
			distWithTarget = m_nextRoutePointPos - GetPosition();
			distWithTarget.z = 0.0f;
			if (TravelsByCar(this, distWithTarget))
				break;
			// fall through
		}
		case OBJECTIVE_GOTO_AREA_ON_FOOT:
		case OBJECTIVE_RUN_TO_AREA:
		{
			WalkToArea(this, distWithTarget);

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
			CatchTrain();
			break;
		case OBJECTIVE_BUY_ICE_CREAM:
			GoToIceCreamVan(this);
			break;
		case OBJECTIVE_STEAL_ANY_CAR:
			StealAnyCar();
			break;
		case OBJECTIVE_MUG_CHAR:
			if (!MugVictim(distWithTarget))
				return;
			break;
		case OBJECTIVE_FLEE_CAR:
			if (CanFleeFromCar(this)) {
				RestorePreviousObjective();
				SetFlee(m_pMyVehicle, 6000);
				break;
			}
			// fall through
		case OBJECTIVE_LEAVE_CAR:
			LeaveCarWhenAllowed();
			break;
#ifdef VC_PED_PORTS
		case OBJECTIVE_LEAVE_CAR_AND_DIE:
		{
			DieInCarInTime(this);
			break;
		}
#endif
	}
	EndObjectiveIfOver(this);
}
