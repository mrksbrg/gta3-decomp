#include "common.h"

#include "Script.h"
#include "ScriptCommands.h"

#include "CarCtrl.h"
#include "Coronas.h"
#include "Cranes.h"
#include "Darkel.h"
#include "Garages.h"
#include "Messages.h"
#include "Pickups.h"
#include "PointLights.h"
#include "Pools.h"
#include "PowerPoints.h"
#include "Restart.h"

static void
SwapBoundsIfReversed(float &inf, float &sup, int32 infParam, int32 supParam)
{
	if (inf > sup) {
		inf = *(float*)&ScriptParams[infParam];
		sup = *(float*)&ScriptParams[supParam];
	}
}

int8 CRunningScript::SetGarageWithCarModel()
{
	CollectParameters(&m_nIp, 8);
	float infX = *(float*)&ScriptParams[0];
	float infY = *(float*)&ScriptParams[1];
	float infZ = *(float*)&ScriptParams[2];
	float supX = *(float*)&ScriptParams[3];
	float supY = *(float*)&ScriptParams[4];
	float supZ = *(float*)&ScriptParams[5];
	SwapBoundsIfReversed(infX, supX, 3, 0);
	SwapBoundsIfReversed(infY, supY, 4, 1);
	SwapBoundsIfReversed(infZ, supZ, 5, 2);
	ScriptParams[0] = CGarages::AddOne(CVector(infX, infY, infZ), CVector(supX, supY, supZ), ScriptParams[6], ScriptParams[7]);
	StoreParameters(&m_nIp, 1);
	return 0;
}

int8 CRunningScript::SetGarage()
{
	CollectParameters(&m_nIp, 7);
	float infX = *(float*)&ScriptParams[0];
	float infY = *(float*)&ScriptParams[1];
	float infZ = *(float*)&ScriptParams[2];
	float supX = *(float*)&ScriptParams[3];
	float supY = *(float*)&ScriptParams[4];
	float supZ = *(float*)&ScriptParams[5];
	SwapBoundsIfReversed(infX, supX, 3, 0);
	SwapBoundsIfReversed(infY, supY, 4, 1);
	SwapBoundsIfReversed(infZ, supZ, 5, 2);
	ScriptParams[0] = CGarages::AddOne(CVector(infX, infY, infZ), CVector(supX, supY, supZ), ScriptParams[6], 0);
	StoreParameters(&m_nIp, 1);
	return 0;
}

int8 CRunningScript::SwitchPedRoadsOn()
{
	CollectParameters(&m_nIp, 6);
	float infX = *(float*)&ScriptParams[0];
	float infY = *(float*)&ScriptParams[1];
	float infZ = *(float*)&ScriptParams[2];
	float supX = *(float*)&ScriptParams[3];
	float supY = *(float*)&ScriptParams[4];
	float supZ = *(float*)&ScriptParams[5];
	SwapBoundsIfReversed(infX, supX, 3, 0);
	SwapBoundsIfReversed(infY, supY, 4, 1);
	SwapBoundsIfReversed(infZ, supZ, 5, 2);
	ThePaths.SwitchPedRoadsOffInArea({ infX, supX, infY, supY, infZ, supZ }, false);
	return 0;
}

int8 CRunningScript::SwitchPedRoadsOff()
{
	CollectParameters(&m_nIp, 6);
	float infX = *(float*)&ScriptParams[0];
	float infY = *(float*)&ScriptParams[1];
	float infZ = *(float*)&ScriptParams[2];
	float supX = *(float*)&ScriptParams[3];
	float supY = *(float*)&ScriptParams[4];
	float supZ = *(float*)&ScriptParams[5];
	SwapBoundsIfReversed(infX, supX, 3, 0);
	SwapBoundsIfReversed(infY, supY, 4, 1);
	SwapBoundsIfReversed(infZ, supZ, 5, 2);
	ThePaths.SwitchPedRoadsOffInArea({ infX, supX, infY, supY, infZ, supZ }, true);
	return 0;
}

int8 CRunningScript::SetTargetCarForMissionGarage()
{
	CollectParameters(&m_nIp, 2);
	CVehicle* pTarget;
	if (ScriptParams[1] >= 0) {
		pTarget = CPools::GetVehiclePool()->GetAt(ScriptParams[1]);
		script_assert(pTarget);
	}
	else {
		pTarget = nil;
	}
	CGarages::SetTargetCarForMissonGarage(ScriptParams[0], pTarget);
	return 0;
}

int8 CRunningScript::CreatePickup()
{
	CollectParameters(&m_nIp, 5);
	int16 model = ScriptParams[0];
	if (model < 0)
		model = CTheScripts::UsedObjectArray[-model].index;
	CVector pos = *(CVector*)&ScriptParams[2];
	if (pos.z <= MAP_Z_LOW_LIMIT)
		pos.z = CWorld::FindGroundZForCoord(pos.x, pos.y) + PICKUP_PLACEMENT_OFFSET;
	CPickups::GetActualPickupIndex(CollectNextParameterWithoutIncreasingPC(m_nIp));
	ScriptParams[0] = CPickups::GenerateNewOne(pos, model, ScriptParams[1], 0);
	StoreParameters(&m_nIp, 1);
	return 0;
}

int8 CRunningScript::RestartCriticalMission()
{
	CollectParameters(&m_nIp, 4);
	CVector pos = *(CVector*)&ScriptParams[0];
	if (pos.z <= MAP_Z_LOW_LIMIT)
		pos.z = CWorld::FindGroundZForCoord(pos.x, pos.y);
	CRestart::OverrideNextRestart(pos, *(float*)&ScriptParams[3]);
	if (CWorld::Players[CWorld::PlayerInFocus].m_WBState != WBSTATE_PLAYING)
		printf("RESTART_CRITICAL_MISSION - Player state is not PLAYING\n");
	CWorld::Players[CWorld::PlayerInFocus].PlayerFailedCriticalMission();
	return 0;
}

int8 CRunningScript::DrawCorona()
{
	CollectParameters(&m_nIp, 9);
	CVector pos = *(CVector*)&ScriptParams[0];
	if (pos.z <= MAP_Z_LOW_LIMIT)
		pos.z = CWorld::FindGroundZForCoord(pos.x, pos.y);
	CCoronas::RegisterCorona((uintptr)this + m_nIp, ScriptParams[6], ScriptParams[7], ScriptParams[8],
		255, pos, *(float*)&ScriptParams[3], 150.0f, ScriptParams[4], ScriptParams[5], 1, 0, 0, 0.0f);
	return 0;
}

int8 CRunningScript::ChangeCarColour()
{
	CollectParameters(&m_nIp, 3);
	CVehicle* pVehicle = CPools::GetVehiclePool()->GetAt(ScriptParams[0]);
	if (ScriptParams[1] >= 256 || ScriptParams[2] >= 256)
		debug("CHANGE_CAR_COLOUR - Colours must be less than %d", 256);
	pVehicle->m_currentColour1 = ScriptParams[1];
	pVehicle->m_currentColour2 = ScriptParams[2];
	return 0;
}

int8 CRunningScript::ArmCarWithBomb()
{
	CollectParameters(&m_nIp, 2);
	CVehicle* pVehicle = CPools::GetVehiclePool()->GetAt(ScriptParams[0]);
	script_assert(pVehicle);
	script_assert(pVehicle->m_vehType == VEHICLE_TYPE_CAR);
	((CAutomobile*)pVehicle)->m_bombType = ScriptParams[1];
	((CAutomobile*)pVehicle)->m_pBombRigger = FindPlayerPed();
	return 0;
}

int8 CRunningScript::IsCarArmedWithBomb()
{
	CollectParameters(&m_nIp, 2);
	CAutomobile* pCar = (CAutomobile*)CPools::GetVehiclePool()->GetAt(ScriptParams[0]);
	script_assert(pCar);
	script_assert(pCar->m_vehType == VEHICLE_TYPE_CAR);
	UpdateCompareFlag(pCar->m_bombType == ScriptParams[1]); //TODO: enum
	return 0;
}

int8 CRunningScript::IsCarArmedWithAnyBomb()
{
	CollectParameters(&m_nIp, 1);
	CAutomobile* pCar = (CAutomobile*)CPools::GetVehiclePool()->GetAt(ScriptParams[0]);
	script_assert(pCar);
	script_assert(pCar->m_vehType == VEHICLE_TYPE_CAR);
	UpdateCompareFlag(pCar->m_bombType != 0); //TODO: enum
	return 0;
}

int8 CRunningScript::SetTaxiLights()
{
	CollectParameters(&m_nIp, 2);
	CVehicle* pVehicle = CPools::GetVehiclePool()->GetAt(ScriptParams[0]);
	script_assert(pVehicle);
	script_assert(pVehicle->m_vehType == VEHICLE_TYPE_CAR);
	((CAutomobile*)pVehicle)->SetTaxiLight(ScriptParams[1] != 0);
	return 0;
}

int8 CRunningScript::StartKillFrenzy()
{
	wchar* text = CTheScripts::GetTextByKeyFromScript(&m_nIp);
	CollectParameters(&m_nIp, 8);
	CDarkel::StartFrenzy((eWeaponType)ScriptParams[0], ScriptParams[1], ScriptParams[2],
		ScriptParams[3], text, ScriptParams[4], ScriptParams[5],
		ScriptParams[6], ScriptParams[7] != 0, false);
	return 0;
}

int8 CRunningScript::DrawLight()
{
	CollectParameters(&m_nIp, 6);
	CVector pos = *(CVector*)&ScriptParams[0];
	CVector unused(0.0f, 0.0f, 0.0f);
	CPointLights::AddLight(0, *(CVector*)&ScriptParams[0], CVector(0.0f, 0.0f, 0.0f), 12.0f,
		ScriptParams[3] / 255.0f, ScriptParams[4] / 255.0f, ScriptParams[5] / 255.0f, 0, true);
	return 0;
}

int8 CRunningScript::GetCarHealth()
{
	CollectParameters(&m_nIp, 1);
	CVehicle* pVehicle = CPools::GetVehiclePool()->GetAt(ScriptParams[0]);
	script_assert(pVehicle);
	ScriptParams[0] = pVehicle->m_fHealth; // correct cast float to int
	StoreParameters(&m_nIp, 1);
	return 0;
}

int8 CRunningScript::SetCarHealth()
{
	CollectParameters(&m_nIp, 2);
	CVehicle* pVehicle = CPools::GetVehiclePool()->GetAt(ScriptParams[0]);
	script_assert(pVehicle);
	pVehicle->m_fHealth = ScriptParams[1];
	return 0;
}

int8 CRunningScript::PrintWithNumberBigQ()
{
	wchar* text = CTheScripts::GetTextByKeyFromScript(&m_nIp);
	CollectParameters(&m_nIp, 3);
	CMessages::AddBigMessageWithNumberQ(text, ScriptParams[1], ScriptParams[2] - 1,
		ScriptParams[0], -1, -1, -1, -1, -1);
	return 0;
}
