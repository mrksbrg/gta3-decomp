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

static void
ReplaceObjective(CPed *ped, eObjective newObj)
{
	ped->bObjectiveCompleted = false;
	if (ped->IsTemporaryObjective(ped->m_objective) && !ped->IsTemporaryObjective(newObj)) {
		ped->m_prevObjective = newObj;
	} else {
		if (ped->m_objective != newObj) {
			if (ped->IsTemporaryObjective(newObj))
				ped->ForceStoredObjective(newObj);
			else
				ped->SetStoredObjective();
		}
		ped->m_objective = newObj;
	}
}

static void
WaitForTurnToLeaveBus(CPed *ped)
{
	ped->m_carInObjective->RegisterReference((CEntity **)&ped->m_carInObjective);
	if (ped->m_carInObjective->bIsBus && ped->m_leaveCarTimer == 0) {
		for (int i = 0; i < ped->m_carInObjective->m_nNumMaxPassengers; i++) {
			if (ped->m_carInObjective->pPassengers[i] == ped) {
				ped->m_leaveCarTimer = CTimer::GetTimeInMilliseconds() + 1200 * i;
				break;
			}
		}
	}
}

static bool
IsWaitingForPlayer(CPed *ped)
{
	return ped->m_objective == OBJECTIVE_ENTER_CAR_AS_PASSENGER && ped->CharCreatedBy == MISSION_CHAR && (ped->m_carInObjective->GetStatus() == STATUS_PLAYER_DISABLED || CPad::GetPad(CWorld::PlayerInFocus)->ArePlayerControlsDisabled());
}

static bool
CannotEnterBoat(CPed *ped, void *entity)
{
	return ((CVehicle*)entity)->m_vehType == VEHICLE_TYPE_BOAT && !ped->IsPlayer();
}

static void
SetCarInObjective(CPed *ped, eObjective newObj, void *entity)
{
	ped->m_carInObjective = (CVehicle*)entity;
	ped->m_carInObjective->RegisterReference((CEntity**)&ped->m_carInObjective);
	ped->m_pSeekTarget = ped->m_carInObjective;
	ped->m_pSeekTarget->RegisterReference((CEntity**)&ped->m_pSeekTarget);
	ped->m_vecSeekPos = CVector(0.0f, 0.0f, 0.0f);
	if (newObj == OBJECTIVE_SOLICIT_VEHICLE) {
		ped->m_objectiveTimer = CTimer::GetTimeInMilliseconds() + 10000;
	} else if (IsWaitingForPlayer(ped)) {
		ped->SetObjectiveTimer(14000);
	} else {
		ped->m_objectiveTimer = 0;
	}
}

static void
SetTargetOfObjective(CPed *ped, eObjective newObj, void *entity)
{
	switch (newObj) {
		case OBJECTIVE_WAIT_IN_CAR_THEN_GET_OUT:

			// In this special case, entity parameter isn't CEntity, but int.
			ped->SetObjectiveTimer((uintptr)entity);
			break;
		case OBJECTIVE_KILL_CHAR_ON_FOOT:
		case OBJECTIVE_KILL_CHAR_ANY_MEANS:
		case OBJECTIVE_MUG_CHAR:
			ped->m_pNextPathNode = nil;
			ped->bUsePedNodeSeek = false;
			ped->m_vecSeekPos = CVector(0.0f, 0.0f, 0.0f);
			ped->m_pedInObjective = (CPed*)entity;
			ped->m_pedInObjective->RegisterReference((CEntity**)&ped->m_pedInObjective);
			ped->m_pLookTarget = (CEntity*)entity;
			ped->m_pLookTarget->RegisterReference((CEntity**)&ped->m_pLookTarget);
			break;
		case OBJECTIVE_FLEE_CHAR_ON_FOOT_TILL_SAFE:
		case OBJECTIVE_FLEE_CHAR_ON_FOOT_ALWAYS:
		case OBJECTIVE_GOTO_CHAR_ON_FOOT:
		case OBJECTIVE_GUARD_ATTACK:
			ped->m_vecSeekPos = CVector(0.0f, 0.0f, 0.0f);
			ped->m_pedInObjective = (CPed*)entity;
			ped->m_pedInObjective->RegisterReference((CEntity**)&ped->m_pedInObjective);
			break;
		case OBJECTIVE_FOLLOW_CHAR_IN_FORMATION:
			ped->m_pedInObjective = (CPed*)entity;
			ped->m_pedInObjective->RegisterReference((CEntity**)&ped->m_pedInObjective);
			ped->m_pedFormation = FORMATION_REAR;
			break;
		case OBJECTIVE_LEAVE_CAR:
#ifdef VC_PED_PORTS
		case OBJECTIVE_LEAVE_CAR_AND_DIE:
#endif
		case OBJECTIVE_FLEE_CAR:
			ped->m_carInObjective = (CVehicle*)entity;
			WaitForTurnToLeaveBus(ped);

			break;
		case OBJECTIVE_ENTER_CAR_AS_PASSENGER:
		case OBJECTIVE_ENTER_CAR_AS_DRIVER:
			if (ped->m_nMoveState == PEDMOVE_STILL)
				ped->SetMoveState(PEDMOVE_RUN);

			if (CannotEnterBoat(ped, entity)) {
				ped->RestorePreviousObjective();
				break;
			}
			// fall through
		case OBJECTIVE_DESTROY_CAR:
		case OBJECTIVE_SOLICIT_VEHICLE:
		case OBJECTIVE_BUY_ICE_CREAM:
			SetCarInObjective(ped, newObj, entity);
			break;
		case OBJECTIVE_SET_LEADER:
			ped->SetLeader((CEntity*)entity);
			ped->RestorePreviousObjective();
			break;
		default:
			break;
	}
}

void
CPed::SetObjective(eObjective newObj, void *entity)
{
	if (DyingOrDead())
		return;

	if (m_prevObjective == newObj) {
		// Why?
		if (m_prevObjective != OBJECTIVE_NONE)
			return;
	}

	if (entity == this)
		return;

	SetObjectiveTimer(0);
	if (m_objective == newObj) {
		switch (newObj) {
			case OBJECTIVE_KILL_CHAR_ON_FOOT:
			case OBJECTIVE_KILL_CHAR_ANY_MEANS:
			case OBJECTIVE_GOTO_CHAR_ON_FOOT:
			case OBJECTIVE_FOLLOW_CHAR_IN_FORMATION:
			case OBJECTIVE_GOTO_AREA_ANY_MEANS:
			case OBJECTIVE_GUARD_ATTACK:
				if (m_pedInObjective == entity)
					return;

				break;
			case OBJECTIVE_LEAVE_CAR:
			case OBJECTIVE_FLEE_CAR:
#ifdef VC_PED_PORTS
			case OBJECTIVE_LEAVE_CAR_AND_DIE:
#endif
				return;
			case OBJECTIVE_ENTER_CAR_AS_PASSENGER:
			case OBJECTIVE_ENTER_CAR_AS_DRIVER:
			case OBJECTIVE_DESTROY_CAR:
			case OBJECTIVE_SOLICIT_VEHICLE:
			case OBJECTIVE_BUY_ICE_CREAM:
				if (m_carInObjective == entity)
					return;

				break;
			case OBJECTIVE_SET_LEADER:
				if (m_leader == entity)
					return;

				break;
			default:
				break;
		}
	} else {
		if ((newObj == OBJECTIVE_LEAVE_CAR
#ifdef VC_PED_PORTS
			|| newObj == OBJECTIVE_LEAVE_CAR_AND_DIE
#endif
			) && !bInVehicle)
			return;
	}

#ifdef VC_PED_PORTS
	ClearPointGunAt();
#endif
	ReplaceObjective(this, newObj);

	SetTargetOfObjective(this, newObj, entity);
}
