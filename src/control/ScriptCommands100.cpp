#include "common.h"

#include "Script.h"
#include "ScriptCommands.h"
#include "Boat.h"
#include "Camera.h"
#include "CarCtrl.h"
#include "CivilianPed.h"
#include "Clock.h"
#include "CopPed.h"
#include "EmergencyPed.h"
#include "General.h"
#include "HandlingMgr.h"
#include "Messages.h"
#include "Pools.h"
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
DontCleanUpAfterMission(CRunningScript *script, int32 handle, uint8 type)
{
	if (script->m_bIsMissionScript)
		CTheScripts::MissionCleanUp.RemoveEntityFromList(handle, type);
}

static int8
SubIntLvarFromIntVar(CRunningScript *script, int32)
{
	int *nScriptVar1;
	nScriptVar1 = script->GetPointerToScriptVariable(&script->m_nIp, VAR_GLOBAL);
	*nScriptVar1 -= *script->GetPointerToScriptVariable(&script->m_nIp, VAR_LOCAL);
	return 0;
}

static int8
SubIntVarFromIntLvar(CRunningScript *script, int32)
{
	int *nScriptVar1;
	nScriptVar1 = script->GetPointerToScriptVariable(&script->m_nIp, VAR_LOCAL);
	*nScriptVar1 -= *script->GetPointerToScriptVariable(&script->m_nIp, VAR_GLOBAL);
	return 0;
}

static int8
SubFloatLvarFromFloatVar(CRunningScript *script, int32)
{
	float *fScriptVar1;
	fScriptVar1 = (float*)script->GetPointerToScriptVariable(&script->m_nIp, VAR_GLOBAL);
	*fScriptVar1 -= *(float*)script->GetPointerToScriptVariable(&script->m_nIp, VAR_LOCAL);
	return 0;
}

static int8
SubFloatVarFromFloatLvar(CRunningScript *script, int32)
{
	float *fScriptVar1;
	fScriptVar1 = (float*)script->GetPointerToScriptVariable(&script->m_nIp, VAR_LOCAL);
	*fScriptVar1 -= *(float*)script->GetPointerToScriptVariable(&script->m_nIp, VAR_GLOBAL);
	return 0;
}

static int8
MultIntVarByIntVar(CRunningScript *script, int32)
{
	int *nScriptVar1;
	nScriptVar1 = script->GetPointerToScriptVariable(&script->m_nIp, VAR_GLOBAL);
	*nScriptVar1 *= *script->GetPointerToScriptVariable(&script->m_nIp, VAR_GLOBAL);
	return 0;
}

static int8
MultIntVarByIntLvar(CRunningScript *script, int32)
{
	int *nScriptVar1;
	nScriptVar1 = script->GetPointerToScriptVariable(&script->m_nIp, VAR_GLOBAL);
	*nScriptVar1 *= *script->GetPointerToScriptVariable(&script->m_nIp, VAR_LOCAL);
	return 0;
}

static int8
MultIntLvarByIntVar(CRunningScript *script, int32)
{
	int *nScriptVar1;
	nScriptVar1 = script->GetPointerToScriptVariable(&script->m_nIp, VAR_LOCAL);
	*nScriptVar1 *= *script->GetPointerToScriptVariable(&script->m_nIp, VAR_GLOBAL);
	return 0;
}

static int8
MultIntLvarByIntLvar(CRunningScript *script, int32)
{
	int *nScriptVar1;
	nScriptVar1 = script->GetPointerToScriptVariable(&script->m_nIp, VAR_LOCAL);
	*nScriptVar1 *= *script->GetPointerToScriptVariable(&script->m_nIp, VAR_LOCAL);
	return 0;
}

static int8
MultFloatVarByFloatVar(CRunningScript *script, int32)
{
	float *fScriptVar1;
	fScriptVar1 = (float*)script->GetPointerToScriptVariable(&script->m_nIp, VAR_GLOBAL);
	*fScriptVar1 *= *(float*)script->GetPointerToScriptVariable(&script->m_nIp, VAR_GLOBAL);
	return 0;
}

static int8
MultFloatVarByFloatLvar(CRunningScript *script, int32)
{
	float *fScriptVar1;
	fScriptVar1 = (float*)script->GetPointerToScriptVariable(&script->m_nIp, VAR_GLOBAL);
	*fScriptVar1 *= *(float*)script->GetPointerToScriptVariable(&script->m_nIp, VAR_LOCAL);
	return 0;
}

static int8
MultFloatLvarByFloatVar(CRunningScript *script, int32)
{
	float *fScriptVar1;
	fScriptVar1 = (float*)script->GetPointerToScriptVariable(&script->m_nIp, VAR_LOCAL);
	*fScriptVar1 *= *(float*)script->GetPointerToScriptVariable(&script->m_nIp, VAR_GLOBAL);
	return 0;
}

static int8
MultFloatLvarByFloatLvar(CRunningScript *script, int32)
{
	float *fScriptVar1;
	fScriptVar1 = (float*)script->GetPointerToScriptVariable(&script->m_nIp, VAR_LOCAL);
	*fScriptVar1 *= *(float*)script->GetPointerToScriptVariable(&script->m_nIp, VAR_LOCAL);
	return 0;
}

static int8
DivIntVarByIntVar(CRunningScript *script, int32)
{
	int *nScriptVar1;
	nScriptVar1 = script->GetPointerToScriptVariable(&script->m_nIp, VAR_GLOBAL);
	*nScriptVar1 /= *script->GetPointerToScriptVariable(&script->m_nIp, VAR_GLOBAL);
	return 0;
}

static int8
DivIntVarByIntLvar(CRunningScript *script, int32)
{
	int *nScriptVar1;
	nScriptVar1 = script->GetPointerToScriptVariable(&script->m_nIp, VAR_GLOBAL);
	*nScriptVar1 /= *script->GetPointerToScriptVariable(&script->m_nIp, VAR_LOCAL);
	return 0;
}

static int8
DivIntLvarByIntVar(CRunningScript *script, int32)
{
	int *nScriptVar1;
	nScriptVar1 = script->GetPointerToScriptVariable(&script->m_nIp, VAR_LOCAL);
	*nScriptVar1 /= *script->GetPointerToScriptVariable(&script->m_nIp, VAR_GLOBAL);
	return 0;
}

static int8
DivIntLvarByIntLvar(CRunningScript *script, int32)
{
	int *nScriptVar1;
	nScriptVar1 = script->GetPointerToScriptVariable(&script->m_nIp, VAR_LOCAL);
	*nScriptVar1 /= *script->GetPointerToScriptVariable(&script->m_nIp, VAR_LOCAL);
	return 0;
}

static int8
DivFloatVarByFloatVar(CRunningScript *script, int32)
{
	float *fScriptVar1;
	fScriptVar1 = (float*)script->GetPointerToScriptVariable(&script->m_nIp, VAR_GLOBAL);
	*fScriptVar1 /= *(float*)script->GetPointerToScriptVariable(&script->m_nIp, VAR_GLOBAL);
	return 0;
}

static int8
DivFloatVarByFloatLvar(CRunningScript *script, int32)
{
	float *fScriptVar1;
	fScriptVar1 = (float*)script->GetPointerToScriptVariable(&script->m_nIp, VAR_GLOBAL);
	*fScriptVar1 /= *(float*)script->GetPointerToScriptVariable(&script->m_nIp, VAR_LOCAL);
	return 0;
}

static int8
DivFloatLvarByFloatVar(CRunningScript *script, int32)
{
	float *fScriptVar1;
	fScriptVar1 = (float*)script->GetPointerToScriptVariable(&script->m_nIp, VAR_LOCAL);
	*fScriptVar1 /= *(float*)script->GetPointerToScriptVariable(&script->m_nIp, VAR_GLOBAL);
	return 0;
}

static int8
DivFloatLvarByFloatLvar(CRunningScript *script, int32)
{
	float *fScriptVar1;
	fScriptVar1 = (float*)script->GetPointerToScriptVariable(&script->m_nIp, VAR_LOCAL);
	*fScriptVar1 /= *(float*)script->GetPointerToScriptVariable(&script->m_nIp, VAR_LOCAL);
	return 0;
}

static int8
AddTimedValToFloatVar(CRunningScript *script, int32)
{
	int32* ptr = script->GetPointerToScriptVariable(&script->m_nIp, VAR_GLOBAL);
	script->CollectParameters(&script->m_nIp, 1);
	*(float*)ptr += CTimer::GetTimeStep() * *(float*)&ScriptParams[0];
	return 0;
}

static int8
AddTimedValToFloatLvar(CRunningScript *script, int32)
{
	int32* ptr = script->GetPointerToScriptVariable(&script->m_nIp, VAR_LOCAL);
	script->CollectParameters(&script->m_nIp, 1);
	*(float*)ptr += CTimer::GetTimeStep() * *(float*)&ScriptParams[0];
	return 0;
}

static int8
AddTimedFloatVarToFloatVar(CRunningScript *script, int32)
{
	float *fScriptVar1;
	fScriptVar1 = (float*)script->GetPointerToScriptVariable(&script->m_nIp, VAR_GLOBAL);
	*fScriptVar1 += CTimer::GetTimeStep() * *(float*)script->GetPointerToScriptVariable(&script->m_nIp, VAR_GLOBAL);
	return 0;
}

static int8
AddTimedFloatVarToFloatLvar(CRunningScript *script, int32)
{
	float *fScriptVar1;
	fScriptVar1 = (float*)script->GetPointerToScriptVariable(&script->m_nIp, VAR_GLOBAL);
	*fScriptVar1 += CTimer::GetTimeStep() * *(float*)script->GetPointerToScriptVariable(&script->m_nIp, VAR_LOCAL);
	return 0;
}

static int8
AddTimedFloatLvarToFloatVar(CRunningScript *script, int32)
{
	float *fScriptVar1;
	fScriptVar1 = (float*)script->GetPointerToScriptVariable(&script->m_nIp, VAR_LOCAL);
	*fScriptVar1 += CTimer::GetTimeStep() * *(float*)script->GetPointerToScriptVariable(&script->m_nIp, VAR_GLOBAL);
	return 0;
}

static int8
AddTimedFloatLvarToFloatLvar(CRunningScript *script, int32)
{
	float *fScriptVar1;
	fScriptVar1 = (float*)script->GetPointerToScriptVariable(&script->m_nIp, VAR_LOCAL);
	*fScriptVar1 += CTimer::GetTimeStep() * *(float*)script->GetPointerToScriptVariable(&script->m_nIp, VAR_LOCAL);
	return 0;
}

static int8
SubTimedValFromFloatVar(CRunningScript *script, int32)
{
	int32* ptr = script->GetPointerToScriptVariable(&script->m_nIp, VAR_GLOBAL);
	script->CollectParameters(&script->m_nIp, 1);
	*(float*)ptr -= CTimer::GetTimeStep() * *(float*)&ScriptParams[0];
	return 0;
}

static int8
SubTimedValFromFloatLvar(CRunningScript *script, int32)
{
	int32* ptr = script->GetPointerToScriptVariable(&script->m_nIp, VAR_LOCAL);
	script->CollectParameters(&script->m_nIp, 1);
	*(float*)ptr -= CTimer::GetTimeStep() * *(float*)&ScriptParams[0];
	return 0;
}

static int8
SubTimedFloatVarFromFloatVar(CRunningScript *script, int32)
{
	float *fScriptVar1;
	fScriptVar1 = (float*)script->GetPointerToScriptVariable(&script->m_nIp, VAR_GLOBAL);
	*fScriptVar1 -= CTimer::GetTimeStep() * *(float*)script->GetPointerToScriptVariable(&script->m_nIp, VAR_GLOBAL);
	return 0;
}

static int8
SubTimedFloatVarFromFloatLvar(CRunningScript *script, int32)
{
	float *fScriptVar1;
	fScriptVar1 = (float*)script->GetPointerToScriptVariable(&script->m_nIp, VAR_GLOBAL);
	*fScriptVar1 -= CTimer::GetTimeStep() * *(float*)script->GetPointerToScriptVariable(&script->m_nIp, VAR_LOCAL);
	return 0;
}

static int8
SubTimedFloatLvarFromFloatVar(CRunningScript *script, int32)
{
	float *fScriptVar1;
	fScriptVar1 = (float*)script->GetPointerToScriptVariable(&script->m_nIp, VAR_LOCAL);
	*fScriptVar1 -= CTimer::GetTimeStep() * *(float*)script->GetPointerToScriptVariable(&script->m_nIp, VAR_GLOBAL);
	return 0;
}

static int8
SubTimedFloatLvarFromFloatLvar(CRunningScript *script, int32)
{
	float *fScriptVar1;
	fScriptVar1 = (float*)script->GetPointerToScriptVariable(&script->m_nIp, VAR_LOCAL);
	*fScriptVar1 -= CTimer::GetTimeStep() * *(float*)script->GetPointerToScriptVariable(&script->m_nIp, VAR_LOCAL);
	return 0;
}

static int8
SetVarIntToVarInt(CRunningScript *script, int32)
{
	int32* ptr = script->GetPointerToScriptVariable(&script->m_nIp, VAR_GLOBAL);
	*ptr = *script->GetPointerToScriptVariable(&script->m_nIp, VAR_GLOBAL);
	return 0;
}

static int8
SetVarIntToLvarInt(CRunningScript *script, int32)
{
	int32* ptr = script->GetPointerToScriptVariable(&script->m_nIp, VAR_GLOBAL);
	*ptr = *script->GetPointerToScriptVariable(&script->m_nIp, VAR_LOCAL);
	return 0;
}

static int8
SetLvarIntToVarInt(CRunningScript *script, int32)
{
	int32* ptr = script->GetPointerToScriptVariable(&script->m_nIp, VAR_LOCAL);
	*ptr = *script->GetPointerToScriptVariable(&script->m_nIp, VAR_GLOBAL);
	return 0;
}

static int8
SetLvarIntToLvarInt(CRunningScript *script, int32)
{
	int32* ptr = script->GetPointerToScriptVariable(&script->m_nIp, VAR_LOCAL);
	*ptr = *script->GetPointerToScriptVariable(&script->m_nIp, VAR_LOCAL);
	return 0;
}

static int8
SetVarFloatToVarFloat(CRunningScript *script, int32)
{
	float* ptr = (float*)script->GetPointerToScriptVariable(&script->m_nIp, VAR_GLOBAL);
	*ptr = *(float*)script->GetPointerToScriptVariable(&script->m_nIp, VAR_GLOBAL);
	return 0;
}

static int8
SetVarFloatToLvarFloat(CRunningScript *script, int32)
{
	float* ptr = (float*)script->GetPointerToScriptVariable(&script->m_nIp, VAR_GLOBAL);
	*ptr = *(float*)script->GetPointerToScriptVariable(&script->m_nIp, VAR_LOCAL);
	return 0;
}

static int8
SetLvarFloatToVarFloat(CRunningScript *script, int32)
{
	float* ptr = (float*)script->GetPointerToScriptVariable(&script->m_nIp, VAR_LOCAL);
	*ptr = *(float*)script->GetPointerToScriptVariable(&script->m_nIp, VAR_GLOBAL);
	return 0;
}

static int8
SetLvarFloatToLvarFloat(CRunningScript *script, int32)
{
	float* ptr = (float*)script->GetPointerToScriptVariable(&script->m_nIp, VAR_LOCAL);
	*ptr = *(float*)script->GetPointerToScriptVariable(&script->m_nIp, VAR_LOCAL);
	return 0;
}

static int8
CsetVarIntToVarFloat(CRunningScript *script, int32)
{
	int32* ptr = script->GetPointerToScriptVariable(&script->m_nIp, VAR_GLOBAL);
	*ptr = *(float*)script->GetPointerToScriptVariable(&script->m_nIp, VAR_GLOBAL);
	return 0;
}

static int8
CsetVarIntToLvarFloat(CRunningScript *script, int32)
{
	int32* ptr = script->GetPointerToScriptVariable(&script->m_nIp, VAR_GLOBAL);
	*ptr = *(float*)script->GetPointerToScriptVariable(&script->m_nIp, VAR_LOCAL);
	return 0;
}

static int8
CsetLvarIntToVarFloat(CRunningScript *script, int32)
{
	int32* ptr = script->GetPointerToScriptVariable(&script->m_nIp, VAR_LOCAL);
	*ptr = *(float*)script->GetPointerToScriptVariable(&script->m_nIp, VAR_GLOBAL);
	return 0;
}

static int8
CsetLvarIntToLvarFloat(CRunningScript *script, int32)
{
	int32* ptr = script->GetPointerToScriptVariable(&script->m_nIp, VAR_LOCAL);
	*ptr = *(float*)script->GetPointerToScriptVariable(&script->m_nIp, VAR_LOCAL);
	return 0;
}

static int8
CsetVarFloatToVarInt(CRunningScript *script, int32)
{
	float* ptr = (float*)script->GetPointerToScriptVariable(&script->m_nIp, VAR_GLOBAL);
	*ptr = *script->GetPointerToScriptVariable(&script->m_nIp, VAR_GLOBAL);
	return 0;
}

static int8
CsetVarFloatToLvarInt(CRunningScript *script, int32)
{
	float* ptr = (float*)script->GetPointerToScriptVariable(&script->m_nIp, VAR_GLOBAL);
	*ptr = *script->GetPointerToScriptVariable(&script->m_nIp, VAR_LOCAL);
	return 0;
}

static int8
CsetLvarFloatToVarInt(CRunningScript *script, int32)
{
	float* ptr = (float*)script->GetPointerToScriptVariable(&script->m_nIp, VAR_LOCAL);
	*ptr = *script->GetPointerToScriptVariable(&script->m_nIp, VAR_GLOBAL);
	return 0;
}

static int8
CsetLvarFloatToLvarInt(CRunningScript *script, int32)
{
	float* ptr = (float*)script->GetPointerToScriptVariable(&script->m_nIp, VAR_LOCAL);
	*ptr = *script->GetPointerToScriptVariable(&script->m_nIp, VAR_LOCAL);
	return 0;
}

static int8
AbsVarInt(CRunningScript *script, int32)
{
	int32* ptr = script->GetPointerToScriptVariable(&script->m_nIp, VAR_GLOBAL);
	*ptr = ABS(*ptr);
	return 0;
}

static int8
AbsLvarInt(CRunningScript *script, int32)
{
	int32* ptr = script->GetPointerToScriptVariable(&script->m_nIp, VAR_LOCAL);
	*ptr = ABS(*ptr);
	return 0;
}

static int8
AbsVarFloat(CRunningScript *script, int32)
{
	float* ptr = (float*)script->GetPointerToScriptVariable(&script->m_nIp, VAR_GLOBAL);
	*ptr = ABS(*ptr);
	return 0;
}

static int8
AbsLvarFloat(CRunningScript *script, int32)
{
	float* ptr = (float*)script->GetPointerToScriptVariable(&script->m_nIp, VAR_LOCAL);
	*ptr = ABS(*ptr);
	return 0;
}

static int8
GenerateRandomFloat(CRunningScript *script, int32)
{
	return script->GenerateRandomFloat();
}

static int8
GenerateRandomInt(CRunningScript *script, int32)
{
	*script->GetPointerToScriptVariable(&script->m_nIp, VAR_GLOBAL) = CGeneral::GetRandomNumber();
	return 0;
}

static int8
CreateChar(CRunningScript *script, int32)
{
	return script->CreateChar();
}

static int8
DeleteChar(CRunningScript *script, int32)
{
	return script->DeleteChar();
}

static int8
CharWanderDir(CRunningScript *script, int32)
{
	return script->CharWanderDir();
}

static int8
CharFollowPath(CRunningScript *script, int32)
{
	script->CollectParameters(&script->m_nIp, 4);
	CPed* ped = CPools::GetPedPool()->GetAt(ScriptParams[0]);
	script_assert(ped);
	CVector pos = *(CVector*)&ScriptParams[1];
	PutOnGroundIfNoHeight(pos);
	ped->ClearAll();
	ped->SetFollowPath(pos);
	return 0;
}

static int8
CharSetIdle(CRunningScript *script, int32)
{
	script->CollectParameters(&script->m_nIp, 1);
	CPed* ped = CPools::GetPedPool()->GetAt(ScriptParams[0]);
	script_assert(ped);
	ped->bScriptObjectiveCompleted = false;
	ped->SetObjective(OBJECTIVE_WAIT_ON_FOOT);
	return 0;
}

static int8
GetCharCoordinates(CRunningScript *script, int32)
{
	return script->GetCharCoordinates();
}

static int8
SetCharCoordinates(CRunningScript *script, int32 command)
{
	return script->SetCharCoordinates(command);
}

static int8
IsCharStillAlive(CRunningScript *script, int32)
{
	return script->IsCharStillAlive();
}

static int8
IsCharInArea2d(CRunningScript *script, int32)
{
	return script->IsCharInArea2D();
}

static int8
IsCharInArea3d(CRunningScript *script, int32)
{
	return script->IsCharInArea3D();
}

static int8
CreateCar(CRunningScript *script, int32)
{
	return script->CreateCar();
}

static int8
DeleteCar(CRunningScript *script, int32)
{
	script->CollectParameters(&script->m_nIp, 1);
	CVehicle* car = CPools::GetVehiclePool()->GetAt(ScriptParams[0]);
	if (car) {
		CWorld::Remove(car);
		CWorld::RemoveReferencesToDeletedObject(car);
		delete car;
	}
	DontCleanUpAfterMission(script, ScriptParams[0], CLEANUP_CAR);
	return 0;
}

static int8
CarGotoCoordinates(CRunningScript *script, int32)
{
	return script->CarGotoCoordinates();
}

static int8
CarWanderRandomly(CRunningScript *script, int32)
{
	script->CollectParameters(&script->m_nIp, 1);
	CVehicle* car = CPools::GetVehiclePool()->GetAt(ScriptParams[0]);
	script_assert(car);
	CCarCtrl::JoinCarWithRoadSystem(car);
	car->AutoPilot.m_nCarMission = MISSION_CRUISE;
	car->bEngineOn = true;
	car->AutoPilot.m_nCruiseSpeed = Max(6, car->AutoPilot.m_nCruiseSpeed);
	car->AutoPilot.m_nAntiReverseTimer = CTimer::GetTimeInMilliseconds();
	return 0;
}

static int8
CarSetIdle(CRunningScript *script, int32)
{
	script->CollectParameters(&script->m_nIp, 1);
	CVehicle* car = CPools::GetVehiclePool()->GetAt(ScriptParams[0]);
	script_assert(car);
	car->AutoPilot.m_nCarMission = MISSION_NONE;
	return 0;
}

static int8
GetCarCoordinates(CRunningScript *script, int32)
{
	script->CollectParameters(&script->m_nIp, 1);
	CVehicle* car = CPools::GetVehiclePool()->GetAt(ScriptParams[0]);
	script_assert(car);
	*(CVector*)&ScriptParams[0] = car->GetPosition();
	script->StoreParameters(&script->m_nIp, 3);
	return 0;
}

static int8
SetCarCoordinates(CRunningScript *script, int32)
{
	return script->SetCarCoordinates();
}

static int8
IsCarStillAlive(CRunningScript *script, int32)
{
	return script->IsCarStillAlive();
}

static int8
SetCarCruiseSpeed(CRunningScript *script, int32)
{
	return script->SetCarCruiseSpeed();
}

static int8
SetCarDrivingStyle(CRunningScript *script, int32)
{
	script->CollectParameters(&script->m_nIp, 2);
	CVehicle* car = CPools::GetVehiclePool()->GetAt(ScriptParams[0]);
	script_assert(car);
	car->AutoPilot.m_nDrivingStyle = (uint8)ScriptParams[1];
	return 0;
}

static int8
SetCarMission(CRunningScript *script, int32)
{
	script->CollectParameters(&script->m_nIp, 2);
	CVehicle* car = CPools::GetVehiclePool()->GetAt(ScriptParams[0]);
	script_assert(car);
	car->AutoPilot.m_nCarMission = (uint8)ScriptParams[1];
	car->AutoPilot.m_nAntiReverseTimer = CTimer::GetTimeInMilliseconds();
	car->bEngineOn = true;
	return 0;
}

static int8
IsCarInArea2d(CRunningScript *script, int32)
{
	return script->IsCarInArea2D();
}

static int8
IsCarInArea3d(CRunningScript *script, int32)
{
	return script->IsCarInArea3D();
}

static int8
RefuseSpecialCommand(CRunningScript *script, int32)
{
	script_assert(0);
	return 0;
}

static int8
PrintBig(CRunningScript *script, int32)
{
	return script->PrintBig();
}

static int8
Print(CRunningScript *script, int32)
{
	wchar* key = TheText.Get((char*)&CTheScripts::ScriptSpace[script->m_nIp]);
	script->m_nIp += KEY_LENGTH_IN_SCRIPT;
	script->CollectParameters(&script->m_nIp, 2);
	CMessages::AddMessage(key, ScriptParams[0], ScriptParams[1]);
	return 0;
}

static int8
PrintNow(CRunningScript *script, int32)
{
	wchar* key = TheText.Get((char*)&CTheScripts::ScriptSpace[script->m_nIp]);
	script->m_nIp += KEY_LENGTH_IN_SCRIPT;
	script->CollectParameters(&script->m_nIp, 2);
	CMessages::AddMessageJumpQ(key, ScriptParams[0], ScriptParams[1]);
	return 0;
}

static int8
PrintSoon(CRunningScript *script, int32)
{
	wchar* key = TheText.Get((char*)&CTheScripts::ScriptSpace[script->m_nIp]);
	script->m_nIp += KEY_LENGTH_IN_SCRIPT;
	script->CollectParameters(&script->m_nIp, 2);
	CMessages::AddMessageSoon(key, ScriptParams[0], ScriptParams[1]);
	return 0;
}

static int8
ClearPrints(CRunningScript *script, int32)
{
	CMessages::ClearMessages();
	return 0;
}

static int8
GetTimeOfDay(CRunningScript *script, int32)
{
	ScriptParams[0] = CClock::GetHours();
	ScriptParams[1] = CClock::GetMinutes();
	script->StoreParameters(&script->m_nIp, 2);
	return 0;
}

static int8
SetTimeOfDay(CRunningScript *script, int32)
{
	script->CollectParameters(&script->m_nIp, 2);
	CClock::SetGameClock(ScriptParams[0], ScriptParams[1]);
	return 0;
}

static int8
GetMinutesToTimeOfDay(CRunningScript *script, int32)
{
	script->CollectParameters(&script->m_nIp, 2);
	ScriptParams[0] = CClock::GetGameClockMinutesUntil(ScriptParams[0], ScriptParams[1]);
	script->StoreParameters(&script->m_nIp, 1);
	return 0;
}

static int8
IsPointOnScreen(CRunningScript *script, int32)
{
	return script->IsPointOnScreen();
}

static int8
DebugOn(CRunningScript *script, int32)
{
	CTheScripts::DbgFlag = true;
	return 0;
}

static int8
DebugOff(CRunningScript *script, int32)
{
	CTheScripts::DbgFlag = false;
	return 0;
}

static int8
ReturnTrue(CRunningScript *script, int32)
{
	script->UpdateCompareFlag(true);
	return 0;
}

static int8
ReturnFalse(CRunningScript *script, int32)
{
	script->UpdateCompareFlag(false);
	return 0;
}

struct CommandHandler
{
	int32 command;
	int8 (*run)(CRunningScript *script, int32 command);
};

static const CommandHandler Handlers[] = {
	{ COMMAND_SUB_INT_LVAR_FROM_INT_VAR, SubIntLvarFromIntVar },
	{ COMMAND_SUB_INT_VAR_FROM_INT_LVAR, SubIntVarFromIntLvar },
	{ COMMAND_SUB_FLOAT_LVAR_FROM_FLOAT_VAR, SubFloatLvarFromFloatVar },
	{ COMMAND_SUB_FLOAT_VAR_FROM_FLOAT_LVAR, SubFloatVarFromFloatLvar },
	{ COMMAND_MULT_INT_VAR_BY_INT_VAR, MultIntVarByIntVar },
	{ COMMAND_MULT_INT_VAR_BY_INT_LVAR, MultIntVarByIntLvar },
	{ COMMAND_MULT_INT_LVAR_BY_INT_VAR, MultIntLvarByIntVar },
	{ COMMAND_MULT_INT_LVAR_BY_INT_LVAR, MultIntLvarByIntLvar },
	{ COMMAND_MULT_FLOAT_VAR_BY_FLOAT_VAR, MultFloatVarByFloatVar },
	{ COMMAND_MULT_FLOAT_VAR_BY_FLOAT_LVAR, MultFloatVarByFloatLvar },
	{ COMMAND_MULT_FLOAT_LVAR_BY_FLOAT_VAR, MultFloatLvarByFloatVar },
	{ COMMAND_MULT_FLOAT_LVAR_BY_FLOAT_LVAR, MultFloatLvarByFloatLvar },
	{ COMMAND_DIV_INT_VAR_BY_INT_VAR, DivIntVarByIntVar },
	{ COMMAND_DIV_INT_VAR_BY_INT_LVAR, DivIntVarByIntLvar },
	{ COMMAND_DIV_INT_LVAR_BY_INT_VAR, DivIntLvarByIntVar },
	{ COMMAND_DIV_INT_LVAR_BY_INT_LVAR, DivIntLvarByIntLvar },
	{ COMMAND_DIV_FLOAT_VAR_BY_FLOAT_VAR, DivFloatVarByFloatVar },
	{ COMMAND_DIV_FLOAT_VAR_BY_FLOAT_LVAR, DivFloatVarByFloatLvar },
	{ COMMAND_DIV_FLOAT_LVAR_BY_FLOAT_VAR, DivFloatLvarByFloatVar },
	{ COMMAND_DIV_FLOAT_LVAR_BY_FLOAT_LVAR, DivFloatLvarByFloatLvar },
	{ COMMAND_ADD_TIMED_VAL_TO_FLOAT_VAR, AddTimedValToFloatVar },
	{ COMMAND_ADD_TIMED_VAL_TO_FLOAT_LVAR, AddTimedValToFloatLvar },
	{ COMMAND_ADD_TIMED_FLOAT_VAR_TO_FLOAT_VAR, AddTimedFloatVarToFloatVar },
#ifdef FIX_BUGS
	{ COMMAND_ADD_TIMED_FLOAT_VAR_TO_FLOAT_LVAR, AddTimedFloatVarToFloatLvar },
#else
	{ COMMAND_ADD_TIMED_FLOAT_LVAR_TO_FLOAT_VAR, AddTimedFloatVarToFloatLvar },
#endif
#ifdef FIX_BUGS
	{ COMMAND_ADD_TIMED_FLOAT_LVAR_TO_FLOAT_VAR, AddTimedFloatLvarToFloatVar },
#else
	{ COMMAND_ADD_TIMED_FLOAT_VAR_TO_FLOAT_LVAR, AddTimedFloatLvarToFloatVar },
#endif
	{ COMMAND_ADD_TIMED_FLOAT_LVAR_TO_FLOAT_LVAR, AddTimedFloatLvarToFloatLvar },
	{ COMMAND_SUB_TIMED_VAL_FROM_FLOAT_VAR, SubTimedValFromFloatVar },
	{ COMMAND_SUB_TIMED_VAL_FROM_FLOAT_LVAR, SubTimedValFromFloatLvar },
	{ COMMAND_SUB_TIMED_FLOAT_VAR_FROM_FLOAT_VAR, SubTimedFloatVarFromFloatVar },
#ifdef FIX_BUGS // in SA it was fixed by reversing their order in enum
	{ COMMAND_SUB_TIMED_FLOAT_VAR_FROM_FLOAT_LVAR, SubTimedFloatVarFromFloatLvar },
#else
	{ COMMAND_SUB_TIMED_FLOAT_LVAR_FROM_FLOAT_VAR, SubTimedFloatVarFromFloatLvar },
#endif
#ifdef FIX_BUGS
	{ COMMAND_SUB_TIMED_FLOAT_LVAR_FROM_FLOAT_VAR, SubTimedFloatLvarFromFloatVar },
#else
	{ COMMAND_SUB_TIMED_FLOAT_VAR_FROM_FLOAT_LVAR, SubTimedFloatLvarFromFloatVar },
#endif
	{ COMMAND_SUB_TIMED_FLOAT_LVAR_FROM_FLOAT_LVAR, SubTimedFloatLvarFromFloatLvar },
	{ COMMAND_SET_VAR_INT_TO_VAR_INT, SetVarIntToVarInt },
	{ COMMAND_SET_VAR_INT_TO_LVAR_INT, SetVarIntToLvarInt },
	{ COMMAND_SET_LVAR_INT_TO_VAR_INT, SetLvarIntToVarInt },
	{ COMMAND_SET_LVAR_INT_TO_LVAR_INT, SetLvarIntToLvarInt },
	{ COMMAND_SET_VAR_FLOAT_TO_VAR_FLOAT, SetVarFloatToVarFloat },
	{ COMMAND_SET_VAR_FLOAT_TO_LVAR_FLOAT, SetVarFloatToLvarFloat },
	{ COMMAND_SET_LVAR_FLOAT_TO_VAR_FLOAT, SetLvarFloatToVarFloat },
	{ COMMAND_SET_LVAR_FLOAT_TO_LVAR_FLOAT, SetLvarFloatToLvarFloat },
	{ COMMAND_CSET_VAR_INT_TO_VAR_FLOAT, CsetVarIntToVarFloat },
	{ COMMAND_CSET_VAR_INT_TO_LVAR_FLOAT, CsetVarIntToLvarFloat },
	{ COMMAND_CSET_LVAR_INT_TO_VAR_FLOAT, CsetLvarIntToVarFloat },
	{ COMMAND_CSET_LVAR_INT_TO_LVAR_FLOAT, CsetLvarIntToLvarFloat },
	{ COMMAND_CSET_VAR_FLOAT_TO_VAR_INT, CsetVarFloatToVarInt },
	{ COMMAND_CSET_VAR_FLOAT_TO_LVAR_INT, CsetVarFloatToLvarInt },
	{ COMMAND_CSET_LVAR_FLOAT_TO_VAR_INT, CsetLvarFloatToVarInt },
	{ COMMAND_CSET_LVAR_FLOAT_TO_LVAR_INT, CsetLvarFloatToLvarInt },
	{ COMMAND_ABS_VAR_INT, AbsVarInt },
	{ COMMAND_ABS_LVAR_INT, AbsLvarInt },
	{ COMMAND_ABS_VAR_FLOAT, AbsVarFloat },
	{ COMMAND_ABS_LVAR_FLOAT, AbsLvarFloat },
	{ COMMAND_GENERATE_RANDOM_FLOAT, GenerateRandomFloat },
	{ COMMAND_GENERATE_RANDOM_INT, GenerateRandomInt },
	{ COMMAND_CREATE_CHAR, CreateChar },
	{ COMMAND_DELETE_CHAR, DeleteChar },
	{ COMMAND_CHAR_WANDER_DIR, CharWanderDir },
	/* Not implemented.
	case COMMAND_CHAR_WANDER_RANGE:
	*/
	{ COMMAND_CHAR_FOLLOW_PATH, CharFollowPath },
	{ COMMAND_CHAR_SET_IDLE, CharSetIdle },
	{ COMMAND_GET_CHAR_COORDINATES, GetCharCoordinates },
	{ COMMAND_SET_CHAR_COORDINATES, SetCharCoordinates },
	{ COMMAND_IS_CHAR_STILL_ALIVE, IsCharStillAlive },
	{ COMMAND_IS_CHAR_IN_AREA_2D, IsCharInArea2d },
	{ COMMAND_IS_CHAR_IN_AREA_3D, IsCharInArea3d },
	{ COMMAND_CREATE_CAR, CreateCar },
	{ COMMAND_DELETE_CAR, DeleteCar },
	{ COMMAND_CAR_GOTO_COORDINATES, CarGotoCoordinates },
	{ COMMAND_CAR_WANDER_RANDOMLY, CarWanderRandomly },
	{ COMMAND_CAR_SET_IDLE, CarSetIdle },
	{ COMMAND_GET_CAR_COORDINATES, GetCarCoordinates },
	{ COMMAND_SET_CAR_COORDINATES, SetCarCoordinates },
	{ COMMAND_IS_CAR_STILL_ALIVE, IsCarStillAlive },
	{ COMMAND_SET_CAR_CRUISE_SPEED, SetCarCruiseSpeed },
	{ COMMAND_SET_CAR_DRIVING_STYLE, SetCarDrivingStyle },
	{ COMMAND_SET_CAR_MISSION, SetCarMission },
	{ COMMAND_IS_CAR_IN_AREA_2D, IsCarInArea2d },
	{ COMMAND_IS_CAR_IN_AREA_3D, IsCarInArea3d },
	{ COMMAND_SPECIAL_0, RefuseSpecialCommand },
	{ COMMAND_SPECIAL_1, RefuseSpecialCommand },
	{ COMMAND_SPECIAL_2, RefuseSpecialCommand },
	{ COMMAND_SPECIAL_3, RefuseSpecialCommand },
	{ COMMAND_SPECIAL_4, RefuseSpecialCommand },
	{ COMMAND_SPECIAL_5, RefuseSpecialCommand },
	{ COMMAND_SPECIAL_6, RefuseSpecialCommand },
	{ COMMAND_SPECIAL_7, RefuseSpecialCommand },
	{ COMMAND_PRINT_BIG, PrintBig },
	{ COMMAND_PRINT, Print },
	{ COMMAND_PRINT_NOW, PrintNow },
	{ COMMAND_PRINT_SOON, PrintSoon },
	{ COMMAND_CLEAR_PRINTS, ClearPrints },
	{ COMMAND_GET_TIME_OF_DAY, GetTimeOfDay },
	{ COMMAND_SET_TIME_OF_DAY, SetTimeOfDay },
	{ COMMAND_GET_MINUTES_TO_TIME_OF_DAY, GetMinutesToTimeOfDay },
	{ COMMAND_IS_POINT_ON_SCREEN, IsPointOnScreen },
	{ COMMAND_DEBUG_ON, DebugOn },
	{ COMMAND_DEBUG_OFF, DebugOff },
	{ COMMAND_RETURN_TRUE, ReturnTrue },
	{ COMMAND_RETURN_FALSE, ReturnFalse },
	/* Special command only used by compiler.
	case COMMAND_VAR_INT:
	*/
};

static int8
RunCommand(CRunningScript *script, int32 command)
{
	for (const CommandHandler &handler : Handlers) {
		if (handler.command == command)
			return handler.run(script, command);
	}
	script_assert(0);
	return -1;
}

int8 CRunningScript::ProcessCommands100To199(int32 command)
{
	return RunCommand(this, command);
}
