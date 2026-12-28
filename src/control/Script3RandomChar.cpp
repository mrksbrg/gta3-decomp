#include "common.h"

#include "Script.h"
#include "ScriptCommands.h"

#include "CarCtrl.h"
#include "Cranes.h"
#include "Pickups.h"
#include "Population.h"
#include "Pools.h"
#include "WaterLevel.h"
#include "Zones.h"

static bool
IsPedActive(CPed *pPed)
{
	return pPed->IsPedInControl() && !pPed->bRemoveFromWorld && !pPed->bFadeOut;
}

static bool
IsPedAtOtherHeight(CPed *pPed, const CVector &pos)
{
	return pos.z - PED_FIND_Z_OFFSET > pPed->GetPosition().z ||
		pos.z + PED_FIND_Z_OFFSET < pPed->GetPosition().z;
}

static bool
IsLeaderOrFollower(CPed *pPed)
{
	return pPed->bIsLeader || pPed->m_leader;
}

static bool
IsRandomPedFree(CRunningScript *script, CPed *pPed)
{
	if (CTheScripts::LastRandomPedId == CPools::GetPedPool()->GetIndex(pPed))
		return false;
	if (pPed->CharCreatedBy != RANDOM_CHAR)
		return false;
	if (!IsPedActive(pPed))
		return false;
	if (pPed->GetModelIndex() == MI_SCUM_WOM || pPed->GetModelIndex() == MI_SCUM_MAN)
		return false;
	if (!script->ThisIsAValidRandomPed(pPed->m_nPedType))
		return false;
	if (IsLeaderOrFollower(pPed))
		return false;
	return true;
}

static int
TakePedForMission(CRunningScript *script, CPed *pPed)
{
	int ped_handle = CPools::GetPedPool()->GetIndex(pPed);
	CTheScripts::LastRandomPedId = ped_handle;
	pPed->CharCreatedBy = MISSION_CHAR;
	pPed->bRespondsToThreats = false;
	++CPopulation::ms_nTotalMissionPeds;
	if (script->m_bIsMissionScript)
		CTheScripts::MissionCleanUp.AddEntityToList(ped_handle, CLEANUP_CHAR);
	return ped_handle;
}

struct CAreaOfRandomChar
{
	float x1;
	float y1;
	float x2;
	float y2;
	CVector pos;
};

static void
TakePedIfFreeInArea(CRunningScript *script, CPed *pPed, const CAreaOfRandomChar &area, int &ped_handle)
{
	if (!pPed)
		return;
	if (!IsRandomPedFree(script, pPed))
		return;
	if (!pPed->IsWithinArea(area.x1, area.y1, area.x2, area.y2))
		return;
	if (IsPedAtOtherHeight(pPed, area.pos))
		return;
	ped_handle = TakePedForMission(script, pPed);
}

int8 CRunningScript::GetRandomCharInArea()
{
	CollectParameters(&m_nIp, 4);
	int ped_handle = -1;
	CVector pos = FindPlayerCoors();
	float x1 = *(float*)&ScriptParams[0];
	float y1 = *(float*)&ScriptParams[1];
	float x2 = *(float*)&ScriptParams[2];
	float y2 = *(float*)&ScriptParams[3];
	int i = CPools::GetPedPool()->GetSize();
	while (--i && ped_handle == -1){
		CPed* pPed = CPools::GetPedPool()->GetSlot(i);
		TakePedIfFreeInArea(this, pPed, { x1, y1, x2, y2, pos }, ped_handle);
	}
	ScriptParams[0] = ped_handle;
	StoreParameters(&m_nIp, 1);
	return 0;
}
