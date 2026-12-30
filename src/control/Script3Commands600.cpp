#include "common.h"

#include "Script.h"
#include "ScriptCommands.h"
#include "Cranes.h"
#include "Darkel.h"
#include "Garages.h"
#include "Pad.h"
#include "ParticleObject.h"
#include "Pools.h"
#include "Radar.h"
#include "Streaming.h"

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
AddSpriteBlipForPlace(CRunningScript *script, eBlipType type, int32 color)
{
	script->CollectParameters(&script->m_nIp, 4);
	CVector pos = *(CVector*)&ScriptParams[0];
	PutOnGroundIfNoHeight(pos);
	CRadar::GetActualBlipArrayIndex(script->CollectNextParameterWithoutIncreasingPC(script->m_nIp));
	int id = CRadar::SetCoordBlip(type, pos, color, BLIP_DISPLAY_BOTH);
	CRadar::SetBlipSprite(id, ScriptParams[3]);
	ScriptParams[0] = id;
	script->StoreParameters(&script->m_nIp, 1);
}

static void
SwitchWideScreen(void)
{
	if (ScriptParams[0] != 0)
		TheCamera.SetWideScreenOn();
	else
		TheCamera.SetWideScreenOff();
}

static bool
IsTaxiModel(int mi)
{
	return mi == MI_TAXI || mi == MI_CABBIE || mi == MI_BORGNINE;
}

#ifdef GTA_SCRIPT_COLLECTIVE
static int8
SetCollObjWaitOnFoot(CRunningScript *script, int32)
{
	script->CollectParameters(&script->m_nIp, 1);
	CTheScripts::SetObjectiveForAllPedsInCollective(ScriptParams[0], OBJECTIVE_WAIT_ON_FOOT);
	return 0;
}

static int8
SetCollObjFleeOnFootTillSafe(CRunningScript *script, int32)
{
	script->CollectParameters(&script->m_nIp, 1);
	CTheScripts::SetObjectiveForAllPedsInCollective(ScriptParams[0], OBJECTIVE_FLEE_ON_FOOT_TILL_SAFE);
	return 0;
}

static int8
SetCollObjGuardSpot(CRunningScript *script, int32)
{
	script->CollectParameters(&script->m_nIp, 4);
	CVector pos = *(CVector*)&ScriptParams[1];
	PutOnGroundIfNoHeight(pos);
	CTheScripts::SetObjectiveForAllPedsInCollective(ScriptParams[0], OBJECTIVE_GUARD_AREA, pos);
	return 0;
}

static int8
SetCollObjGuardArea(CRunningScript *script, int32)
{
	script->CollectParameters(&script->m_nIp, 5);
	float infX = *(float*)&ScriptParams[1];
	float supX = *(float*)&ScriptParams[3];
	SwapBoundsIfReversed(infX, supX, 3, 1);
	float infY = *(float*)&ScriptParams[2];
	float supY = *(float*)&ScriptParams[4];
	SwapBoundsIfReversed(infY, supY, 4, 2);
	CVector pos;
	pos.x = (infX + supX) / 2;
	pos.y = (infY + supY) / 2;
	pos.z = CWorld::FindGroundZForCoord(pos.x, pos.y);
	float radius = Max(pos.x - infX, pos.y - infY);
	CTheScripts::SetObjectiveForAllPedsInCollective(ScriptParams[0], OBJECTIVE_GUARD_AREA, pos, radius);
	return 0;
}

static int8
SetCollObjWaitInCar(CRunningScript *script, int32)
{
	script->CollectParameters(&script->m_nIp, 1);
	CTheScripts::SetObjectiveForAllPedsInCollective(ScriptParams[0], OBJECTIVE_WAIT_IN_CAR);
	return 0;
}

static int8
SetCollObjKillCharOnFoot(CRunningScript *script, int32)
{
	script->CollectParameters(&script->m_nIp, 2);
	CPed* pPed = CPools::GetPedPool()->GetAt(ScriptParams[1]);
	CTheScripts::SetObjectiveForAllPedsInCollective(ScriptParams[0], OBJECTIVE_KILL_CHAR_ON_FOOT, pPed);
	return 0;
}

static int8
SetCollObjKillPlayerOnFoot(CRunningScript *script, int32)
{
	script->CollectParameters(&script->m_nIp, 2);
	CPed* pPed = CWorld::Players[ScriptParams[1]].m_pPed;
	CTheScripts::SetObjectiveForAllPedsInCollective(ScriptParams[0], OBJECTIVE_KILL_CHAR_ON_FOOT, pPed);
	return 0;
}

static int8
SetCollObjKillCharAnyMeans(CRunningScript *script, int32)
{
	script->CollectParameters(&script->m_nIp, 2);
	CPed* pPed = CPools::GetPedPool()->GetAt(ScriptParams[1]);
	CTheScripts::SetObjectiveForAllPedsInCollective(ScriptParams[0], OBJECTIVE_KILL_CHAR_ANY_MEANS, pPed);
	return 0;
}

static int8
SetCollObjKillPlayerAnyMeans(CRunningScript *script, int32)
{
	script->CollectParameters(&script->m_nIp, 2);
	CPed* pPed = CWorld::Players[ScriptParams[1]].m_pPed;
	CTheScripts::SetObjectiveForAllPedsInCollective(ScriptParams[0], OBJECTIVE_KILL_CHAR_ANY_MEANS, pPed);
	return 0;
}

static int8
SetCollObjFleeCharOnFootTillSafe(CRunningScript *script, int32)
{
	script->CollectParameters(&script->m_nIp, 2);
	CPed* pPed = CPools::GetPedPool()->GetAt(ScriptParams[1]);
	CTheScripts::SetObjectiveForAllPedsInCollective(ScriptParams[0], OBJECTIVE_FLEE_CHAR_ON_FOOT_TILL_SAFE, pPed);
	return 0;
}

static int8
SetCollObjFleePlayerOnFootTillSafe(CRunningScript *script, int32)
{
	script->CollectParameters(&script->m_nIp, 2);
	CPed* pPed = CWorld::Players[ScriptParams[1]].m_pPed;
	CTheScripts::SetObjectiveForAllPedsInCollective(ScriptParams[0], OBJECTIVE_FLEE_CHAR_ON_FOOT_TILL_SAFE, pPed);
	return 0;
}

static int8
SetCollObjFleeCharOnFootAlways(CRunningScript *script, int32)
{
	script->CollectParameters(&script->m_nIp, 2);
	CPed* pPed = CPools::GetPedPool()->GetAt(ScriptParams[1]);
	CTheScripts::SetObjectiveForAllPedsInCollective(ScriptParams[0], OBJECTIVE_FLEE_CHAR_ON_FOOT_ALWAYS, pPed);
	return 0;
}

static int8
SetCollObjFleePlayerOnFootAlways(CRunningScript *script, int32)
{
	script->CollectParameters(&script->m_nIp, 2);
	CPed* pPed = CWorld::Players[ScriptParams[1]].m_pPed;
	CTheScripts::SetObjectiveForAllPedsInCollective(ScriptParams[0], OBJECTIVE_FLEE_CHAR_ON_FOOT_ALWAYS, pPed);
	return 0;
}

static int8
SetCollObjGotoCharOnFoot(CRunningScript *script, int32)
{
	script->CollectParameters(&script->m_nIp, 2);
	CPed* pPed = CPools::GetPedPool()->GetAt(ScriptParams[1]);
	CTheScripts::SetObjectiveForAllPedsInCollective(ScriptParams[0], OBJECTIVE_GOTO_CHAR_ON_FOOT, pPed);
	return 0;
}

static int8
SetCollObjGotoPlayerOnFoot(CRunningScript *script, int32)
{
	script->CollectParameters(&script->m_nIp, 2);
	CPed* pPed = CWorld::Players[ScriptParams[1]].m_pPed;
	CTheScripts::SetObjectiveForAllPedsInCollective(ScriptParams[0], OBJECTIVE_GOTO_CHAR_ON_FOOT, pPed);
	return 0;
}

static int8
SetCollObjLeaveCar(CRunningScript *script, int32)
{
	script->CollectParameters(&script->m_nIp, 1);
	CTheScripts::SetObjectiveForAllPedsInCollective(ScriptParams[0], OBJECTIVE_LEAVE_CAR);
	return 0;
}

static int8
SetCollObjEnterCarAsPassenger(CRunningScript *script, int32)
{
	script->CollectParameters(&script->m_nIp, 2);
	CVehicle* pVehicle = CPools::GetVehiclePool()->GetAt(ScriptParams[1]);
	CTheScripts::SetObjectiveForAllPedsInCollective(ScriptParams[0], OBJECTIVE_ENTER_CAR_AS_PASSENGER, pVehicle);
	return 0;
}

static int8
SetCollObjEnterCarAsDriver(CRunningScript *script, int32)
{
	script->CollectParameters(&script->m_nIp, 2);
	CVehicle* pVehicle = CPools::GetVehiclePool()->GetAt(ScriptParams[1]);
	CTheScripts::SetObjectiveForAllPedsInCollective(ScriptParams[0], OBJECTIVE_ENTER_CAR_AS_DRIVER, pVehicle);
	return 0;
}

static int8
SetCollObjDestroyCar(CRunningScript *script, int32)
{
	script->CollectParameters(&script->m_nIp, 2);
	CVehicle* pVehicle = CPools::GetVehiclePool()->GetAt(ScriptParams[1]);
	CTheScripts::SetObjectiveForAllPedsInCollective(ScriptParams[0], OBJECTIVE_DESTROY_CAR, pVehicle);
	return 0;
}

static int8
SetCollObjGotoAreaOnFoot(CRunningScript *script, int32)
{
	script->CollectParameters(&script->m_nIp, 5);
	float infX = *(float*)&ScriptParams[1];
	float supX = *(float*)&ScriptParams[3];
	SwapBoundsIfReversed(infX, supX, 3, 1);
	float infY = *(float*)&ScriptParams[2];
	float supY = *(float*)&ScriptParams[4];
	SwapBoundsIfReversed(infY, supY, 4, 2);
	CVector pos;
	pos.x = (infX + supX) / 2;
	pos.y = (infY + supY) / 2;
	pos.z = CWorld::FindGroundZForCoord(pos.x, pos.y);
	float radius = Max(pos.x - infX, pos.y - infY);
	CTheScripts::SetObjectiveForAllPedsInCollective(ScriptParams[0], OBJECTIVE_GOTO_AREA_ON_FOOT, pos, radius);
	return 0;
}

static int8
SetCollObjFollowRoute(CRunningScript *script, int32)
{
	script->CollectParameters(&script->m_nIp, 3);
	CTheScripts::SetObjectiveForAllPedsInCollective(ScriptParams[0], OBJECTIVE_FOLLOW_ROUTE, ScriptParams[1], ScriptParams[2]);
	return 0;
}

static int8
SetCollObjGotoCoordOnFoot(CRunningScript *script, int32)
{
	script->CollectParameters(&script->m_nIp, 3);
	CVector pos(*(float*)&ScriptParams[1], *(float*)&ScriptParams[2], CWorld::FindGroundZForCoord(*(float*)&ScriptParams[1], *(float*)&ScriptParams[2]));
	CTheScripts::SetObjectiveForAllPedsInCollective(ScriptParams[0], OBJECTIVE_GOTO_AREA_ON_FOOT, pos);
	return 0;
}

static int8
SetCollObjRunToArea(CRunningScript *script, int32)
{
	script->CollectParameters(&script->m_nIp, 5);
	float infX = *(float*)&ScriptParams[1];
	float supX = *(float*)&ScriptParams[3];
	SwapBoundsIfReversed(infX, supX, 3, 1);
	float infY = *(float*)&ScriptParams[2];
	float supY = *(float*)&ScriptParams[4];
	SwapBoundsIfReversed(infY, supY, 4, 2);
	CVector pos;
	pos.x = (infX + supX) / 2;
	pos.y = (infY + supY) / 2;
	pos.z = CWorld::FindGroundZForCoord(pos.x, pos.y);
	float radius = Max(pos.x - infX, pos.y - infY);
	CTheScripts::SetObjectiveForAllPedsInCollective(ScriptParams[0], OBJECTIVE_RUN_TO_AREA, pos, radius);
	return 0;
}

static int8
SetCollObjRunToCoord(CRunningScript *script, int32)
{
	script->CollectParameters(&script->m_nIp, 3);
	CVector pos(*(float*)&ScriptParams[1], *(float*)&ScriptParams[2], CWorld::FindGroundZForCoord(*(float*)&ScriptParams[1], *(float*)&ScriptParams[2]));
	CTheScripts::SetObjectiveForAllPedsInCollective(ScriptParams[0], OBJECTIVE_RUN_TO_AREA, pos);
	return 0;
}

static int8
AddPedsInAreaToColl(CRunningScript *script, int32)
{
	script->CollectParameters(&script->m_nIp, 3);
	float X = *(float*)&ScriptParams[0];
	float Y = *(float*)&ScriptParams[1];
	float Z = CWorld::FindGroundZForCoord(X, Y);
	float radius = *(float*)&ScriptParams[2];
	ScriptParams[0] = CTheScripts::AddPedsInAreaToCollective(X, Y, Z, radius);
	script->StoreParameters(&script->m_nIp, 1);
	return 0;
}

static int8
AddPedsInVehicleToColl(CRunningScript *script, int32)
{
	script->CollectParameters(&script->m_nIp, 1);
	ScriptParams[0] = CTheScripts::AddPedsInVehicleToCollective(ScriptParams[0]);
	script->StoreParameters(&script->m_nIp, 1);
	return 0;
}

static int8
ClearColl(CRunningScript *script, int32)
{
	script->CollectParameters(&script->m_nIp, 1);
	for (int i = 0; i < MAX_NUM_COLLECTIVES; i++) {
		if (CTheScripts::CollectiveArray[i].colIndex == ScriptParams[0]) {
			CTheScripts::CollectiveArray[i].colIndex = -1;
			CTheScripts::CollectiveArray[i].pedIndex = 0;
		}
	}
	return 0;
}

static int8
IsCollInCars(CRunningScript *script, int32)
{
	script->CollectParameters(&script->m_nIp, 1);
	bool result = true;
	for (int i = 0; i < MAX_NUM_COLLECTIVES; i++) {
		CPed* pPed = CPools::GetPedPool()->GetAt(CTheScripts::CollectiveArray[i].pedIndex);
		if (!pPed) {
			CTheScripts::CollectiveArray[i].colIndex = -1;
			CTheScripts::CollectiveArray[i].pedIndex = 0;
		}
		else {
			result = false;
			break;
		}
	}
	script->UpdateCompareFlag(result);
	return 0;
}

static int8
LocateCollAnyMeans2d(CRunningScript *script, int32 command)
{
	script->LocateCollectiveCommand(command, &script->m_nIp);
	return 0;
}

static int8
LocateCollAnyMeansChar2d(CRunningScript *script, int32 command)
{
	script->LocateCollectiveCharCommand(command, &script->m_nIp);
	return 0;
}

static int8
LocateCollAnyMeansCar2d(CRunningScript *script, int32 command)
{
	script->LocateCollectiveCarCommand(command, &script->m_nIp);
	return 0;
}

static int8
LocateCollAnyMeansPlayer2d(CRunningScript *script, int32 command)
{
	script->LocateCollectivePlayerCommand(command, &script->m_nIp);
	return 0;
}

static int8
IsCollInArea2d(CRunningScript *script, int32 command)
{
	script->CollectiveInAreaCheckCommand(command, &script->m_nIp);
	return 0;
}

static int8
GetNumberOfPedsInColl(CRunningScript *script, int32)
{
	script->CollectParameters(&script->m_nIp, 1);
	int total = 0;
	for (int i = 0; i < MAX_NUM_COLLECTIVES; i++) {
		CPed* pPed = CPools::GetPedPool()->GetAt(CTheScripts::CollectiveArray[i].pedIndex);
		if (!pPed) {
			CTheScripts::CollectiveArray[i].colIndex = -1;
			CTheScripts::CollectiveArray[i].pedIndex = 0;
		}
		else {
			total++;
		}
	}
	ScriptParams[0] = total;
	script->StoreParameters(&script->m_nIp, 1);
	return 0;
}

#endif

static int8
SetCharHeedThreats(CRunningScript *script, int32)
{
	script->CollectParameters(&script->m_nIp, 2);
	CPed* pPed = CPools::GetPedPool()->GetAt(ScriptParams[0]);
	script_assert(pPed);
	pPed->bRespondsToThreats = (ScriptParams[1] != 0);
	return 0;
}

static int8
SetPlayerHeedThreats(CRunningScript *script, int32)
{
	return script->SetPlayerHeedThreats();
}

static int8
GetControllerMode(CRunningScript *script, int32)
{
#ifdef GTA_PC
#ifdef DETECT_PAD_INPUT_SWITCH
	ScriptParams[0] = CPad::IsAffectedByController ? CPad::GetPad(0)->Mode : 0;
#else
	ScriptParams[0] = 0;
#endif
#else
	ScriptParams[0] = CPad::GetPad(0)->Mode;
#endif
	script->StoreParameters(&script->m_nIp, 1);
	return 0;
}

static int8
SetCanResprayCar(CRunningScript *script, int32)
{
	return script->SetCanResprayCar();
}

static int8
IsTaxi(CRunningScript *script, int32)
{
	script->CollectParameters(&script->m_nIp, 1);
	CVehicle* pVehicle = CPools::GetVehiclePool()->GetAt(ScriptParams[0]);
	script_assert(pVehicle);
	int mi = pVehicle->GetModelIndex();
	script->UpdateCompareFlag(IsTaxiModel(mi));
	return 0;
}

static int8
UnloadSpecialCharacter(CRunningScript *script, int32)
{
	script->CollectParameters(&script->m_nIp, 1);
	CStreaming::SetMissionDoesntRequireSpecialChar(ScriptParams[0] - 1);
	return 0;
}

static int8
ResetNumOfModelsKilledByPlayer(CRunningScript *script, int32)
{
	CDarkel::ResetModelsKilledByPlayer();
	return 0;
}

static int8
GetNumOfModelsKilledByPlayer(CRunningScript *script, int32)
{
	return script->GetNumOfModelsKilledByPlayer();
}

static int8
ActivateGarage(CRunningScript *script, int32)
{
	script->CollectParameters(&script->m_nIp, 1);
	CGarages::ActivateGarage(ScriptParams[0]);
	return 0;
}

static int8
SwitchTaxiTimer(CRunningScript *script, int32)
{
	return script->SwitchTaxiTimer();
}

static int8
CreateObjectNoOffset(CRunningScript *script, int32)
{
	return script->CreateObjectNoOffset();
}

static int8
IsBoat(CRunningScript *script, int32)
{
	script->CollectParameters(&script->m_nIp, 1);
	CVehicle* pVehicle = CPools::GetVehiclePool()->GetAt(ScriptParams[0]);
	script_assert(pVehicle);
	script->UpdateCompareFlag(pVehicle->m_vehType == VEHICLE_TYPE_BOAT);
	return 0;
}

static int8
SetCharObjGotoAreaAnyMeans(CRunningScript *script, int32)
{
	return script->SetCharObjGotoAreaAnyMeans();
}

#ifdef GTA_SCRIPT_COLLECTIVE
static int8
SetCollObjGotoAreaAnyMeans(CRunningScript *script, int32)
{
	script->CollectParameters(&script->m_nIp, 5);
	float infX = *(float*)&ScriptParams[1];
	float supX = *(float*)&ScriptParams[3];
	SwapBoundsIfReversed(infX, supX, 3, 1);
	float infY = *(float*)&ScriptParams[2];
	float supY = *(float*)&ScriptParams[4];
	SwapBoundsIfReversed(infY, supY, 4, 2);
	CVector pos;
	pos.x = (infX + supX) / 2;
	pos.y = (infY + supY) / 2;
	pos.z = CWorld::FindGroundZForCoord(pos.x, pos.y);
	float radius = Max(pos.x - infX, pos.y - infY);
	CTheScripts::SetObjectiveForAllPedsInCollective(ScriptParams[0], OBJECTIVE_GOTO_AREA_ANY_MEANS, pos, radius);
	return 0;
}

#endif

static int8
IsPlayerStopped(CRunningScript *script, int32)
{
	script->CollectParameters(&script->m_nIp, 1);
	CPlayerInfo* pPlayer = &CWorld::Players[ScriptParams[0]];
	script->UpdateCompareFlag(CTheScripts::IsPlayerStopped(pPlayer));
	return 0;
}

static int8
IsCharStopped(CRunningScript *script, int32)
{
	return script->IsCharStopped();
}

static int8
MessageWait(CRunningScript *script, int32)
{
	return script->MessageWait();
}

static int8
AddParticleEffect(CRunningScript *script, int32)
{
	return script->AddParticleEffect();
}

static int8
SwitchWidescreen(CRunningScript *script, int32)
{
	script->CollectParameters(&script->m_nIp, 1);
	SwitchWideScreen();
	return 0;
}

static int8
AddSpriteBlipForCar(CRunningScript *script, int32)
{
	return script->AddSpriteBlipForCar();
}

static int8
AddSpriteBlipForChar(CRunningScript *script, int32)
{
	return script->AddSpriteBlipForChar();
}

static int8
AddSpriteBlipForObject(CRunningScript *script, int32)
{
	return script->AddSpriteBlipForObject();
}

static int8
AddSpriteBlipForContactPoint(CRunningScript *script, int32)
{
	AddSpriteBlipForPlace(script, BLIP_CONTACT_POINT, 2);
	return 0;
}

static int8
AddSpriteBlipForCoord(CRunningScript *script, int32)
{
	AddSpriteBlipForPlace(script, BLIP_COORD, 5);
	return 0;
}

static int8
SetCharOnlyDamagedByPlayer(CRunningScript *script, int32)
{
	return script->SetCharOnlyDamagedByPlayer();
}

static int8
SetCarOnlyDamagedByPlayer(CRunningScript *script, int32)
{
	return script->SetCarOnlyDamagedByPlayer();
}

static int8
SetCharProofs(CRunningScript *script, int32)
{
	script->CollectParameters(&script->m_nIp, 6);
	CPed* pPed = CPools::GetPedPool()->GetAt(ScriptParams[0]);
	script_assert(pPed);
	pPed->bBulletProof = (ScriptParams[1] != 0);
	pPed->bFireProof = (ScriptParams[2] != 0);
	pPed->bExplosionProof = (ScriptParams[3] != 0);
	pPed->bCollisionProof = (ScriptParams[4] != 0);
	pPed->bMeleeProof = (ScriptParams[5] != 0);
	return 0;
}

static int8
SetCarProofs(CRunningScript *script, int32)
{
	script->CollectParameters(&script->m_nIp, 6);
	CVehicle* pVehicle = CPools::GetVehiclePool()->GetAt(ScriptParams[0]);
	script_assert(pVehicle);
	pVehicle->bBulletProof = (ScriptParams[1] != 0);
	pVehicle->bFireProof = (ScriptParams[2] != 0);
	pVehicle->bExplosionProof = (ScriptParams[3] != 0);
	pVehicle->bCollisionProof = (ScriptParams[4] != 0);
	pVehicle->bMeleeProof = (ScriptParams[5] != 0);
	return 0;
}

static int8
IsPlayerInAngledArea2d(CRunningScript *script, int32 command)
{
	script->PlayerInAngledAreaCheckCommand(command, &script->m_nIp);
	return 0;
}

static int8
DeactivateGarage(CRunningScript *script, int32)
{
	script->CollectParameters(&script->m_nIp, 1);
	CGarages::DeActivateGarage(ScriptParams[0]);
	return 0;
}

static int8
GetNumberOfCarsCollectedByGarage(CRunningScript *script, int32)
{
	return script->GetNumberOfCarsCollectedByGarage();
}

static int8
HasCarBeenTakenToGarage(CRunningScript *script, int32)
{
	script->CollectParameters(&script->m_nIp, 2);
	script->UpdateCompareFlag(CGarages::HasThisCarBeenCollected(ScriptParams[0], ScriptParams[1] - 1));
	return 0;
}

struct CommandHandler
{
	int32 command;
	int8 (*run)(CRunningScript *script, int32 command);
};

static const CommandHandler Handlers[] = {
#ifdef GTA_SCRIPT_COLLECTIVE
	{ COMMAND_SET_COLL_OBJ_WAIT_ON_FOOT, SetCollObjWaitOnFoot },
	{ COMMAND_SET_COLL_OBJ_FLEE_ON_FOOT_TILL_SAFE, SetCollObjFleeOnFootTillSafe },
	{ COMMAND_SET_COLL_OBJ_GUARD_SPOT, SetCollObjGuardSpot },
	{ COMMAND_SET_COLL_OBJ_GUARD_AREA, SetCollObjGuardArea },
	{ COMMAND_SET_COLL_OBJ_WAIT_IN_CAR, SetCollObjWaitInCar },
	{ COMMAND_SET_COLL_OBJ_KILL_CHAR_ON_FOOT, SetCollObjKillCharOnFoot },
	{ COMMAND_SET_COLL_OBJ_KILL_PLAYER_ON_FOOT, SetCollObjKillPlayerOnFoot },
	{ COMMAND_SET_COLL_OBJ_KILL_CHAR_ANY_MEANS, SetCollObjKillCharAnyMeans },
	{ COMMAND_SET_COLL_OBJ_KILL_PLAYER_ANY_MEANS, SetCollObjKillPlayerAnyMeans },
	{ COMMAND_SET_COLL_OBJ_FLEE_CHAR_ON_FOOT_TILL_SAFE, SetCollObjFleeCharOnFootTillSafe },
	{ COMMAND_SET_COLL_OBJ_FLEE_PLAYER_ON_FOOT_TILL_SAFE, SetCollObjFleePlayerOnFootTillSafe },
	{ COMMAND_SET_COLL_OBJ_FLEE_CHAR_ON_FOOT_ALWAYS, SetCollObjFleeCharOnFootAlways },
	{ COMMAND_SET_COLL_OBJ_FLEE_PLAYER_ON_FOOT_ALWAYS, SetCollObjFleePlayerOnFootAlways },
	{ COMMAND_SET_COLL_OBJ_GOTO_CHAR_ON_FOOT, SetCollObjGotoCharOnFoot },
	{ COMMAND_SET_COLL_OBJ_GOTO_PLAYER_ON_FOOT, SetCollObjGotoPlayerOnFoot },
	{ COMMAND_SET_COLL_OBJ_LEAVE_CAR, SetCollObjLeaveCar },
	{ COMMAND_SET_COLL_OBJ_ENTER_CAR_AS_PASSENGER, SetCollObjEnterCarAsPassenger },
	{ COMMAND_SET_COLL_OBJ_ENTER_CAR_AS_DRIVER, SetCollObjEnterCarAsDriver },
	/*
	case COMMAND_SET_COLL_OBJ_FOLLOW_CAR_IN_CAR:
	case COMMAND_SET_COLL_OBJ_FIRE_AT_OBJECT_FROM_VEHICLE:
	case COMMAND_SET_COLL_OBJ_DESTROY_OBJECT:
	*/
	{ COMMAND_SET_COLL_OBJ_DESTROY_CAR, SetCollObjDestroyCar },
	{ COMMAND_SET_COLL_OBJ_GOTO_AREA_ON_FOOT, SetCollObjGotoAreaOnFoot },
	/*
	case COMMAND_SET_COLL_OBJ_GOTO_AREA_IN_CAR:
	case COMMAND_SET_COLL_OBJ_FOLLOW_CAR_ON_FOOT_WITH_OFFSET:
	case COMMAND_SET_COLL_OBJ_GUARD_ATTACK:
	*/
	{ COMMAND_SET_COLL_OBJ_FOLLOW_ROUTE, SetCollObjFollowRoute },
	{ COMMAND_SET_COLL_OBJ_GOTO_COORD_ON_FOOT, SetCollObjGotoCoordOnFoot },
	//case COMMAND_SET_COLL_OBJ_GOTO_COORD_IN_CAR:
	{ COMMAND_SET_COLL_OBJ_RUN_TO_AREA, SetCollObjRunToArea },
	{ COMMAND_SET_COLL_OBJ_RUN_TO_COORD, SetCollObjRunToCoord },
	{ COMMAND_ADD_PEDS_IN_AREA_TO_COLL, AddPedsInAreaToColl },
	{ COMMAND_ADD_PEDS_IN_VEHICLE_TO_COLL, AddPedsInVehicleToColl },
	{ COMMAND_CLEAR_COLL, ClearColl },
	{ COMMAND_IS_COLL_IN_CARS, IsCollInCars },
	{ COMMAND_LOCATE_COLL_ANY_MEANS_2D, LocateCollAnyMeans2d },
	{ COMMAND_LOCATE_COLL_ON_FOOT_2D, LocateCollAnyMeans2d },
	{ COMMAND_LOCATE_COLL_IN_CAR_2D, LocateCollAnyMeans2d },
	{ COMMAND_LOCATE_STOPPED_COLL_ANY_MEANS_2D, LocateCollAnyMeans2d },
	{ COMMAND_LOCATE_STOPPED_COLL_ON_FOOT_2D, LocateCollAnyMeans2d },
	{ COMMAND_LOCATE_STOPPED_COLL_IN_CAR_2D, LocateCollAnyMeans2d },
	{ COMMAND_LOCATE_COLL_ANY_MEANS_CHAR_2D, LocateCollAnyMeansChar2d },
	{ COMMAND_LOCATE_COLL_ON_FOOT_CHAR_2D, LocateCollAnyMeansChar2d },
	{ COMMAND_LOCATE_COLL_IN_CAR_CHAR_2D, LocateCollAnyMeansChar2d },
	{ COMMAND_LOCATE_COLL_ANY_MEANS_CAR_2D, LocateCollAnyMeansCar2d },
	{ COMMAND_LOCATE_COLL_ON_FOOT_CAR_2D, LocateCollAnyMeansCar2d },
	{ COMMAND_LOCATE_COLL_IN_CAR_CAR_2D, LocateCollAnyMeansCar2d },
	{ COMMAND_LOCATE_COLL_ANY_MEANS_PLAYER_2D, LocateCollAnyMeansPlayer2d },
	{ COMMAND_LOCATE_COLL_ON_FOOT_PLAYER_2D, LocateCollAnyMeansPlayer2d },
	{ COMMAND_LOCATE_COLL_IN_CAR_PLAYER_2D, LocateCollAnyMeansPlayer2d },
	{ COMMAND_IS_COLL_IN_AREA_2D, IsCollInArea2d },
	{ COMMAND_IS_COLL_IN_AREA_ON_FOOT_2D, IsCollInArea2d },
	{ COMMAND_IS_COLL_IN_AREA_IN_CAR_2D, IsCollInArea2d },
	{ COMMAND_IS_COLL_STOPPED_IN_AREA_2D, IsCollInArea2d },
	{ COMMAND_IS_COLL_STOPPED_IN_AREA_ON_FOOT_2D, IsCollInArea2d },
	{ COMMAND_IS_COLL_STOPPED_IN_AREA_IN_CAR_2D, IsCollInArea2d },
	{ COMMAND_GET_NUMBER_OF_PEDS_IN_COLL, GetNumberOfPedsInColl },
#endif
	{ COMMAND_SET_CHAR_HEED_THREATS, SetCharHeedThreats },
	{ COMMAND_SET_PLAYER_HEED_THREATS, SetPlayerHeedThreats },
	{ COMMAND_GET_CONTROLLER_MODE, GetControllerMode },
	{ COMMAND_SET_CAN_RESPRAY_CAR, SetCanResprayCar },
	{ COMMAND_IS_TAXI, IsTaxi },
	{ COMMAND_UNLOAD_SPECIAL_CHARACTER, UnloadSpecialCharacter },
	{ COMMAND_RESET_NUM_OF_MODELS_KILLED_BY_PLAYER, ResetNumOfModelsKilledByPlayer },
	{ COMMAND_GET_NUM_OF_MODELS_KILLED_BY_PLAYER, GetNumOfModelsKilledByPlayer },
	{ COMMAND_ACTIVATE_GARAGE, ActivateGarage },
	{ COMMAND_SWITCH_TAXI_TIMER, SwitchTaxiTimer },
	{ COMMAND_CREATE_OBJECT_NO_OFFSET, CreateObjectNoOffset },
	{ COMMAND_IS_BOAT, IsBoat },
	{ COMMAND_SET_CHAR_OBJ_GOTO_AREA_ANY_MEANS, SetCharObjGotoAreaAnyMeans },
#ifdef GTA_SCRIPT_COLLECTIVE
	{ COMMAND_SET_COLL_OBJ_GOTO_AREA_ANY_MEANS, SetCollObjGotoAreaAnyMeans },
#endif
	{ COMMAND_IS_PLAYER_STOPPED, IsPlayerStopped },
	{ COMMAND_IS_CHAR_STOPPED, IsCharStopped },
	{ COMMAND_MESSAGE_WAIT, MessageWait },
	{ COMMAND_ADD_PARTICLE_EFFECT, AddParticleEffect },
	{ COMMAND_SWITCH_WIDESCREEN, SwitchWidescreen },
	{ COMMAND_ADD_SPRITE_BLIP_FOR_CAR, AddSpriteBlipForCar },
	{ COMMAND_ADD_SPRITE_BLIP_FOR_CHAR, AddSpriteBlipForChar },
	{ COMMAND_ADD_SPRITE_BLIP_FOR_OBJECT, AddSpriteBlipForObject },
	{ COMMAND_ADD_SPRITE_BLIP_FOR_CONTACT_POINT, AddSpriteBlipForContactPoint },
	{ COMMAND_ADD_SPRITE_BLIP_FOR_COORD, AddSpriteBlipForCoord },
	{ COMMAND_SET_CHAR_ONLY_DAMAGED_BY_PLAYER, SetCharOnlyDamagedByPlayer },
	{ COMMAND_SET_CAR_ONLY_DAMAGED_BY_PLAYER, SetCarOnlyDamagedByPlayer },
	{ COMMAND_SET_CHAR_PROOFS, SetCharProofs },
	{ COMMAND_SET_CAR_PROOFS, SetCarProofs },
	{ COMMAND_IS_PLAYER_IN_ANGLED_AREA_2D, IsPlayerInAngledArea2d },
	{ COMMAND_IS_PLAYER_IN_ANGLED_AREA_ON_FOOT_2D, IsPlayerInAngledArea2d },
	{ COMMAND_IS_PLAYER_IN_ANGLED_AREA_IN_CAR_2D, IsPlayerInAngledArea2d },
	{ COMMAND_IS_PLAYER_STOPPED_IN_ANGLED_AREA_2D, IsPlayerInAngledArea2d },
	{ COMMAND_IS_PLAYER_STOPPED_IN_ANGLED_AREA_ON_FOOT_2D, IsPlayerInAngledArea2d },
	{ COMMAND_IS_PLAYER_STOPPED_IN_ANGLED_AREA_IN_CAR_2D, IsPlayerInAngledArea2d },
	{ COMMAND_IS_PLAYER_IN_ANGLED_AREA_3D, IsPlayerInAngledArea2d },
	{ COMMAND_IS_PLAYER_IN_ANGLED_AREA_ON_FOOT_3D, IsPlayerInAngledArea2d },
	{ COMMAND_IS_PLAYER_IN_ANGLED_AREA_IN_CAR_3D, IsPlayerInAngledArea2d },
	{ COMMAND_IS_PLAYER_STOPPED_IN_ANGLED_AREA_3D, IsPlayerInAngledArea2d },
	{ COMMAND_IS_PLAYER_STOPPED_IN_ANGLED_AREA_ON_FOOT_3D, IsPlayerInAngledArea2d },
	{ COMMAND_IS_PLAYER_STOPPED_IN_ANGLED_AREA_IN_CAR_3D, IsPlayerInAngledArea2d },
	{ COMMAND_DEACTIVATE_GARAGE, DeactivateGarage },
	{ COMMAND_GET_NUMBER_OF_CARS_COLLECTED_BY_GARAGE, GetNumberOfCarsCollectedByGarage },
	{ COMMAND_HAS_CAR_BEEN_TAKEN_TO_GARAGE, HasCarBeenTakenToGarage },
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

int8 CRunningScript::ProcessCommands600To699(int32 command)
{
	return RunCommand(this, command);
}
