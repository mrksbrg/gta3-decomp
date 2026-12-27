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

int8 CRunningScript::SetCharObjFleeCharOnFootTillSafe()
{
	CollectParameters(&m_nIp, 2);
	CPed* pPed = CPools::GetPedPool()->GetAt(ScriptParams[0]);
	script_assert(pPed);
	CPed* pTarget = CPools::GetPedPool()->GetAt(ScriptParams[1]);
	pPed->bScriptObjectiveCompleted = false;
	pPed->SetObjective(OBJECTIVE_FLEE_CHAR_ON_FOOT_TILL_SAFE, pTarget);
	return 0;
}

int8 CRunningScript::SetCharObjFleePlayerOnFootTillSafe()
{
	CollectParameters(&m_nIp, 2);
	CPed* pPed = CPools::GetPedPool()->GetAt(ScriptParams[0]);
	script_assert(pPed);
	CPed* pTarget = CWorld::Players[ScriptParams[1]].m_pPed;
	pPed->bScriptObjectiveCompleted = false;
	pPed->SetObjective(OBJECTIVE_FLEE_CHAR_ON_FOOT_TILL_SAFE, pTarget);
	return 0;
}

int8 CRunningScript::SetCharObjFleeCharOnFootAlways()
{
	CollectParameters(&m_nIp, 2);
	CPed* pPed = CPools::GetPedPool()->GetAt(ScriptParams[0]);
	script_assert(pPed);
	CPed* pTarget = CPools::GetPedPool()->GetAt(ScriptParams[1]);
	pPed->bScriptObjectiveCompleted = false;
	pPed->SetObjective(OBJECTIVE_FLEE_CHAR_ON_FOOT_ALWAYS, pTarget);
	return 0;
}

int8 CRunningScript::SetCharObjFleePlayerOnFootAlways()
{
	CollectParameters(&m_nIp, 2);
	CPed* pPed = CPools::GetPedPool()->GetAt(ScriptParams[0]);
	script_assert(pPed);
	CPed* pTarget = CWorld::Players[ScriptParams[1]].m_pPed;
	pPed->bScriptObjectiveCompleted = false;
	pPed->SetObjective(OBJECTIVE_FLEE_CHAR_ON_FOOT_ALWAYS, pTarget);
	return 0;
}
