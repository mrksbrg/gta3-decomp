#include "common.h"

#include "Script.h"
#include "ScriptCommands.h"

#include "AnimBlendAssociation.h"
#include "AudioManager.h"
#include "CarCtrl.h"
#include "CivilianPed.h"
#include "CopPed.h"
#include "EmergencyPed.h"
#include "Pad.h"
#include "Pickups.h"
#include "Population.h"
#include "Remote.h"
#include "Replay.h"
#include "Zones.h"

static void
CleanUpAfterMission(CRunningScript *script, int32 handle, uint8 type)
{
	if (script->m_bIsMissionScript)
		CTheScripts::MissionCleanUp.AddEntityToList(handle, type);
}

static void
PutOnGroundIfNoHeight(CVector &pos)
{
	if (pos.z <= MAP_Z_LOW_LIMIT)
		pos.z = CWorld::FindGroundZForCoord(pos.x, pos.y);
}

static void
StoreMissionVehicle(int handle, CVehicle *pCurrent)
{
	CTheScripts::StoreVehicleIndex = handle;
	switch (pCurrent->VehicleCreatedBy){
	case RANDOM_VEHICLE:
		pCurrent->VehicleCreatedBy = MISSION_VEHICLE;
		CCarCtrl::NumMissionCars++;
		CCarCtrl::NumRandomCars--;
		CTheScripts::StoreVehicleWasRandom = true;
		CTheScripts::MissionCleanUp.AddEntityToList(CTheScripts::StoreVehicleIndex, CLEANUP_CAR);
		break;
	case PARKED_VEHICLE:
		pCurrent->VehicleCreatedBy = MISSION_VEHICLE;
		CCarCtrl::NumMissionCars++;
		CCarCtrl::NumParkedCars--;
		CTheScripts::StoreVehicleWasRandom = true;
		CTheScripts::MissionCleanUp.AddEntityToList(CTheScripts::StoreVehicleIndex, CLEANUP_CAR);
		break;
	case MISSION_VEHICLE:
	case PERMANENT_VEHICLE:
		CTheScripts::StoreVehicleWasRandom = false;
		break;
	default:
		break;
	}
}

static void
StoreVehicle(int handle, CVehicle *pCurrent)
{
	CVehicle* pOld = CPools::GetVehiclePool()->GetAt(CTheScripts::StoreVehicleIndex);
	if (pOld){
		CCarCtrl::RemoveFromInterestingVehicleList(pOld);
		if (pOld->VehicleCreatedBy == MISSION_VEHICLE && CTheScripts::StoreVehicleWasRandom){
			pOld->VehicleCreatedBy = RANDOM_VEHICLE;
			pOld->bIsLocked = false;
			CCarCtrl::NumRandomCars++;
			CCarCtrl::NumMissionCars--;
			CTheScripts::MissionCleanUp.RemoveEntityFromList(CTheScripts::StoreVehicleIndex, CLEANUP_CAR);
		}
	}

	StoreMissionVehicle(handle, pCurrent);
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

static void
TakePlayerOutOfVehicle(CPlayerInfo* pPlayer)
{
	script_assert(pPlayer->m_pPed->m_pMyVehicle);
	if (pPlayer->m_pPed->m_pMyVehicle->bIsBus)
		pPlayer->m_pPed->bRenderPedInCar = true;
	if (pPlayer->m_pPed->m_pMyVehicle->pDriver == pPlayer->m_pPed){
		pPlayer->m_pPed->m_pMyVehicle->RemoveDriver();
		pPlayer->m_pPed->m_pMyVehicle->SetStatus(STATUS_ABANDONED);
		pPlayer->m_pPed->m_pMyVehicle->bEngineOn = false;
		pPlayer->m_pPed->m_pMyVehicle->AutoPilot.m_nCruiseSpeed = 0;
	}else{
		pPlayer->m_pPed->m_pMyVehicle->RemovePassenger(pPlayer->m_pPed);
	}
}

static void
SeatMissionDriver(CPed* pPed, CVehicle* pVehicle)
{
	pPed->CharCreatedBy = MISSION_CHAR;
	pPed->bRespondsToThreats = false;
	pPed->bAllowMedicsToReviveMe = false;
	pPed->SetPosition(pVehicle->GetPosition());
	pPed->SetOrientation(0.0f, 0.0f, 0.0f);
	pPed->SetPedState(PED_DRIVING);
	CPopulation::ms_nTotalMissionPeds++;
	script_assert(!pVehicle->pDriver);
	pVehicle->pDriver = pPed;
	pVehicle->pDriver->RegisterReference((CEntity**)&pVehicle->pDriver);
	pPed->m_pMyVehicle = pVehicle;
	pPed->m_pMyVehicle->RegisterReference((CEntity**)&pPed->m_pMyVehicle);
	pPed->bInVehicle = true;
	pVehicle->SetStatus(STATUS_PHYSICS);
	if (!pVehicle->IsBoat())
		pVehicle->AutoPilot.m_nCarMission = MISSION_CRUISE;
	pVehicle->bEngineOn = true;
	pPed->bUsesCollision = false;
}

static CObject*
CreateMissionObject(void)
{
	int mi = ScriptParams[0] >= 0 ? ScriptParams[0] : CTheScripts::UsedObjectArray[-ScriptParams[0]].index;
	CObject* pObj = new CObject(mi, false);
	pObj->ObjectCreatedBy = MISSION_OBJECT;
	CVector pos = *(CVector*)&ScriptParams[1];
	PutOnGroundIfNoHeight(pos);
	pos.z += pObj->GetDistanceFromCentreOfMassToBaseOfModel();
	pObj->SetPosition(pos);
	pObj->SetOrientation(0.0f, 0.0f, 0.0f);
	pObj->GetMatrix().UpdateRW();
	pObj->UpdateRwFrame();
	CTheScripts::ClearSpaceForMissionEntity(pos, pObj);
	CWorld::Add(pObj);
	return pObj;
}

static CPed*
CreatePedOfType(void)
{
	if (ScriptParams[1] == PEDTYPE_COP)
		return new CCopPed((eCopType)ScriptParams[2]);
	else if (ScriptParams[1] == PEDTYPE_EMERGENCY || ScriptParams[1] == PEDTYPE_FIREMAN)
		return new CEmergencyPed(ScriptParams[2]);
	else
		return new CCivilianPed((ePedType)ScriptParams[1], ScriptParams[2]);
}

int8 CRunningScript::Andor()
{
	CollectParameters(&m_nIp, 1);
	m_nAndOrState = ScriptParams[0];
	if (m_nAndOrState == ANDOR_NONE){
		m_bCondResult = false; // pointless
	}else if (m_nAndOrState >= ANDS_1 && m_nAndOrState <= ANDS_8){
		m_bCondResult = true;
		m_nAndOrState++;
	}else if (m_nAndOrState >= ORS_1 && m_nAndOrState <= ORS_8){
		m_bCondResult = false;
		m_nAndOrState++;
	}else{
		script_assert(0 && "COMMAND_ANDOR: invalid ANDOR state");
	}
	return 0;
}

int8 CRunningScript::WarpPlayerFromCarToCoord()
{
	CollectParameters(&m_nIp, 4);
	CVector pos = *(CVector*)&ScriptParams[1];
	CPlayerInfo* pPlayer = &CWorld::Players[ScriptParams[0]];
	PutOnGroundIfNoHeight(pos);
	if (pPlayer->m_pPed->bInVehicle){
		TakePlayerOutOfVehicle(pPlayer);
	}
	pPlayer->m_pPed->bInVehicle = false;
	pPlayer->m_pPed->m_pMyVehicle = nil;
	pPlayer->m_pPed->SetPedState(PED_IDLE);
	pPlayer->m_pPed->bUsesCollision = true;
	pPlayer->m_pPed->SetMoveSpeed(0.0f, 0.0f, 0.0f);
	pPlayer->m_pPed->AddWeaponModel(CWeaponInfo::GetWeaponInfo(pPlayer->m_pPed->GetWeapon()->m_eWeaponType)->m_nModelId);
	pPlayer->m_pPed->RemoveInCarAnims();
	if (pPlayer->m_pPed->m_pVehicleAnim)
		pPlayer->m_pPed->m_pVehicleAnim->blendDelta = -1000.0f;
	pPlayer->m_pPed->m_pVehicleAnim = nil;
	pPlayer->m_pPed->SetMoveState(PEDMOVE_NONE);
	CAnimManager::BlendAnimation(pPlayer->m_pPed->GetClump(), pPlayer->m_pPed->m_animGroup, ANIM_STD_IDLE, 100.0f);
	pPlayer->m_pPed->RestartNonPartialAnims();
	AudioManager.PlayerJustLeftCar();
	pos.z += pPlayer->m_pPed->GetDistanceFromCentreOfMassToBaseOfModel();
	pPlayer->m_pPed->Teleport(pos);
	CTheScripts::ClearSpaceForMissionEntity(pos, pPlayer->m_pPed);
	return 0;
}

int8 CRunningScript::StoreCarCharIsIn()
{
	CollectParameters(&m_nIp, 1);
	CPed* ped = CPools::GetPedPool()->GetAt(ScriptParams[0]);
	script_assert(ped);
	CVehicle* pCurrent = nil;
	if (ped->bInVehicle) {
		pCurrent = ped->m_pMyVehicle;
	}
	script_assert(pCurrent); // GetIndex(0) doesn't look good
	int handle = CPools::GetVehiclePool()->GetIndex(pCurrent);
	if (handle != CTheScripts::StoreVehicleIndex && m_bIsMissionScript){
		StoreVehicle(handle, pCurrent);
	}
	ScriptParams[0] = CTheScripts::StoreVehicleIndex;
	StoreParameters(&m_nIp, 1);
	return 0;
}

int8 CRunningScript::StoreCarPlayerIsIn()
{
	CollectParameters(&m_nIp, 1);
	CPed* ped = CWorld::Players[ScriptParams[0]].m_pPed;
	script_assert(ped);
	if (!ped->bInVehicle)
		return 0; // No value written to output variable
	CVehicle* pCurrent = ped->m_pMyVehicle;
	script_assert(pCurrent); // Here pCurrent shouldn't be NULL anyway
	int handle = CPools::GetVehiclePool()->GetIndex(pCurrent);
	if (handle != CTheScripts::StoreVehicleIndex && m_bIsMissionScript) {
		StoreVehicle(handle, pCurrent);
	}
	ScriptParams[0] = CTheScripts::StoreVehicleIndex;
	StoreParameters(&m_nIp, 1);
	return 0;
}

int8 CRunningScript::CreateCharInsideCar()
{
	CollectParameters(&m_nIp, 3);
	CVehicle* pVehicle = CPools::GetVehiclePool()->GetAt(ScriptParams[0]);
	script_assert(pVehicle);
	ChooseKindOfServicePed();
	CPed* pPed = CreatePedOfType();
	SeatMissionDriver(pPed, pVehicle);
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

int8 CRunningScript::MissionHasFinished()
{
	if (!m_bIsMissionScript)
		return 0;
	if (strcmp(m_abScriptName, "love3") == 0) /* A Drop in the Ocean */
		CPickups::RemoveAllFloatingPickups();
	CTheScripts::MissionCleanUp.Process();
	return 0;
}

int8 CRunningScript::IsCharInCar()
{
	CollectParameters(&m_nIp, 2);
	CPed* pPed = CPools::GetPedPool()->GetAt(ScriptParams[0]);
	CVehicle* pCheckedVehicle = CPools::GetVehiclePool()->GetAt(ScriptParams[1]);
	CVehicle* pActualVehicle = pPed->bInVehicle ? pPed->m_pMyVehicle : nil;
	UpdateCompareFlag(pActualVehicle && pActualVehicle == pCheckedVehicle);
	return 0;
}

int8 CRunningScript::IsPlayerPressingHorn()
{
	CollectParameters(&m_nIp, 1);
	UpdateCompareFlag(CWorld::Players[ScriptParams[0]].m_pPed->GetPedState() == PED_DRIVING &&
		CPad::GetPad(ScriptParams[0])->GetHorn());
	/* Is it correct that same parameter is used both as index of Players */
	/* and as ID of pad? Pratically this parameter is always 0 anyway of course. */
	return 0;
}

int8 CRunningScript::IsCharInModel()
{
	CollectParameters(&m_nIp, 2);
	CPed* pPed = CPools::GetPedPool()->GetAt(ScriptParams[0]);
	CVehicle* pActualVehicle = pPed->bInVehicle ? pPed->m_pMyVehicle : nil;
	UpdateCompareFlag(pActualVehicle && pActualVehicle->GetModelIndex() == ScriptParams[1]);
	return 0;
}

int8 CRunningScript::CreateObject()
{
	CollectParameters(&m_nIp, 4);
	CObject* pObj = CreateMissionObject();
	ScriptParams[0] = CPools::GetObjectPool()->GetIndex(pObj);
	StoreParameters(&m_nIp, 1);
	CleanUpAfterMission(this, ScriptParams[0], CLEANUP_OBJECT);
	return 0;
}

int8 CRunningScript::SetCharObjNoObj()
{
	CollectParameters(&m_nIp, 1);
	CPed* pPed = CPools::GetPedPool()->GetAt(ScriptParams[0]);
	script_assert(pPed);
	pPed->bScriptObjectiveCompleted = false;
	pPed->ClearObjective();
	return 0;
}

int8 CRunningScript::GiveRemoteControlledCarToPlayer()
{
	CollectParameters(&m_nIp, 5);
	CVector pos = *(CVector*)&ScriptParams[1];
	PutOnGroundIfNoHeight(pos);
	CRemote::GivePlayerRemoteControlledCar(pos.x, pos.y, pos.z, DEGTORAD(*(float*)&ScriptParams[4]), MI_RCBANDIT);
	return 0;
}
