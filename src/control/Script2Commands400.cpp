#include "common.h"

#include "Script.h"
#include "ScriptCommands.h"
#include "CarCtrl.h"
#include "CivilianPed.h"
#include "CopPed.h"
#include "Cranes.h"
#include "EmergencyPed.h"
#include "General.h"
#include "Messages.h"
#include "PedRoutes.h"
#include "Pools.h"
#include "Population.h"
#include "Wanted.h"
#include "Weather.h"
#include "World.h"
#include "Zones.h"
#include "Script2SelectWeapon.h"

static void
TurnPedIfOnFoot(CPed *pPed, CVehicle *pVehicle, float heading)
{
	if (heading > TWOPI)
		heading -= TWOPI;
	if (!pVehicle) {
		pPed->m_fRotationCur = heading;
		pPed->m_fRotationDest = heading;
		pPed->SetHeading(heading);
	}
}

static void
SwapBoundsIfReversed(float &inf, float &sup, int32 infParam, int32 supParam)
{
	if (inf > sup) {
		inf = *(float*)&ScriptParams[infParam];
		sup = *(float*)&ScriptParams[supParam];
	}
}

static void
TurnPedToCoord(CPed *pPed)
{
	CVehicle* pVehicle;
	CVector pos;
	if (pPed->bInVehicle)
		pVehicle = pPed->m_pMyVehicle;
	else
		pVehicle = nil;
	if (pVehicle)
		pos = pVehicle->GetPosition();
	else
		pos = pPed->GetPosition();
	float heading = CGeneral::GetATanOfXY(pos.x - *(float*)&ScriptParams[1], pos.y - *(float*)&ScriptParams[2]);
	heading += HALFPI;
	TurnPedIfOnFoot(pPed, pVehicle, heading);
}

static void
SwitchRoadsOnInArea(void)
{
	float infX = *(float*)&ScriptParams[0];
	float infY = *(float*)&ScriptParams[1];
	float infZ = *(float*)&ScriptParams[2];
	float supX = *(float*)&ScriptParams[3];
	float supY = *(float*)&ScriptParams[4];
	float supZ = *(float*)&ScriptParams[5];
	SwapBoundsIfReversed(infX, supX, 3, 0);
	SwapBoundsIfReversed(infY, supY, 4, 1);
	SwapBoundsIfReversed(infZ, supZ, 5, 2);
	ThePaths.SwitchRoadsOffInArea({ infX, supX, infY, supY, infZ, supZ }, false);
}

static void
ActivateCraneOfScript(void)
{
	float infX = *(float*)&ScriptParams[2];
	float infY = *(float*)&ScriptParams[3];
	float supX = *(float*)&ScriptParams[4];
	float supY = *(float*)&ScriptParams[5];
	SwapBoundsIfReversed(infX, supX, 4, 2);
	SwapBoundsIfReversed(infY, supY, 5, 3);
	CCranes::ActivateCrane(infX, supX, infY, supY,
		*(float*)&ScriptParams[6], *(float*)&ScriptParams[7], *(float*)&ScriptParams[8],
		DEGTORAD(*(float*)&ScriptParams[9]), false, false,
		*(float*)&ScriptParams[0], *(float*)&ScriptParams[1]);
}

static int8
AddUpsidedownCarCheck(CRunningScript *script, int32)
{
	script->CollectParameters(&script->m_nIp, 1);
	CVehicle* pVehicle = CPools::GetVehiclePool()->GetAt(ScriptParams[0]);
	script_assert(pVehicle);
	CTheScripts::UpsideDownCars.AddCarToCheck(ScriptParams[0]);
	return 0;
}

static int8
RemoveUpsidedownCarCheck(CRunningScript *script, int32)
{
	script->CollectParameters(&script->m_nIp, 1);
	CVehicle* pVehicle = CPools::GetVehiclePool()->GetAt(ScriptParams[0]);
	script_assert(pVehicle);
	CTheScripts::UpsideDownCars.RemoveCarFromCheck(ScriptParams[0]);
	return 0;
}

static int8
SetCharObjWaitOnFoot(CRunningScript *script, int32)
{
	return script->SetCharObjWaitOnFoot();
}

static int8
SetCharObjFleeOnFootTillSafe(CRunningScript *script, int32)
{
	script->CollectParameters(&script->m_nIp, 1);
	CPed* pPed = CPools::GetPedPool()->GetAt(ScriptParams[0]);
	script_assert(pPed);
	pPed->bScriptObjectiveCompleted = false;
	pPed->SetObjective(OBJECTIVE_FLEE_CHAR_ON_FOOT_TILL_SAFE);
	return 0;
}

static int8
SetCharObjGuardSpot(CRunningScript *script, int32)
{
	return script->SetCharObjGuardSpot();
}

static int8
SetCharObjGuardArea(CRunningScript *script, int32)
{
	return script->SetCharObjGuardArea();
}

static int8
SetCharObjWaitInCar(CRunningScript *script, int32)
{
	script->CollectParameters(&script->m_nIp, 1);
	CPed* pPed = CPools::GetPedPool()->GetAt(ScriptParams[0]);
	script_assert(pPed);
	pPed->bScriptObjectiveCompleted = false;
	pPed->SetObjective(OBJECTIVE_WAIT_IN_CAR);
	return 0;
}

static int8
IsPlayerInAreaOnFoot2d(CRunningScript *script, int32 command)
{
	script->PlayerInAreaCheckCommand(command, &script->m_nIp);
	return 0;
}

static int8
IsCharInAreaOnFoot2d(CRunningScript *script, int32 command)
{
	script->CharInAreaCheckCommand(command, &script->m_nIp);
	return 0;
}

static int8
IsCarStoppedInArea2d(CRunningScript *script, int32 command)
{
	script->CarInAreaCheckCommand(command, &script->m_nIp);
	return 0;
}

static int8
LocateCar2d(CRunningScript *script, int32 command)
{
	script->LocateCarCommand(command, &script->m_nIp);
	return 0;
}

static int8
GiveWeaponToPlayer(CRunningScript *script, int32)
{
	script->CollectParameters(&script->m_nIp, 3);
	CPlayerPed* pPed = CWorld::Players[ScriptParams[0]].m_pPed;
	script_assert(pPed);
	pPed->m_nSelectedWepSlot = pPed->GiveWeapon((eWeaponType)ScriptParams[1], ScriptParams[2]);
	return 0;
}

static int8
GiveWeaponToChar(CRunningScript *script, int32)
{
	return script->GiveWeaponToChar();
}

static int8
SetPlayerControl(CRunningScript *script, int32)
{
	return script->SetPlayerControl();
}

static int8
ForceWeather(CRunningScript *script, int32)
{
	script->CollectParameters(&script->m_nIp, 1);
	CWeather::ForceWeather(ScriptParams[0]);
	return 0;
}

static int8
ForceWeatherNow(CRunningScript *script, int32)
{
	script->CollectParameters(&script->m_nIp, 1);
	CWeather::ForceWeatherNow(ScriptParams[0]);
	return 0;
}

static int8
ReleaseWeather(CRunningScript *script, int32)
{
	CWeather::ReleaseWeather();
	return 0;
}

static int8
SetCurrentPlayerWeapon(CRunningScript *script, int32)
{
	script->CollectParameters(&script->m_nIp, 2);
	CPlayerPed* pPed = CWorld::Players[ScriptParams[0]].m_pPed;
	SelectWeaponOfPlayer(pPed);
	return 0;
}

static int8
SetCurrentCharWeapon(CRunningScript *script, int32)
{
	script->CollectParameters(&script->m_nIp, 2);
	CPed* pPed = CPools::GetPedPool()->GetAt(ScriptParams[0]);
	SelectWeaponOfPed(pPed);
	return 0;
}

static int8
GetObjectCoordinates(CRunningScript *script, int32)
{
	return script->GetObjectCoordinates();
}

static int8
SetObjectCoordinates(CRunningScript *script, int32)
{
	return script->SetObjectCoordinates();
}

static int8
GetGameTimer(CRunningScript *script, int32)
{
	ScriptParams[0] = CTimer::GetTimeInMilliseconds();
	script->StoreParameters(&script->m_nIp, 1);
	return 0;
}

static int8
TurnCharToFaceCoord(CRunningScript *script, int32)
{
	script->CollectParameters(&script->m_nIp, 4);
	CPed* pPed = CPools::GetPedPool()->GetAt(ScriptParams[0]);
	script_assert(pPed);
	TurnPedToCoord(pPed);
	return 0;
}

static int8
TurnPlayerToFaceCoord(CRunningScript *script, int32)
{
	script->CollectParameters(&script->m_nIp, 4);
	CPed* pPed = CWorld::Players[ScriptParams[0]].m_pPed;
	script_assert(pPed);
	TurnPedToCoord(pPed);
	return 0;
}

static int8
StoreWantedLevel(CRunningScript *script, int32)
{
	script->CollectParameters(&script->m_nIp, 1);
	CPlayerPed* pPed = CWorld::Players[ScriptParams[0]].m_pPed;
	script_assert(pPed);
	ScriptParams[0] = pPed->m_pWanted->GetWantedLevel();
	script->StoreParameters(&script->m_nIp, 1);
	return 0;
}

static int8
IsCarStopped(CRunningScript *script, int32)
{
	return script->IsCarStopped();
}

static int8
MarkCharAsNoLongerNeeded(CRunningScript *script, int32)
{
	return script->MarkCharAsNoLongerNeeded();
}

static int8
MarkCarAsNoLongerNeeded(CRunningScript *script, int32)
{
	return script->MarkCarAsNoLongerNeeded();
}

static int8
MarkObjectAsNoLongerNeeded(CRunningScript *script, int32)
{
	return script->MarkObjectAsNoLongerNeeded();
}

static int8
DontRemoveChar(CRunningScript *script, int32)
{
	script->CollectParameters(&script->m_nIp, 1);
	CPed* pPed = CPools::GetPedPool()->GetAt(ScriptParams[0]);
	script_assert(pPed);
	CTheScripts::MissionCleanUp.RemoveEntityFromList(ScriptParams[0], CLEANUP_CHAR);
	return 0;
}

static int8
DontRemoveCar(CRunningScript *script, int32)
{
	script->CollectParameters(&script->m_nIp, 1);
	CVehicle* pVehicle = CPools::GetVehiclePool()->GetAt(ScriptParams[0]);
	script_assert(pVehicle);
	CTheScripts::MissionCleanUp.RemoveEntityFromList(ScriptParams[0], CLEANUP_CAR);
	return 0;
}

static int8
DontRemoveObject(CRunningScript *script, int32)
{
	return script->DontRemoveObject();
}

static int8
CreateCharAsPassenger(CRunningScript *script, int32)
{
	return script->CreateCharAsPassenger();
}

static int8
SetCharObjKillCharOnFoot(CRunningScript *script, int32)
{
	return script->SetCharObjKillCharOnFoot();
}

static int8
SetCharObjKillPlayerOnFoot(CRunningScript *script, int32)
{
	return script->SetCharObjKillPlayerOnFoot();
}

static int8
SetCharObjKillCharAnyMeans(CRunningScript *script, int32)
{
	return script->SetCharObjKillCharAnyMeans();
}

static int8
SetCharObjKillPlayerAnyMeans(CRunningScript *script, int32)
{
	return script->SetCharObjKillPlayerAnyMeans();
}

static int8
SetCharObjFleeCharOnFootTillSafe(CRunningScript *script, int32)
{
	return script->SetCharObjFleeCharOnFootTillSafe();
}

static int8
SetCharObjFleePlayerOnFootTillSafe(CRunningScript *script, int32)
{
	return script->SetCharObjFleePlayerOnFootTillSafe();
}

static int8
SetCharObjFleeCharOnFootAlways(CRunningScript *script, int32)
{
	return script->SetCharObjFleeCharOnFootAlways();
}

static int8
SetCharObjFleePlayerOnFootAlways(CRunningScript *script, int32)
{
	return script->SetCharObjFleePlayerOnFootAlways();
}

static int8
SetCharObjGotoCharOnFoot(CRunningScript *script, int32)
{
	return script->SetCharObjGotoCharOnFoot();
}

static int8
SetCharObjGotoPlayerOnFoot(CRunningScript *script, int32)
{
	script->CollectParameters(&script->m_nIp, 2);
	CPed* pPed = CPools::GetPedPool()->GetAt(ScriptParams[0]);
	script_assert(pPed);
	CPed* pTarget = CWorld::Players[ScriptParams[1]].m_pPed;
	pPed->bScriptObjectiveCompleted = false;
	pPed->SetObjective(OBJECTIVE_GOTO_CHAR_ON_FOOT, pTarget);
	return 0;
}

static int8
SetCharObjLeaveCar(CRunningScript *script, int32)
{
	return script->SetCharObjLeaveCar();
}

static int8
SetCharObjEnterCarAsPassenger(CRunningScript *script, int32)
{
	return script->SetCharObjEnterCarAsPassenger();
}

static int8
SetCharObjEnterCarAsDriver(CRunningScript *script, int32)
{
	script->CollectParameters(&script->m_nIp, 2);
	CPed* pPed = CPools::GetPedPool()->GetAt(ScriptParams[0]);
	script_assert(pPed);
	CVehicle* pVehicle = CPools::GetVehiclePool()->GetAt(ScriptParams[1]);
	pPed->bScriptObjectiveCompleted = false;
	pPed->SetObjective(OBJECTIVE_ENTER_CAR_AS_DRIVER, pVehicle);
	return 0;
}

static int8
SetCharObjDestroyCar(CRunningScript *script, int32)
{
	script->CollectParameters(&script->m_nIp, 2);
	CPed* pPed = CPools::GetPedPool()->GetAt(ScriptParams[0]);
	script_assert(pPed);
	CVehicle* pVehicle = CPools::GetVehiclePool()->GetAt(ScriptParams[1]);
	pPed->bScriptObjectiveCompleted = false;
	pPed->SetObjective(OBJECTIVE_DESTROY_CAR, pVehicle);
	return 0;
}

static int8
SetCharObjGotoAreaOnFoot(CRunningScript *script, int32)
{
	return script->SetCharObjGotoAreaOnFoot();
}

static int8
SetCharAsLeader(CRunningScript *script, int32)
{
	script->CollectParameters(&script->m_nIp, 2);
	CPed* pPed = CPools::GetPedPool()->GetAt(ScriptParams[0]);
	script_assert(pPed);
	CPed* pTarget = CPools::GetPedPool()->GetAt(ScriptParams[1]);
	pPed->SetObjective(OBJECTIVE_SET_LEADER, pTarget);
	return 0;
}

static int8
SetPlayerAsLeader(CRunningScript *script, int32)
{
	script->CollectParameters(&script->m_nIp, 2);
	CPed* pPed = CPools::GetPedPool()->GetAt(ScriptParams[0]);
	script_assert(pPed);
	CPed* pTarget = CWorld::Players[ScriptParams[1]].m_pPed;
	pPed->SetObjective(OBJECTIVE_SET_LEADER, pTarget);
	return 0;
}

static int8
LeaveGroup(CRunningScript *script, int32)
{
	script->CollectParameters(&script->m_nIp, 1);
	CPed* pPed = CPools::GetPedPool()->GetAt(ScriptParams[0]);
	script_assert(pPed);
	pPed->ClearLeader();
	return 0;
}

static int8
SetCharObjFollowRoute(CRunningScript *script, int32)
{
	script->CollectParameters(&script->m_nIp, 3);
	CPed* pPed = CPools::GetPedPool()->GetAt(ScriptParams[0]);
	script_assert(pPed);
	pPed->bScriptObjectiveCompleted = false;
	pPed->SetObjective(OBJECTIVE_FOLLOW_ROUTE, ScriptParams[1], ScriptParams[2]);
	return 0;
}

static int8
AddRoutePoint(CRunningScript *script, int32)
{
	script->CollectParameters(&script->m_nIp, 4);
	CRouteNode::AddRoutePoint(ScriptParams[0], *(CVector*)&ScriptParams[1]);
	return 0;
}

static int8
PrintWithNumberBig(CRunningScript *script, int32)
{
	wchar* text = CTheScripts::GetTextByKeyFromScript(&script->m_nIp);
	script->CollectParameters(&script->m_nIp, 3);
	CMessages::AddBigMessageWithNumber(text, ScriptParams[1], ScriptParams[2] - 1, { ScriptParams[0], -1, -1, -1, -1, -1 });
	return 0;
}

static int8
PrintWithNumber(CRunningScript *script, int32)
{
	wchar* text = CTheScripts::GetTextByKeyFromScript(&script->m_nIp);
	script->CollectParameters(&script->m_nIp, 3);
	CMessages::AddMessageWithNumber(text, ScriptParams[1], ScriptParams[2], { ScriptParams[0], -1, -1, -1, -1, -1 });
	return 0;
}

static int8
PrintWithNumberNow(CRunningScript *script, int32)
{
	wchar* text = CTheScripts::GetTextByKeyFromScript(&script->m_nIp);
	script->CollectParameters(&script->m_nIp, 3);
	CMessages::AddMessageJumpQWithNumber(text, ScriptParams[1], ScriptParams[2], { ScriptParams[0], -1, -1, -1, -1, -1 });
	return 0;
}

static int8
SwitchRoadsOn(CRunningScript *script, int32)
{
	script->CollectParameters(&script->m_nIp, 6);
	SwitchRoadsOnInArea();
	return 0;
}

static int8
SwitchRoadsOff(CRunningScript *script, int32)
{
	return script->SwitchRoadsOff();
}

static int8
GetNumberOfPassengers(CRunningScript *script, int32)
{
	return script->GetNumberOfPassengers();
}

static int8
GetMaximumNumberOfPassengers(CRunningScript *script, int32)
{
	return script->GetMaximumNumberOfPassengers();
}

static int8
SetCarDensityMultiplier(CRunningScript *script, int32)
{
	script->CollectParameters(&script->m_nIp, 1);
	CCarCtrl::CarDensityMultiplier = *(float*)&ScriptParams[0];
	return 0;
}

static int8
SetCarHeavy(CRunningScript *script, int32)
{
	script->CollectParameters(&script->m_nIp, 2);
	CVehicle* pVehicle = CPools::GetVehiclePool()->GetAt(ScriptParams[0]);
	script_assert(pVehicle);
	pVehicle->bIsHeavy = (ScriptParams[1] != 0);
	return 0;
}

static int8
ClearCharThreatSearch(CRunningScript *script, int32)
{
	return script->ClearCharThreatSearch();
}

static int8
ActivateCrane(CRunningScript *script, int32)
{
	script->CollectParameters(&script->m_nIp, 10);
	ActivateCraneOfScript();
	return 0;
}

static int8
DeactivateCrane(CRunningScript *script, int32)
{
	script->CollectParameters(&script->m_nIp, 2);
	CCranes::DeActivateCrane(*(float*)&ScriptParams[0], *(float*)&ScriptParams[1]);
	return 0;
}

static int8
SetMaxWantedLevel(CRunningScript *script, int32)
{
	script->CollectParameters(&script->m_nIp, 1);
	CWanted::SetMaximumWantedLevel(ScriptParams[0]);
	return 0;
}

static int8
IsCarInAirProper(CRunningScript *script, int32)
{
	return script->IsCarInAirProper();
}

struct CommandHandler
{
	int32 command;
	int8 (*run)(CRunningScript *script, int32 command);
};

static const CommandHandler Handlers[] = {
	{ COMMAND_ADD_UPSIDEDOWN_CAR_CHECK, AddUpsidedownCarCheck },
	{ COMMAND_REMOVE_UPSIDEDOWN_CAR_CHECK, RemoveUpsidedownCarCheck },
	{ COMMAND_SET_CHAR_OBJ_WAIT_ON_FOOT, SetCharObjWaitOnFoot },
	{ COMMAND_SET_CHAR_OBJ_FLEE_ON_FOOT_TILL_SAFE, SetCharObjFleeOnFootTillSafe },
	{ COMMAND_SET_CHAR_OBJ_GUARD_SPOT, SetCharObjGuardSpot },
	{ COMMAND_SET_CHAR_OBJ_GUARD_AREA, SetCharObjGuardArea },
	{ COMMAND_SET_CHAR_OBJ_WAIT_IN_CAR, SetCharObjWaitInCar },
	{ COMMAND_IS_PLAYER_IN_AREA_ON_FOOT_2D, IsPlayerInAreaOnFoot2d },
	{ COMMAND_IS_PLAYER_IN_AREA_IN_CAR_2D, IsPlayerInAreaOnFoot2d },
	{ COMMAND_IS_PLAYER_STOPPED_IN_AREA_2D, IsPlayerInAreaOnFoot2d },
	{ COMMAND_IS_PLAYER_STOPPED_IN_AREA_ON_FOOT_2D, IsPlayerInAreaOnFoot2d },
	{ COMMAND_IS_PLAYER_STOPPED_IN_AREA_IN_CAR_2D, IsPlayerInAreaOnFoot2d },
	{ COMMAND_IS_PLAYER_IN_AREA_ON_FOOT_3D, IsPlayerInAreaOnFoot2d },
	{ COMMAND_IS_PLAYER_IN_AREA_IN_CAR_3D, IsPlayerInAreaOnFoot2d },
	{ COMMAND_IS_PLAYER_STOPPED_IN_AREA_3D, IsPlayerInAreaOnFoot2d },
	{ COMMAND_IS_PLAYER_STOPPED_IN_AREA_ON_FOOT_3D, IsPlayerInAreaOnFoot2d },
	{ COMMAND_IS_PLAYER_STOPPED_IN_AREA_IN_CAR_3D, IsPlayerInAreaOnFoot2d },
	{ COMMAND_IS_CHAR_IN_AREA_ON_FOOT_2D, IsCharInAreaOnFoot2d },
	{ COMMAND_IS_CHAR_IN_AREA_IN_CAR_2D, IsCharInAreaOnFoot2d },
	{ COMMAND_IS_CHAR_STOPPED_IN_AREA_2D, IsCharInAreaOnFoot2d },
	{ COMMAND_IS_CHAR_STOPPED_IN_AREA_ON_FOOT_2D, IsCharInAreaOnFoot2d },
	{ COMMAND_IS_CHAR_STOPPED_IN_AREA_IN_CAR_2D, IsCharInAreaOnFoot2d },
	{ COMMAND_IS_CHAR_IN_AREA_ON_FOOT_3D, IsCharInAreaOnFoot2d },
	{ COMMAND_IS_CHAR_IN_AREA_IN_CAR_3D, IsCharInAreaOnFoot2d },
	{ COMMAND_IS_CHAR_STOPPED_IN_AREA_3D, IsCharInAreaOnFoot2d },
	{ COMMAND_IS_CHAR_STOPPED_IN_AREA_ON_FOOT_3D, IsCharInAreaOnFoot2d },
	{ COMMAND_IS_CHAR_STOPPED_IN_AREA_IN_CAR_3D, IsCharInAreaOnFoot2d },
	{ COMMAND_IS_CAR_STOPPED_IN_AREA_2D, IsCarStoppedInArea2d },
	{ COMMAND_IS_CAR_STOPPED_IN_AREA_3D, IsCarStoppedInArea2d },
	{ COMMAND_LOCATE_CAR_2D, LocateCar2d },
	{ COMMAND_LOCATE_STOPPED_CAR_2D, LocateCar2d },
	{ COMMAND_LOCATE_CAR_3D, LocateCar2d },
	{ COMMAND_LOCATE_STOPPED_CAR_3D, LocateCar2d },
	{ COMMAND_GIVE_WEAPON_TO_PLAYER, GiveWeaponToPlayer },
	{ COMMAND_GIVE_WEAPON_TO_CHAR, GiveWeaponToChar },
	/* Not implemented */
	//case COMMAND_GIVE_WEAPON_TO_CAR:
	{ COMMAND_SET_PLAYER_CONTROL, SetPlayerControl },
	{ COMMAND_FORCE_WEATHER, ForceWeather },
	{ COMMAND_FORCE_WEATHER_NOW, ForceWeatherNow },
	{ COMMAND_RELEASE_WEATHER, ReleaseWeather },
	{ COMMAND_SET_CURRENT_PLAYER_WEAPON, SetCurrentPlayerWeapon },
	{ COMMAND_SET_CURRENT_CHAR_WEAPON, SetCurrentCharWeapon },
	/* Not implemented */
	//case COMMAND_SET_CURRENT_CAR_WEAPON:
	{ COMMAND_GET_OBJECT_COORDINATES, GetObjectCoordinates },
	{ COMMAND_SET_OBJECT_COORDINATES, SetObjectCoordinates },
	{ COMMAND_GET_GAME_TIMER, GetGameTimer },
	{ COMMAND_TURN_CHAR_TO_FACE_COORD, TurnCharToFaceCoord },
	{ COMMAND_TURN_PLAYER_TO_FACE_COORD, TurnPlayerToFaceCoord },
	{ COMMAND_STORE_WANTED_LEVEL, StoreWantedLevel },
	{ COMMAND_IS_CAR_STOPPED, IsCarStopped },
	{ COMMAND_MARK_CHAR_AS_NO_LONGER_NEEDED, MarkCharAsNoLongerNeeded },
	{ COMMAND_MARK_CAR_AS_NO_LONGER_NEEDED, MarkCarAsNoLongerNeeded },
	{ COMMAND_MARK_OBJECT_AS_NO_LONGER_NEEDED, MarkObjectAsNoLongerNeeded },
	{ COMMAND_DONT_REMOVE_CHAR, DontRemoveChar },
	{ COMMAND_DONT_REMOVE_CAR, DontRemoveCar },
	{ COMMAND_DONT_REMOVE_OBJECT, DontRemoveObject },
	{ COMMAND_CREATE_CHAR_AS_PASSENGER, CreateCharAsPassenger },
	{ COMMAND_SET_CHAR_OBJ_KILL_CHAR_ON_FOOT, SetCharObjKillCharOnFoot },
	{ COMMAND_SET_CHAR_OBJ_KILL_PLAYER_ON_FOOT, SetCharObjKillPlayerOnFoot },
	{ COMMAND_SET_CHAR_OBJ_KILL_CHAR_ANY_MEANS, SetCharObjKillCharAnyMeans },
	{ COMMAND_SET_CHAR_OBJ_KILL_PLAYER_ANY_MEANS, SetCharObjKillPlayerAnyMeans },
	{ COMMAND_SET_CHAR_OBJ_FLEE_CHAR_ON_FOOT_TILL_SAFE, SetCharObjFleeCharOnFootTillSafe },
	{ COMMAND_SET_CHAR_OBJ_FLEE_PLAYER_ON_FOOT_TILL_SAFE, SetCharObjFleePlayerOnFootTillSafe },
	{ COMMAND_SET_CHAR_OBJ_FLEE_CHAR_ON_FOOT_ALWAYS, SetCharObjFleeCharOnFootAlways },
	{ COMMAND_SET_CHAR_OBJ_FLEE_PLAYER_ON_FOOT_ALWAYS, SetCharObjFleePlayerOnFootAlways },
	{ COMMAND_SET_CHAR_OBJ_GOTO_CHAR_ON_FOOT, SetCharObjGotoCharOnFoot },
	{ COMMAND_SET_CHAR_OBJ_GOTO_PLAYER_ON_FOOT, SetCharObjGotoPlayerOnFoot },
	{ COMMAND_SET_CHAR_OBJ_LEAVE_CAR, SetCharObjLeaveCar },
	{ COMMAND_SET_CHAR_OBJ_ENTER_CAR_AS_PASSENGER, SetCharObjEnterCarAsPassenger },
	{ COMMAND_SET_CHAR_OBJ_ENTER_CAR_AS_DRIVER, SetCharObjEnterCarAsDriver },
	/* Not implemented.
	case COMMAND_SET_CHAR_OBJ_FOLLOW_CAR_IN_CAR:
	case COMMAND_SET_CHAR_OBJ_FIRE_AT_OBJECT_FROM_VEHICLE:
	case COMMAND_SET_CHAR_OBJ_DESTROY_OBJECT:
	*/
	{ COMMAND_SET_CHAR_OBJ_DESTROY_CAR, SetCharObjDestroyCar },
	{ COMMAND_SET_CHAR_OBJ_GOTO_AREA_ON_FOOT, SetCharObjGotoAreaOnFoot },
	/* Not implemented.
	case COMMAND_SET_CHAR_OBJ_GOTO_AREA_IN_CAR:
	case COMMAND_SET_CHAR_OBJ_FOLLOW_CAR_ON_FOOT_WITH_OFFSET:
	case COMMAND_SET_CHAR_OBJ_GUARD_ATTACK:
	*/
	{ COMMAND_SET_CHAR_AS_LEADER, SetCharAsLeader },
	{ COMMAND_SET_PLAYER_AS_LEADER, SetPlayerAsLeader },
	{ COMMAND_LEAVE_GROUP, LeaveGroup },
	{ COMMAND_SET_CHAR_OBJ_FOLLOW_ROUTE, SetCharObjFollowRoute },
	{ COMMAND_ADD_ROUTE_POINT, AddRoutePoint },
	{ COMMAND_PRINT_WITH_NUMBER_BIG, PrintWithNumberBig },
	{ COMMAND_PRINT_WITH_NUMBER, PrintWithNumber },
	{ COMMAND_PRINT_WITH_NUMBER_NOW, PrintWithNumberNow },
	/* Not implemented.
	case COMMAND_PRINT_WITH_NUMBER_SOON:
	*/
	{ COMMAND_SWITCH_ROADS_ON, SwitchRoadsOn },
	{ COMMAND_SWITCH_ROADS_OFF, SwitchRoadsOff },
	{ COMMAND_GET_NUMBER_OF_PASSENGERS, GetNumberOfPassengers },
	{ COMMAND_GET_MAXIMUM_NUMBER_OF_PASSENGERS, GetMaximumNumberOfPassengers },
	{ COMMAND_SET_CAR_DENSITY_MULTIPLIER, SetCarDensityMultiplier },
	{ COMMAND_SET_CAR_HEAVY, SetCarHeavy },
	{ COMMAND_CLEAR_CHAR_THREAT_SEARCH, ClearCharThreatSearch },
	{ COMMAND_ACTIVATE_CRANE, ActivateCrane },
	{ COMMAND_DEACTIVATE_CRANE, DeactivateCrane },
	{ COMMAND_SET_MAX_WANTED_LEVEL, SetMaxWantedLevel },
	/* Debug commands?
	case COMMAND_SAVE_VAR_INT:
	case COMMAND_SAVE_VAR_FLOAT:
	*/
	{ COMMAND_IS_CAR_IN_AIR_PROPER, IsCarInAirProper },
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

int8 CRunningScript::ProcessCommands400To499(int32 command)
{
	return RunCommand(this, command);
}
