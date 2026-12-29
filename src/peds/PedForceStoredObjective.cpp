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
StaysOutOfCar(eObjective objective)
{
	return objective != OBJECTIVE_ENTER_CAR_AS_DRIVER && objective != OBJECTIVE_ENTER_CAR_AS_PASSENGER;
}

void
CPed::ForceStoredObjective(eObjective objective)
{
	struct tObjectiveNotStored
	{
		eObjective objective;
	};

	static const tObjectiveNotStored aObjectivesNotStored[] = {
		{ OBJECTIVE_FLEE_ON_FOOT_TILL_SAFE },
		{ OBJECTIVE_KILL_CHAR_ON_FOOT },
		{ OBJECTIVE_FLEE_CHAR_ON_FOOT_TILL_SAFE },
		{ OBJECTIVE_FLEE_CHAR_ON_FOOT_ALWAYS },
		{ OBJECTIVE_GOTO_CHAR_ON_FOOT },
		{ OBJECTIVE_ENTER_CAR_AS_PASSENGER },
		{ OBJECTIVE_ENTER_CAR_AS_DRIVER },
		{ OBJECTIVE_GOTO_AREA_ON_FOOT },
		{ OBJECTIVE_RUN_TO_AREA },
	};

	if (StaysOutOfCar(objective)) {
		m_prevObjective = m_objective;
		return;
	}

	for (const tObjectiveNotStored &notStored : aObjectivesNotStored) {
		if (notStored.objective == m_objective)
			return;
	}

	m_prevObjective = m_objective;
}
