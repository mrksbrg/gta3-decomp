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
KeepPlayerSafeForNow()
{
	CTheScripts::CountdownToMakePlayerUnsafe = 50;
	if (CTheScripts::DelayMakingPlayerUnsafeThisTime)
		CTheScripts::DelayMakingPlayerUnsafeThisTime--;
}

static bool
IsPlayerKeptSafe(void)
{
	return CGame::playingIntro || CTheScripts::DelayMakingPlayerUnsafeThisTime;
}

static void
GiveControlToPlayer(CPlayerInfo *pPlayer)
{
	if (IsPlayerKeptSafe()){
		KeepPlayerSafeForNow();
	}else{
		pPlayer->MakePlayerSafe(false);
	}
}

static void
LetPlayerStandStill(CPlayerInfo *pPlayer)
{
	pPlayer->m_pPed->SetMoveSpeed(0.0f, 0.0f, 0.0f);
	pPlayer->m_pPed->SetTurnSpeed(0.0f, 0.0f, 0.0f);
	CAnimManager::BlendAnimation((RpClump*)pPlayer->m_pPed->m_rwObject, pPlayer->m_pPed->m_animGroup, ANIM_STD_IDLE, 1000.0f);
}

static void
PutOnGroundIfNoHeight(CVector &pos)
{
	if (pos.z <= MAP_Z_LOW_LIMIT)
		pos.z = CWorld::FindGroundZForCoord(pos.x, pos.y);
}

static void
TakeControlFromPlayer(CPlayerInfo* pPlayer, const char* scriptName)
{
	pPlayer->MakePlayerSafe(true);
	if (strcmp(scriptName, "camera") == 0){
		LetPlayerStandStill(pPlayer);
	}
}

int8 CRunningScript::IsCarInAirProper()
{
	CollectParameters(&m_nIp, 1);
	CVehicle* pVehicle = CPools::GetVehiclePool()->GetAt(ScriptParams[0]);
	script_assert(pVehicle);
#ifdef FIX_BUGS
	// don't wanna get stuck in unique stunt jump cam forever
	bool usj_with_dodo = strcmp(m_abScriptName, "usj") == 0 && pVehicle->GetModelIndex() == MI_DODO;
	UpdateCompareFlag(pVehicle->m_nCollisionRecords == 0 && !usj_with_dodo);
#else
	UpdateCompareFlag(pVehicle->m_nCollisionRecords == 0);
#endif
	return 0;
}

int8 CRunningScript::SetPlayerControl()
{
	CollectParameters(&m_nIp, 2);
	CPlayerInfo* pPlayer = &CWorld::Players[ScriptParams[0]];
	if (ScriptParams[1]){
		GiveControlToPlayer(pPlayer);
	}else{
		TakeControlFromPlayer(pPlayer, m_abScriptName);
	}
	return 0;
}

int8 CRunningScript::GiveWeaponToChar()
{
	CollectParameters(&m_nIp, 3);
	CPed* pPed = CPools::GetPedPool()->GetAt(ScriptParams[0]);
	script_assert(pPed);
	pPed->SetCurrentWeapon(pPed->GiveWeapon((eWeaponType)ScriptParams[1], ScriptParams[2]));
	if (pPed->bInVehicle)
		pPed->RemoveWeaponModel(CWeaponInfo::GetWeaponInfo(pPed->m_weapons[pPed->m_currentWeapon].m_eWeaponType)->m_nModelId);
	return 0;
}

int8 CRunningScript::MarkObjectAsNoLongerNeeded()
{
	CollectParameters(&m_nIp, 1);
	CObject* pObject = CPools::GetObjectPool()->GetAt(ScriptParams[0]);
	CTheScripts::CleanUpThisObject(pObject);
	if (m_bIsMissionScript)
		CTheScripts::MissionCleanUp.RemoveEntityFromList(ScriptParams[0], CLEANUP_OBJECT);
	return 0;
}

int8 CRunningScript::SetObjectCoordinates()
{
	CollectParameters(&m_nIp, 4);
	CObject* pObject = CPools::GetObjectPool()->GetAt(ScriptParams[0]);
	script_assert(pObject);
	CVector pos = *(CVector*)&ScriptParams[1];
	PutOnGroundIfNoHeight(pos);
	pObject->Teleport(pos);
	CTheScripts::ClearSpaceForMissionEntity(pos, pObject);
	return 0;
}

