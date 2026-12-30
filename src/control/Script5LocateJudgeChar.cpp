#include "common.h"

#include "Script.h"
#include "ScriptCommands.h"
#include "BulletInfo.h"
#include "Pools.h"
#include "World.h"
#include "main.h"
#include "Script5LocateJudge.h"

static void
JudgeCharInCarCommand(int32 command, CPed *pPed, bool &result)
{
	switch (command) {
	case COMMAND_LOCATE_CHAR_IN_CAR_2D:
	case COMMAND_LOCATE_CHAR_IN_CAR_3D:
	case COMMAND_LOCATE_STOPPED_CHAR_IN_CAR_2D:
	case COMMAND_LOCATE_STOPPED_CHAR_IN_CAR_3D:
		result = pPed->bInVehicle;
		break;
	default:
		script_assert(false);
		break;
	}
}

static void
JudgeCharOnFootCommand(int32 command, CPed *pPed, bool &result)
{
	switch (command) {
	case COMMAND_LOCATE_CHAR_ON_FOOT_2D:
	case COMMAND_LOCATE_CHAR_ON_FOOT_3D:
	case COMMAND_LOCATE_STOPPED_CHAR_ON_FOOT_2D:
	case COMMAND_LOCATE_STOPPED_CHAR_ON_FOOT_3D:
		result = !pPed->bInVehicle;
		break;
	default:
		JudgeCharInCarCommand(command, pPed, result);
		break;
	}
}

void
JudgeLocateCharCommand(int32 command, CPed *pPed, bool &result)
{
	switch (command) {
	case COMMAND_LOCATE_CHAR_ANY_MEANS_2D:
	case COMMAND_LOCATE_CHAR_ANY_MEANS_3D:
	case COMMAND_LOCATE_STOPPED_CHAR_ANY_MEANS_2D:
	case COMMAND_LOCATE_STOPPED_CHAR_ANY_MEANS_3D:
		result = true;
		break;
	default:
		JudgeCharOnFootCommand(command, pPed, result);
		break;
	}
}
