#include "common.h"

#include "Script.h"
#include "ScriptCommands.h"

#include "CarCtrl.h"
#include "Pools.h"
#include "Streaming.h"
#include "World.h"
#include "Wanted.h"

static void
SetIgnoredByEveryone(CPlayerPed *pPed)
{
	if (ScriptParams[1]) {
		pPed->m_pWanted->m_bIgnoredByEveryone = true;
		CWorld::StopAllLawEnforcersInTheirTracks();
	}
	else {
		pPed->m_pWanted->m_bIgnoredByEveryone = false;
	}
}

int8 CRunningScript::LoadAllModelsNow()
{
	CTimer::Stop();
	CStreaming::LoadAllRequestedModels(false);
	CTimer::Update();
	return 0;
}

int8 CRunningScript::SwitchCarSiren()
{
	CollectParameters(&m_nIp, 2);
	CVehicle* pVehicle = CPools::GetVehiclePool()->GetAt(ScriptParams[0]);
	script_assert(pVehicle);
	pVehicle->m_bSirenOrAlarm = ScriptParams[1] != 0;
	return 0;
}

int8 CRunningScript::SwitchPedRoadsOffAngled()
{
	CollectParameters(&m_nIp, 7);
	ThePaths.SwitchRoadsInAngledArea({ *(float*)&ScriptParams[0], *(float*)&ScriptParams[1], *(float*)&ScriptParams[2],
		*(float*)&ScriptParams[3], *(float*)&ScriptParams[4], *(float*)&ScriptParams[5], *(float*)&ScriptParams[6] }, 0, 0);
	return 0;
}

int8 CRunningScript::SetCharCantBeDraggedOut()
{
	CollectParameters(&m_nIp, 2);
	CPed* pPed = CPools::GetPedPool()->GetAt(ScriptParams[0]);
	script_assert(pPed);
	pPed->bDontDragMeOutCar = ScriptParams[1] != 0;
	return 0;
}

int8 CRunningScript::IsCharMale()
{
	CollectParameters(&m_nIp, 1);
	CPed* pPed = CPools::GetPedPool()->GetAt(ScriptParams[0]);
	script_assert(pPed);
	UpdateCompareFlag(pPed->m_nPedType != PEDTYPE_CIVFEMALE && pPed->m_nPedType != PEDTYPE_PROSTITUTE);
	return 0;
}

int8 CRunningScript::SetEveryoneIgnorePlayer()
{
	CollectParameters(&m_nIp, 2);
	CPlayerPed* pPed = CWorld::Players[ScriptParams[0]].m_pPed;
	script_assert(pPed);
	SetIgnoredByEveryone(pPed);
	return 0;
}

int8 CRunningScript::LoadSceneAtPosition()
{
	CollectParameters(&m_nIp, 3);
	CVector pos = *(CVector*)&ScriptParams[0];
	CTimer::Stop();
	CStreaming::LoadScene(pos);
	CTimer::Update();
	return 0;
}
