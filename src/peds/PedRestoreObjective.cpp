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
CPed::SetStoredObjective(void)
{
	struct tObjectiveNotStored
	{
		eObjective objective;
	};

	static const tObjectiveNotStored aObjectivesNotStored[] = {
		{ OBJECTIVE_FLEE_ON_FOOT_TILL_SAFE },
		{ OBJECTIVE_KILL_CHAR_ON_FOOT },
		{ OBJECTIVE_KILL_CHAR_ANY_MEANS },
		{ OBJECTIVE_FLEE_CHAR_ON_FOOT_TILL_SAFE },
		{ OBJECTIVE_FLEE_CHAR_ON_FOOT_ALWAYS },
		{ OBJECTIVE_GOTO_CHAR_ON_FOOT },
		{ OBJECTIVE_FOLLOW_CHAR_IN_FORMATION },
		{ OBJECTIVE_LEAVE_CAR },
		{ OBJECTIVE_ENTER_CAR_AS_PASSENGER },
		{ OBJECTIVE_ENTER_CAR_AS_DRIVER },
		{ OBJECTIVE_GOTO_AREA_ON_FOOT },
		{ OBJECTIVE_RUN_TO_AREA },
	};

	if (m_objective == m_prevObjective)
		return;

	for (const tObjectiveNotStored &notStored : aObjectivesNotStored) {
		if (notStored.objective == m_objective)
			return;
	}

	m_prevObjective = m_objective;
}

void
CPed::ClearObjective(void)
{
	if (!IsPedInControl() && m_nPedState != PED_DRIVING) {
		bClearObjective = true;
		return;
	}

	m_objective = OBJECTIVE_NONE;
#ifdef VC_PED_PORTS
	m_pedInObjective = nil;
	m_carInObjective = nil;
#endif
	if (m_nPedState == PED_DRIVING && m_pMyVehicle) {

		if (m_pMyVehicle->pDriver != this) {
#if defined VC_PED_PORTS || defined FIX_BUGS
			if(!IsPlayer())
#endif
				bWanderPathAfterExitingCar = true;

			SetObjective(OBJECTIVE_LEAVE_CAR, m_pMyVehicle);
		}
#ifdef VC_PED_PORTS
		m_nLastPedState = PED_NONE;
#endif
	} else {
		SetIdle();
		SetMoveState(PEDMOVE_STILL);
	}
}

static bool
IsNotUsingCar(CPed *ped)
{
	return ped->m_objective != OBJECTIVE_LEAVE_CAR && ped->m_objective != OBJECTIVE_ENTER_CAR_AS_PASSENGER && ped->m_objective != OBJECTIVE_ENTER_CAR_AS_DRIVER;
}

static bool
IsNotUsingOrStealingCar(CPed *ped)
{
	return IsNotUsingCar(ped)
#if defined VC_PED_PORTS || defined FIX_BUGS
		&& ped->m_nPedState != PED_CARJACK
#endif
		;
}

void
CPed::RestorePreviousObjective(void)
{
	if (m_objective == OBJECTIVE_NONE)
		return;

	if (IsNotUsingOrStealingCar(this))
		m_pedInObjective = nil;

	if (m_objective == OBJECTIVE_WAIT_IN_CAR_THEN_GET_OUT) {
		m_objective = OBJECTIVE_NONE;
		if (m_pMyVehicle)
			SetObjective(OBJECTIVE_LEAVE_CAR, m_pMyVehicle);

	} else {
		m_objective = m_prevObjective;
		m_prevObjective = OBJECTIVE_NONE;
	}
	bObjectiveCompleted = false;
}
