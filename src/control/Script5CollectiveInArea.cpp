#include "common.h"

#include "Script.h"
#include "ScriptCommands.h"
#include "Pools.h"
#include "World.h"
#include "main.h"
#include "Script5CollectiveInArea.h"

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

bool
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

#endif
