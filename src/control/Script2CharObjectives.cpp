#include "common.h"

#include "Script.h"
#include "ScriptCommands.h"

#include "CivilianPed.h"
#include "CopPed.h"
#include "EmergencyPed.h"
#include "Pools.h"
#include "Population.h"
#include "World.h"
#include "Zones.h"

static void
SwapBoundsIfReversed(float &inf, float &sup, int32 infParam, int32 supParam)
{
	if (inf > sup) {
		inf = *(float*)&ScriptParams[infParam];
		sup = *(float*)&ScriptParams[supParam];
	}
}

static void
PutOnGroundIfNoHeight(CVector &pos)
{
	if (pos.z <= MAP_Z_LOW_LIMIT)
		pos.z = CWorld::FindGroundZForCoord(pos.x, pos.y);
}

static float
FindCentreOfArea(CVector &pos)
{
	float infX = *(float*)&ScriptParams[1];
	float infY = *(float*)&ScriptParams[2];
	float supX = *(float*)&ScriptParams[3];
	float supY = *(float*)&ScriptParams[4];
	SwapBoundsIfReversed(infX, supX, 3, 1);
	SwapBoundsIfReversed(infY, supY, 4, 2);
	pos.x = (infX + supX) / 2;
	pos.y = (infY + supY) / 2;
	pos.z = CWorld::FindGroundZForCoord(pos.x, pos.y);
	return Max(pos.x - infX, pos.y - infY);
}

static void
SetObjectiveForArea(CPed *pPed, eObjective objective)
{
	CVector pos;
	float radius = FindCentreOfArea(pos);
	pPed->bScriptObjectiveCompleted = false;
	pPed->SetObjective(objective, pos, radius);
}

int8 CRunningScript::SetCharObjGuardSpot()
{
	CollectParameters(&m_nIp, 4);
	CPed* pPed = CPools::GetPedPool()->GetAt(ScriptParams[0]);
	script_assert(pPed);
	CVector pos = *(CVector*)&ScriptParams[1];
	PutOnGroundIfNoHeight(pos);
	pPed->bScriptObjectiveCompleted = false;
	pPed->SetObjective(OBJECTIVE_GUARD_SPOT, pos);
	return 0;
}

int8 CRunningScript::SetCharObjGuardArea()
{
	CollectParameters(&m_nIp, 5);
	CPed* pPed = CPools::GetPedPool()->GetAt(ScriptParams[0]);
	script_assert(pPed);
	SetObjectiveForArea(pPed, OBJECTIVE_GUARD_SPOT);
	return 0;
}

int8 CRunningScript::SetCharObjGotoAreaOnFoot()
{
	CollectParameters(&m_nIp, 5);
	CPed* pPed = CPools::GetPedPool()->GetAt(ScriptParams[0]);
	script_assert(pPed);
	SetObjectiveForArea(pPed, OBJECTIVE_GOTO_AREA_ON_FOOT);
	return 0;
}

int8 CRunningScript::SetCharObjGotoCharOnFoot()
{
	CollectParameters(&m_nIp, 2);
	CPed* pPed = CPools::GetPedPool()->GetAt(ScriptParams[0]);
	script_assert(pPed);
	CPed* pTarget = CPools::GetPedPool()->GetAt(ScriptParams[1]);
	pPed->bScriptObjectiveCompleted = false;
	pPed->SetObjective(OBJECTIVE_GOTO_CHAR_ON_FOOT, pTarget);
	return 0;
}
