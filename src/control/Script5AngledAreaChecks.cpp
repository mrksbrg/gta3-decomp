#include "common.h"

#include "Script.h"
#include "ScriptCommands.h"
#include "General.h"
#include "Pools.h"
#include "Shadows.h"
#include "World.h"
#include "main.h"
#include "Script5AreaChecks.h"

void
CheckIfPlayerInAngledAreaIs3D(int32 command, bool &b3D)
{
	switch (command) {
	case COMMAND_IS_PLAYER_IN_ANGLED_AREA_3D:
	case COMMAND_IS_PLAYER_IN_ANGLED_AREA_ON_FOOT_3D:
	case COMMAND_IS_PLAYER_IN_ANGLED_AREA_IN_CAR_3D:
	case COMMAND_IS_PLAYER_STOPPED_IN_ANGLED_AREA_3D:
	case COMMAND_IS_PLAYER_STOPPED_IN_ANGLED_AREA_ON_FOOT_3D:
	case COMMAND_IS_PLAYER_STOPPED_IN_ANGLED_AREA_IN_CAR_3D:
		b3D = true;
		break;
	default:
		b3D = false;
		break;
	}
}

static void
JudgePlayerInCarCommand(int32 command, CPlayerInfo *pPlayerInfo, bool &result)
{
	switch (command) {
	case COMMAND_IS_PLAYER_IN_ANGLED_AREA_IN_CAR_2D:
	case COMMAND_IS_PLAYER_IN_ANGLED_AREA_IN_CAR_3D:
	case COMMAND_IS_PLAYER_STOPPED_IN_ANGLED_AREA_IN_CAR_2D:
	case COMMAND_IS_PLAYER_STOPPED_IN_ANGLED_AREA_IN_CAR_3D:
		result = pPlayerInfo->m_pPed->bInVehicle;
		break;
	default:
		script_assert(false);
		break;
	}
}

static void
JudgePlayerOnFootCommand(int32 command, CPlayerInfo *pPlayerInfo, bool &result)
{
	switch (command) {
	case COMMAND_IS_PLAYER_IN_ANGLED_AREA_ON_FOOT_2D:
	case COMMAND_IS_PLAYER_IN_ANGLED_AREA_ON_FOOT_3D:
	case COMMAND_IS_PLAYER_STOPPED_IN_ANGLED_AREA_ON_FOOT_2D:
	case COMMAND_IS_PLAYER_STOPPED_IN_ANGLED_AREA_ON_FOOT_3D:
		result = !pPlayerInfo->m_pPed->bInVehicle;
		break;
	default:
		JudgePlayerInCarCommand(command, pPlayerInfo, result);
		break;
	}
}

void
JudgePlayerInAngledAreaCommand(int32 command, CPlayerInfo *pPlayerInfo, bool &result)
{
	switch (command) {
	case COMMAND_IS_PLAYER_IN_ANGLED_AREA_2D:
	case COMMAND_IS_PLAYER_IN_ANGLED_AREA_3D:
	case COMMAND_IS_PLAYER_STOPPED_IN_ANGLED_AREA_2D:
	case COMMAND_IS_PLAYER_STOPPED_IN_ANGLED_AREA_3D:
		result = true;
		break;
	default:
		JudgePlayerOnFootCommand(command, pPlayerInfo, result);
		break;
	}
}

