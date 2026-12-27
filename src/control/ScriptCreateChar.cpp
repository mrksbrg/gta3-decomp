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
ChooseModelOfSpecialPed(void)
{
	switch (ScriptParams[1]) {
	case MI_COP:
		if (ScriptParams[0] == PEDTYPE_COP)
			ScriptParams[1] = COP_STREET;
		break;
	case MI_SWAT:
		if (ScriptParams[0] == PEDTYPE_COP)
			ScriptParams[1] = COP_SWAT;
		break;
	case MI_FBI:
		if (ScriptParams[0] == PEDTYPE_COP)
			ScriptParams[1] = COP_FBI;
		break;
	case MI_ARMY:
		if (ScriptParams[0] == PEDTYPE_COP)
			ScriptParams[1] = COP_ARMY;
		break;
	case MI_MEDIC:
		if (ScriptParams[0] == PEDTYPE_EMERGENCY)
			ScriptParams[1] = PEDTYPE_EMERGENCY;
		break;
	case MI_FIREMAN:
		if (ScriptParams[0] == PEDTYPE_FIREMAN)
			ScriptParams[1] = PEDTYPE_FIREMAN;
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
