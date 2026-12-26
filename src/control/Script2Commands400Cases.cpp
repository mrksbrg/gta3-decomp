#include "common.h"

#include "Script.h"
#include "ScriptCommands.h"

#include "CarCtrl.h"
#include "Pools.h"

static void
DontCleanUpAfterMission(CRunningScript *script, int32 handle, uint8 type)
{
	if (script->m_bIsMissionScript)
		CTheScripts::MissionCleanUp.RemoveEntityFromList(handle, type);
}

int8 CRunningScript::SwitchRoadsOff()
{
	CollectParameters(&m_nIp, 6);
	float infX = *(float*)&ScriptParams[0];
	float infY = *(float*)&ScriptParams[1];
	float infZ = *(float*)&ScriptParams[2];
	float supX = *(float*)&ScriptParams[3];
	float supY = *(float*)&ScriptParams[4];
	float supZ = *(float*)&ScriptParams[5];
	if (infX > supX) {
		infX = *(float*)&ScriptParams[3];
		supX = *(float*)&ScriptParams[0];
	}
	if (infY > supY) {
		infY = *(float*)&ScriptParams[4];
		supY = *(float*)&ScriptParams[1];
	}
	if (infZ > supZ) {
		infZ = *(float*)&ScriptParams[5];
		supZ = *(float*)&ScriptParams[2];
	}
	ThePaths.SwitchRoadsOffInArea(infX, supX, infY, supY, infZ, supZ, true);
	return 0;
}

int8 CRunningScript::SetCharObjLeaveCar()
{
	CollectParameters(&m_nIp, 2);
	CPed* pPed = CPools::GetPedPool()->GetAt(ScriptParams[0]);
	script_assert(pPed);
	CVehicle* pVehicle = CPools::GetVehiclePool()->GetAt(ScriptParams[1]);
	pPed->bScriptObjectiveCompleted = false;
	pPed->SetObjective(OBJECTIVE_LEAVE_CAR, pVehicle);
	return 0;
}

int8 CRunningScript::SetCharObjEnterCarAsPassenger()
{
	CollectParameters(&m_nIp, 2);
	CPed* pPed = CPools::GetPedPool()->GetAt(ScriptParams[0]);
	script_assert(pPed);
	CVehicle* pVehicle = CPools::GetVehiclePool()->GetAt(ScriptParams[1]);
	pPed->bScriptObjectiveCompleted = false;
	pPed->SetObjective(OBJECTIVE_ENTER_CAR_AS_PASSENGER, pVehicle);
	return 0;
}

int8 CRunningScript::SetCharObjWaitOnFoot()
{
	CollectParameters(&m_nIp, 1);
	CPed* pPed = CPools::GetPedPool()->GetAt(ScriptParams[0]);
	script_assert(pPed);
	pPed->bScriptObjectiveCompleted = false;
	pPed->SetObjective(OBJECTIVE_WAIT_ON_FOOT);
	return 0;
}

int8 CRunningScript::GetObjectCoordinates()
{
	CollectParameters(&m_nIp, 1);
	CObject* pObject = CPools::GetObjectPool()->GetAt(ScriptParams[0]);
	script_assert(pObject);
	*(CVector*)&ScriptParams[0] = pObject->GetPosition();
	StoreParameters(&m_nIp, 3);
	return 0;
}

int8 CRunningScript::GetNumberOfPassengers()
{
	CollectParameters(&m_nIp, 1);
	CVehicle* pVehicle = CPools::GetVehiclePool()->GetAt(ScriptParams[0]);
	script_assert(pVehicle);
	ScriptParams[0] = pVehicle->m_nNumPassengers;
	StoreParameters(&m_nIp, 1);
	return 0;
}

int8 CRunningScript::GetMaximumNumberOfPassengers()
{
	CollectParameters(&m_nIp, 1);
	CVehicle* pVehicle = CPools::GetVehiclePool()->GetAt(ScriptParams[0]);
	script_assert(pVehicle);
	ScriptParams[0] = pVehicle->m_nNumMaxPassengers;
	StoreParameters(&m_nIp, 1);
	return 0;
}

int8 CRunningScript::IsCarStopped()
{
	CollectParameters(&m_nIp, 1);
	CVehicle* pVehicle = CPools::GetVehiclePool()->GetAt(ScriptParams[0]);
	script_assert(pVehicle);
	UpdateCompareFlag(CTheScripts::IsVehicleStopped(pVehicle));
	return 0;
}

int8 CRunningScript::MarkCharAsNoLongerNeeded()
{
	CollectParameters(&m_nIp, 1);
	CPed* pPed = CPools::GetPedPool()->GetAt(ScriptParams[0]);
	CTheScripts::CleanUpThisPed(pPed);
	DontCleanUpAfterMission(this, ScriptParams[0], CLEANUP_CHAR);
	return 0;
}

int8 CRunningScript::MarkCarAsNoLongerNeeded()
{
	CollectParameters(&m_nIp, 1);
	CVehicle* pVehicle = CPools::GetVehiclePool()->GetAt(ScriptParams[0]);
	CTheScripts::CleanUpThisVehicle(pVehicle);
	DontCleanUpAfterMission(this, ScriptParams[0], CLEANUP_CAR);
	return 0;
}

int8 CRunningScript::DontRemoveObject()
{
	CollectParameters(&m_nIp, 1);
	CObject* pObject = CPools::GetObjectPool()->GetAt(ScriptParams[0]);
	script_assert(pObject);
	CTheScripts::MissionCleanUp.RemoveEntityFromList(ScriptParams[0], CLEANUP_OBJECT);
	return 0;
}

int8 CRunningScript::ClearCharThreatSearch()
{
	CollectParameters(&m_nIp, 1);
	CPed* pPed = CPools::GetPedPool()->GetAt(ScriptParams[0]);
	script_assert(pPed);
	pPed->m_fearFlags = 0;
	return 0;
}
