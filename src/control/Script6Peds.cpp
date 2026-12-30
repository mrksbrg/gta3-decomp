#include "common.h"

#include "Script.h"
#include "ScriptCommands.h"

#include "Bike.h"
#include "CarCtrl.h"
#include "Cranes.h"
#include "Credits.h"
#include "CutsceneMgr.h"
#include "DMAudio.h"
#include "FileMgr.h"
#include "Fire.h"
#include "Frontend.h"
#include "Garages.h"
#include "General.h"
#ifdef MISSION_REPLAY
#include "GenericGameStorage.h"
#endif
#include "Messages.h"
#include "Pad.h"
#include "Particle.h"
#include "Phones.h"
#include "Population.h"
#include "Pools.h"
#include "Record.h"
#include "Remote.h"
#include "Restart.h"
#include "SpecialFX.h"
#include "Stats.h"
#include "Streaming.h"
#include "Weather.h"
#include "Zones.h"
#include "main.h"
#include "Script6Cars.h"
#include "Script6Peds.h"

static void
CleanUpAfterMission(CRunningScript *script, int32 handle, uint8 type)
{
	if (script->m_bIsMissionScript)
		CTheScripts::MissionCleanUp.AddEntityToList(handle, type);
}

static void
SayScriptSound(CPed *pPed, int32 sound)
{
	switch (sound) {
	case SCRIPT_SOUND_CHUNKY_RUN_SHOUT:
		pPed->Say(SOUND_PED_FLEE_RUN);
		break;
	case SCRIPT_SOUND_SECURITY_GUARD_AWAY_SHOUT:
		pPed->Say(SOUND_PED_FLEE_RUN);
		break;
	case SCRIPT_SOUND_SWAT_PED_SHOUT:
		pPed->Say(SOUND_PED_PURSUIT_SWAT);
		break;
	case SCRIPT_SOUND_AMMUNATION_CHAT_1:
		pPed->Say(SOUND_AMMUNATION_WELCOME_1);
		break;
	case SCRIPT_SOUND_AMMUNATION_CHAT_2:
		pPed->Say(SOUND_AMMUNATION_WELCOME_2);
		break;
	case SCRIPT_SOUND_AMMUNATION_CHAT_3:
		pPed->Say(SOUND_AMMUNATION_WELCOME_3);
		break;
	default:
		break;
	}
}

int8
IsCharInControl(CRunningScript *script, int32)
{
	script->CollectParameters(&script->m_nIp, 1);
	CPed* pPed = CPools::GetPedPool()->GetAt(ScriptParams[0]);
	script->UpdateCompareFlag(pPed->IsPedInControl());
	return 0;
}

int8
CanPlayerStartMission(CRunningScript *script, int32)
{
	script->CollectParameters(&script->m_nIp, 1);
	CPlayerPed* pPlayerPed = CWorld::Players[ScriptParams[0]].m_pPed;
	script_assert(pPlayerPed);
	script->UpdateCompareFlag(pPlayerPed->IsPedInControl() || pPlayerPed->m_nPedState == PED_DRIVING);
	return 0;
}

int8
MakePlayerSafeForCutscene(CRunningScript *script, int32)
{
	script->CollectParameters(&script->m_nIp, 1);
#ifdef MISSION_REPLAY
	AllowMissionReplay = MISSION_RETRY_STAGE_NORMAL;
	SaveGameForPause(SAVE_TYPE_QUICKSAVE_FOR_MISSION_REPLAY);
#endif
	CPlayerInfo* pPlayerInfo = &CWorld::Players[ScriptParams[0]];
	CPad::GetPad(ScriptParams[0])->SetDisablePlayerControls(PLAYERCONTROL_CUTSCENE);
	pPlayerInfo->MakePlayerSafe(true);
	CCutsceneMgr::StartCutsceneProcessing();
	return 0;
}

int8
SetThreatForPedType(CRunningScript *script, int32)
{
	script->CollectParameters(&script->m_nIp, 2);
	CPedType::AddThreat(ScriptParams[0], ScriptParams[1]);
	return 0;
}

int8
ClearThreatForPedType(CRunningScript *script, int32)
{
	script->CollectParameters(&script->m_nIp, 2);
	CPedType::RemoveThreat(ScriptParams[0], ScriptParams[1]);
	return 0;
}

int8
SetGangPedModelPreference(CRunningScript *script, int32)
{
	script->CollectParameters(&script->m_nIp, 2);
	CGangs::SetGangPedModelOverride(ScriptParams[0], ScriptParams[1]);
	return 0;
}

int8
SetCharSay(CRunningScript *script, int32)
{
	script->CollectParameters(&script->m_nIp, 2);
	CPed* pPed = CPools::GetPedPool()->GetAt(ScriptParams[0]);
	SayScriptSound(pPed, ScriptParams[1]);
	return 0;
}

int8
SetCharAvoidLevelTransitions(CRunningScript *script, int32)
{
	script->CollectParameters(&script->m_nIp, 2);
	CPed* pPed = CPools::GetPedPool()->GetAt(ScriptParams[1]);
	script_assert(pPed);
	// not implemented
	return 0;
}

int8
IsThreatForPedType(CRunningScript *script, int32)
{
	script->CollectParameters(&script->m_nIp, 2);
	script->UpdateCompareFlag(CPedType::IsThreat(ScriptParams[0], ScriptParams[1]));
	return 0;
}

int8
SetCharIsChrisCriminal(CRunningScript *script, int32)
{
	script->CollectParameters(&script->m_nIp, 2);
	CPed* pPed = CPools::GetPedPool()->GetAt(ScriptParams[0]);
	script_assert(pPed);
	pPed->bChrisCriminal = !!ScriptParams[1];
	return 0;
}

int8
IsPlayerSittingInAnyCar(CRunningScript *script, int32)
{
	script->CollectParameters(&script->m_nIp, 1);
	CPlayerPed* pPed = CWorld::Players[ScriptParams[0]].m_pPed;
	script_assert(pPed);
	script->UpdateCompareFlag(pPed->GetPedState() == PED_DRIVING);
	return 0;
}

int8
SetCharSuffersCriticalHits(CRunningScript *script, int32)
{
	script->CollectParameters(&script->m_nIp, 2);
	CPed* pPed = CPools::GetPedPool()->GetAt(ScriptParams[0]);
	script_assert(pPed);
	pPed->bNoCriticalHits = (ScriptParams[0] == 0);
	return 0;
}

int8
IsPlayerLiftingAPhone(CRunningScript *script, int32)
{
	script->CollectParameters(&script->m_nIp, 1);
	CPlayerPed* pPed = CWorld::Players[ScriptParams[0]].m_pPed;
	script_assert(pPed);
	script->UpdateCompareFlag(pPed->GetPedState() == PED_MAKE_CALL);
	return 0;
}

int8
IsCharSittingInAnyCar(CRunningScript *script, int32)
{
	script->CollectParameters(&script->m_nIp, 1);
	CPed* pPed = CPools::GetPedPool()->GetAt(ScriptParams[0]);
	script_assert(pPed);
	script->UpdateCompareFlag(pPed->GetPedState() == PED_DRIVING);
	return 0;
}

#if GTA_VERSION > GTA3_PS2_160
static bool
IsPedLeavingOrInGroup(CPed *pPed)
{
	return pPed->bRemoveFromWorld || pPed->bFadeOut || pPed->bIsLeader || pPed->m_leader;
}

static bool
IsPedAtOtherHeight(CPed *pPed, const CVector &pos)
{
	return pos.z - PED_FIND_Z_OFFSET > pPed->GetPosition().z ||
		pos.z + PED_FIND_Z_OFFSET < pPed->GetPosition().z;
}

static int
FindZoneAndSkipLabel(CRunningScript *script, char *label)
{
	int zone = CTheZones::FindZoneByLabelAndReturnIndex(label);
	if (zone != -1)
		script->m_nIp += KEY_LENGTH_IN_SCRIPT;
	return zone;
}

int8
IsPlayerTargettingAnyChar(CRunningScript *script, int32)
{
	script->CollectParameters(&script->m_nIp, 1);
	CPlayerPed* pPed = CWorld::Players[ScriptParams[0]].m_pPed;
	script_assert(pPed);
	CEntity* pTarget = pPed->m_pPointGunAt;
	script->UpdateCompareFlag(pTarget && pTarget->IsPed());
	return 0;
}

int8
IsPlayerTargettingChar(CRunningScript *script, int32)
{
	script->CollectParameters(&script->m_nIp, 2);
	CPlayerPed* pPed = CWorld::Players[ScriptParams[0]].m_pPed;
	script_assert(pPed);
	CPed* pTestedPed = CPools::GetPedPool()->GetAt(ScriptParams[1]);
	script_assert(pTestedPed);
	CEntity* pTarget = pPed->m_pPointGunAt;
	script->UpdateCompareFlag(pTarget && pTarget->IsPed() && pTarget == pTestedPed);
	return 0;
}

int8
IsPlayerTargettingObject(CRunningScript *script, int32)
{
	script->CollectParameters(&script->m_nIp, 2);
	CPlayerPed* pPed = CWorld::Players[ScriptParams[0]].m_pPed;
	script_assert(pPed);
	CObject* pTestedObject = CPools::GetObjectPool()->GetAt(ScriptParams[1]);
	script_assert(pTestedObject);
	CEntity* pTarget = pPed->m_pPointGunAt;
	script->UpdateCompareFlag(pTarget && pTarget->IsObject() && pTarget == pTestedObject);
	return 0;
}

int8
AttachCharToCar(CRunningScript *script, int32)
{
	// empty implementation
	return 0;
}

int8
DetachCharFromCar(CRunningScript *script, int32)
{
	// empty implementation
	return 0;
}

int8
ClearCharLastWeaponDamage(CRunningScript *script, int32)
{
	script->CollectParameters(&script->m_nIp, 1);
	CPed* pPed = CPools::GetPedPool()->GetAt(ScriptParams[0]);
	script_assert(pPed);
	pPed->m_lastWepDam = -1;
	return 0;
}

static bool
IsRandomCopFree(CPed *pPed)
{
	if (!pPed)
		return false;
	if (CTheScripts::LastRandomPedId == CPools::GetPedPool()->GetIndex(pPed))
		return false;
	if (pPed->m_nPedType != PEDTYPE_COP)
		return false;
	if (pPed->CharCreatedBy != RANDOM_CHAR)
		return false;
	if (!pPed->IsPedInControl() && pPed->GetPedState() != PED_DRIVING)
		return false;
	if (IsPedLeavingOrInGroup(pPed))
		return false;
	return true;
}

struct CAreaOfRandomCop
{
	float x1;
	float y1;
	float x2;
	float y2;
	CVector pos;
};

static void
TakeCopIfFreeInArea(CRunningScript *script, CPed *pPed, const CAreaOfRandomCop &area, int &ped_handle)
{
	if (!IsRandomCopFree(pPed))
		return;
	if (!pPed->IsWithinArea(area.x1, area.y1, area.x2, area.y2))
		return;
	if (IsPedAtOtherHeight(pPed, area.pos))
		return;
	ped_handle = CPools::GetPedPool()->GetIndex(pPed);
	CTheScripts::LastRandomPedId = ped_handle;
	pPed->CharCreatedBy = MISSION_CHAR;
	pPed->bRespondsToThreats = false;
	++CPopulation::ms_nTotalMissionPeds;
	CleanUpAfterMission(script, ped_handle, CLEANUP_CHAR);
}

int8
GetRandomCopInArea(CRunningScript *script, int32)
{
	script->CollectParameters(&script->m_nIp, 4);
	int ped_handle = -1;
	CVector pos = FindPlayerCoors();
	float x1 = *(float*)&ScriptParams[0];
	float y1 = *(float*)&ScriptParams[1];
	float x2 = *(float*)&ScriptParams[2];
	float y2 = *(float*)&ScriptParams[3];
	int i = CPools::GetPedPool()->GetSize();
	while (--i && ped_handle == -1) {
		CPed* pPed = CPools::GetPedPool()->GetSlot(i);
		TakeCopIfFreeInArea(script, pPed, { x1, y1, x2, y2, pos }, ped_handle);
	}
	ScriptParams[0] = ped_handle;
	script->StoreParameters(&script->m_nIp, 1);
	return 0;
}

static bool
IsPedInZone(CPed *pPed, CZone *pZone)
{
	return CTheZones::PointLiesWithinZone(&pPed->GetPosition(), pZone);
}

static bool
IsPedInZoneAndNear(CPed *pPed, CZone *pZone, const CVector &pos)
{
	return IsPedInZone(pPed, pZone) && !IsPedAtOtherHeight(pPed, pos);
}

int8
GetRandomCopInZone(CRunningScript *script, int32)
{
	char zone[KEY_LENGTH_IN_SCRIPT];
	strncpy(zone, (const char*)&CTheScripts::ScriptSpace[script->m_nIp], KEY_LENGTH_IN_SCRIPT);
	int nZone = FindZoneAndSkipLabel(script, zone);
	CZone* pZone = CTheZones::GetZone(nZone);
	int ped_handle = -1;
	CVector pos = FindPlayerCoors();
	int i = CPools::GetPedPool()->GetSize();
	while (--i && ped_handle == -1) {
		CPed* pPed = CPools::GetPedPool()->GetSlot(i);
		if (!IsRandomCopFree(pPed))
			continue;
		if (!IsPedInZoneAndNear(pPed, pZone, pos))
			continue;
		ped_handle = CPools::GetPedPool()->GetIndex(pPed);
		CTheScripts::LastRandomPedId = ped_handle;
		pPed->CharCreatedBy = MISSION_CHAR;
		pPed->bRespondsToThreats = false;
		++CPopulation::ms_nTotalMissionPeds;
		CleanUpAfterMission(script, ped_handle, CLEANUP_CHAR);
	}
	ScriptParams[0] = ped_handle;
	script->StoreParameters(&script->m_nIp, 1);
	return 0;
}

int8
SetCharObjFleeCar(CRunningScript *script, int32)
{
	script->CollectParameters(&script->m_nIp, 2);
	CPed* pPed = CPools::GetPedPool()->GetAt(ScriptParams[0]);
	script_assert(pPed);
	CVehicle* pVehicle = CPools::GetVehiclePool()->GetAt(ScriptParams[1]);
	script_assert(pVehicle);
	pPed->bScriptObjectiveCompleted = false;
	pPed->SetObjective(OBJECTIVE_FLEE_CAR, pVehicle);
	return 0;
}

int8
GetNumberOfFollowers(CRunningScript *script, int32)
{
	script->CollectParameters(&script->m_nIp, 1);
	CPed* pLeader = CPools::GetPedPool()->GetAt(ScriptParams[0]);
	script_assert(pLeader);
	int total = 0;
	int i = CPools::GetPedPool()->GetSize();
	while (--i) {
		CPed* pPed = CPools::GetPedPool()->GetSlot(i);
		if (!pPed)
			continue;
		if (pPed->m_leader == pLeader)
			total++;
	}
	ScriptParams[0] = total;
	script->StoreParameters(&script->m_nIp, 1);
	return 0;
}

int8
GetCurrentPlayerWeapon(CRunningScript *script, int32)
{
	script->CollectParameters(&script->m_nIp, 1);
	CPed* pPed = CWorld::Players[ScriptParams[0]].m_pPed;
	script_assert(pPed);
	ScriptParams[0] = pPed->m_weapons[pPed->m_currentWeapon].m_eWeaponType;
	script->StoreParameters(&script->m_nIp, 1);
	return 0;
}

int8
GetCurrentCharWeapon(CRunningScript *script, int32)
{
	script->CollectParameters(&script->m_nIp, 1);
	CPed* pPed = CPools::GetPedPool()->GetAt(ScriptParams[0]);
	script_assert(pPed);
	ScriptParams[0] = pPed->m_weapons[pPed->m_currentWeapon].m_eWeaponType;
	script->StoreParameters(&script->m_nIp, 1);
	return 0;
}

int8
LocateCharAnyMeansObject2d(CRunningScript *script, int32 command)
{
	script->LocateCharObjectCommand(command, &script->m_nIp);
	return 0;
}

int8
IsCharOnAnyBike(CRunningScript *script, int32)
{
	script->CollectParameters(&script->m_nIp, 1);
	CPed* pPed = CPools::GetPedPool()->GetAt(ScriptParams[0]);
	script_assert(pPed);
	script->UpdateCompareFlag(pPed->bInVehicle&& pPed->m_pMyVehicle->m_vehType == VEHICLE_TYPE_BIKE);
	return 0;
}

int8
IsPlayerOnAnyBike(CRunningScript *script, int32)
{
	script->CollectParameters(&script->m_nIp, 1);
	CPed* pPed = CWorld::Players[ScriptParams[0]].m_pPed;
	script_assert(pPed);
	script->UpdateCompareFlag(pPed->bInVehicle && pPed->m_pMyVehicle->m_vehType == VEHICLE_TYPE_BIKE);
	return 0;
}

int8
IsCharLyingDown(CRunningScript *script, int32)
{
	script->CollectParameters(&script->m_nIp, 1);
	CPed* pPed = CPools::GetPedPool()->GetAt(ScriptParams[0]);
	script_assert(pPed);
	script->UpdateCompareFlag(pPed->bFallenDown);
	return 0;
}

static bool
CanSeeDeadPedOfType(CPed *pPed, CPed *pTestPed, int pedtype)
{
	return pTestPed->m_fHealth <= 0.0f && pTestPed->m_nPedType == pedtype && pPed->OurPedCanSeeThisOne(pTestPed);
}

int8
CanCharSeeDeadChar(CRunningScript *script, int32)
{
	script->CollectParameters(&script->m_nIp, 2);
	CPed* pPed = CPools::GetPedPool()->GetAt(ScriptParams[0]);
	script_assert(pPed);
	int pedtype = ScriptParams[1];
	bool can = false;
	for (int i = 0; i < pPed->m_numNearPeds; i++) {
		CPed* pTestPed = pPed->m_nearPeds[i];
		if (CanSeeDeadPedOfType(pPed, pTestPed, pedtype))
			can = true;
	}
	script->UpdateCompareFlag(can);
	return 0;
}

#endif
