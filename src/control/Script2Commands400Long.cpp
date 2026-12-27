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
CleanUpAfterMission(CRunningScript *script, int32 handle, uint8 type)
{
	if (script->m_bIsMissionScript)
		CTheScripts::MissionCleanUp.AddEntityToList(handle, type);
}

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
ChooseKindOfServicePed(void)
{
	switch (ScriptParams[2]) {
	case MI_COP:
		if (ScriptParams[1] == PEDTYPE_COP)
			ScriptParams[2] = COP_STREET;
		break;
	case MI_SWAT:
		if (ScriptParams[1] == PEDTYPE_COP)
			ScriptParams[2] = COP_SWAT;
		break;
	case MI_FBI:
		if (ScriptParams[1] == PEDTYPE_COP)
			ScriptParams[2] = COP_FBI;
		break;
	case MI_ARMY:
		if (ScriptParams[1] == PEDTYPE_COP)
			ScriptParams[2] = COP_ARMY;
		break;
	case MI_MEDIC:
		if (ScriptParams[1] == PEDTYPE_EMERGENCY)
			ScriptParams[2] = PEDTYPE_EMERGENCY;
		break;
	case MI_FIREMAN:
		if (ScriptParams[1] == PEDTYPE_FIREMAN)
			ScriptParams[2] = PEDTYPE_FIREMAN;
		break;
	default:
		break;
	}
}

static CPed*
CreatePedOfType(void)
{
	CPed* pPed;
	if (ScriptParams[1] == PEDTYPE_COP)
		pPed = new CCopPed((eCopType)ScriptParams[2]);
	else if (ScriptParams[1] == PEDTYPE_EMERGENCY || ScriptParams[1] == PEDTYPE_FIREMAN)
		pPed = new CEmergencyPed(ScriptParams[2]);
	else
		pPed = new CCivilianPed((ePedType)ScriptParams[1], ScriptParams[2]);
	return pPed;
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
SeatMissionPassenger(CPed* pPed, CVehicle* pVehicle)
{
	pPed->CharCreatedBy = MISSION_CHAR;
	pPed->bRespondsToThreats = false;
	pPed->bAllowMedicsToReviveMe = false;
	pPed->SetPosition(pVehicle->GetPosition());
	pPed->SetOrientation(0.0f, 0.0f, 0.0f);
	pPed->SetPedState(PED_DRIVING);
	CPopulation::ms_nTotalMissionPeds++;
	if (ScriptParams[3] >= 0)
		pVehicle->AddPassenger(pPed, ScriptParams[3]);
	else
		pVehicle->AddPassenger(pPed);
	pPed->m_pMyVehicle = pVehicle;
	pPed->m_pMyVehicle->RegisterReference((CEntity**)&pPed->m_pMyVehicle);
	pPed->bInVehicle = true;
	pPed->SetPedState(PED_DRIVING);
	pVehicle->SetStatus(STATUS_PHYSICS);
	pPed->bUsesCollision = false;
}

static void
TakeControlFromPlayer(CPlayerInfo* pPlayer, const char* scriptName)
{
	pPlayer->MakePlayerSafe(true);
	if (strcmp(scriptName, "camera") == 0){
		LetPlayerStandStill(pPlayer);
	}
}

int8 CRunningScript::CreateCharAsPassenger()
{
	CollectParameters(&m_nIp, 4);
	CVehicle* pVehicle = CPools::GetVehiclePool()->GetAt(ScriptParams[0]);
	script_assert(pVehicle);
	ChooseKindOfServicePed();
	CPed* pPed = CreatePedOfType();
	SeatMissionPassenger(pPed, pVehicle);
#ifdef FIX_BUGS
	AnimationId anim = pVehicle->GetDriverAnim();
#else
	AnimationId anim = pVehicle->bLowVehicle ? ANIM_STD_CAR_SIT_LO : ANIM_STD_CAR_SIT;
#endif
	pPed->m_pVehicleAnim = CAnimManager::BlendAnimation(pPed->GetClump(), ASSOCGRP_STD, anim, 100.0f);
	pPed->StopNonPartialAnims();
	pPed->m_nZoneLevel = CTheZones::GetLevelFromPosition(&pPed->GetPosition());
	CWorld::Add(pPed);
	ScriptParams[0] = CPools::GetPedPool()->GetIndex(pPed);
	StoreParameters(&m_nIp, 1);
	CleanUpAfterMission(this, ScriptParams[0], CLEANUP_CHAR);
	return 0;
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
	CVector pos;
	float radius = FindCentreOfArea(pos);
	pPed->bScriptObjectiveCompleted = false;
	pPed->SetObjective(OBJECTIVE_GUARD_SPOT, pos, radius);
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

int8 CRunningScript::SetCharObjGotoAreaOnFoot()
{
	CollectParameters(&m_nIp, 5);
	CPed* pPed = CPools::GetPedPool()->GetAt(ScriptParams[0]);
	script_assert(pPed);
	CVector pos;
	float radius = FindCentreOfArea(pos);
	pPed->bScriptObjectiveCompleted = false;
	pPed->SetObjective(OBJECTIVE_GOTO_AREA_ON_FOOT, pos, radius);
	return 0;
}

int8 CRunningScript::SetCharObjKillCharOnFoot()
{
	CollectParameters(&m_nIp, 2);
	CPed* pPed = CPools::GetPedPool()->GetAt(ScriptParams[0]);
	script_assert(pPed);
	CPed* pTarget = CPools::GetPedPool()->GetAt(ScriptParams[1]);
	pPed->bScriptObjectiveCompleted = false;
	pPed->SetObjective(OBJECTIVE_KILL_CHAR_ON_FOOT, pTarget);
	return 0;
}

int8 CRunningScript::SetCharObjKillPlayerOnFoot()
{
	CollectParameters(&m_nIp, 2);
	CPed* pPed = CPools::GetPedPool()->GetAt(ScriptParams[0]);
	script_assert(pPed);
	CPed* pTarget = CWorld::Players[ScriptParams[1]].m_pPed;
	pPed->bScriptObjectiveCompleted = false;
	pPed->SetObjective(OBJECTIVE_KILL_CHAR_ON_FOOT, pTarget);
	return 0;
}

int8 CRunningScript::SetCharObjKillCharAnyMeans()
{
	CollectParameters(&m_nIp, 2);
	CPed* pPed = CPools::GetPedPool()->GetAt(ScriptParams[0]);
	script_assert(pPed);
	CPed* pTarget = CPools::GetPedPool()->GetAt(ScriptParams[1]);
	pPed->bScriptObjectiveCompleted = false;
	pPed->SetObjective(OBJECTIVE_KILL_CHAR_ANY_MEANS, pTarget);
	return 0;
}

int8 CRunningScript::SetCharObjKillPlayerAnyMeans()
{
	CollectParameters(&m_nIp, 2);
	CPed* pPed = CPools::GetPedPool()->GetAt(ScriptParams[0]);
	script_assert(pPed);
	CPed* pTarget = CWorld::Players[ScriptParams[1]].m_pPed;
	pPed->bScriptObjectiveCompleted = false;
	pPed->SetObjective(OBJECTIVE_KILL_CHAR_ANY_MEANS, pTarget);
	return 0;
}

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
