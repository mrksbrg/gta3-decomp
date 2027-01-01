#include "common.h"

#include "Script.h"
#include "ScriptCommands.h"
#include "Pools.h"
#include "World.h"
#include "main.h"
#include "Script5CollectiveInArea.h"

#ifdef GTA_SCRIPT_COLLECTIVE

static bool
Is3DCollectiveInAreaCommand(int32 command)
{
	switch (command) {
	case COMMAND_IS_COLL_IN_AREA_2D:
	case COMMAND_IS_COLL_IN_AREA_ON_FOOT_2D:
	case COMMAND_IS_COLL_IN_AREA_IN_CAR_2D:
	case COMMAND_IS_COLL_STOPPED_IN_AREA_2D:
	case COMMAND_IS_COLL_STOPPED_IN_AREA_ON_FOOT_2D:
	case COMMAND_IS_COLL_STOPPED_IN_AREA_IN_CAR_2D:
		return false;
	default:
		return true;
	}}

static void
DrawDebugArea(const CheckedCollectiveArea &area, const float &infZ, const float &supZ)
{
	if (CTheScripts::DbgFlag) {
		if (area.b3D)
			CTheScripts::DrawDebugCube({ area.infX, area.infY, infZ, area.supX, area.supY, supZ });
		else
			CTheScripts::DrawDebugSquare(area.infX, area.infY, area.supX, area.supY);
	}
}

static void
SwapIfReversed(float &inf, float &sup)
{
	if (inf > sup) {
		float tmp = inf;
		inf = sup;
		sup = tmp;
	}
}

static int16
GetNumberOfParameters(bool b3D)
{
	return b3D ? 8 : 6;
}

static float
GetHeightToHighlight(bool b3D, const float &infZ, const float &supZ)
{
	return b3D ? (infZ + supZ) / 2 : MAP_Z_LOW_LIMIT;
}

void CRunningScript::CollectiveInAreaCheckCommand(int32 command, uint32* pIp)
{
	bool b3D, result, debug;
	float infX, infY, infZ, supX, supY, supZ;
	b3D = Is3DCollectiveInAreaCommand(command);

	CollectParameters(pIp, GetNumberOfParameters(b3D));
	infX = *(float*)&ScriptParams[1];
	infY = *(float*)&ScriptParams[2];
	if (b3D) {
		infZ = *(float*)&ScriptParams[3];
		supX = *(float*)&ScriptParams[4];
		supY = *(float*)&ScriptParams[5];
		supZ = *(float*)&ScriptParams[6];
		if (infZ > supZ) {
			infZ = *(float*)&ScriptParams[6];
			supZ = *(float*)&ScriptParams[3];
		}
		debug = ScriptParams[7];
	}
	else {
		supX = *(float*)&ScriptParams[3];
		supY = *(float*)&ScriptParams[4];
		debug = ScriptParams[5];
	}
	SwapIfReversed(infX, supX);
	SwapIfReversed(infY, supY);
	result = IsCollectiveInArea(command, { b3D, infX, infY, supX, supY }, infZ, supZ);
	UpdateCompareFlag(result);
	if (debug)
		CTheScripts::HighlightImportantArea((uintptr)this + m_nIp, { infX, infY, supX, supY }, GetHeightToHighlight(b3D, infZ, supZ));
	DrawDebugArea({ b3D, infX, infY, supX, supY }, infZ, supZ);
}
#endif

#ifdef GTA_SCRIPT_COLLECTIVE
#endif
