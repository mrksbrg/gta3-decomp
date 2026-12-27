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
CleanUpAfterMission(CRunningScript *script, int32 handle, uint8 type)
{
	if (script->m_bIsMissionScript)
		CTheScripts::MissionCleanUp.AddEntityToList(handle, type);
}

static void
DontCleanUpAfterMission(CRunningScript *script, int32 handle, uint8 type)
{
	if (script->m_bIsMissionScript)
		CTheScripts::MissionCleanUp.RemoveEntityFromList(handle, type);
}

static void
LeaveVehicle(CPed *ped)
{
	if (ped->InVehicle()) {
		if (ped->m_pMyVehicle->pDriver == ped) {
			ped->m_pMyVehicle->RemoveDriver();
			ped->m_pMyVehicle->SetStatus(STATUS_ABANDONED);
			if (ped->m_pMyVehicle->m_nDoorLock == CARLOCK_LOCKED_INITIALLY)
				ped->m_pMyVehicle->m_nDoorLock = CARLOCK_UNLOCKED;
			if (ped->m_nPedType == PEDTYPE_COP && ped->m_pMyVehicle->IsLawEnforcementVehicle())
				ped->m_pMyVehicle->ChangeLawEnforcerState(0);
		}
		else {
			ped->m_pMyVehicle->RemovePassenger(ped);
		}
	}
}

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

int8 CRunningScript::SetCarCoordinates()
{
	CollectParameters(&m_nIp, 4);
	CVehicle* car = CPools::GetVehiclePool()->GetAt(ScriptParams[0]);
	script_assert(car);
	CVector pos = *(CVector*)&ScriptParams[1];
	PutOnGroundIfNoHeight(pos);
	pos.z += car->GetDistanceFromCentreOfMassToBaseOfModel();
	car->SetIsStatic(false);
	/* Again weird usage of virtual functions. */
	if (car->IsBoat()) {
		car->Teleport(pos);
		CTheScripts::ClearSpaceForMissionEntity(pos, car);
	}
	else {
		car->Teleport(pos);
		CTheScripts::ClearSpaceForMissionEntity(pos, car);
		/* May the following be inlined CCarCtrl function? */
		switch (car->AutoPilot.m_nCarMission) {
		case MISSION_CRUISE:
			CCarCtrl::JoinCarWithRoadSystem(car);
			break;
		case MISSION_RAMPLAYER_FARAWAY:
		case MISSION_RAMPLAYER_CLOSE:
		case MISSION_BLOCKPLAYER_FARAWAY:
		case MISSION_BLOCKPLAYER_CLOSE:
		case MISSION_BLOCKPLAYER_HANDBRAKESTOP:
			CCarCtrl::JoinCarWithRoadSystemGotoCoors(car, FindPlayerCoors(), false);
			break;
		case MISSION_GOTOCOORDS:
		case MISSION_GOTOCOORDS_STRAIGHT:
			CCarCtrl::JoinCarWithRoadSystemGotoCoors(car, car->AutoPilot.m_vecDestinationCoors, false);
			break;
		case MISSION_GOTOCOORDS_ACCURATE:
		case MISSION_GOTO_COORDS_STRAIGHT_ACCURATE:
			CCarCtrl::JoinCarWithRoadSystemGotoCoors(car, car->AutoPilot.m_vecDestinationCoors, false);
			break;
		case MISSION_RAMCAR_FARAWAY:
		case MISSION_RAMCAR_CLOSE:
		case MISSION_BLOCKCAR_FARAWAY:
		case MISSION_BLOCKCAR_CLOSE:
		case MISSION_BLOCKCAR_HANDBRAKESTOP:
			CCarCtrl::JoinCarWithRoadSystemGotoCoors(car, car->AutoPilot.m_pTargetCar->GetPosition(), false);
			break;
		default:
			break;
		}
	}
	return 0;
}

int8 CRunningScript::CreateChar()
{
	CollectParameters(&m_nIp, 5);
	switch (ScriptParams[1]) {
	case MI_COP:
		if (ScriptParams[0] == PEDTYPE_COP)
			ScriptParams[1] = COP_STREET;
		break;
	case MI_SWAT:
		if (ScriptParams[0] == PEDTYPE_COP)
			ScriptParams[1] = COP_SWAT;
		break;
	case MI_FBI:
		if (ScriptParams[0] == PEDTYPE_COP)
			ScriptParams[1] = COP_FBI;
		break;
	case MI_ARMY:
		if (ScriptParams[0] == PEDTYPE_COP)
			ScriptParams[1] = COP_ARMY;
		break;
	case MI_MEDIC:
		if (ScriptParams[0] == PEDTYPE_EMERGENCY)
			ScriptParams[1] = PEDTYPE_EMERGENCY;
		break;
	case MI_FIREMAN:
		if (ScriptParams[0] == PEDTYPE_FIREMAN)
			ScriptParams[1] = PEDTYPE_FIREMAN;
		break;
	default:
		break;
	}
	CPed* ped;
	if (ScriptParams[0] == PEDTYPE_COP)
		ped = new CCopPed((eCopType)ScriptParams[1]);
	else if (ScriptParams[0] == PEDTYPE_EMERGENCY || ScriptParams[0] == PEDTYPE_FIREMAN)
		ped = new CEmergencyPed(ScriptParams[1]);
	else
		ped = new CCivilianPed((ePedType)ScriptParams[0], ScriptParams[1]);
	ped->CharCreatedBy = MISSION_CHAR;
	ped->bRespondsToThreats = false;
	ped->bAllowMedicsToReviveMe = false;
	CVector pos = *(CVector*)&ScriptParams[2];
	PutOnGroundIfNoHeight(pos);
	pos.z += 1.0f;
	ped->SetPosition(pos);
	ped->SetOrientation(0.0f, 0.0f, 0.0f);
	CTheScripts::ClearSpaceForMissionEntity(pos, ped);
	CWorld::Add(ped);
	ped->m_nZoneLevel = CTheZones::GetLevelFromPosition(&pos);
	CPopulation::ms_nTotalMissionPeds++;
	ScriptParams[0] = CPools::GetPedPool()->GetIndex(ped);
	StoreParameters(&m_nIp, 1);
	CleanUpAfterMission(this, ScriptParams[0], CLEANUP_CHAR);
	return 0;
}

int8 CRunningScript::SetCharCoordinates(int32 command)
{
	CollectParameters(&m_nIp, 4);
	CPed* ped = CPools::GetPedPool()->GetAt(ScriptParams[0]);
	script_assert(ped);
	CVehicle* vehicle;
	vehicle = FindVehicleOfPed(ped);
	CVector pos = *(CVector*)&ScriptParams[1];
	PutOnGroundIfNoHeight(pos);
	/* The following block was once again written
	 * by someone not familiar with virtual functions.
	 * It doesn't require any ifs at all.
	 * To keep as close to original as possible, I'll keep it.
	 * Maybe there was more commented out/debug
	 * stuff, but I doubt it.
	 */
	if (!vehicle) {
		pos.z += ped->GetDistanceFromCentreOfMassToBaseOfModel();
		ped->Teleport(pos);
		CTheScripts::ClearSpaceForMissionEntity(pos, ped);
	}
	else if (vehicle->IsBoat()) {
		pos.z += vehicle->GetDistanceFromCentreOfMassToBaseOfModel();
		vehicle->Teleport(pos);
		CTheScripts::ClearSpaceForMissionEntity(pos, vehicle);
	}
	else {
		pos.z += vehicle->GetDistanceFromCentreOfMassToBaseOfModel();
		vehicle->Teleport(pos);
		CTheScripts::ClearSpaceForMissionEntity(pos, vehicle);
	}
	/* Short version of this command.
	 *
	 * CollectParameters(&m_nIp, 4);
	 * CPed* ped = CPools::GetPedPool()->GetAt(ScriptParams[0]);
	 * script_assert(ped);
	 * CEntity* entityToMove = ped->bInVehicle ? ped->m_pMyVehicle : ped;
	 * CVector pos = *(CVector*)&ScriptParams[1];
	 * if (pos.z <= MAP_Z_LOW_LIMIT)
	 *	pos.z = CWorld::FindGroundZForCoord(pos.x, pos.y);
	 * pos.z += entityToMove->GetDistanceFromCentreOfMassToBaseOfModel();
	 * entityToMove->Teleport(pos);
	 * CTheScripts::ClearSpaceForMissionEntity(pos, entityToMove);
	 *
	 */
	return 0;
}

int8 CRunningScript::CreateCar()
{
	CollectParameters(&m_nIp, 4);
	int32 handle;
	if (CModelInfo::IsBoatModel(ScriptParams[0])) {
		CBoat* boat = new CBoat(ScriptParams[0], MISSION_VEHICLE);
		CVector pos = *(CVector*)&ScriptParams[1];
		PutOnGroundIfNoHeight(pos);
		pos.z += boat->GetDistanceFromCentreOfMassToBaseOfModel();
		boat->SetPosition(pos);
		CTheScripts::ClearSpaceForMissionEntity(pos, boat);
		boat->SetStatus(STATUS_ABANDONED);
		boat->bIsLocked = true;
		boat->AutoPilot.m_nCarMission = MISSION_NONE;
		boat->AutoPilot.m_nTempAction = TEMPACT_NONE; /* Animation ID? */
		boat->AutoPilot.m_nCruiseSpeed = boat->AutoPilot.m_fMaxTrafficSpeed = 20.0f;
		CWorld::Add(boat);
		handle = CPools::GetVehiclePool()->GetIndex(boat);
	}
	else {
		CVehicle* car;
		if (!CModelInfo::IsBikeModel(ScriptParams[0]))
			car = new CAutomobile(ScriptParams[0], MISSION_VEHICLE);
		CVector pos = *(CVector*)&ScriptParams[1];
		PutOnGroundIfNoHeight(pos);
		pos.z += car->GetDistanceFromCentreOfMassToBaseOfModel();
		car->SetPosition(pos);
		CTheScripts::ClearSpaceForMissionEntity(pos, car);
		car->SetStatus(STATUS_ABANDONED);
		car->bIsLocked = true;
		CCarCtrl::JoinCarWithRoadSystem(car);
		car->AutoPilot.m_nCarMission = MISSION_NONE;
		car->AutoPilot.m_nTempAction = TEMPACT_NONE; /* Animation ID? */
		car->AutoPilot.m_nDrivingStyle = DRIVINGSTYLE_STOP_FOR_CARS;
		car->AutoPilot.m_nCruiseSpeed = car->AutoPilot.m_fMaxTrafficSpeed = 9.0f;
		car->AutoPilot.m_nCurrentLane = car->AutoPilot.m_nNextLane = 0;
		car->bEngineOn = false;
		car->m_nZoneLevel = CTheZones::GetLevelFromPosition(&pos);
		car->bHasBeenOwnedByPlayer = true;
		CWorld::Add(car);
		handle = CPools::GetVehiclePool()->GetIndex(car);
	}
	ScriptParams[0] = handle;
	StoreParameters(&m_nIp, 1);
	CleanUpAfterMission(this, handle, CLEANUP_CAR);
	return 0;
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
		UpdateCompareFlag(ped->m_pMyVehicle->IsWithinArea(x1, y1, z1, x2, y2, z2));
	else
		UpdateCompareFlag(ped->IsWithinArea(x1, y1, z1, x2, y2, z2));
	if (ScriptParams[7])
		CTheScripts::HighlightImportantArea((uintptr)this + m_nIp, { x1, y1, x2, y2 }, (z1 + z2) / 2);
	if (CTheScripts::DbgFlag)
		CTheScripts::DrawDebugCube(x1, y1, z1, x2, y2, z2);
	return 0;
}

int8 CRunningScript::SetCarCruiseSpeed()
{
	CollectParameters(&m_nIp, 2);
	CVehicle* car = CPools::GetVehiclePool()->GetAt(ScriptParams[0]);
	script_assert(car);
#if defined MISSION_REPLAY && defined SIMPLIER_MISSIONS
	car->AutoPilot.m_nCruiseSpeed = *(float*)&ScriptParams[1];
	if (missionRetryScriptIndex == 40 && car->GetModelIndex() == MI_CHEETAH) // Turismo
		car->AutoPilot.m_nCruiseSpeed = 8 * car->AutoPilot.m_nCruiseSpeed / 10;
	car->AutoPilot.m_nCruiseSpeed = Min(car->AutoPilot.m_nCruiseSpeed, 60.0f * car->pHandling->Transmission.fMaxCruiseVelocity);
#else
	car->AutoPilot.m_nCruiseSpeed = Min(*(float*)&ScriptParams[1], 60.0f * car->pHandling->Transmission.fMaxCruiseVelocity);
#endif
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
	UpdateCompareFlag(vehicle->IsWithinArea(x1, y1, z1, x2, y2, z2));
	if (ScriptParams[7])
		CTheScripts::HighlightImportantArea((uintptr)this + m_nIp, { x1, y1, x2, y2 }, (z1 + z2) / 2);
	if (CTheScripts::DbgFlag)
		CTheScripts::DrawDebugCube(x1, y1, z1, x2, y2, z2);
	return 0;
}

int8 CRunningScript::CharWanderDir()
{
	CollectParameters(&m_nIp, 2);
	CPed* ped = CPools::GetPedPool()->GetAt(ScriptParams[0]);
	script_assert(ped);
	ped->ClearAll();
	int8 path = ScriptParams[1];
	if (ScriptParams[1] < 0 || ScriptParams[1] > 7)
		// Max number GetRandomNumberInRange returns is max-1
#ifdef FIX_BUGS
		path = CGeneral::GetRandomNumberInRange(0, 8);
#else
		path = CGeneral::GetRandomNumberInRange(0, 7);
#endif
	ped->SetWanderPath(path);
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

int8 CRunningScript::IsCarStillAlive()
{
	CollectParameters(&m_nIp, 1);
	CVehicle* car = CPools::GetVehiclePool()->GetAt(ScriptParams[0]);
	UpdateCompareFlag(car && car->GetStatus() != STATUS_WRECKED && (car->IsBoat() || !car->bIsInWater));
	return 0;
}

int8 CRunningScript::PrintBig()
{
	wchar* key = TheText.Get((char*)&CTheScripts::ScriptSpace[m_nIp]);
#ifdef MISSION_REPLAY
	if (strcmp((char*)&CTheScripts::ScriptSpace[m_nIp], "M_FAIL") == 0 && CanAllowMissionReplay())
		AllowMissionReplay = MISSION_RETRY_STAGE_WAIT_FOR_SCRIPT_TO_TERMINATE;
#endif
	m_nIp += KEY_LENGTH_IN_SCRIPT;
	CollectParameters(&m_nIp, 2);
	CMessages::AddBigMessage(key, ScriptParams[0], ScriptParams[1] - 1);
	return 0;
}

int8 CRunningScript::CarGotoCoordinates()
{
	CollectParameters(&m_nIp, 4);
	CVehicle* car = CPools::GetVehiclePool()->GetAt(ScriptParams[0]);
	script_assert(car);
	CVector pos = *(CVector*)&ScriptParams[1];
	PutOnGroundIfNoHeight(pos);
	pos.z += car->GetDistanceFromCentreOfMassToBaseOfModel();
	if (CCarCtrl::JoinCarWithRoadSystemGotoCoors(car, pos, false))
		car->AutoPilot.m_nCarMission = MISSION_GOTOCOORDS_STRAIGHT;
	else
		car->AutoPilot.m_nCarMission = MISSION_GOTOCOORDS;
	car->SetStatus(STATUS_PHYSICS);
	car->bEngineOn = true;
	car->AutoPilot.m_nCruiseSpeed = Max(6, car->AutoPilot.m_nCruiseSpeed);
	car->AutoPilot.m_nAntiReverseTimer = CTimer::GetTimeInMilliseconds();
	return 0;
}

int8 CRunningScript::GetCharCoordinates()
{
	CollectParameters(&m_nIp, 1);
	CPed* ped = CPools::GetPedPool()->GetAt(ScriptParams[0]);
	script_assert(ped);
	CVehicle* vehicle;
	CVector pos;
	/* Seems a bit clumsy but I'll leave original flow */
	vehicle = FindVehicleOfPed(ped);
	if (vehicle)
		pos = vehicle->GetPosition();
	else
		pos = ped->GetPosition();
	*(CVector*)&ScriptParams[0] = pos;
	StoreParameters(&m_nIp, 3);
	return 0;
}

int8 CRunningScript::IsCharStillAlive()
{
	CollectParameters(&m_nIp, 1);
	CPed* ped = CPools::GetPedPool()->GetAt(ScriptParams[0]);
	UpdateCompareFlag(ped && ped->GetPedState() != PED_DEAD && ped->GetPedState() != PED_DIE);
	return 0;
}

int8 CRunningScript::DeleteChar()
{
	CollectParameters(&m_nIp, 1);
	CPed* ped = CPools::GetPedPool()->GetAt(ScriptParams[0]);
	if (ped) {
		LeaveVehicle(ped);
		CWorld::RemoveReferencesToDeletedObject(ped);
		delete ped;
		--CPopulation::ms_nTotalMissionPeds;
	}
	DontCleanUpAfterMission(this, ScriptParams[0], CLEANUP_CHAR);
	return 0;
}

int8 CRunningScript::IsPointOnScreen()
{
	CollectParameters(&m_nIp, 4);
	CVector pos = *(CVector*)&ScriptParams[0];
	if (pos.z <= -100)
		pos.z = CWorld::FindGroundZForCoord(pos.x, pos.y);
	UpdateCompareFlag(TheCamera.IsSphereVisible(pos, *(float*)&ScriptParams[3]));
	return 0;
}

int8 CRunningScript::GenerateRandomFloat()
{
	float* ptr = (float*)GetPointerToScriptVariable(&m_nIp, VAR_GLOBAL);
	CGeneral::GetRandomNumber();
	CGeneral::GetRandomNumber();
	CGeneral::GetRandomNumber(); /* To make it EXTRA random! */
#ifdef FIX_BUGS
	*ptr = CGeneral::GetRandomNumberInRange(0.0f, 1.0f);
#else
	*ptr = CGeneral::GetRandomNumber() / 65536.0f;
	/* Between 0 and 0.5 on PC (oh well...), never used in original script. */
#endif

	return 0;
}

int8 CRunningScript::ProcessCommands100To199(int32 command)
{
	float *fScriptVar1;
	int *nScriptVar1;
	switch (command) {
	case COMMAND_SUB_INT_LVAR_FROM_INT_VAR:
		nScriptVar1 = GetPointerToScriptVariable(&m_nIp, VAR_GLOBAL);
		*nScriptVar1 -= *GetPointerToScriptVariable(&m_nIp, VAR_LOCAL);
		return 0;
	case COMMAND_SUB_INT_VAR_FROM_INT_LVAR:
		nScriptVar1 = GetPointerToScriptVariable(&m_nIp, VAR_LOCAL);
		*nScriptVar1 -= *GetPointerToScriptVariable(&m_nIp, VAR_GLOBAL);
		return 0;
	case COMMAND_SUB_FLOAT_LVAR_FROM_FLOAT_VAR:
		fScriptVar1 = (float*)GetPointerToScriptVariable(&m_nIp, VAR_GLOBAL);
		*fScriptVar1 -= *(float*)GetPointerToScriptVariable(&m_nIp, VAR_LOCAL);
		return 0;
	case COMMAND_SUB_FLOAT_VAR_FROM_FLOAT_LVAR:
		fScriptVar1 = (float*)GetPointerToScriptVariable(&m_nIp, VAR_LOCAL);
		*fScriptVar1 -= *(float*)GetPointerToScriptVariable(&m_nIp, VAR_GLOBAL);
		return 0;
	case COMMAND_MULT_INT_VAR_BY_INT_VAR:
		nScriptVar1 = GetPointerToScriptVariable(&m_nIp, VAR_GLOBAL);
		*nScriptVar1 *= *GetPointerToScriptVariable(&m_nIp, VAR_GLOBAL);
		return 0;
	case COMMAND_MULT_INT_VAR_BY_INT_LVAR:
		nScriptVar1 = GetPointerToScriptVariable(&m_nIp, VAR_GLOBAL);
		*nScriptVar1 *= *GetPointerToScriptVariable(&m_nIp, VAR_LOCAL);
		return 0;
	case COMMAND_MULT_INT_LVAR_BY_INT_VAR:
		nScriptVar1 = GetPointerToScriptVariable(&m_nIp, VAR_LOCAL);
		*nScriptVar1 *= *GetPointerToScriptVariable(&m_nIp, VAR_GLOBAL);
		return 0;
	case COMMAND_MULT_INT_LVAR_BY_INT_LVAR:
		nScriptVar1 = GetPointerToScriptVariable(&m_nIp, VAR_LOCAL);
		*nScriptVar1 *= *GetPointerToScriptVariable(&m_nIp, VAR_LOCAL);
		return 0;
	case COMMAND_MULT_FLOAT_VAR_BY_FLOAT_VAR:
		fScriptVar1 = (float*)GetPointerToScriptVariable(&m_nIp, VAR_GLOBAL);
		*fScriptVar1 *= *(float*)GetPointerToScriptVariable(&m_nIp, VAR_GLOBAL);
		return 0;
	case COMMAND_MULT_FLOAT_VAR_BY_FLOAT_LVAR:
		fScriptVar1 = (float*)GetPointerToScriptVariable(&m_nIp, VAR_GLOBAL);
		*fScriptVar1 *= *(float*)GetPointerToScriptVariable(&m_nIp, VAR_LOCAL);
		return 0;
	case COMMAND_MULT_FLOAT_LVAR_BY_FLOAT_VAR:
		fScriptVar1 = (float*)GetPointerToScriptVariable(&m_nIp, VAR_LOCAL);
		*fScriptVar1 *= *(float*)GetPointerToScriptVariable(&m_nIp, VAR_GLOBAL);
		return 0;
	case COMMAND_MULT_FLOAT_LVAR_BY_FLOAT_LVAR:
		fScriptVar1 = (float*)GetPointerToScriptVariable(&m_nIp, VAR_LOCAL);
		*fScriptVar1 *= *(float*)GetPointerToScriptVariable(&m_nIp, VAR_LOCAL);
		return 0;
	case COMMAND_DIV_INT_VAR_BY_INT_VAR:
		nScriptVar1 = GetPointerToScriptVariable(&m_nIp, VAR_GLOBAL);
		*nScriptVar1 /= *GetPointerToScriptVariable(&m_nIp, VAR_GLOBAL);
		return 0;
	case COMMAND_DIV_INT_VAR_BY_INT_LVAR:
		nScriptVar1 = GetPointerToScriptVariable(&m_nIp, VAR_GLOBAL);
		*nScriptVar1 /= *GetPointerToScriptVariable(&m_nIp, VAR_LOCAL);
		return 0;
	case COMMAND_DIV_INT_LVAR_BY_INT_VAR:
		nScriptVar1 = GetPointerToScriptVariable(&m_nIp, VAR_LOCAL);
		*nScriptVar1 /= *GetPointerToScriptVariable(&m_nIp, VAR_GLOBAL);
		return 0;
	case COMMAND_DIV_INT_LVAR_BY_INT_LVAR:
		nScriptVar1 = GetPointerToScriptVariable(&m_nIp, VAR_LOCAL);
		*nScriptVar1 /= *GetPointerToScriptVariable(&m_nIp, VAR_LOCAL);
		return 0;
	case COMMAND_DIV_FLOAT_VAR_BY_FLOAT_VAR:
		fScriptVar1 = (float*)GetPointerToScriptVariable(&m_nIp, VAR_GLOBAL);
		*fScriptVar1 /= *(float*)GetPointerToScriptVariable(&m_nIp, VAR_GLOBAL);
		return 0;
	case COMMAND_DIV_FLOAT_VAR_BY_FLOAT_LVAR:
		fScriptVar1 = (float*)GetPointerToScriptVariable(&m_nIp, VAR_GLOBAL);
		*fScriptVar1 /= *(float*)GetPointerToScriptVariable(&m_nIp, VAR_LOCAL);
		return 0;
	case COMMAND_DIV_FLOAT_LVAR_BY_FLOAT_VAR:
		fScriptVar1 = (float*)GetPointerToScriptVariable(&m_nIp, VAR_LOCAL);
		*fScriptVar1 /= *(float*)GetPointerToScriptVariable(&m_nIp, VAR_GLOBAL);
		return 0;
	case COMMAND_DIV_FLOAT_LVAR_BY_FLOAT_LVAR:
		fScriptVar1 = (float*)GetPointerToScriptVariable(&m_nIp, VAR_LOCAL);
		*fScriptVar1 /= *(float*)GetPointerToScriptVariable(&m_nIp, VAR_LOCAL);
		return 0;
	case COMMAND_ADD_TIMED_VAL_TO_FLOAT_VAR:
	{
		int32* ptr = GetPointerToScriptVariable(&m_nIp, VAR_GLOBAL);
		CollectParameters(&m_nIp, 1);
		*(float*)ptr += CTimer::GetTimeStep() * *(float*)&ScriptParams[0];
		return 0;
	}
	case COMMAND_ADD_TIMED_VAL_TO_FLOAT_LVAR:
	{
		int32* ptr = GetPointerToScriptVariable(&m_nIp, VAR_LOCAL);
		CollectParameters(&m_nIp, 1);
		*(float*)ptr += CTimer::GetTimeStep() * *(float*)&ScriptParams[0];
		return 0;
	}
	case COMMAND_ADD_TIMED_FLOAT_VAR_TO_FLOAT_VAR:
		fScriptVar1 = (float*)GetPointerToScriptVariable(&m_nIp, VAR_GLOBAL);
		*fScriptVar1 += CTimer::GetTimeStep() * *(float*)GetPointerToScriptVariable(&m_nIp, VAR_GLOBAL);
		return 0;
#ifdef FIX_BUGS
	case COMMAND_ADD_TIMED_FLOAT_VAR_TO_FLOAT_LVAR:
#else
	case COMMAND_ADD_TIMED_FLOAT_LVAR_TO_FLOAT_VAR:
#endif
		fScriptVar1 = (float*)GetPointerToScriptVariable(&m_nIp, VAR_GLOBAL);
		*fScriptVar1 += CTimer::GetTimeStep() * *(float*)GetPointerToScriptVariable(&m_nIp, VAR_LOCAL);
		return 0;
#ifdef FIX_BUGS
	case COMMAND_ADD_TIMED_FLOAT_LVAR_TO_FLOAT_VAR:
#else
	case COMMAND_ADD_TIMED_FLOAT_VAR_TO_FLOAT_LVAR:
#endif
		fScriptVar1 = (float*)GetPointerToScriptVariable(&m_nIp, VAR_LOCAL);
		*fScriptVar1 += CTimer::GetTimeStep() * *(float*)GetPointerToScriptVariable(&m_nIp, VAR_GLOBAL);
		return 0;
	case COMMAND_ADD_TIMED_FLOAT_LVAR_TO_FLOAT_LVAR:
		fScriptVar1 = (float*)GetPointerToScriptVariable(&m_nIp, VAR_LOCAL);
		*fScriptVar1 += CTimer::GetTimeStep() * *(float*)GetPointerToScriptVariable(&m_nIp, VAR_LOCAL);
		return 0;
	case COMMAND_SUB_TIMED_VAL_FROM_FLOAT_VAR:
	{
		int32* ptr = GetPointerToScriptVariable(&m_nIp, VAR_GLOBAL);
		CollectParameters(&m_nIp, 1);
		*(float*)ptr -= CTimer::GetTimeStep() * *(float*)&ScriptParams[0];
		return 0;
	}
	case COMMAND_SUB_TIMED_VAL_FROM_FLOAT_LVAR:
	{
		int32* ptr = GetPointerToScriptVariable(&m_nIp, VAR_LOCAL);
		CollectParameters(&m_nIp, 1);
		*(float*)ptr -= CTimer::GetTimeStep() * *(float*)&ScriptParams[0];
		return 0;
	}
	case COMMAND_SUB_TIMED_FLOAT_VAR_FROM_FLOAT_VAR:
		fScriptVar1 = (float*)GetPointerToScriptVariable(&m_nIp, VAR_GLOBAL);
		*fScriptVar1 -= CTimer::GetTimeStep() * *(float*)GetPointerToScriptVariable(&m_nIp, VAR_GLOBAL);
		return 0;
#ifdef FIX_BUGS // in SA it was fixed by reversing their order in enum
	case COMMAND_SUB_TIMED_FLOAT_VAR_FROM_FLOAT_LVAR:
#else
	case COMMAND_SUB_TIMED_FLOAT_LVAR_FROM_FLOAT_VAR:
#endif
		fScriptVar1 = (float*)GetPointerToScriptVariable(&m_nIp, VAR_GLOBAL);
		*fScriptVar1 -= CTimer::GetTimeStep() * *(float*)GetPointerToScriptVariable(&m_nIp, VAR_LOCAL);
		return 0;
#ifdef FIX_BUGS
	case COMMAND_SUB_TIMED_FLOAT_LVAR_FROM_FLOAT_VAR:
#else
	case COMMAND_SUB_TIMED_FLOAT_VAR_FROM_FLOAT_LVAR:
#endif
		fScriptVar1 = (float*)GetPointerToScriptVariable(&m_nIp, VAR_LOCAL);
		*fScriptVar1 -= CTimer::GetTimeStep() * *(float*)GetPointerToScriptVariable(&m_nIp, VAR_GLOBAL);
		return 0;
	case COMMAND_SUB_TIMED_FLOAT_LVAR_FROM_FLOAT_LVAR:
		fScriptVar1 = (float*)GetPointerToScriptVariable(&m_nIp, VAR_LOCAL);
		*fScriptVar1 -= CTimer::GetTimeStep() * *(float*)GetPointerToScriptVariable(&m_nIp, VAR_LOCAL);
		return 0;
	case COMMAND_SET_VAR_INT_TO_VAR_INT:
	{
		int32* ptr = GetPointerToScriptVariable(&m_nIp, VAR_GLOBAL);
		*ptr = *GetPointerToScriptVariable(&m_nIp, VAR_GLOBAL);
		return 0;
	}
	case COMMAND_SET_VAR_INT_TO_LVAR_INT:
	{
		int32* ptr = GetPointerToScriptVariable(&m_nIp, VAR_GLOBAL);
		*ptr = *GetPointerToScriptVariable(&m_nIp, VAR_LOCAL);
		return 0;
	}
	case COMMAND_SET_LVAR_INT_TO_VAR_INT:
	{
		int32* ptr = GetPointerToScriptVariable(&m_nIp, VAR_LOCAL);
		*ptr = *GetPointerToScriptVariable(&m_nIp, VAR_GLOBAL);
		return 0;
	}
	case COMMAND_SET_LVAR_INT_TO_LVAR_INT:
	{
		int32* ptr = GetPointerToScriptVariable(&m_nIp, VAR_LOCAL);
		*ptr = *GetPointerToScriptVariable(&m_nIp, VAR_LOCAL);
		return 0;
	}
	case COMMAND_SET_VAR_FLOAT_TO_VAR_FLOAT:
	{
		float* ptr = (float*)GetPointerToScriptVariable(&m_nIp, VAR_GLOBAL);
		*ptr = *(float*)GetPointerToScriptVariable(&m_nIp, VAR_GLOBAL);
		return 0;
	}
	case COMMAND_SET_VAR_FLOAT_TO_LVAR_FLOAT:
	{
		float* ptr = (float*)GetPointerToScriptVariable(&m_nIp, VAR_GLOBAL);
		*ptr = *(float*)GetPointerToScriptVariable(&m_nIp, VAR_LOCAL);
		return 0;
	}
	case COMMAND_SET_LVAR_FLOAT_TO_VAR_FLOAT:
	{
		float* ptr = (float*)GetPointerToScriptVariable(&m_nIp, VAR_LOCAL);
		*ptr = *(float*)GetPointerToScriptVariable(&m_nIp, VAR_GLOBAL);
		return 0;
	}
	case COMMAND_SET_LVAR_FLOAT_TO_LVAR_FLOAT:
	{
		float* ptr = (float*)GetPointerToScriptVariable(&m_nIp, VAR_LOCAL);
		*ptr = *(float*)GetPointerToScriptVariable(&m_nIp, VAR_LOCAL);
		return 0;
	}
	case COMMAND_CSET_VAR_INT_TO_VAR_FLOAT:
	{
		int32* ptr = GetPointerToScriptVariable(&m_nIp, VAR_GLOBAL);
		*ptr = *(float*)GetPointerToScriptVariable(&m_nIp, VAR_GLOBAL);
		return 0;
	}
	case COMMAND_CSET_VAR_INT_TO_LVAR_FLOAT:
	{
		int32* ptr = GetPointerToScriptVariable(&m_nIp, VAR_GLOBAL);
		*ptr = *(float*)GetPointerToScriptVariable(&m_nIp, VAR_LOCAL);
		return 0;
	}
	case COMMAND_CSET_LVAR_INT_TO_VAR_FLOAT:
	{
		int32* ptr = GetPointerToScriptVariable(&m_nIp, VAR_LOCAL);
		*ptr = *(float*)GetPointerToScriptVariable(&m_nIp, VAR_GLOBAL);
		return 0;
	}
	case COMMAND_CSET_LVAR_INT_TO_LVAR_FLOAT:
	{
		int32* ptr = GetPointerToScriptVariable(&m_nIp, VAR_LOCAL);
		*ptr = *(float*)GetPointerToScriptVariable(&m_nIp, VAR_LOCAL);
		return 0;
	}
	case COMMAND_CSET_VAR_FLOAT_TO_VAR_INT:
	{
		float* ptr = (float*)GetPointerToScriptVariable(&m_nIp, VAR_GLOBAL);
		*ptr = *GetPointerToScriptVariable(&m_nIp, VAR_GLOBAL);
		return 0;
	}
	case COMMAND_CSET_VAR_FLOAT_TO_LVAR_INT:
	{
		float* ptr = (float*)GetPointerToScriptVariable(&m_nIp, VAR_GLOBAL);
		*ptr = *GetPointerToScriptVariable(&m_nIp, VAR_LOCAL);
		return 0;
	}
	case COMMAND_CSET_LVAR_FLOAT_TO_VAR_INT:
	{
		float* ptr = (float*)GetPointerToScriptVariable(&m_nIp, VAR_LOCAL);
		*ptr = *GetPointerToScriptVariable(&m_nIp, VAR_GLOBAL);
		return 0;
	}
	case COMMAND_CSET_LVAR_FLOAT_TO_LVAR_INT:
	{
		float* ptr = (float*)GetPointerToScriptVariable(&m_nIp, VAR_LOCAL);
		*ptr = *GetPointerToScriptVariable(&m_nIp, VAR_LOCAL);
		return 0;
	}
	case COMMAND_ABS_VAR_INT:
	{
		int32* ptr = GetPointerToScriptVariable(&m_nIp, VAR_GLOBAL);
		*ptr = ABS(*ptr);
		return 0;
	}
	case COMMAND_ABS_LVAR_INT:
	{
		int32* ptr = GetPointerToScriptVariable(&m_nIp, VAR_LOCAL);
		*ptr = ABS(*ptr);
		return 0;
	}
	case COMMAND_ABS_VAR_FLOAT:
	{
		float* ptr = (float*)GetPointerToScriptVariable(&m_nIp, VAR_GLOBAL);
		*ptr = ABS(*ptr);
		return 0;
	}
	case COMMAND_ABS_LVAR_FLOAT:
	{
		float* ptr = (float*)GetPointerToScriptVariable(&m_nIp, VAR_LOCAL);
		*ptr = ABS(*ptr);
		return 0;
	}
	case COMMAND_GENERATE_RANDOM_FLOAT:
		return GenerateRandomFloat();
	case COMMAND_GENERATE_RANDOM_INT:
		*GetPointerToScriptVariable(&m_nIp, VAR_GLOBAL) = CGeneral::GetRandomNumber();
		return 0;
	case COMMAND_CREATE_CHAR:
		return CreateChar();
	case COMMAND_DELETE_CHAR:
		return DeleteChar();
	case COMMAND_CHAR_WANDER_DIR:
		return CharWanderDir();
	/* Not implemented.
	case COMMAND_CHAR_WANDER_RANGE:
	*/
	case COMMAND_CHAR_FOLLOW_PATH:
	{
		CollectParameters(&m_nIp, 4);
		CPed* ped = CPools::GetPedPool()->GetAt(ScriptParams[0]);
		script_assert(ped);
		CVector pos = *(CVector*)&ScriptParams[1];
		PutOnGroundIfNoHeight(pos);
		ped->ClearAll();
		ped->SetFollowPath(pos);
		return 0;
	}
	case COMMAND_CHAR_SET_IDLE:
	{
		CollectParameters(&m_nIp, 1);
		CPed* ped = CPools::GetPedPool()->GetAt(ScriptParams[0]);
		script_assert(ped);
		ped->bScriptObjectiveCompleted = false;
		ped->SetObjective(OBJECTIVE_WAIT_ON_FOOT);
		return 0;
	}
	case COMMAND_GET_CHAR_COORDINATES:
		return GetCharCoordinates();
	case COMMAND_SET_CHAR_COORDINATES:
		return SetCharCoordinates(command);
	case COMMAND_IS_CHAR_STILL_ALIVE:
		return IsCharStillAlive();
	case COMMAND_IS_CHAR_IN_AREA_2D:
		return IsCharInArea2D();
	case COMMAND_IS_CHAR_IN_AREA_3D:
		return IsCharInArea3D();
	case COMMAND_CREATE_CAR:
		return CreateCar();
	case COMMAND_DELETE_CAR:
	{
		CollectParameters(&m_nIp, 1);
		CVehicle* car = CPools::GetVehiclePool()->GetAt(ScriptParams[0]);
		if (car) {
			CWorld::Remove(car);
			CWorld::RemoveReferencesToDeletedObject(car);
			delete car;
		}
		DontCleanUpAfterMission(this, ScriptParams[0], CLEANUP_CAR);
		return 0;
	}
	case COMMAND_CAR_GOTO_COORDINATES:
		return CarGotoCoordinates();
	case COMMAND_CAR_WANDER_RANDOMLY:
	{
		CollectParameters(&m_nIp, 1);
		CVehicle* car = CPools::GetVehiclePool()->GetAt(ScriptParams[0]);
		script_assert(car);
		CCarCtrl::JoinCarWithRoadSystem(car);
		car->AutoPilot.m_nCarMission = MISSION_CRUISE;
		car->bEngineOn = true;
		car->AutoPilot.m_nCruiseSpeed = Max(6, car->AutoPilot.m_nCruiseSpeed);
		car->AutoPilot.m_nAntiReverseTimer = CTimer::GetTimeInMilliseconds();
		return 0;
	}
	case COMMAND_CAR_SET_IDLE:
	{
		CollectParameters(&m_nIp, 1);
		CVehicle* car = CPools::GetVehiclePool()->GetAt(ScriptParams[0]);
		script_assert(car);
		car->AutoPilot.m_nCarMission = MISSION_NONE;
		return 0;
	}
	case COMMAND_GET_CAR_COORDINATES:
	{
		CollectParameters(&m_nIp, 1);
		CVehicle* car = CPools::GetVehiclePool()->GetAt(ScriptParams[0]);
		script_assert(car);
		*(CVector*)&ScriptParams[0] = car->GetPosition();
		StoreParameters(&m_nIp, 3);
		return 0;
	}
	case COMMAND_SET_CAR_COORDINATES:
		return SetCarCoordinates();
	case COMMAND_IS_CAR_STILL_ALIVE:
		return IsCarStillAlive();
	case COMMAND_SET_CAR_CRUISE_SPEED:
		return SetCarCruiseSpeed();
	case COMMAND_SET_CAR_DRIVING_STYLE:
	{
		CollectParameters(&m_nIp, 2);
		CVehicle* car = CPools::GetVehiclePool()->GetAt(ScriptParams[0]);
		script_assert(car);
		car->AutoPilot.m_nDrivingStyle = (uint8)ScriptParams[1];
		return 0;
	}
	case COMMAND_SET_CAR_MISSION:
	{
		CollectParameters(&m_nIp, 2);
		CVehicle* car = CPools::GetVehiclePool()->GetAt(ScriptParams[0]);
		script_assert(car);
		car->AutoPilot.m_nCarMission = (uint8)ScriptParams[1];
		car->AutoPilot.m_nAntiReverseTimer = CTimer::GetTimeInMilliseconds();
		car->bEngineOn = true;
		return 0;
	}
	case COMMAND_IS_CAR_IN_AREA_2D:
		return IsCarInArea2D();
	case COMMAND_IS_CAR_IN_AREA_3D:
		return IsCarInArea3D();
	case COMMAND_SPECIAL_0:
	case COMMAND_SPECIAL_1:
	case COMMAND_SPECIAL_2:
	case COMMAND_SPECIAL_3:
	case COMMAND_SPECIAL_4:
	case COMMAND_SPECIAL_5:
	case COMMAND_SPECIAL_6:
	case COMMAND_SPECIAL_7:
		script_assert(0);
		return 0;
	case COMMAND_PRINT_BIG:
		return PrintBig();
	case COMMAND_PRINT:
	{
		wchar* key = TheText.Get((char*)&CTheScripts::ScriptSpace[m_nIp]);
		m_nIp += KEY_LENGTH_IN_SCRIPT;
		CollectParameters(&m_nIp, 2);
		CMessages::AddMessage(key, ScriptParams[0], ScriptParams[1]);
		return 0;
	}
	case COMMAND_PRINT_NOW:
	{
		wchar* key = TheText.Get((char*)&CTheScripts::ScriptSpace[m_nIp]);
		m_nIp += KEY_LENGTH_IN_SCRIPT;
		CollectParameters(&m_nIp, 2);
		CMessages::AddMessageJumpQ(key, ScriptParams[0], ScriptParams[1]);
		return 0;
	}
	case COMMAND_PRINT_SOON:
	{
		wchar* key = TheText.Get((char*)&CTheScripts::ScriptSpace[m_nIp]);
		m_nIp += KEY_LENGTH_IN_SCRIPT;
		CollectParameters(&m_nIp, 2);
		CMessages::AddMessageSoon(key, ScriptParams[0], ScriptParams[1]);
		return 0;
	}
	case COMMAND_CLEAR_PRINTS:
		CMessages::ClearMessages();
		return 0;
	case COMMAND_GET_TIME_OF_DAY:
		ScriptParams[0] = CClock::GetHours();
		ScriptParams[1] = CClock::GetMinutes();
		StoreParameters(&m_nIp, 2);
		return 0;
	case COMMAND_SET_TIME_OF_DAY:
		CollectParameters(&m_nIp, 2);
		CClock::SetGameClock(ScriptParams[0], ScriptParams[1]);
		return 0;
	case COMMAND_GET_MINUTES_TO_TIME_OF_DAY:
		CollectParameters(&m_nIp, 2);
		ScriptParams[0] = CClock::GetGameClockMinutesUntil(ScriptParams[0], ScriptParams[1]);
		StoreParameters(&m_nIp, 1);
		return 0;
	case COMMAND_IS_POINT_ON_SCREEN:
		return IsPointOnScreen();
	case COMMAND_DEBUG_ON:
		CTheScripts::DbgFlag = true;
		return 0;
	case COMMAND_DEBUG_OFF:
		CTheScripts::DbgFlag = false;
		return 0;
	case COMMAND_RETURN_TRUE:
		UpdateCompareFlag(true);
		return 0;
	case COMMAND_RETURN_FALSE:
		UpdateCompareFlag(false);
		return 0;
	/* Special command only used by compiler.
	case COMMAND_VAR_INT:
	*/
	default:
		script_assert(0);
		break;
	}
	return -1;
}
