#include "common.h"

#include "Script.h"
#include "ScriptCommands.h"

#include "Pad.h"
#include "Replay.h"
#include "Zones.h"

static int
FindZoneAndSkipLabel(CRunningScript *script, char *label)
{
	int zone = CTheZones::FindZoneByLabelAndReturnIndex(label);
	if (zone != -1)
		script->m_nIp += KEY_LENGTH_IN_SCRIPT;
	return zone;
}

#ifdef GTA_PC_CONTROLS
static bool
IsSkipIntroKeyJustDown(void)
{
	return CPad::GetPad(0)->GetLeftMouseJustDown() ||
			CPad::GetPad(0)->GetEnterJustDown() ||
			CPad::GetPad(0)->GetCharJustDown(' ');
}
#endif

#ifdef GTA_PC_CONTROLS
static bool
IsIntroAskingForSkipButton(void)
{
	return CGame::playingIntro && ScriptParams[0] == 0 && ScriptParams[1] == 12;
}
#endif

int8 CRunningScript::IsButtonPressed()
{
	CollectParameters(&m_nIp, 2);
	bool value = GetPadState(ScriptParams[0], ScriptParams[1]) != 0;
#ifdef GTA_PC_CONTROLS
	if (IsIntroAskingForSkipButton()) {
		if (IsSkipIntroKeyJustDown())
			value = true;
	}
#endif
	UpdateCompareFlag(value);
	return 0;
}

int8 CRunningScript::IsPlayerInZone()
{
	CollectParameters(&m_nIp, 1);
	CPlayerInfo* pPlayer = &CWorld::Players[ScriptParams[0]];
	char label[12];
	CTheScripts::ReadTextLabelFromScript(&m_nIp, label);
	int zoneToCheck = FindZoneAndSkipLabel(this, label); /* why only if zone != -1? */
	CVector pos = pPlayer->GetPos();
	CZone* pZone = CTheZones::GetZone(zoneToCheck);
	UpdateCompareFlag(CTheZones::PointLiesWithinZone(&pos, pZone));
	return 0;
}

int8 CRunningScript::IsPlayerInCar()
{
	CollectParameters(&m_nIp, 2);
	CVehicle* pCheckedVehicle = CPools::GetVehiclePool()->GetAt(ScriptParams[1]);
	CPed* pPed = CWorld::Players[ScriptParams[0]].m_pPed;
	UpdateCompareFlag(pPed->bInVehicle && pPed->m_pMyVehicle == pCheckedVehicle);
	return 0;
}

int8 CRunningScript::LaunchMission()
{
	CollectParameters(&m_nIp, 1);
	CRunningScript* pNew = CTheScripts::StartNewScript(ScriptParams[0]);
	pNew->m_bIsMissionScript = true;
	return 0;
}

int8 CRunningScript::IsPlayerInModel()
{
	CollectParameters(&m_nIp, 2);
	CPed* pPed = CWorld::Players[ScriptParams[0]].m_pPed;
	UpdateCompareFlag(pPed->bInVehicle && pPed->m_pMyVehicle->GetModelIndex() == ScriptParams[1]);
	return 0;
}

int8 CRunningScript::IsCharInAnyCar()
{
	CollectParameters(&m_nIp, 1);
	CPed* pPed = CPools::GetPedPool()->GetAt(ScriptParams[0]);
	UpdateCompareFlag(pPed->bInVehicle);
	return 0;
}

int8 CRunningScript::IsPlayerInAnyCar()
{
	CollectParameters(&m_nIp, 1);
	CPed* pPed = CWorld::Players[ScriptParams[0]].m_pPed;
	UpdateCompareFlag(pPed->bInVehicle);
	return 0;
}

int8 CRunningScript::IsCharDead()
{
	CollectParameters(&m_nIp, 1);
	CPed* pPed = CPools::GetPedPool()->GetAt(ScriptParams[0]);
	UpdateCompareFlag(!pPed || pPed->GetPedState() == PED_DIE || pPed->GetPedState() == PED_DEAD);
	return 0;
}

int8 CRunningScript::IsCarDead()
{
	CollectParameters(&m_nIp, 1);
	CVehicle* pVehicle = CPools::GetVehiclePool()->GetAt(ScriptParams[0]);
	UpdateCompareFlag(!pVehicle || pVehicle->GetStatus() == STATUS_WRECKED || !pVehicle->IsBoat() && pVehicle->bIsInWater);
	return 0;
}
