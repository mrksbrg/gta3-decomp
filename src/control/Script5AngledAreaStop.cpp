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
FailIfPlayerMoves(CPlayerInfo *pPlayerInfo, bool &result, bool &decided)
{
	if (!CTheScripts::IsPlayerStopped(pPlayerInfo)) {
		result = false;
		decided = true;
	}
}

void
RequirePlayerInAngledAreaToStop(int32 command, CPlayerInfo *pPlayerInfo, bool &result, bool &decided)
{
	switch (command) {
	case COMMAND_IS_PLAYER_STOPPED_IN_ANGLED_AREA_3D:
	case COMMAND_IS_PLAYER_STOPPED_IN_ANGLED_AREA_ON_FOOT_3D:
	case COMMAND_IS_PLAYER_STOPPED_IN_ANGLED_AREA_IN_CAR_3D:
	case COMMAND_IS_PLAYER_STOPPED_IN_ANGLED_AREA_2D:
	case COMMAND_IS_PLAYER_STOPPED_IN_ANGLED_AREA_ON_FOOT_2D:
	case COMMAND_IS_PLAYER_STOPPED_IN_ANGLED_AREA_IN_CAR_2D:
		FailIfPlayerMoves(pPlayerInfo, result, decided);
		break;
	default:
		break;
	}
}
