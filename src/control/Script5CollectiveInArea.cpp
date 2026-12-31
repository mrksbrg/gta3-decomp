#include "common.h"

#include "Script.h"
#include "ScriptCommands.h"
#include "Pools.h"
#include "World.h"
#include "main.h"
#include "Script5CollectiveInArea.h"
#include "Script5CollectiveJudge.h"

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
