#include "common.h"

#include "Script.h"
#include "ScriptCommands.h"

#include "AnimBlendAssociation.h"
#include "CarAI.h"
#include "CarCtrl.h"
#include "CivilianPed.h"
#include "Fire.h"
#include "Pools.h"
#include "Population.h"
#include "World.h"
#include "Zones.h"

static void
PutOnGroundIfNoHeight(CVector &pos)
{
	if (pos.z <= MAP_Z_LOW_LIMIT)
		pos.z = CWorld::FindGroundZForCoord(pos.x, pos.y);
}

static void
TurnIntoMissionCar(CVehicle* pVehicle)
{
	pVehicle->VehicleCreatedBy = MISSION_VEHICLE;
	++CCarCtrl::NumMissionCars;
	--CCarCtrl::NumRandomCars;
}

static bool
IsNoCivilian(ePedType pedtype)
{
	return pedtype != PEDTYPE_CIVMALE && pedtype != PEDTYPE_CIVFEMALE;
}

int8 CRunningScript::CreateRandomChar()
{
	CollectParameters(&m_nIp, 3);
	CZoneInfo zoneinfo;
	CTheZones::GetZoneInfoForTimeOfDay(&CWorld::Players[CWorld::PlayerInFocus].GetPos(), &zoneinfo);
	int mi;
	ePedType pedtype = PEDTYPE_COP;
	int attempt = 0;
	while (IsNoCivilian(pedtype) && attempt < 5) {
		mi = CPopulation::ChooseCivilianOccupation(zoneinfo.pedGroup);
		if (CModelInfo::GetModelInfo(mi)->GetRwObject())
			pedtype = ((CPedModelInfo*)(CModelInfo::GetModelInfo(mi)))->m_pedType;
		attempt++;
	}
	if (!CModelInfo::GetModelInfo(mi)->GetRwObject()) {
		mi = MI_MALE01;
		pedtype = ((CPedModelInfo*)(CModelInfo::GetModelInfo(mi)))->m_pedType;
	}
	CPed* ped = new CCivilianPed(pedtype, mi);
	ped->CharCreatedBy = MISSION_CHAR;
	ped->bRespondsToThreats = false;
	ped->bAllowMedicsToReviveMe = false;
	CVector pos = *(CVector*)&ScriptParams[0];
	if (pos.z <= MAP_Z_LOW_LIMIT)
		pos.z = CWorld::FindGroundZForCoord(pos.x, pos.y);
	pos.z += 1.0f;
	ped->SetPosition(pos);
	ped->SetOrientation(0.0f, 0.0f, 0.0f);
	CTheScripts::ClearSpaceForMissionEntity(pos, ped);
	CWorld::Add(ped);
	ped->m_nZoneLevel = CTheZones::GetLevelFromPosition(&pos);
	CPopulation::ms_nTotalMissionPeds++;
	ScriptParams[0] = CPools::GetPedPool()->GetIndex(ped);
	StoreParameters(&m_nIp, 1);
	if (m_bIsMissionScript)
		CTheScripts::MissionCleanUp.AddEntityToList(ScriptParams[0], CLEANUP_CHAR);
	return 0;
}

int8 CRunningScript::ExplodePlayerHead()
{
	CollectParameters(&m_nIp, 1);
	CPed* pPed = CWorld::Players[ScriptParams[0]].m_pPed;
	script_assert(pPed);
	if (CGame::nastyGame) {
		pPed->ApplyHeadShot(WEAPONTYPE_SNIPERRIFLE, pPed->GetNodePosition(PED_HEAD), true);
	}
	else {
		pPed->SetDie(ANIM_STD_KO_FRONT, 4.0f, 0.0f);
	}
	return 0;
}

int8 CRunningScript::ExplodeCharHead()
{
	CollectParameters(&m_nIp, 1);
	CPed* pPed = CPools::GetPedPool()->GetAt(ScriptParams[0]);
	script_assert(pPed);
	if (pPed->m_nPedState == PED_DRIVING) {
		pPed->SetDead();
		if (!pPed->IsPlayer())
			pPed->FlagToDestroyWhenNextProcessed();
	}
	else if (CGame::nastyGame && pPed->IsPedInControl()) {
		pPed->ApplyHeadShot(WEAPONTYPE_SNIPERRIFLE, pPed->GetNodePosition(PED_HEAD), true);
	}
	else {
		pPed->SetDie(ANIM_STD_KO_FRONT, 4.0f, 0.0f);
	}
	return 0;
}

int8 CRunningScript::WarpCharFromCarToCoord()
{
	CollectParameters(&m_nIp, 4);
	CPed* pPed = CPools::GetPedPool()->GetAt(ScriptParams[0]);
	script_assert(pPed);
	CVector pos = *(CVector*)&ScriptParams[1];
	PutOnGroundIfNoHeight(pos);
	if (pPed->bInVehicle){
		if (pPed->m_pMyVehicle->bIsBus)
			pPed->bRenderPedInCar = true;
		if (pPed->m_pMyVehicle->pDriver == pPed){
			pPed->m_pMyVehicle->RemoveDriver();
			pPed->m_pMyVehicle->SetStatus(STATUS_ABANDONED);
			pPed->m_pMyVehicle->bEngineOn = false;
			pPed->m_pMyVehicle->AutoPilot.m_nCruiseSpeed = 0;
		}else{
			pPed->m_pMyVehicle->RemovePassenger(pPed);
		}
		pPed->m_pMyVehicle->SetMoveSpeed(0.0f, 0.0f, -0.00001f);
		pPed->m_pMyVehicle->SetTurnSpeed(0.0f, 0.0f, 0.0f);
	}
	pPed->bInVehicle = false;
	pPed->m_pMyVehicle = nil;
	pPed->SetPedState(PED_IDLE);
	pPed->m_nLastPedState = PED_NONE;
	pPed->bUsesCollision = true;
	pPed->SetMoveSpeed(0.0f, 0.0f, 0.0f);
	pPed->AddWeaponModel(CWeaponInfo::GetWeaponInfo(pPed->m_weapons[pPed->m_currentWeapon].m_eWeaponType)->m_nModelId);
	pPed->RemoveInCarAnims();
	if (pPed->m_pVehicleAnim)
		pPed->m_pVehicleAnim->blendDelta = -1000.0f;
	pPed->m_pVehicleAnim = nil;
	pPed->RestartNonPartialAnims();
	pPed->SetMoveState(PEDMOVE_NONE);
	CAnimManager::BlendAnimation(pPed->GetClump(), pPed->m_animGroup, ANIM_STD_IDLE, 100.0f);
	pos.z += pPed->GetDistanceFromCentreOfMassToBaseOfModel();
	pPed->Teleport(pos);
	CTheScripts::ClearSpaceForMissionEntity(pos, pPed);
	return 0;
}

static void
WarpIntoCarOfScript(CPed* pPed)
{
	script_assert(pPed);
	CVehicle* pVehicle = CPools::GetVehiclePool()->GetAt(ScriptParams[1]);
	script_assert(pVehicle);
	pPed->SetObjective(OBJECTIVE_ENTER_CAR_AS_DRIVER, pVehicle);
	pPed->WarpPedIntoCar(pVehicle);
}

int8 CRunningScript::WarpPlayerIntoCar()
{
	CollectParameters(&m_nIp, 2);
	CPed* pPed = CWorld::Players[ScriptParams[0]].m_pPed;
	WarpIntoCarOfScript(pPed);
	return 0;
}

int8 CRunningScript::WarpCharIntoCar()
{
	CollectParameters(&m_nIp, 2);
	CPed* pPed = CPools::GetPedPool()->GetAt(ScriptParams[0]);
	WarpIntoCarOfScript(pPed);
	return 0;
}

static void
TakeOutOfVehicle(CPed* pPed)
{
	if (pPed->m_pMyVehicle){
		if (pPed == pPed->m_pMyVehicle->pDriver){
			pPed->m_pMyVehicle->RemoveDriver();
			pPed->m_pMyVehicle->SetStatus(STATUS_ABANDONED);
			if (pPed->m_pMyVehicle->m_nDoorLock == CARLOCK_LOCKED_INITIALLY)
				pPed->m_pMyVehicle->m_nDoorLock = CARLOCK_UNLOCKED;
			if (pPed->m_nPedType == PEDTYPE_COP && pPed->m_pMyVehicle->IsLawEnforcementVehicle())
				pPed->m_pMyVehicle->ChangeLawEnforcerState(0);
		}else{
			pPed->m_pMyVehicle->RemovePassenger(pPed);
		}
	}
}

int8 CRunningScript::RemoveCharElegantly()
{
	CollectParameters(&m_nIp, 1);
	CPed* pPed = CPools::GetPedPool()->GetAt(ScriptParams[0]);
	if (pPed && pPed->CharCreatedBy == MISSION_CHAR){
		CWorld::RemoveReferencesToDeletedObject(pPed);
		if (pPed->bInVehicle){
			TakeOutOfVehicle(pPed);
			delete pPed;
			--CPopulation::ms_nTotalMissionPeds;
		}else{
			pPed->CharCreatedBy = RANDOM_CHAR;
			pPed->bRespondsToThreats = true;
			pPed->bScriptObjectiveCompleted = false;
			pPed->ClearLeader();
			--CPopulation::ms_nTotalMissionPeds;
			pPed->bFadeOut = true;
		}
	}
	if (m_bIsMissionScript)
		CTheScripts::MissionCleanUp.RemoveEntityFromList(ScriptParams[0], CLEANUP_CHAR);
	return 0;
}

static bool
IsNotTheCarWanted(CVehicle* pVehicle)
{
	if (!pVehicle)
		return true;
	if (ScriptParams[4] != pVehicle->GetModelIndex() && ScriptParams[4] >= 0)
		return true;
	if (pVehicle->VehicleCreatedBy != RANDOM_VEHICLE)
		return true;
	return false;
}

int8 CRunningScript::GetRandomCarOfTypeInArea()
{
	CollectParameters(&m_nIp, 5);
	int handle = -1;
	uint32 i = CPools::GetVehiclePool()->GetSize();
	float infX = *(float*)&ScriptParams[0];
	float infY = *(float*)&ScriptParams[1];
	float supX = *(float*)&ScriptParams[2];
	float supY = *(float*)&ScriptParams[3];
	while (i--) {
		CVehicle* pVehicle = CPools::GetVehiclePool()->GetSlot(i);
		if (IsNotTheCarWanted(pVehicle))
			continue;
		if (!pVehicle->IsWithinArea(infX, infY, supX, supY))
			continue;
		handle = CPools::GetVehiclePool()->GetIndex(pVehicle);
		TurnIntoMissionCar(pVehicle);
		if (m_bIsMissionScript)
			CTheScripts::MissionCleanUp.AddEntityToList(handle, CLEANUP_CAR);
	}
	ScriptParams[0] = handle;
	StoreParameters(&m_nIp, 1);
	return 0;
}

int8 CRunningScript::DressChar()
{
	CollectParameters(&m_nIp, 1);
	CPed* pPed = CPools::GetPedPool()->GetAt(ScriptParams[0]);
	script_assert(pPed);
	int mi = pPed->GetModelIndex();
	pPed->m_modelIndex = -1;
	pPed->SetModelIndex(mi);
	CWorld::Add(pPed);
	return 0;
}

static CVehicle*
GetVehicleOfParam(int param)
{
	CVehicle* pVehicle = CPools::GetVehiclePool()->GetAt(ScriptParams[param]);
	script_assert(pVehicle);
	return pVehicle;
}

int8 CRunningScript::SetCarRamCar()
{
	CollectParameters(&m_nIp, 2);
	CVehicle* pVehicle = GetVehicleOfParam(0);
	CVehicle* pTarget = GetVehicleOfParam(1);
	CCarAI::TellCarToRamOtherCar(pVehicle, pTarget);
	return 0;
}

int8 CRunningScript::SetCarBlockCar()
{
	CollectParameters(&m_nIp, 2);
	CVehicle* pVehicle = GetVehicleOfParam(0);
	CVehicle* pTarget = GetVehicleOfParam(1);
	CCarAI::TellCarToBlockOtherCar(pVehicle, pTarget);
	return 0;
}

int8 CRunningScript::SetCarBigWheels()
{
	CollectParameters(&m_nIp, 2);
	CVehicle* pVehicle = CPools::GetVehiclePool()->GetAt(ScriptParams[0]);
	script_assert(pVehicle);
	script_assert(pVehicle->m_vehType == VEHICLE_TYPE_CAR);
	CAutomobile* pCar = (CAutomobile*)pVehicle;
	pCar->bBigWheels = (ScriptParams[1] != 0);
	return 0;
}

int8 CRunningScript::IsCharInPlayersGroup()
{
	CollectParameters(&m_nIp, 2);
	CPed* pPed = CPools::GetPedPool()->GetAt(ScriptParams[0]);
	CPed* pLeader = CWorld::Players[ScriptParams[1]].m_pPed;
	script_assert(pPed);
	script_assert(pLeader);
	UpdateCompareFlag(pPed->m_leader == pLeader);
	return 0;
}

int8 CRunningScript::HasCharSpottedChar()
{
	CollectParameters(&m_nIp, 2);
	CPed* pPed = CPools::GetPedPool()->GetAt(ScriptParams[0]);
	script_assert(pPed);
	CPed* pTarget = CPools::GetPedPool()->GetAt(ScriptParams[1]);
	script_assert(pTarget);
	UpdateCompareFlag(pPed->OurPedCanSeeThisOne(pTarget));
	return 0;
}

int8 CRunningScript::IsIcecreamJingleOn()
{
	CollectParameters(&m_nIp, 1);
	CVehicle* pVehicle = CPools::GetVehiclePool()->GetAt(ScriptParams[0]);
	script_assert(pVehicle);
	// Adding this check to correspond to command name.
	// All original game scripts always assume that the vehicle is actually Mr. Whoopee,
	// but maybe there are mods that use it as "is alarm activated"?
	script_assert(pVehicle->GetModelIndex() == MI_MRWHOOP);
	UpdateCompareFlag(pVehicle->m_bSirenOrAlarm);
	return 0;
}

int8 CRunningScript::StartCharFire()
{
	CollectParameters(&m_nIp, 1);
	CPed* pPed = CPools::GetPedPool()->GetAt(ScriptParams[0]);
	script_assert(pPed);
	ScriptParams[0] = gFireManager.StartScriptFire(pPed->GetPosition(), pPed, 0.8f, 1);
	StoreParameters(&m_nIp, 1);
	return 0;
}

int8 CRunningScript::StartCarFire()
{
	CollectParameters(&m_nIp, 1);
	CVehicle* pVehicle = CPools::GetVehiclePool()->GetAt(ScriptParams[0]);
	script_assert(pVehicle);
	ScriptParams[0] = gFireManager.StartScriptFire(pVehicle->GetPosition(), pVehicle, 0.8f, 1);
	StoreParameters(&m_nIp, 1);
	return 0;
}

int8 CRunningScript::SetCharObjStealAnyCar()
{
	CollectParameters(&m_nIp, 1);
	CPed* pPed = CPools::GetPedPool()->GetAt(ScriptParams[0]);
	script_assert(pPed);
	pPed->bScriptObjectiveCompleted = false;
	pPed->SetObjective(OBJECTIVE_STEAL_ANY_CAR);
	return 0;
}
