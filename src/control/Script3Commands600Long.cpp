#include "common.h"

#include "Script.h"
#include "ScriptCommands.h"

#include "Cranes.h"
#include "Darkel.h"
#include "Garages.h"
#include "ParticleObject.h"
#include "Pools.h"
#include "Radar.h"

static void
SwapBoundsIfReversed(float &inf, float &sup, int32 infParam, int32 supParam)
{
	if (inf > sup) {
		inf = *(float*)&ScriptParams[infParam];
		sup = *(float*)&ScriptParams[supParam];
	}
}

static void
PutOnGroundIfNoHeight(CVector &pos)
{
	if (pos.z <= MAP_Z_LOW_LIMIT)
		pos.z = CWorld::FindGroundZForCoord(pos.x, pos.y);
}

static void
ReturnSpriteBlip(int id, int32 sprite)
{
	CRadar::SetBlipSprite(id, sprite);
	ScriptParams[0] = id;
}

int8 CRunningScript::CreateObjectNoOffset()
{
	CollectParameters(&m_nIp, 4);
	int mi = ScriptParams[0] >= 0 ? ScriptParams[0] : CTheScripts::UsedObjectArray[-ScriptParams[0]].index;
	CObject* pObj = new CObject(mi, false);
	pObj->ObjectCreatedBy = MISSION_OBJECT;
	CVector pos = *(CVector*)&ScriptParams[1];
	PutOnGroundIfNoHeight(pos);
	pObj->SetPosition(pos);
	pObj->SetOrientation(0.0f, 0.0f, 0.0f);
	pObj->GetMatrix().UpdateRW();
	pObj->UpdateRwFrame();
	CTheScripts::ClearSpaceForMissionEntity(pos, pObj);
	CWorld::Add(pObj);
	ScriptParams[0] = CPools::GetObjectPool()->GetIndex(pObj);
	StoreParameters(&m_nIp, 1);
	if (m_bIsMissionScript)
		CTheScripts::MissionCleanUp.AddEntityToList(ScriptParams[0], CLEANUP_OBJECT);
	return 0;
}

int8 CRunningScript::SetCharObjGotoAreaAnyMeans()
{
	CollectParameters(&m_nIp, 5);
	CPed* pPed = CPools::GetPedPool()->GetAt(ScriptParams[0]);
	script_assert(pPed);
	float infX = *(float*)&ScriptParams[1];
	float infY = *(float*)&ScriptParams[2];
	float supX = *(float*)&ScriptParams[3];
	float supY = *(float*)&ScriptParams[4];
	SwapBoundsIfReversed(infX, supX, 3, 1);
	SwapBoundsIfReversed(infY, supY, 4, 2);
	CVector pos;
	pos.x = (infX + supX) / 2;
	pos.y = (infY + supY) / 2;
	pos.z = CWorld::FindGroundZForCoord(pos.x, pos.y);
	float radius = Max(pos.x - infX, pos.y - infY);
	pPed->bScriptObjectiveCompleted = false;
	pPed->SetObjective(OBJECTIVE_GOTO_AREA_ANY_MEANS, pos, radius);
	return 0;
}

int8 CRunningScript::SwitchTaxiTimer()
{
	CollectParameters(&m_nIp, 1);
	if (ScriptParams[0] != 0){
		CWorld::Players[CWorld::PlayerInFocus].m_nUnusedTaxiTimer = CTimer::GetTimeInMilliseconds();
		CWorld::Players[CWorld::PlayerInFocus].m_bUnusedTaxiThing = true;
	}else{
		CWorld::Players[CWorld::PlayerInFocus].m_bUnusedTaxiThing = false;
	}
	return 0;
}

int8 CRunningScript::MessageWait()
{
	CollectParameters(&m_nIp, 2);
	m_nWakeTime = CTimer::GetTimeInMilliseconds() + ScriptParams[0];
	if (ScriptParams[1] != 0)
		m_bSkipWakeTime = true;
	return 1;
}

int8 CRunningScript::AddSpriteBlipForCar()
{
	CollectParameters(&m_nIp, 2);
	CVehicle* pVehicle = CPools::GetVehiclePool()->GetAt(ScriptParams[0]);
	script_assert(pVehicle);
	CRadar::GetActualBlipArrayIndex(CollectNextParameterWithoutIncreasingPC(m_nIp));
	int id = CRadar::SetEntityBlip(BLIP_CAR, ScriptParams[0], 0, BLIP_DISPLAY_BOTH);
	ReturnSpriteBlip(id, ScriptParams[1]);
	StoreParameters(&m_nIp, 1);
	return 0;
}

int8 CRunningScript::AddSpriteBlipForChar()
{
	CollectParameters(&m_nIp, 2);
	CPed* pPed = CPools::GetPedPool()->GetAt(ScriptParams[0]);
	script_assert(pPed);
	CRadar::GetActualBlipArrayIndex(CollectNextParameterWithoutIncreasingPC(m_nIp));
	int id = CRadar::SetEntityBlip(BLIP_CHAR, ScriptParams[0], 1, BLIP_DISPLAY_BOTH);
	ReturnSpriteBlip(id, ScriptParams[1]);
	StoreParameters(&m_nIp, 1);
	return 0;
}

int8 CRunningScript::AddSpriteBlipForObject()
{
	CollectParameters(&m_nIp, 2);
	CObject* pObject = CPools::GetObjectPool()->GetAt(ScriptParams[0]);
	script_assert(pObject);
	CRadar::GetActualBlipArrayIndex(CollectNextParameterWithoutIncreasingPC(m_nIp));
	int id = CRadar::SetEntityBlip(BLIP_OBJECT, ScriptParams[0], 6, BLIP_DISPLAY_BOTH);
	ReturnSpriteBlip(id, ScriptParams[1]);
	StoreParameters(&m_nIp, 1);
	return 0;
}

int8 CRunningScript::SetCanResprayCar()
{
	CollectParameters(&m_nIp, 2);
	CVehicle* pVehicle = CPools::GetVehiclePool()->GetAt(ScriptParams[0]);
	script_assert(pVehicle);
	script_assert(pVehicle->m_vehType == VEHICLE_TYPE_CAR);
	((CAutomobile*)pVehicle)->bFixedColour = (ScriptParams[1] == 0);
	return 0;
}

int8 CRunningScript::SetPlayerHeedThreats()
{
	CollectParameters(&m_nIp, 2);
	CPed* pPed = CWorld::Players[ScriptParams[0]].m_pPed;
	script_assert(pPed);
	pPed->bRespondsToThreats = (ScriptParams[1] != 0);
	return 0;
}

int8 CRunningScript::AddParticleEffect()
{
	CollectParameters(&m_nIp, 5);
	CVector pos = *(CVector*)&ScriptParams[1];
	PutOnGroundIfNoHeight(pos);
	CParticleObject::AddObject(ScriptParams[0], pos, ScriptParams[4] != 0);
	return 0;
}

int8 CRunningScript::SetCharOnlyDamagedByPlayer()
{
	CollectParameters(&m_nIp, 2);
	CPed* pPed = CPools::GetPedPool()->GetAt(ScriptParams[0]);
	script_assert(pPed);
	pPed->bOnlyDamagedByPlayer = (ScriptParams[1] != 0);
	return 0;
}

int8 CRunningScript::SetCarOnlyDamagedByPlayer()
{
	CollectParameters(&m_nIp, 2);
	CVehicle* pVehicle = CPools::GetVehiclePool()->GetAt(ScriptParams[0]);
	script_assert(pVehicle);
	pVehicle->bOnlyDamagedByPlayer = (ScriptParams[1] != 0);
	return 0;
}

int8 CRunningScript::GetNumOfModelsKilledByPlayer()
{
	CollectParameters(&m_nIp, 1);
	ScriptParams[0] = CDarkel::QueryModelsKilledByPlayer(ScriptParams[0]);
	StoreParameters(&m_nIp, 1);
	return 0;
}

int8 CRunningScript::IsCharStopped()
{
	CollectParameters(&m_nIp, 1);
	CPed* pPed = CPools::GetPedPool()->GetAt(ScriptParams[0]);
	UpdateCompareFlag(CTheScripts::IsPedStopped(pPed));
	return 0;
}

int8 CRunningScript::GetNumberOfCarsCollectedByGarage()
{
	CollectParameters(&m_nIp, 1);
	ScriptParams[0] = CGarages::QueryCarsCollected(ScriptParams[0]);
	StoreParameters(&m_nIp, 1);
	return 0;
}
