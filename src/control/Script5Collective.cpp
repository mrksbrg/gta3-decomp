#include "common.h"

#include "Script.h"
#include "ScriptCommands.h"
#include "Pools.h"
#include "World.h"
#include "main.h"

#ifdef GTA_SCRIPT_COLLECTIVE


static void
ForgetCollectiveMember(int i)
{
	CTheScripts::CollectiveArray[i].colIndex = -1;
	CTheScripts::CollectiveArray[i].pedIndex = 0;
}

static CVector
GetPositionOfMember(CPed* pPed)
{
	return pPed->bInVehicle ? pPed->m_pMyVehicle->GetPosition() : pPed->GetPosition();
}

static void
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

struct CheckedCollectiveArea
{
	bool b3D;
	float infX;
	float infY;
	float supX;
	float supY;
};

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
JudgeMember(CPed* pPed, int32 command, bool in_area, bool& result)
{
	result = false;
	if (in_area) {
		DecideByVehicle(pPed, command, result);
	}
}

static bool
IsWithinArea2D(const CVector &pos, const CheckedCollectiveArea &area)
{
	return area.infX <= pos.x &&
		area.supX >= pos.x &&
		area.infY <= pos.y &&
		area.supY >= pos.y;
}

static bool
IsMemberInArea(const CVector &pos, const CheckedCollectiveArea &area, const float &infZ, const float &supZ)
{
	bool in_area;
	if (area.b3D) {
		in_area = IsWithinArea2D(pos, area) &&
			infZ <= pos.z &&
			supZ >= pos.z;
	}
	else {
		in_area = IsWithinArea2D(pos, area);
	}
	return in_area;
}

static bool
IsCollectiveInArea(int32 command, const CheckedCollectiveArea &area, const float &infZ, const float &supZ)
{
	bool result, decided = false;
	result = true;
	for (int i = 0; i < MAX_NUM_COLLECTIVES && result; i++) {
		if (ScriptParams[0] != CTheScripts::CollectiveArray[i].colIndex)
			continue;
		CPed* pPed = CPools::GetPedPool()->GetAt(CTheScripts::CollectiveArray[i].pedIndex);
		if (!pPed) {
			ForgetCollectiveMember(i);
			continue;
		}
		CVector pos = GetPositionOfMember(pPed);
		DecideByCommand(pPed, command, result, decided);
		if (!decided) {
			bool in_area = IsMemberInArea(pos, area, infZ, supZ);
			JudgeMember(pPed, command, in_area, result);
		}
	}
	return result;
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
