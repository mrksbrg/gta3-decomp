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
#include "PedObjectiveTarget.h"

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

static bool
LeavesCarOnFoot(CPed *ped, eObjective newObj)
{
	return (newObj == OBJECTIVE_LEAVE_CAR
		#ifdef VC_PED_PORTS
		|| newObj == OBJECTIVE_LEAVE_CAR_AND_DIE
		#endif
		) && !ped->bInVehicle;
}

static bool
IsCarObjectiveRepeated(CPed *ped, eObjective newObj, void *entity)
{
	switch (newObj) {
		case OBJECTIVE_ENTER_CAR_AS_PASSENGER:
		case OBJECTIVE_ENTER_CAR_AS_DRIVER:
		case OBJECTIVE_DESTROY_CAR:
		case OBJECTIVE_SOLICIT_VEHICLE:
		case OBJECTIVE_BUY_ICE_CREAM:
			if (ped->m_carInObjective == entity)
				return true;

			break;
		default:
			break;
	}
	return false;
}

static bool
IsObjectiveRepeated(CPed *ped, eObjective newObj, void *entity)
{
	switch (newObj) {
		case OBJECTIVE_KILL_CHAR_ON_FOOT:
		case OBJECTIVE_KILL_CHAR_ANY_MEANS:
		case OBJECTIVE_GOTO_CHAR_ON_FOOT:
		case OBJECTIVE_FOLLOW_CHAR_IN_FORMATION:
		case OBJECTIVE_GOTO_AREA_ANY_MEANS:
		case OBJECTIVE_GUARD_ATTACK:
			if (ped->m_pedInObjective == entity)
				return true;

			break;
		case OBJECTIVE_LEAVE_CAR:
		case OBJECTIVE_FLEE_CAR:
#ifdef VC_PED_PORTS
		case OBJECTIVE_LEAVE_CAR_AND_DIE:
#endif
			return true;
		case OBJECTIVE_SET_LEADER:
			if (ped->m_leader == entity)
				return true;

			break;
		default:
			return IsCarObjectiveRepeated(ped, newObj, entity);
	}
	return false;
}

static bool
KeepsObjective(CPed *ped, eObjective newObj, void *entity)
{
	if (ped->m_objective == newObj)
		return IsObjectiveRepeated(ped, newObj, entity);
	return LeavesCarOnFoot(ped, newObj);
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
	if (KeepsObjective(this, newObj, entity))
		return;

#ifdef VC_PED_PORTS
	ClearPointGunAt();
#endif
	ReplaceObjective(this, newObj);

	SetTargetOfObjective(this, newObj, entity);
}
