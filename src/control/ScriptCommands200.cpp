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
#include "Pools.h"
#include "Population.h"
#include "Remote.h"
#include "Replay.h"
#include "Wanted.h"
#include "Zones.h"

static void
DontCleanUpAfterMission(CRunningScript *script, int32 handle, uint8 type)
{
	if (script->m_bIsMissionScript)
		CTheScripts::MissionCleanUp.RemoveEntityFromList(handle, type);
}

static void
DeleteMissionObject(CObject* pObj)
{
	if (pObj){
		CWorld::Remove(pObj);
		CWorld::RemoveReferencesToDeletedObject(pObj);
		delete pObj;
	}
}

static int8
Andor(CRunningScript *script, int32)
{
	return script->Andor();
}

static int8
LaunchMission(CRunningScript *script, int32)
{
	return script->LaunchMission();
}

static int8
MissionHasFinished(CRunningScript *script, int32)
{
	return script->MissionHasFinished();
}

static int8
StoreCarCharIsIn(CRunningScript *script, int32)
{
	return script->StoreCarCharIsIn();
}

static int8
StoreCarPlayerIsIn(CRunningScript *script, int32)
{
	return script->StoreCarPlayerIsIn();
}

static int8
IsCharInCar(CRunningScript *script, int32)
{
	return script->IsCharInCar();
}

static int8
IsPlayerInCar(CRunningScript *script, int32)
{
	return script->IsPlayerInCar();
}

static int8
IsCharInModel(CRunningScript *script, int32)
{
	return script->IsCharInModel();
}

static int8
IsPlayerInModel(CRunningScript *script, int32)
{
	return script->IsPlayerInModel();
}

static int8
IsCharInAnyCar(CRunningScript *script, int32)
{
	return script->IsCharInAnyCar();
}

static int8
IsPlayerInAnyCar(CRunningScript *script, int32)
{
	return script->IsPlayerInAnyCar();
}

static int8
IsButtonPressed(CRunningScript *script, int32)
{
	return script->IsButtonPressed();
}

static int8
GetPadState(CRunningScript *script, int32)
{
	script->CollectParameters(&script->m_nIp, 1);
	ScriptParams[0] = script->GetPadState(ScriptParams[0], ScriptParams[1]);
	script->StoreParameters(&script->m_nIp, 1);
	return 0;
}

static int8
LocatePlayerAnyMeans2d(CRunningScript *script, int32 command)
{
	script->LocatePlayerCommand(command, &script->m_nIp);
	return 0;
}

static int8
LocatePlayerAnyMeansChar2d(CRunningScript *script, int32 command)
{
	script->LocatePlayerCharCommand(command, &script->m_nIp);
	return 0;
}

static int8
LocateCharAnyMeans2d(CRunningScript *script, int32 command)
{
	script->LocateCharCommand(command, &script->m_nIp);
	return 0;
}

static int8
LocateCharAnyMeansChar2d(CRunningScript *script, int32 command)
{
	script->LocateCharCharCommand(command, &script->m_nIp);
	return 0;
}

static int8
LocatePlayerAnyMeans3d(CRunningScript *script, int32 command)
{
	script->LocatePlayerCommand(command, &script->m_nIp);
	return 0;
}

static int8
LocatePlayerAnyMeansChar3d(CRunningScript *script, int32 command)
{
	script->LocatePlayerCharCommand(command, &script->m_nIp);
	return 0;
}

static int8
LocateCharAnyMeans3d(CRunningScript *script, int32 command)
{
	script->LocateCharCommand(command, &script->m_nIp);
	return 0;
}

static int8
LocateCharAnyMeansChar3d(CRunningScript *script, int32 command)
{
	script->LocateCharCharCommand(command, &script->m_nIp);
	return 0;
}

static int8
CreateObject(CRunningScript *script, int32)
{
	return script->CreateObject();
}

static int8
DeleteObject(CRunningScript *script, int32)
{
	script->CollectParameters(&script->m_nIp, 1);
	CObject* pObj = CPools::GetObjectPool()->GetAt(ScriptParams[0]);
	DeleteMissionObject(pObj);
	DontCleanUpAfterMission(script, ScriptParams[0], CLEANUP_OBJECT);
	return 0;
}

static int8
AddScore(CRunningScript *script, int32)
{
	script->CollectParameters(&script->m_nIp, 2);
	CWorld::Players[ScriptParams[0]].m_nMoney += ScriptParams[1];
	return 0;
}

static int8
IsScoreGreater(CRunningScript *script, int32)
{
	script->CollectParameters(&script->m_nIp, 2);
	script->UpdateCompareFlag(CWorld::Players[ScriptParams[0]].m_nMoney > ScriptParams[1]);
	return 0;
}

static int8
StoreScore(CRunningScript *script, int32)
{
	script->CollectParameters(&script->m_nIp, 1);
	ScriptParams[0] = CWorld::Players[ScriptParams[0]].m_nMoney;
	script->StoreParameters(&script->m_nIp, 1);
	return 0;
}

static int8
GiveRemoteControlledCarToPlayer(CRunningScript *script, int32)
{
	return script->GiveRemoteControlledCarToPlayer();
}

static int8
AlterWantedLevel(CRunningScript *script, int32)
{
	script->CollectParameters(&script->m_nIp, 2);
	CWorld::Players[ScriptParams[0]].m_pPed->SetWantedLevel(ScriptParams[1]);
	return 0;
}

static int8
AlterWantedLevelNoDrop(CRunningScript *script, int32)
{
	script->CollectParameters(&script->m_nIp, 2);
	CWorld::Players[ScriptParams[0]].m_pPed->SetWantedLevelNoDrop(ScriptParams[1]);
	return 0;
}

static int8
IsWantedLevelGreater(CRunningScript *script, int32)
{
	script->CollectParameters(&script->m_nIp, 2);
	script->UpdateCompareFlag(CWorld::Players[ScriptParams[0]].m_pPed->m_pWanted->GetWantedLevel() > ScriptParams[1]);
	return 0;
}

static int8
ClearWantedLevel(CRunningScript *script, int32)
{
	script->CollectParameters(&script->m_nIp, 1);
	CWorld::Players[ScriptParams[0]].m_pPed->SetWantedLevel(0);
	return 0;
}

static int8
SetDeatharrestState(CRunningScript *script, int32)
{
	script->CollectParameters(&script->m_nIp, 1);
	script->m_bDeatharrestEnabled = (ScriptParams[0] == 1);
	return 0;
}

static int8
HasDeatharrestBeenExecuted(CRunningScript *script, int32)
{
	script->UpdateCompareFlag(script->m_bDeatharrestExecuted);
	return 0;
}

static int8
AddAmmoToPlayer(CRunningScript *script, int32)
{
	script->CollectParameters(&script->m_nIp, 3);
	CWorld::Players[ScriptParams[0]].m_pPed->GrantAmmo((eWeaponType)ScriptParams[1], ScriptParams[2]);
	return 0;
}

static int8
AddAmmoToChar(CRunningScript *script, int32)
{
	script->CollectParameters(&script->m_nIp, 3);
	CPed* pPed = CPools::GetPedPool()->GetAt(ScriptParams[0]);
	script_assert(pPed);
	pPed->GrantAmmo((eWeaponType)ScriptParams[1], ScriptParams[2]);
	return 0;
}

static int8
IsPlayerDead(CRunningScript *script, int32)
{
	script->CollectParameters(&script->m_nIp, 1);
	script->UpdateCompareFlag(CWorld::Players[ScriptParams[0]].m_WBState == WBSTATE_WASTED);
	return 0;
}

static int8
IsCharDead(CRunningScript *script, int32)
{
	return script->IsCharDead();
}

static int8
IsCarDead(CRunningScript *script, int32)
{
	return script->IsCarDead();
}

static int8
SetCharThreatSearch(CRunningScript *script, int32)
{
	script->CollectParameters(&script->m_nIp, 2);
	CPed* pPed = CPools::GetPedPool()->GetAt(ScriptParams[0]);
	script_assert(pPed);
	pPed->m_fearFlags |= ScriptParams[1];
	return 0;
}

static int8
SetCharObjNoObj(CRunningScript *script, int32)
{
	return script->SetCharObjNoObj();
}

static int8
IsPlayerInZone(CRunningScript *script, int32)
{
	return script->IsPlayerInZone();
}

static int8
IsPlayerPressingHorn(CRunningScript *script, int32)
{
	return script->IsPlayerPressingHorn();
}

static int8
HasCharSpottedPlayer(CRunningScript *script, int32)
{
	script->CollectParameters(&script->m_nIp, 2);
	CPed* pPed = CPools::GetPedPool()->GetAt(ScriptParams[0]);
	script_assert(pPed);
	script->UpdateCompareFlag(pPed->OurPedCanSeeThisOne(CWorld::Players[ScriptParams[1]].m_pPed));
	return 0;
}

static int8
IsCharObjectivePassed(CRunningScript *script, int32)
{
	script->CollectParameters(&script->m_nIp, 1);
	CPed* pPed = CPools::GetPedPool()->GetAt(ScriptParams[0]);
	script_assert(pPed);
	script->UpdateCompareFlag(pPed->bScriptObjectiveCompleted);
	return 0;
}

static int8
CreateCharInsideCar(CRunningScript *script, int32)
{
	return script->CreateCharInsideCar();
}

static int8
WarpPlayerFromCarToCoord(CRunningScript *script, int32)
{
	return script->WarpPlayerFromCarToCoord();
}

struct CommandHandler
{
	int32 command;
	int8 (*run)(CRunningScript *script, int32 command);
};

static const CommandHandler Handlers[] = {
	/* Special commands.
	case COMMAND_VAR_FLOAT:
	case COMMAND_LVAR_INT:
	case COMMAND_LVAR_FLOAT:
	case COMMAND_LBRACKET:
	case COMMAND_RBRACKET:
	case COMMAND_REPEAT:
	case COMMAND_ENDREPEAT:
	case COMMAND_IF:
	case COMMAND_IFNOT:
	case COMMAND_ELSE:
	case COMMAND_ENDIF:
	case COMMAND_WHILE:
	case COMMAND_WHILENOT:
	case COMMAND_ENDWHILE:
	*/
	{ COMMAND_ANDOR, Andor },
	{ COMMAND_LAUNCH_MISSION, LaunchMission },
	{ COMMAND_MISSION_HAS_FINISHED, MissionHasFinished },
	{ COMMAND_STORE_CAR_CHAR_IS_IN, StoreCarCharIsIn },
	{ COMMAND_STORE_CAR_PLAYER_IS_IN, StoreCarPlayerIsIn },
	{ COMMAND_IS_CHAR_IN_CAR, IsCharInCar },
	{ COMMAND_IS_PLAYER_IN_CAR, IsPlayerInCar },
	{ COMMAND_IS_CHAR_IN_MODEL, IsCharInModel },
	{ COMMAND_IS_PLAYER_IN_MODEL, IsPlayerInModel },
	{ COMMAND_IS_CHAR_IN_ANY_CAR, IsCharInAnyCar },
	{ COMMAND_IS_PLAYER_IN_ANY_CAR, IsPlayerInAnyCar },
	{ COMMAND_IS_BUTTON_PRESSED, IsButtonPressed },
	{ COMMAND_GET_PAD_STATE, GetPadState },
	{ COMMAND_LOCATE_PLAYER_ANY_MEANS_2D, LocatePlayerAnyMeans2d },
	{ COMMAND_LOCATE_PLAYER_ON_FOOT_2D, LocatePlayerAnyMeans2d },
	{ COMMAND_LOCATE_PLAYER_IN_CAR_2D, LocatePlayerAnyMeans2d },
	{ COMMAND_LOCATE_STOPPED_PLAYER_ANY_MEANS_2D, LocatePlayerAnyMeans2d },
	{ COMMAND_LOCATE_STOPPED_PLAYER_ON_FOOT_2D, LocatePlayerAnyMeans2d },
	{ COMMAND_LOCATE_STOPPED_PLAYER_IN_CAR_2D, LocatePlayerAnyMeans2d },
	{ COMMAND_LOCATE_PLAYER_ANY_MEANS_CHAR_2D, LocatePlayerAnyMeansChar2d },
	{ COMMAND_LOCATE_PLAYER_ON_FOOT_CHAR_2D, LocatePlayerAnyMeansChar2d },
	{ COMMAND_LOCATE_PLAYER_IN_CAR_CHAR_2D, LocatePlayerAnyMeansChar2d },
	{ COMMAND_LOCATE_CHAR_ANY_MEANS_2D, LocateCharAnyMeans2d },
	{ COMMAND_LOCATE_CHAR_ON_FOOT_2D, LocateCharAnyMeans2d },
	{ COMMAND_LOCATE_CHAR_IN_CAR_2D, LocateCharAnyMeans2d },
	{ COMMAND_LOCATE_STOPPED_CHAR_ANY_MEANS_2D, LocateCharAnyMeans2d },
	{ COMMAND_LOCATE_STOPPED_CHAR_ON_FOOT_2D, LocateCharAnyMeans2d },
	{ COMMAND_LOCATE_STOPPED_CHAR_IN_CAR_2D, LocateCharAnyMeans2d },
	{ COMMAND_LOCATE_CHAR_ANY_MEANS_CHAR_2D, LocateCharAnyMeansChar2d },
	{ COMMAND_LOCATE_CHAR_ON_FOOT_CHAR_2D, LocateCharAnyMeansChar2d },
	{ COMMAND_LOCATE_CHAR_IN_CAR_CHAR_2D, LocateCharAnyMeansChar2d },
	{ COMMAND_LOCATE_PLAYER_ANY_MEANS_3D, LocatePlayerAnyMeans3d },
	{ COMMAND_LOCATE_PLAYER_ON_FOOT_3D, LocatePlayerAnyMeans3d },
	{ COMMAND_LOCATE_PLAYER_IN_CAR_3D, LocatePlayerAnyMeans3d },
	{ COMMAND_LOCATE_STOPPED_PLAYER_ANY_MEANS_3D, LocatePlayerAnyMeans3d },
	{ COMMAND_LOCATE_STOPPED_PLAYER_ON_FOOT_3D, LocatePlayerAnyMeans3d },
	{ COMMAND_LOCATE_STOPPED_PLAYER_IN_CAR_3D, LocatePlayerAnyMeans3d },
	{ COMMAND_LOCATE_PLAYER_ANY_MEANS_CHAR_3D, LocatePlayerAnyMeansChar3d },
	{ COMMAND_LOCATE_PLAYER_ON_FOOT_CHAR_3D, LocatePlayerAnyMeansChar3d },
	{ COMMAND_LOCATE_PLAYER_IN_CAR_CHAR_3D, LocatePlayerAnyMeansChar3d },
	{ COMMAND_LOCATE_CHAR_ANY_MEANS_3D, LocateCharAnyMeans3d },
	{ COMMAND_LOCATE_CHAR_ON_FOOT_3D, LocateCharAnyMeans3d },
	{ COMMAND_LOCATE_CHAR_IN_CAR_3D, LocateCharAnyMeans3d },
	{ COMMAND_LOCATE_STOPPED_CHAR_ANY_MEANS_3D, LocateCharAnyMeans3d },
	{ COMMAND_LOCATE_STOPPED_CHAR_ON_FOOT_3D, LocateCharAnyMeans3d },
	{ COMMAND_LOCATE_STOPPED_CHAR_IN_CAR_3D, LocateCharAnyMeans3d },
	{ COMMAND_LOCATE_CHAR_ANY_MEANS_CHAR_3D, LocateCharAnyMeansChar3d },
	{ COMMAND_LOCATE_CHAR_ON_FOOT_CHAR_3D, LocateCharAnyMeansChar3d },
	{ COMMAND_LOCATE_CHAR_IN_CAR_CHAR_3D, LocateCharAnyMeansChar3d },
	{ COMMAND_CREATE_OBJECT, CreateObject },
	{ COMMAND_DELETE_OBJECT, DeleteObject },
	{ COMMAND_ADD_SCORE, AddScore },
	{ COMMAND_IS_SCORE_GREATER, IsScoreGreater },
	{ COMMAND_STORE_SCORE, StoreScore },
	{ COMMAND_GIVE_REMOTE_CONTROLLED_CAR_TO_PLAYER, GiveRemoteControlledCarToPlayer },
	{ COMMAND_ALTER_WANTED_LEVEL, AlterWantedLevel },
	{ COMMAND_ALTER_WANTED_LEVEL_NO_DROP, AlterWantedLevelNoDrop },
	{ COMMAND_IS_WANTED_LEVEL_GREATER, IsWantedLevelGreater },
	{ COMMAND_CLEAR_WANTED_LEVEL, ClearWantedLevel },
	{ COMMAND_SET_DEATHARREST_STATE, SetDeatharrestState },
	{ COMMAND_HAS_DEATHARREST_BEEN_EXECUTED, HasDeatharrestBeenExecuted },
	{ COMMAND_ADD_AMMO_TO_PLAYER, AddAmmoToPlayer },
	{ COMMAND_ADD_AMMO_TO_CHAR, AddAmmoToChar },
	/* Not implemented
	case COMMAND_ADD_AMMO_TO_CAR:
	case COMMAND_IS_PLAYER_STILL_ALIVE:
	*/
	{ COMMAND_IS_PLAYER_DEAD, IsPlayerDead },
	{ COMMAND_IS_CHAR_DEAD, IsCharDead },
	{ COMMAND_IS_CAR_DEAD, IsCarDead },
	{ COMMAND_SET_CHAR_THREAT_SEARCH, SetCharThreatSearch },
	/* Not implemented.
	case COMMAND_SET_CHAR_THREAT_REACTION:
	*/
	{ COMMAND_SET_CHAR_OBJ_NO_OBJ, SetCharObjNoObj },
	/* Not implemented.
	case COMMAND_ORDER_DRIVER_OUT_OF_CAR:
	case COMMAND_ORDER_CHAR_TO_DRIVE_CAR:
	case COMMAND_ADD_PATROL_POINT:
	case COMMAND_IS_PLAYER_IN_GANGZONE:
	*/
	{ COMMAND_IS_PLAYER_IN_ZONE, IsPlayerInZone },
	{ COMMAND_IS_PLAYER_PRESSING_HORN, IsPlayerPressingHorn },
	{ COMMAND_HAS_CHAR_SPOTTED_PLAYER, HasCharSpottedPlayer },
	/* Not implemented.
	case COMMAND_ORDER_CHAR_TO_BACKDOOR:
	case COMMAND_ADD_CHAR_TO_GANG:
	*/
	{ COMMAND_IS_CHAR_OBJECTIVE_PASSED, IsCharObjectivePassed },
	/* Not implemented.
	case COMMAND_SET_CHAR_DRIVE_AGGRESSION:
	case COMMAND_SET_CHAR_MAX_DRIVESPEED:
	*/
	{ COMMAND_CREATE_CHAR_INSIDE_CAR, CreateCharInsideCar },
	{ COMMAND_WARP_PLAYER_FROM_CAR_TO_COORD, WarpPlayerFromCarToCoord },
	/* Not implemented.
	case COMMAND_MAKE_CHAR_DO_NOTHING:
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

int8 CRunningScript::ProcessCommands200To299(int32 command)
{
	return RunCommand(this, command);
}
