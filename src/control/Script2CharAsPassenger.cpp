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
CleanUpAfterMission(CRunningScript *script, int32 handle, uint8 type)
{
	if (script->m_bIsMissionScript)
		CTheScripts::MissionCleanUp.AddEntityToList(handle, type);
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
