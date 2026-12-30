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

static void
CleanUpAfterMission(CRunningScript *script, int32 handle, uint8 type)
{
	if (script->m_bIsMissionScript)
		CTheScripts::MissionCleanUp.AddEntityToList(handle, type);
}

int8
HasMilitaryCraneCollectedAllCars(CRunningScript *script, int32)
{
	script->UpdateCompareFlag(CCranes::HaveAllCarsBeenCollectedByMilitaryCrane());
	return 0;
}

int8
SetUpsidedownCarNotDamaged(CRunningScript *script, int32)
{
	script->CollectParameters(&script->m_nIp, 2);
	CVehicle* pVehicle = CPools::GetVehiclePool()->GetAt(ScriptParams[0]);
	script_assert(pVehicle);
	script_assert(pVehicle->m_vehType == VEHICLE_TYPE_CAR);
	CAutomobile* pCar = (CAutomobile*)pVehicle;
	pCar->bNotDamagedUpsideDown = (ScriptParams[1] != 0);
	return 0;
}

int8
GetCarColours(CRunningScript *script, int32)
{
	script->CollectParameters(&script->m_nIp, 1);
	CVehicle* pVehicle = CPools::GetVehiclePool()->GetAt(ScriptParams[0]);
	script_assert(pVehicle);
	ScriptParams[0] = pVehicle->m_currentColour1;
	ScriptParams[1] = pVehicle->m_currentColour2;
	script->StoreParameters(&script->m_nIp, 2);
	return 0;
}

int8
BlowUpRcBuggy(CRunningScript *script, int32)
{
	CWorld::Players[CWorld::PlayerInFocus].BlowUpRCBuggy();
	return 0;
}

int8
SwitchVehicleWeapons(CRunningScript *script, int32)
{
	script->CollectParameters(&script->m_nIp, 2);
	CVehicle* pVehicle = CPools::GetVehiclePool()->GetAt(ScriptParams[0]);
	script_assert(pVehicle);
	pVehicle->bGunSwitchedOff = !ScriptParams[1];
	return 0;
}

int8
IsCarDoorClosed(CRunningScript *script, int32)
{
	script->CollectParameters(&script->m_nIp, 2);
	CVehicle* pVehicle = CPools::GetVehiclePool()->GetAt(ScriptParams[0]);
	script_assert(pVehicle);
	script->UpdateCompareFlag(!pVehicle->IsDoorMissing((eDoors)ScriptParams[1]) && pVehicle->IsDoorClosed((eDoors)ScriptParams[1]));
	return 0;
}

int8
DoesGarageContainCar(CRunningScript *script, int32)
{
	script->CollectParameters(&script->m_nIp, 2);
	CVehicle* pVehicle = CPools::GetVehiclePool()->GetAt(ScriptParams[1]);
	script_assert(pVehicle);
	script->UpdateCompareFlag(CGarages::IsThisCarWithinGarageArea(ScriptParams[0], pVehicle));
	return 0;
}

int8
SetCarAvoidLevelTransitions(CRunningScript *script, int32)
{
	script->CollectParameters(&script->m_nIp, 2);
	CVehicle* pVehicle = CPools::GetVehiclePool()->GetAt(ScriptParams[0]);
	script_assert(pVehicle);
	pVehicle->AutoPilot.m_bStayInCurrentLevel = !!ScriptParams[1];
	return 0;
}

int8
IsCarPassengerSeatFree(CRunningScript *script, int32)
{
	script->CollectParameters(&script->m_nIp, 2);
	CVehicle* pVehicle = CPools::GetVehiclePool()->GetAt(ScriptParams[0]);
	script_assert(pVehicle);
	script->UpdateCompareFlag(ScriptParams[1] < pVehicle->m_nNumMaxPassengers && pVehicle->pPassengers[ScriptParams[1]] == nil);
	return 0;
}

int8
GetChaseCar(CRunningScript *script, int32)
{
	script->CollectParameters(&script->m_nIp, 1);
	CVehicle* pVehicle = CRecordDataForChase::TurnChaseCarIntoScriptCar(ScriptParams[0]);
	ScriptParams[0] = CPools::GetVehiclePool()->GetIndex(pVehicle);
	script->StoreParameters(&script->m_nIp, 1);
	CleanUpAfterMission(script, ScriptParams[0], CLEANUP_CAR);
	return 0;
}

int8
GetCarModel(CRunningScript *script, int32)
{
	script->CollectParameters(&script->m_nIp, 1);
	CVehicle* pVehicle = CPools::GetVehiclePool()->GetAt(ScriptParams[0]);
	script_assert(pVehicle);
	ScriptParams[0] = pVehicle->GetModelIndex();
	script->StoreParameters(&script->m_nIp, 1);
	return 0;
}

#if GTA_VERSION > GTA3_PS2_160
static void
PutOnGroundIfNoHeight(CVector &pos)
{
	if (pos.z <= MAP_Z_LOW_LIMIT)
		pos.z = CWorld::FindGroundZForCoord(pos.x, pos.y);
}

#endif

int8
SetCarIgnoreLevelTransitions(CRunningScript *script, int32)
{
	script->CollectParameters(&script->m_nIp, 2);
	CVehicle* pVehicle = CPools::GetVehiclePool()->GetAt(ScriptParams[0]);
	script_assert(pVehicle);
	if (ScriptParams[1])
		pVehicle->m_nZoneLevel = LEVEL_IGNORE;
	else
		pVehicle->m_nZoneLevel = CTheZones::GetLevelFromPosition(&pVehicle->GetPosition());
	return 0;
}

int8
MakeCraigsCarABitStronger(CRunningScript *script, int32)
{
	script->CollectParameters(&script->m_nIp, 2);
	CVehicle* pVehicle = CPools::GetVehiclePool()->GetAt(ScriptParams[0]);
	script_assert(pVehicle);
	script_assert(pVehicle->m_vehType == VEHICLE_TYPE_CAR);
	CAutomobile* pCar = (CAutomobile*)pVehicle;
	pCar->bMoreResistantToDamage = ScriptParams[1];
	return 0;
}

int8
SetJamesCarOnPathToPlayer(CRunningScript *script, int32)
{
	script->CollectParameters(&script->m_nIp, 1);
	CVehicle* pVehicle = CPools::GetVehiclePool()->GetAt(ScriptParams[0]);
	script_assert(pVehicle);
	CCarCtrl::JoinCarWithRoadSystemGotoCoors(pVehicle, FindPlayerCoors(), false);
	return 0;
}

#if GTA_VERSION > GTA3_PS2_160
int8
SetAllOccupantsOfCarLeaveCar(CRunningScript *script, int32)
{
	script->CollectParameters(&script->m_nIp, 1);
	CVehicle* pVehicle = CPools::GetVehiclePool()->GetAt(ScriptParams[0]);
	script_assert(pVehicle);
	if (pVehicle->pDriver) {
		pVehicle->pDriver->bScriptObjectiveCompleted = false;
		pVehicle->pDriver->SetObjective(OBJECTIVE_LEAVE_CAR, pVehicle);
	}
	for (int i = 0; i < ARRAY_SIZE(pVehicle->pPassengers); i++)
	{
		if (pVehicle->pPassengers[i]) {
			pVehicle->pPassengers[i]->bScriptObjectiveCompleted = false;
			pVehicle->pPassengers[i]->SetObjective(OBJECTIVE_LEAVE_CAR, pVehicle);
		}
	}
	return 0;
}

int8
GetClosestCarNodeWithHeadingTowardsPoint(CRunningScript *script, int32)
{
	script->CollectParameters(&script->m_nIp, 5);
	CVector pos = *(CVector*)&ScriptParams[0];
	PutOnGroundIfNoHeight(pos);
	float destX = *(float*)&ScriptParams[3];
	float destY = *(float*)&ScriptParams[4];
	int32 nid = ThePaths.FindNodeClosestToCoors(pos, 0, 999999.9f, true, true);
	CPathNode* pNode = &ThePaths.m_pathNodes[nid];
	*(CVector*)&ScriptParams[0] = pNode->GetPosition();
	*(float*)&ScriptParams[3] = ThePaths.FindNodeOrientationForCarPlacementFacingDestination(nid, destX, destY, true);
	script->StoreParameters(&script->m_nIp, 4);
	return 0;
}

int8
GetClosestCarNodeWithHeadingAwayPoint(CRunningScript *script, int32)
{
	script->CollectParameters(&script->m_nIp, 5);
	CVector pos = *(CVector*)&ScriptParams[0];
	PutOnGroundIfNoHeight(pos);
	float destX = *(float*)&ScriptParams[3];
	float destY = *(float*)&ScriptParams[4];
	int32 nid = ThePaths.FindNodeClosestToCoors(pos, 0, 999999.9f, true, true);
	CPathNode* pNode = &ThePaths.m_pathNodes[nid];
	*(CVector*)&ScriptParams[0] = pNode->GetPosition();
	*(float*)&ScriptParams[3] = ThePaths.FindNodeOrientationForCarPlacementFacingDestination(nid, destX, destY, false);
	script->StoreParameters(&script->m_nIp, 4);
	return 0;
}

int8
SetCarChangeLane(CRunningScript *script, int32)
{
	script->CollectParameters(&script->m_nIp, 2);
	CVehicle* pVehicle = CPools::GetVehiclePool()->GetAt(ScriptParams[0]);
	script_assert(pVehicle);
	pVehicle->AutoPilot.m_bStayInFastLane = !ScriptParams[1];
	return 0;
}

int8
ClearCarLastWeaponDamage(CRunningScript *script, int32)
{
	script->CollectParameters(&script->m_nIp, 1);
	CVehicle* pVehicle = CPools::GetVehiclePool()->GetAt(ScriptParams[0]);
	pVehicle->m_nLastWeaponDamage = -1;
	return 0;
}

int8
GetDriverOfCar(CRunningScript *script, int32)
{
	script->CollectParameters(&script->m_nIp, 1);
	CVehicle* pVehicle = CPools::GetVehiclePool()->GetAt(ScriptParams[0]);
	script_assert(pVehicle);
	CPed* pDriver = pVehicle->pDriver;
	if (pDriver)
		ScriptParams[0] = CPools::GetPedPool()->GetIndex(pDriver);
	else
		ScriptParams[0] = -1;
	script->StoreParameters(&script->m_nIp, 1);
	return 0;
}

int8
GiveRemoteControlledModelToPlayer(CRunningScript *script, int32)
{
	script->CollectParameters(&script->m_nIp, 6);
	CVector pos = *(CVector*)&ScriptParams[1];
	PutOnGroundIfNoHeight(pos);
	CRemote::GivePlayerRemoteControlledCar(pos.x, pos.y, pos.z, DEGTORAD(*(float*)&ScriptParams[4]), ScriptParams[5]);
	return 0;
}

int8
SetCarHandbrakeTurnLeft(CRunningScript *script, int32)
{
	script->CollectParameters(&script->m_nIp, 2);
	CVehicle* pVehicle = CPools::GetVehiclePool()->GetAt(ScriptParams[0]);
	script_assert(pVehicle);
	pVehicle->AutoPilot.m_nTempAction = TEMPACT_HANDBRAKETURNLEFT;
	pVehicle->AutoPilot.m_nTimeTempAction = CTimer::GetTimeInMilliseconds() + ScriptParams[1];
	return 0;
}

int8
SetCarHandbrakeTurnRight(CRunningScript *script, int32)
{
	script->CollectParameters(&script->m_nIp, 2);
	CVehicle* pVehicle = CPools::GetVehiclePool()->GetAt(ScriptParams[0]);
	script_assert(pVehicle);
	pVehicle->AutoPilot.m_nTempAction = TEMPACT_HANDBRAKETURNRIGHT;
	pVehicle->AutoPilot.m_nTimeTempAction = CTimer::GetTimeInMilliseconds() + ScriptParams[1];
	return 0;
}

int8
SetCarHandbrakeStop(CRunningScript *script, int32)
{
	script->CollectParameters(&script->m_nIp, 2);
	CVehicle* pVehicle = CPools::GetVehiclePool()->GetAt(ScriptParams[0]);
	script_assert(pVehicle);
	pVehicle->AutoPilot.m_nTempAction = TEMPACT_HANDBRAKESTRAIGHT;
	pVehicle->AutoPilot.m_nTimeTempAction = CTimer::GetTimeInMilliseconds() + ScriptParams[1];
	return 0;
}

#endif
