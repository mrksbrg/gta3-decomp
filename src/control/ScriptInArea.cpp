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

static CVehicle*
FindVehicleOfPed(CPed *ped)
{
	CVehicle* vehicle;
	if (ped->bInVehicle)
		vehicle = ped->m_pMyVehicle;
	else
		vehicle = nil;
	return vehicle;
}

int8 CRunningScript::IsCharInArea3D()
{
	CollectParameters(&m_nIp, 8);
	CPed* ped = CPools::GetPedPool()->GetAt(ScriptParams[0]);
	script_assert(ped);
	CVehicle* vehicle;
	vehicle = FindVehicleOfPed(ped);
	float x1 = *(float*)&ScriptParams[1];
	float y1 = *(float*)&ScriptParams[2];
	float z1 = *(float*)&ScriptParams[3];
	float x2 = *(float*)&ScriptParams[4];
	float y2 = *(float*)&ScriptParams[5];
	float z2 = *(float*)&ScriptParams[6];
	if (vehicle)
		UpdateCompareFlag(ped->m_pMyVehicle->IsWithinArea({ x1, y1, z1, x2, y2, z2 }));
	else
		UpdateCompareFlag(ped->IsWithinArea({ x1, y1, z1, x2, y2, z2 }));
	if (ScriptParams[7])
		CTheScripts::HighlightImportantArea((uintptr)this + m_nIp, { x1, y1, x2, y2 }, (z1 + z2) / 2);
	if (CTheScripts::DbgFlag)
		CTheScripts::DrawDebugCube({ x1, y1, z1, x2, y2, z2 });
	return 0;
}

int8 CRunningScript::IsCharInArea2D()
{
	CollectParameters(&m_nIp, 6);
	CPed* ped = CPools::GetPedPool()->GetAt(ScriptParams[0]);
	script_assert(ped);
	CVehicle* vehicle;
	vehicle = FindVehicleOfPed(ped);
	float x1 = *(float*)&ScriptParams[1];
	float y1 = *(float*)&ScriptParams[2];
	float x2 = *(float*)&ScriptParams[3];
	float y2 = *(float*)&ScriptParams[4];
	if (vehicle)
		UpdateCompareFlag(ped->m_pMyVehicle->IsWithinArea(x1, y1, x2, y2));
	else
		UpdateCompareFlag(ped->IsWithinArea(x1, y1, x2, y2));
	if (ScriptParams[5])
		CTheScripts::HighlightImportantArea((uintptr)this + m_nIp, { x1, y1, x2, y2 }, MAP_Z_LOW_LIMIT);
	if (CTheScripts::DbgFlag)
		CTheScripts::DrawDebugSquare(x1, y1, x2, y2);
	return 0;
}

int8 CRunningScript::IsCarInArea3D()
{
	CollectParameters(&m_nIp, 8);
	CVehicle* vehicle = CPools::GetVehiclePool()->GetAt(ScriptParams[0]);
	script_assert(vehicle);
	float x1 = *(float*)&ScriptParams[1];
	float y1 = *(float*)&ScriptParams[2];
	float z1 = *(float*)&ScriptParams[3];
	float x2 = *(float*)&ScriptParams[4];
	float y2 = *(float*)&ScriptParams[5];
	float z2 = *(float*)&ScriptParams[6];
	UpdateCompareFlag(vehicle->IsWithinArea({ x1, y1, z1, x2, y2, z2 }));
	if (ScriptParams[7])
		CTheScripts::HighlightImportantArea((uintptr)this + m_nIp, { x1, y1, x2, y2 }, (z1 + z2) / 2);
	if (CTheScripts::DbgFlag)
		CTheScripts::DrawDebugCube({ x1, y1, z1, x2, y2, z2 });
	return 0;
}

int8 CRunningScript::IsCarInArea2D()
{
	CollectParameters(&m_nIp, 6);
	CVehicle* vehicle = CPools::GetVehiclePool()->GetAt(ScriptParams[0]);
	script_assert(vehicle);
	float x1 = *(float*)&ScriptParams[1];
	float y1 = *(float*)&ScriptParams[2];
	float x2 = *(float*)&ScriptParams[3];
	float y2 = *(float*)&ScriptParams[4];
	UpdateCompareFlag(vehicle->IsWithinArea(x1, y1, x2, y2));
	if (ScriptParams[5])
		CTheScripts::HighlightImportantArea((uintptr)this + m_nIp, { x1, y1, x2, y2 }, MAP_Z_LOW_LIMIT);
	if (CTheScripts::DbgFlag)
		CTheScripts::DrawDebugSquare(x1, y1, x2, y2);
	return 0;
}
