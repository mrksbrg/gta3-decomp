#include "common.h"

#include "Script.h"
#include "ScriptCommands.h"

#include "CarCtrl.h"
#include "Cranes.h"
#include "Pickups.h"
#include "Population.h"
#include "Pools.h"
#include "WaterLevel.h"
#include "Zones.h"

static void
PutOnGroundIfNoHeight(CVector &pos)
{
	if (pos.z <= MAP_Z_LOW_LIMIT)
		pos.z = CWorld::FindGroundZForCoord(pos.x, pos.y);
}

static bool
IsPedActive(CPed *pPed)
{
	return pPed->IsPedInControl() && !pPed->bRemoveFromWorld && !pPed->bFadeOut;
}

static bool
IsPedAtOtherHeight(CPed *pPed, const CVector &pos)
{
	return pos.z - PED_FIND_Z_OFFSET > pPed->GetPosition().z ||
		pos.z + PED_FIND_Z_OFFSET < pPed->GetPosition().z;
}

static bool
IsLeaderOrFollower(CPed *pPed)
{
	return pPed->bIsLeader || pPed->m_leader;
}

static bool
IsRandomPedFree(CRunningScript *script, CPed *pPed)
{
	if (CTheScripts::LastRandomPedId == CPools::GetPedPool()->GetIndex(pPed))
		return false;
	if (pPed->CharCreatedBy != RANDOM_CHAR)
		return false;
	if (!IsPedActive(pPed))
		return false;
	if (pPed->GetModelIndex() == MI_SCUM_WOM || pPed->GetModelIndex() == MI_SCUM_MAN)
		return false;
	if (!script->ThisIsAValidRandomPed(pPed->m_nPedType))
		return false;
	if (IsLeaderOrFollower(pPed))
		return false;
	return true;
}

static int
TakePedForMission(CRunningScript *script, CPed *pPed)
{
	int ped_handle = CPools::GetPedPool()->GetIndex(pPed);
	CTheScripts::LastRandomPedId = ped_handle;
	pPed->CharCreatedBy = MISSION_CHAR;
	pPed->bRespondsToThreats = false;
	++CPopulation::ms_nTotalMissionPeds;
	if (script->m_bIsMissionScript)
		CTheScripts::MissionCleanUp.AddEntityToList(ped_handle, CLEANUP_CHAR);
	return ped_handle;
}

static void
PutPickupAboveGroundIfNoHeight(CVector &pos)
{
	if (pos.z <= MAP_Z_LOW_LIMIT)
		pos.z = CWorld::FindGroundZForCoord(pos.x, pos.y) + PICKUP_PLACEMENT_OFFSET;
}

static void
SendBoatTo(CBoat *pBoat, const CVector &pos)
{
	pBoat->AutoPilot.m_nCarMission = MISSION_GOTOCOORDS_ASTHECROWSWIMS;
	pBoat->AutoPilot.m_vecDestinationCoors = pos;
	pBoat->SetStatus(STATUS_PHYSICS);
	pBoat->bEngineOn = true;
	pBoat->AutoPilot.m_nCruiseSpeed = Max(6, pBoat->AutoPilot.m_nCruiseSpeed);
	pBoat->AutoPilot.m_nAntiReverseTimer = CTimer::GetTimeInMilliseconds();
}

static void
StopBoat(CBoat *pBoat)
{
	pBoat->AutoPilot.m_nCarMission = MISSION_NONE;
	pBoat->SetStatus(STATUS_PHYSICS);
	pBoat->bEngineOn = false;
	pBoat->AutoPilot.m_nCruiseSpeed = 0;
}

static void
SendCarToExactPlace(CVehicle *pVehicle, CVector pos)
{
	if (CCarCtrl::JoinCarWithRoadSystemGotoCoors(pVehicle, pos, false))
		pVehicle->AutoPilot.m_nCarMission = MISSION_GOTO_COORDS_STRAIGHT_ACCURATE;
	else
		pVehicle->AutoPilot.m_nCarMission = MISSION_GOTOCOORDS_ACCURATE;
	pVehicle->SetStatus(STATUS_PHYSICS);
	pVehicle->bEngineOn = true;
	pVehicle->AutoPilot.m_nCruiseSpeed = Max(6, pVehicle->AutoPilot.m_nCruiseSpeed);
	pVehicle->AutoPilot.m_nAntiReverseTimer = CTimer::GetTimeInMilliseconds();
}

static int
FindRandomPedInZone(CRunningScript *script, CZone* pZone)
{
	int ped_handle = -1;
	CVector pos = FindPlayerCoors();
	int i = CPools::GetPedPool()->GetSize();
	while (--i && ped_handle == -1) {
		CPed* pPed = CPools::GetPedPool()->GetSlot(i);
		if (!pPed)
			continue;
		if (!IsRandomPedFree(script, pPed))
			continue;
		if (!CTheZones::PointLiesWithinZone(&pPed->GetPosition(), pZone))
			continue;
		if (IsPedAtOtherHeight(pPed, pos))
			continue;
		ped_handle = TakePedForMission(script, pPed);
	}
	return ped_handle;
}

int8 CRunningScript::GetRandomCharInZone()
{
	char zone[KEY_LENGTH_IN_SCRIPT];
	strncpy(zone, (const char*)&CTheScripts::ScriptSpace[m_nIp], KEY_LENGTH_IN_SCRIPT);
	int nZone = CTheZones::FindZoneByLabelAndReturnIndex(zone);
	if (nZone != -1)
		m_nIp += KEY_LENGTH_IN_SCRIPT;
	CZone* pZone = CTheZones::GetZone(nZone);
	int ped_handle = FindRandomPedInZone(this, pZone);
	ScriptParams[0] = ped_handle;
	StoreParameters(&m_nIp, 1);
	return 0;
}

int8 CRunningScript::GetRandomCharInArea()
{
	CollectParameters(&m_nIp, 4);
	int ped_handle = -1;
	CVector pos = FindPlayerCoors();
	float x1 = *(float*)&ScriptParams[0];
	float y1 = *(float*)&ScriptParams[1];
	float x2 = *(float*)&ScriptParams[2];
	float y2 = *(float*)&ScriptParams[3];
	int i = CPools::GetPedPool()->GetSize();
	while (--i && ped_handle == -1){
		CPed* pPed = CPools::GetPedPool()->GetSlot(i);
		if (!pPed)
			continue;
		if (!IsRandomPedFree(this, pPed))
			continue;
		if (!pPed->IsWithinArea(x1, y1, x2, y2))
			continue;
		if (IsPedAtOtherHeight(pPed, pos))
			continue;
		ped_handle = TakePedForMission(this, pPed);
	}
	ScriptParams[0] = ped_handle;
	StoreParameters(&m_nIp, 1);
	return 0;
}

int8 CRunningScript::ActivateCrusherCrane()
{
	CollectParameters(&m_nIp, 10);
	float infX = *(float*)&ScriptParams[2];
	float infY = *(float*)&ScriptParams[3];
	float supX = *(float*)&ScriptParams[4];
	float supY = *(float*)&ScriptParams[5];
	if (infX > supX) {
		infX = *(float*)&ScriptParams[4];
		supX = *(float*)&ScriptParams[2];
	}
	if (infY > supY) {
		infY = *(float*)&ScriptParams[5];
		supY = *(float*)&ScriptParams[3];
	}
	CCranes::ActivateCrane(infX, supX, infY, supY,
		*(float*)&ScriptParams[6], *(float*)&ScriptParams[7], *(float*)&ScriptParams[8],
		DEGTORAD(*(float*)&ScriptParams[9]), true, false,
		*(float*)&ScriptParams[0], *(float*)&ScriptParams[1]);
	return 0;
}

int8 CRunningScript::BoatGotoCoords()
{
	CollectParameters(&m_nIp, 4);
	CVehicle* pVehicle = CPools::GetVehiclePool()->GetAt(ScriptParams[0]);
	script_assert(pVehicle);
	script_assert(pVehicle->m_vehType == VEHICLE_TYPE_BOAT);
	CBoat* pBoat = (CBoat*)pVehicle;
	CVector pos = *(CVector*)&ScriptParams[1];
	if (pos.z <= MAP_Z_LOW_LIMIT)
		CWaterLevel::GetWaterLevel(pos.x, pos.y, pos.z, &pos.z, false);
	SendBoatTo(pBoat, pos);
	return 0;
}

int8 CRunningScript::IsCarInWater()
{
	CollectParameters(&m_nIp, 1);
	CVehicle* pVehicle = CPools::GetVehiclePool()->GetAt(ScriptParams[0]);
	UpdateCompareFlag(pVehicle && pVehicle->bIsInWater);
	return 0;
}

int8 CRunningScript::CarGotoCoordinatesAccurate()
{
	CollectParameters(&m_nIp, 4);
	CVehicle* pVehicle = CPools::GetVehiclePool()->GetAt(ScriptParams[0]);
	script_assert(pVehicle);
	CVector pos = *(CVector*)&ScriptParams[1];
	PutOnGroundIfNoHeight(pos);
	pos.z += pVehicle->GetDistanceFromCentreOfMassToBaseOfModel();
	SendCarToExactPlace(pVehicle, pos);
	return 0;
}

int8 CRunningScript::SetCharObjFollowCharInFormation()
{
	CollectParameters(&m_nIp, 3);
	CPed* pPed = CPools::GetPedPool()->GetAt(ScriptParams[0]);
	script_assert(pPed);
	CPed* pTargetPed = CPools::GetPedPool()->GetAt(ScriptParams[1]);
	pPed->bScriptObjectiveCompleted = false;
	pPed->SetObjective(OBJECTIVE_FOLLOW_CHAR_IN_FORMATION, pTargetPed);
	pPed->SetFormation((eFormation)ScriptParams[2]);
	return 0;
}

int8 CRunningScript::GetClosestCarNode()
{
	CollectParameters(&m_nIp, 3);
	CVector pos = *(CVector*)&ScriptParams[0];
	PutOnGroundIfNoHeight(pos);
	CPathNode* pNode = &ThePaths.m_pathNodes[ThePaths.FindNodeClosestToCoors(pos, 0, 999999.9f)];
	*(CVector*)&ScriptParams[0] = pNode->GetPosition();
	StoreParameters(&m_nIp, 3);
	return 0;
}

int8 CRunningScript::BoatStop()
{
	CollectParameters(&m_nIp, 1);
	CVehicle* pVehicle = CPools::GetVehiclePool()->GetAt(ScriptParams[0]);
	script_assert(pVehicle);
	script_assert(pVehicle->m_vehType == VEHICLE_TYPE_BOAT);
	CBoat* pBoat = (CBoat*)pVehicle;
	StopBoat(pBoat);
	return 0;
}

int8 CRunningScript::SetBoatCruiseSpeed()
{
	CollectParameters(&m_nIp, 2);
	CVehicle* pVehicle = CPools::GetVehiclePool()->GetAt(ScriptParams[0]);
	script_assert(pVehicle);
	script_assert(pVehicle->m_vehType == VEHICLE_TYPE_BOAT);
	CBoat* pBoat = (CBoat*)pVehicle;
	pBoat->AutoPilot.m_nCruiseSpeed = *(float*)&ScriptParams[1];
	return 0;
}

int8 CRunningScript::CreateMoneyPickup()
{
	CollectParameters(&m_nIp, 4);
	CVector pos = *(CVector*)&ScriptParams[0];
	PutPickupAboveGroundIfNoHeight(pos);
	CPickups::GetActualPickupIndex(CollectNextParameterWithoutIncreasingPC(m_nIp));
	ScriptParams[0] = CPickups::GenerateNewOne(pos, MI_MONEY, PICKUP_MONEY, ScriptParams[3]);
	StoreParameters(&m_nIp, 1);
	return 0;
}

int8 CRunningScript::IsCharInCharsGroup()
{
	CollectParameters(&m_nIp, 2);
	CPed* pPed = CPools::GetPedPool()->GetAt(ScriptParams[0]);
	CPed* pLeader = CPools::GetPedPool()->GetAt(ScriptParams[1]);
	script_assert(pPed);
	script_assert(pLeader);
	UpdateCompareFlag(pPed->m_leader == pLeader);
	return 0;
}
