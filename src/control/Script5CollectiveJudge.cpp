#include "common.h"

#include "Script.h"
#include "ScriptCommands.h"
#include "Pools.h"
#include "World.h"
#include "main.h"
#include "Script5CollectiveInArea.h"
#include "Script5CollectiveJudge.h"

#ifdef GTA_SCRIPT_COLLECTIVE

void
DecideByCommand(CPed* pPed, int32 command, bool& result, bool& decided)
{
	switch (command) {
	case COMMAND_IS_COLL_STOPPED_IN_AREA_2D:
	case COMMAND_IS_COLL_STOPPED_IN_AREA_ON_FOOT_2D:
	case COMMAND_IS_COLL_STOPPED_IN_AREA_IN_CAR_2D:
		if (!CTheScripts::IsPedStopped(pPed)) {
			result = false;
			decided = true;
		}
		break;
	default:
		break;
	}
}

static void
DecideByVehicle(CPed* pPed, int32 command, bool& result)
{
	switch (command) {
	case COMMAND_IS_COLL_IN_AREA_2D:
	case COMMAND_IS_COLL_STOPPED_IN_AREA_2D:
		result = true;
		break;
	case COMMAND_IS_COLL_IN_AREA_ON_FOOT_2D:
	case COMMAND_IS_COLL_STOPPED_IN_AREA_ON_FOOT_2D:
		result = !pPed->bInVehicle;
		break;
	case COMMAND_IS_COLL_IN_AREA_IN_CAR_2D:
	case COMMAND_IS_COLL_STOPPED_IN_AREA_IN_CAR_2D:
		result = pPed->bInVehicle;
		break;
	default:
		script_assert(false);
		break;
	}
}

void
JudgeMember(CPed* pPed, int32 command, bool in_area, bool& result)
{
	result = false;
	if (in_area) {
		DecideByVehicle(pPed, command, result);
	}
}

#endif
