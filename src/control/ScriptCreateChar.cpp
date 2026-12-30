#include "common.h"

#include "Script.h"
#include "ScriptCommands.h"

#include "Camera.h"
#include "CarCtrl.h"
#include "CivilianPed.h"
#include "CopPed.h"
#include "EmergencyPed.h"
#include "General.h"
#include "HandlingMgr.h"
#include "Messages.h"
#include "Population.h"
#include "Replay.h"
#include "Zones.h"

static void
PutOnGroundIfNoHeight(CVector &pos)
{
	if (pos.z <= MAP_Z_LOW_LIMIT)
		pos.z = CWorld::FindGroundZForCoord(pos.x, pos.y);
}

static void
CleanUpAfterMission(CRunningScript *script, int32 handle, uint8 type)
{
	if (script->m_bIsMissionScript)
		CTheScripts::MissionCleanUp.AddEntityToList(handle, type);
}

static void
SetKindOfPedType(int32 pedType, int32 kind)
{
	if (ScriptParams[0] == pedType)
		ScriptParams[1] = kind;
}

static void
ChooseModelOfSpecialPed(void)
{
	switch (ScriptParams[1]) {
	case MI_COP:
		SetKindOfPedType(PEDTYPE_COP, COP_STREET);
		break;
	case MI_SWAT:
		SetKindOfPedType(PEDTYPE_COP, COP_SWAT);
		break;
	case MI_FBI:
		SetKindOfPedType(PEDTYPE_COP, COP_FBI);
		break;
	case MI_ARMY:
		SetKindOfPedType(PEDTYPE_COP, COP_ARMY);
		break;
	case MI_MEDIC:
		SetKindOfPedType(PEDTYPE_EMERGENCY, PEDTYPE_EMERGENCY);
		break;
	case MI_FIREMAN:
		SetKindOfPedType(PEDTYPE_FIREMAN, PEDTYPE_FIREMAN);
		break;
	default:
		break;
	}
}

int8 CRunningScript::CreateChar()
{
	CollectParameters(&m_nIp, 5);
	ChooseModelOfSpecialPed();
	CPed* ped;
	if (ScriptParams[0] == PEDTYPE_COP)
		ped = new CCopPed((eCopType)ScriptParams[1]);
	else if (ScriptParams[0] == PEDTYPE_EMERGENCY || ScriptParams[0] == PEDTYPE_FIREMAN)
		ped = new CEmergencyPed(ScriptParams[1]);
	else
		ped = new CCivilianPed((ePedType)ScriptParams[0], ScriptParams[1]);
	ped->CharCreatedBy = MISSION_CHAR;
	ped->bRespondsToThreats = false;
	ped->bAllowMedicsToReviveMe = false;
	CVector pos = *(CVector*)&ScriptParams[2];
	PutOnGroundIfNoHeight(pos);
	pos.z += 1.0f;
	ped->SetPosition(pos);
	ped->SetOrientation(0.0f, 0.0f, 0.0f);
	CTheScripts::ClearSpaceForMissionEntity(pos, ped);
	CWorld::Add(ped);
	ped->m_nZoneLevel = CTheZones::GetLevelFromPosition(&pos);
	CPopulation::ms_nTotalMissionPeds++;
	ScriptParams[0] = CPools::GetPedPool()->GetIndex(ped);
	StoreParameters(&m_nIp, 1);
	CleanUpAfterMission(this, ScriptParams[0], CLEANUP_CHAR);
	return 0;
}
