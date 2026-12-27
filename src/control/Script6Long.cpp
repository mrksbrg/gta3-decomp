#include "common.h"

#include "Script.h"
#include "ScriptCommands.h"

#include "Bike.h"
#include "Cranes.h"
#include "FileMgr.h"
#include "Frontend.h"
#include "Pools.h"
#include "Stats.h"
#include "Streaming.h"
#include "Zones.h"

int8 CRunningScript::ClearAreaOfChars()
{
	CollectParameters(&m_nIp, 6);
	float infX = *(float*)&ScriptParams[0];
	float infY = *(float*)&ScriptParams[1];
	float infZ = *(float*)&ScriptParams[2];
	float supX = *(float*)&ScriptParams[3];
	float supY = *(float*)&ScriptParams[4];
	float supZ = *(float*)&ScriptParams[5];
	if (infX > supX) {
		infX = *(float*)&ScriptParams[3];
		supX = *(float*)&ScriptParams[0];
	}
	if (infY > supY) {
		infY = *(float*)&ScriptParams[4];
		supY = *(float*)&ScriptParams[1];
	}
	if (infZ > supZ) {
		infZ = *(float*)&ScriptParams[5];
		supZ = *(float*)&ScriptParams[2];
	}
	CWorld::ClearPedsFromArea(infX, infY, infZ, supX, supY, supZ);
	return 0;
}

int8 CRunningScript::LoadAndLaunchMissionInternal()
{
	CollectParameters(&m_nIp, 1);
#ifdef MISSION_REPLAY
	missionRetryScriptIndex = ScriptParams[0];
	if (missionRetryScriptIndex == 19)
		CStats::LastMissionPassedName[0] = '\0';
#endif
	CTimer::Suspend();
	int offset = CTheScripts::MultiScriptArray[ScriptParams[0]];
#ifdef USE_DEBUG_SCRIPT_LOADER
	int handle = CTheScripts::OpenScript();
#else
	CFileMgr::ChangeDir("\\");
	int handle = CFileMgr::OpenFile("data\\main.scm", "rb");
#endif
	CFileMgr::Seek(handle, offset, 0);
	CFileMgr::Read(handle, (char*)&CTheScripts::ScriptSpace[SIZE_MAIN_SCRIPT], SIZE_MISSION_SCRIPT);
	CFileMgr::CloseFile(handle);
	CRunningScript* pMissionScript = CTheScripts::StartNewScript(SIZE_MAIN_SCRIPT);
	CTimer::Resume();
	pMissionScript->m_bIsMissionScript = true;
	pMissionScript->m_bMissionFlag = true;
	CTheScripts::bAlreadyRunningAMissionScript = true;
	return 0;
}

int8 CRunningScript::SetCarTraction()
{
	CollectParameters(&m_nIp, 2);
	CVehicle* pVehicle = CPools::GetVehiclePool()->GetAt(ScriptParams[0]);
	float fTraction = *(float*)&ScriptParams[1];
	script_assert(pVehicle->m_vehType == VEHICLE_TYPE_CAR || pVehicle->m_vehType == VEHICLE_TYPE_BIKE);
	if (pVehicle->m_vehType == VEHICLE_TYPE_CAR)
		((CAutomobile*)pVehicle)->m_fTraction = fTraction;
	else
		// this is certainly not a boat, trane, heli or plane field
		((CBike*)pVehicle)->m_fTraction = fTraction;
	return 0;
}

int8 CRunningScript::SetPlayerHooker()
{
	CollectParameters(&m_nIp, 2);
	CPlayerInfo* pPlayerInfo = &CWorld::Players[ScriptParams[0]];
	if (ScriptParams[1] < 0) {
		pPlayerInfo->m_pHooker = nil;
		pPlayerInfo->m_nNextSexFrequencyUpdateTime = 0;
		pPlayerInfo->m_nNextSexMoneyUpdateTime = 0;
	} else {
		CPed* pHooker = CPools::GetPedPool()->GetAt(ScriptParams[1]);
		script_assert(pHooker);
		pPlayerInfo->m_pHooker = (CCivilianPed*)pHooker;
		pPlayerInfo->m_nNextSexFrequencyUpdateTime = CTimer::GetTimeInMilliseconds() + 1000;
		pPlayerInfo->m_nNextSexMoneyUpdateTime = CTimer::GetTimeInMilliseconds() + 3000;
	}
	return 0;
}

int8 CRunningScript::IsPlayerOnFoot()
{
	CollectParameters(&m_nIp, 1);
	CPlayerPed* pPed = CWorld::Players[ScriptParams[0]].m_pPed;
	script_assert(pPed);
	UpdateCompareFlag(!pPed->bInVehicle && pPed->m_objective != OBJECTIVE_ENTER_CAR_AS_PASSENGER &&
		pPed->m_objective != OBJECTIVE_ENTER_CAR_AS_DRIVER);
	return 0;
}

int8 CRunningScript::IsCharOnFoot()
{
	CollectParameters(&m_nIp, 1);
	CPed* pPed = CPools::GetPedPool()->GetAt(ScriptParams[0]);
	script_assert(pPed);
	UpdateCompareFlag(!pPed->bInVehicle && pPed->m_objective != OBJECTIVE_ENTER_CAR_AS_PASSENGER &&
		pPed->m_objective != OBJECTIVE_ENTER_CAR_AS_DRIVER);
	return 0;
}

int8 CRunningScript::GetAmmoInPlayerWeapon()
{
	CollectParameters(&m_nIp, 2);
	CPlayerPed* pPed = CWorld::Players[ScriptParams[0]].m_pPed;
	script_assert(pPed);
	CWeapon* pWeaponSlot = &pPed->m_weapons[ScriptParams[1]];
	if (pWeaponSlot->m_eWeaponType == (eWeaponType)ScriptParams[1])
		ScriptParams[0] = pWeaponSlot->m_nAmmoTotal;
	else
		ScriptParams[0] = 0;
	StoreParameters(&m_nIp, 1);
	return 0;
}

int8 CRunningScript::GetAmmoInCharWeapon()
{
	CollectParameters(&m_nIp, 2);
	CPed* pPed = CPools::GetPedPool()->GetAt(ScriptParams[0]);
	script_assert(pPed);
	CWeapon* pWeaponSlot = &pPed->m_weapons[ScriptParams[1]];
	if (pWeaponSlot->m_eWeaponType == (eWeaponType)ScriptParams[1])
		ScriptParams[0] = pWeaponSlot->m_nAmmoTotal;
	else
		ScriptParams[0] = 0;
	StoreParameters(&m_nIp, 1);
	return 0;
}

int8 CRunningScript::LoadCollision()
{
	CollectParameters(&m_nIp, 1);
	CTimer::Stop();
	CGame::currLevel = (eLevelName)ScriptParams[0];
	ISLAND_LOADING_IS(LOW)
	{
		CStreaming::RemoveUnusedBigBuildings(CGame::currLevel);
		CStreaming::RemoveUnusedBuildings(CGame::currLevel);
	}
	CCollision::SortOutCollisionAfterLoad();
	ISLAND_LOADING_ISNT(HIGH)
	{
		CStreaming::RequestIslands(CGame::currLevel);
		CStreaming::LoadAllRequestedModels(true);
	}
	CTimer::Update();
	return 0;
}

int8 CRunningScript::SetCarStaysInCurrentLevel()
{
	CollectParameters(&m_nIp, 2);
	CVehicle* pVehicle = CPools::GetVehiclePool()->GetAt(ScriptParams[0]);
	script_assert(pVehicle);
	if (ScriptParams[1])
		pVehicle->m_nZoneLevel = CTheZones::GetLevelFromPosition(&pVehicle->GetPosition());
	else
		pVehicle->m_nZoneLevel = LEVEL_GENERIC;
	return 0;
}

int8 CRunningScript::SetCharStaysInCurrentLevel()
{
	CollectParameters(&m_nIp, 2);
	CPed* pPed = CPools::GetPedPool()->GetAt(ScriptParams[0]);
	script_assert(pPed);
	if (ScriptParams[1])
		pPed->m_nZoneLevel = CTheZones::GetLevelFromPosition(&pPed->GetPosition());
	else
		pPed->m_nZoneLevel = LEVEL_GENERIC;
	return 0;
}

int8 CRunningScript::GetCharInCarPassengerSeat()
{
	CollectParameters(&m_nIp, 2);
	CVehicle* pVehicle = CPools::GetVehiclePool()->GetAt(ScriptParams[0]);
	script_assert(pVehicle);
	script_assert(ScriptParams[1] >= 0 && ScriptParams[1] < ARRAY_SIZE(pVehicle->pPassengers));
	CPed* pPassenger = pVehicle->pPassengers[ScriptParams[1]];
	ScriptParams[0] = CPools::GetPedPool()->GetIndex(pPassenger);
	StoreParameters(&m_nIp, 1);
	return 0;
}

int8 CRunningScript::SetCharIgnoreLevelTransitions()
{
	CollectParameters(&m_nIp, 2);
	CPed* pPed = CPools::GetPedPool()->GetAt(ScriptParams[0]);
	script_assert(pPed);
	if (ScriptParams[1])
		pPed->m_nZoneLevel = LEVEL_IGNORE;
	else
		pPed->m_nZoneLevel = CTheZones::GetLevelFromPosition(&pPed->GetPosition());
	return 0;
}

int8 CRunningScript::SetCharsChatting()
{
	CollectParameters(&m_nIp, 3);
	CPed* pPed1 = CPools::GetPedPool()->GetAt(ScriptParams[0]);
	CPed* pPed2 = CPools::GetPedPool()->GetAt(ScriptParams[1]);
	script_assert(pPed1 && pPed2);
	pPed1->SetChat(pPed2, ScriptParams[2]);
	pPed2->SetChat(pPed1, ScriptParams[2]);
	return 0;
}

int8 CRunningScript::SetCharUsePednodeSeek()
{
	CollectParameters(&m_nIp, 2);
	CPed* pPed = CPools::GetPedPool()->GetAt(ScriptParams[0]);
	script_assert(pPed);
	if (ScriptParams[1])
		pPed->m_pNextPathNode = nil;
	pPed->bUsePedNodeSeek = !!ScriptParams[1];
	return 0;
}

int8 CRunningScript::IsPlayerSittingInCar()
{
	CollectParameters(&m_nIp, 2);
	CPlayerPed* pPed = CWorld::Players[ScriptParams[0]].m_pPed;
	script_assert(pPed);
	CVehicle* pVehicle = CPools::GetVehiclePool()->GetAt(ScriptParams[1]);
	script_assert(pVehicle);
	UpdateCompareFlag(pPed->GetPedState() == PED_DRIVING && pPed->m_pMyVehicle == pVehicle);
	return 0;
}

int8 CRunningScript::IsCharSittingInCar()
{
	CollectParameters(&m_nIp, 2);
	CPed* pPed = CPools::GetPedPool()->GetAt(ScriptParams[0]);
	script_assert(pPed);
	CVehicle* pVehicle = CPools::GetVehiclePool()->GetAt(ScriptParams[1]);
	script_assert(pVehicle);
	UpdateCompareFlag(pPed->GetPedState() == PED_DRIVING && pPed->m_pMyVehicle == pVehicle);
	return 0;
}

int8 CRunningScript::SetCarCanBeDamaged()
{
	CollectParameters(&m_nIp, 2);
	CVehicle* pVehicle = CPools::GetVehiclePool()->GetAt(ScriptParams[0]);
	pVehicle->bCanBeDamaged = ScriptParams[1] != 0;
	if (!ScriptParams[1])
		pVehicle->ExtinguishCarFire();
	return 0;
}
