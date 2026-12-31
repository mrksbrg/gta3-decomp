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

void
CPed::SetObjectiveTimer(int time)
{
	if (time == 0) {
		m_objectiveTimer = 0;
	} else if (CTimer::GetTimeInMilliseconds() > m_objectiveTimer) {
		m_objectiveTimer = CTimer::GetTimeInMilliseconds() + time;
	}
}

bool
CPed::IsTemporaryObjective(eObjective objective)
{
	return objective == OBJECTIVE_LEAVE_CAR || objective == OBJECTIVE_SET_LEADER ||
#ifdef VC_PED_PORTS
		objective == OBJECTIVE_LEAVE_CAR_AND_DIE ||
#endif
		objective == OBJECTIVE_ENTER_CAR_AS_DRIVER || objective == OBJECTIVE_ENTER_CAR_AS_PASSENGER;
}

static void
ReplaceSimpleObjective(CPed *ped, eObjective newObj)
{
	if (ped->IsTemporaryObjective(ped->m_objective)) {
		ped->m_prevObjective = newObj;
	} else {
		if (ped->m_objective != newObj)
			ped->SetStoredObjective();

		ped->m_objective = newObj;
	}
}

static bool
IsGettingInOrOutOfCar(CPed *ped)
{
	return ped->m_objective == OBJECTIVE_LEAVE_CAR || ped->m_objective == OBJECTIVE_ENTER_CAR_AS_DRIVER || ped->m_objective == OBJECTIVE_ENTER_CAR_AS_PASSENGER;
}

static void
StandStillForTaxi(CPed *ped)
{
	ped->m_nWaitTimer = 0;
	ped->SetIdle();
	ped->SetMoveState(PEDMOVE_STILL);
}

static void
PrepareForObjective(CPed *ped, eObjective newObj)
{
	switch (newObj) {
		case OBJECTIVE_NONE:
			ped->m_prevObjective = OBJECTIVE_NONE;
			break;
		case OBJECTIVE_HAIL_TAXI:
			StandStillForTaxi(ped);
			break;
		default:
			break;
	}
}

static void
DropObjective(CPed *ped)
{
	if ((IsGettingInOrOutOfCar(ped)
#ifdef VC_PED_PORTS
		|| ped->m_objective == OBJECTIVE_LEAVE_CAR_AND_DIE)
		&& !ped->IsPlayer()
#else
		)
#endif
		&& !ped->IsPedInControl()) {

		ped->bStartWanderPathOnFoot = true;
		return;
	}
	// Unused code from assembly...
	/*
	else if(ped->m_objective == OBJECTIVE_FLEE_CAR) {

	} else {

	}
	*/
	ped->m_objective = OBJECTIVE_NONE;
	ped->m_prevObjective = OBJECTIVE_NONE;
}

static bool
IsNewObjective(CPed *ped, eObjective newObj)
{
	return ped->m_prevObjective != newObj || ped->m_prevObjective == OBJECTIVE_NONE;
}

void
CPed::SetObjective(eObjective newObj)
{
	if (DyingOrDead())
		return;

	if (newObj == OBJECTIVE_NONE) {
		DropObjective(this);
	} else if (IsNewObjective(this, newObj)) {
		SetObjectiveTimer(0);

		if (m_objective == newObj)
			return;

		ReplaceSimpleObjective(this, newObj);
		bObjectiveCompleted = false;

		PrepareForObjective(this, newObj);
	}
}

static bool
LeadsToArea(eObjective newObj)
{
	return newObj == OBJECTIVE_GOTO_AREA_ANY_MEANS || newObj == OBJECTIVE_GOTO_AREA_ON_FOOT || newObj == OBJECTIVE_RUN_TO_AREA;
}

static bool
HadObjectiveBefore(CPed *ped, eObjective newObj)
{
	return ped->m_prevObjective != OBJECTIVE_NONE && ped->m_prevObjective == newObj;
}

static bool
IsAlreadyGoingTo(CPed *ped, const CVector &dest, float safeDist)
{
	return ped->m_nextRoutePointPos == dest && ped->m_distanceToCountSeekDone == safeDist;
}

static bool
IsAlreadyGuarding(CPed *ped, const CVector &dest, float safeDist)
{
	return ped->m_vecSeekPosEx == dest && ped->m_distanceToCountSeekDoneEx == safeDist;
}

static bool
GoesThereAtThatDistance(CPed *ped, eObjective newObj, const CVector &dest, float safeDist)
{
	if (ped->m_objective != newObj)
		return false;
	if (LeadsToArea(newObj))
		return IsAlreadyGoingTo(ped, dest, safeDist);
	return newObj == OBJECTIVE_GUARD_SPOT && IsAlreadyGuarding(ped, dest, safeDist);
}

static void
GuardSpotFrom(CPed *ped, const CVector &dest, float safeDist)
{
	ped->m_vecSeekPosEx = dest;
	ped->m_distanceToCountSeekDoneEx = safeDist;
}

static void
SeekPoint(CPed *ped, const CVector &dest)
{
	ped->m_pNextPathNode = nil;
	ped->m_nextRoutePointPos = dest;
	ped->m_vecSeekPos = ped->m_nextRoutePointPos;
	ped->bUsePedNodeSeek = true;
}

void
CPed::SetObjective(eObjective newObj, CVector dest, float safeDist)
{
	if (DyingOrDead())
		return;

	if (HadObjectiveBefore(this, newObj))
		return;

	SetObjectiveTimer(0);
	if (GoesThereAtThatDistance(this, newObj, dest, safeDist))
		return;

#ifdef VC_PED_PORTS
	ClearPointGunAt();
#endif
	bObjectiveCompleted = false;
	ReplaceSimpleObjective(this, newObj);
	
	if (newObj == OBJECTIVE_GUARD_SPOT) {
		GuardSpotFrom(this, dest, safeDist);
	} else if (LeadsToArea(newObj)) {
		SeekPoint(this, dest);
	}
}

static void
StartRouteObjective(CPed *ped, eObjective newObj, int16 routePoint, int16 routeType)
{
	ped->bObjectiveCompleted = false;
	ReplaceSimpleObjective(ped, newObj);

	if (newObj == OBJECTIVE_FOLLOW_ROUTE) {
		ped->SetFollowRoute(routePoint, routeType);
	}
}

static bool
FollowsRouteAlready(CPed *ped, eObjective newObj, int16 routePoint, int16 routeType)
{
	return ped->m_objective == newObj && newObj == OBJECTIVE_FOLLOW_ROUTE && ped->m_routeLastPoint == routePoint && ped->m_routeType == routeType;
}

// Only used in 01E1: SET_CHAR_OBJ_FOLLOW_ROUTE opcode
// IDA fails very badly in here, puts a fake loop and ignores SetFollowRoute call...
void
CPed::SetObjective(eObjective newObj, int16 routePoint, int16 routeType)
{
	if (DyingOrDead())
		return;

	if (m_prevObjective == newObj && m_prevObjective != OBJECTIVE_NONE)
		return;

	SetObjectiveTimer(0);

	if (FollowsRouteAlready(this, newObj, routePoint, routeType))
		return;

	StartRouteObjective(this, newObj, routePoint, routeType);
}

static void
ChangeObjective(CPed *ped, eObjective newObj)
{
	if (ped->m_objective != newObj)
		ped->SetStoredObjective();

	ped->m_objective = newObj;
}

static void
StartObjectiveNowOrLater(CPed *ped, eObjective newObj)
{
	if (ped->IsTemporaryObjective(ped->m_objective)) {
		ped->m_prevObjective = newObj;
	} else {
		ChangeObjective(ped, newObj);
	}
}

static bool
IsAtNextRoutePoint(CPed *ped)
{
	return sq(ped->m_distanceToCountSeekDone) > (ped->m_nextRoutePointPos - ped->GetPosition()).MagnitudeSqr2D();
}

static void
SeekArea(CPed *ped, CVector &dest)
{
	ped->m_pNextPathNode = nil;
	ped->m_nextRoutePointPos = dest;
	ped->m_vecSeekPos = ped->m_nextRoutePointPos;
	ped->m_distanceToCountSeekDone = 0.5f;
	ped->bUsePedNodeSeek = true;
}

static void
GuardSpot(CPed *ped, const CVector &dest)
{
	ped->m_vecSeekPosEx = dest;
	ped->m_distanceToCountSeekDoneEx = 5.0f;
	ped->SetMoveState(PEDMOVE_STILL);
}

static bool
GoesThereAlready(CPed *ped, eObjective newObj, const CVector &dest)
{
	if (ped->m_objective != newObj)
		return false;
	if (LeadsToArea(newObj))
		return ped->m_nextRoutePointPos == dest;
	return newObj == OBJECTIVE_GUARD_SPOT && ped->m_vecSeekPosEx == dest;
}

static void
TakeUpObjective(CPed *ped, eObjective newObj, CVector &dest)
{
	switch (newObj) {
		case OBJECTIVE_GUARD_SPOT:
			GuardSpot(ped, dest);
			break;
		case OBJECTIVE_GUARD_AREA:
		case OBJECTIVE_WAIT_IN_CAR:
		case OBJECTIVE_WAIT_IN_CAR_THEN_GET_OUT:
		case OBJECTIVE_KILL_CHAR_ON_FOOT:
		case OBJECTIVE_KILL_CHAR_ANY_MEANS:
		case OBJECTIVE_FLEE_CHAR_ON_FOOT_TILL_SAFE:
		case OBJECTIVE_FLEE_CHAR_ON_FOOT_ALWAYS:
		case OBJECTIVE_GOTO_CHAR_ON_FOOT:
		case OBJECTIVE_FOLLOW_CHAR_IN_FORMATION:
		case OBJECTIVE_LEAVE_CAR:
		case OBJECTIVE_ENTER_CAR_AS_PASSENGER:
		case OBJECTIVE_ENTER_CAR_AS_DRIVER:
		case OBJECTIVE_FOLLOW_CAR_IN_CAR:
		case OBJECTIVE_FIRE_AT_OBJECT_FROM_VEHICLE:
		case OBJECTIVE_DESTROY_OBJECT:
		case OBJECTIVE_DESTROY_CAR:
			break;
		case OBJECTIVE_GOTO_AREA_ANY_MEANS:
		case OBJECTIVE_GOTO_AREA_ON_FOOT:
			ped->bIsRunning = false;
			SeekArea(ped, dest);
			if (IsAtNextRoutePoint(ped))
				return;
			break;
		case OBJECTIVE_RUN_TO_AREA:
			ped->bIsRunning = true;
			SeekArea(ped, dest);
			if (IsAtNextRoutePoint(ped))
				return;
			break;
		default: break;
	}

	StartObjectiveNowOrLater(ped, newObj);
}

void
CPed::SetObjective(eObjective newObj, CVector dest)
{
	if (DyingOrDead())
		return;

	if (HadObjectiveBefore(this, newObj))
		return;

	SetObjectiveTimer(0);
	if (GoesThereAlready(this, newObj, dest))
		return;

#ifdef VC_PED_PORTS
	ClearPointGunAt();
#endif
	bObjectiveCompleted = false;
	TakeUpObjective(this, newObj, dest);
}
