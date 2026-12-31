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
CheckIfPlayerInAreaIs3D(int32 command, bool &b3D)
{
	switch (command) {
	case COMMAND_IS_PLAYER_IN_AREA_3D:
	case COMMAND_IS_PLAYER_IN_AREA_ON_FOOT_3D:
	case COMMAND_IS_PLAYER_IN_AREA_IN_CAR_3D:
	case COMMAND_IS_PLAYER_STOPPED_IN_AREA_3D:
	case COMMAND_IS_PLAYER_STOPPED_IN_AREA_ON_FOOT_3D:
	case COMMAND_IS_PLAYER_STOPPED_IN_AREA_IN_CAR_3D:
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
	case COMMAND_IS_PLAYER_IN_AREA_IN_CAR_2D:
	case COMMAND_IS_PLAYER_IN_AREA_IN_CAR_3D:
	case COMMAND_IS_PLAYER_STOPPED_IN_AREA_IN_CAR_2D:
	case COMMAND_IS_PLAYER_STOPPED_IN_AREA_IN_CAR_3D:
		result = pPlayerInfo->m_pPed->bInVehicle;
		break;
	default:
		script_assert(false);
		break;
	}
}

struct PlainAreaCommand
{
	int32 command;
};

static const PlainAreaCommand aPlainAreaCommands[] = {
	{ COMMAND_IS_PLAYER_IN_AREA_2D },
	{ COMMAND_IS_PLAYER_IN_AREA_3D },
	{ COMMAND_IS_PLAYER_STOPPED_IN_AREA_2D },
	{ COMMAND_IS_PLAYER_STOPPED_IN_AREA_3D },
};

void
JudgePlayerInAreaCommand(int32 command, CPlayerInfo *pPlayerInfo, bool &result)
{
	for (const PlainAreaCommand &plain : aPlainAreaCommands) {
		if (plain.command == command) {
			result = true;
			return;
		}
	}

	switch (command) {
	case COMMAND_IS_PLAYER_IN_AREA_ON_FOOT_2D:
	case COMMAND_IS_PLAYER_IN_AREA_ON_FOOT_3D:
	case COMMAND_IS_PLAYER_STOPPED_IN_AREA_ON_FOOT_2D:
	case COMMAND_IS_PLAYER_STOPPED_IN_AREA_ON_FOOT_3D:
		result = !pPlayerInfo->m_pPed->bInVehicle;
		break;
	default:
		JudgePlayerInCarCommand(command, pPlayerInfo, result);
		break;
	}
}

void
CheckIfCarInAreaIs3D(int32 command, bool &b3D)
{
	switch (command) {
	case COMMAND_IS_CAR_IN_AREA_3D:
	case COMMAND_IS_CAR_STOPPED_IN_AREA_3D:
		b3D = true;
		break;
	default:
		b3D = false;
		break;
	}
}

void
JudgeCarInAreaCommand(int32 command, bool &result)
{
	switch (command) {
	case COMMAND_IS_CAR_IN_AREA_2D:
	case COMMAND_IS_CAR_IN_AREA_3D:
	case COMMAND_IS_CAR_STOPPED_IN_AREA_2D:
	case COMMAND_IS_CAR_STOPPED_IN_AREA_3D:
		result = true;
		break;
	default:
		script_assert(false);
		break;
	}
}

void
RequireCarToStop(int32 command, CVehicle *pVehicle, bool &result, bool &decided)
{
	switch (command) {
	case COMMAND_IS_CAR_STOPPED_IN_AREA_3D:
	case COMMAND_IS_CAR_STOPPED_IN_AREA_2D:
		if (!CTheScripts::IsVehicleStopped(pVehicle)) {
			result = false;
			decided = true;
		}
		break;
	default:
		break;
	}
}
