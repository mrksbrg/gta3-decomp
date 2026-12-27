#include "common.h"

#include "Script.h"
#include "ScriptCommands.h"
#include "General.h"
#include "Pools.h"
#include "Shadows.h"
#include "World.h"
#include "main.h"
#include "Script5AreaChecks.h"

static void
FailIfPedMoves(CPed *pPed, bool &result, bool &decided)
{
	if (!CTheScripts::IsPedStopped(pPed)) {
		result = false;
		decided = true;
	}
}

void
RequireCharToStop(int32 command, CPed *pPed, bool &result, bool &decided)
{
	switch (command) {
	case COMMAND_IS_CHAR_STOPPED_IN_AREA_3D:
	case COMMAND_IS_CHAR_STOPPED_IN_AREA_ON_FOOT_3D:
	case COMMAND_IS_CHAR_STOPPED_IN_AREA_IN_CAR_3D:
	case COMMAND_IS_CHAR_STOPPED_IN_AREA_2D:
	case COMMAND_IS_CHAR_STOPPED_IN_AREA_ON_FOOT_2D:
	case COMMAND_IS_CHAR_STOPPED_IN_AREA_IN_CAR_2D:
		FailIfPedMoves(pPed, result, decided);
		break;
	default:
		break;
	}
}
