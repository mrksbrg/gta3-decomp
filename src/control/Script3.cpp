#include "common.h"

#include "Script.h"
#include "ScriptCommands.h"

#include "Boat.h"
#include "CarCtrl.h"
#include "Clock.h"
#include "Coronas.h"
#include "Cranes.h"
#include "CutsceneMgr.h"
#include "Darkel.h"
#include "Explosion.h"
#include "Fire.h"
#include "General.h"
#include "Garages.h"
#include "Heli.h"
#include "Messages.h"
#include "Pad.h"
#include "ParticleObject.h"
#include "Phones.h"
#include "Pickups.h"
#include "PointLights.h"
#include "Population.h"
#include "Pools.h"
#include "PowerPoints.h"
#include "ProjectileInfo.h"
#include "Radar.h"
#include "Restart.h"
#include "Stats.h"
#include "Streaming.h"
#include "User.h"
#include "WaterLevel.h"
#include "Weather.h"
#include "Zones.h"
#include "Wanted.h"

static void
SwapBoundsIfReversed(float &inf, float &sup, int32 infParam, int32 supParam)
{
	if (inf > sup) {
		inf = *(float*)&ScriptParams[infParam];
		sup = *(float*)&ScriptParams[supParam];
	}
}

static int32
GetModelFromParam(int32 model)
{
	if (model < 0)
		model = CTheScripts::UsedObjectArray[-model].index;
	return model;
}

static int8
IsCarUpsidedown(CRunningScript *script, int32)
{
	script->CollectParameters(&script->m_nIp, 1);
	CVehicle* pVehicle = CPools::GetVehiclePool()->GetAt(ScriptParams[0]);
	script_assert(pVehicle);
	script->UpdateCompareFlag(pVehicle->GetUp().z <= -0.97f);
	return 0;
}

static int8
GetPlayerChar(CRunningScript *script, int32)
{
	return script->GetPlayerChar();
}

static int8
CancelOverrideRestart(CRunningScript *script, int32)
{
	CRestart::CancelOverrideRestart();
	return 0;
}

static int8
SetPoliceIgnorePlayer(CRunningScript *script, int32)
{
	return script->SetPoliceIgnorePlayer();
}

static int8
AddPagerMessageWithNumber(CRunningScript *script, int32)
{
	wchar* text = CTheScripts::GetTextByKeyFromScript(&script->m_nIp);
	script->CollectParameters(&script->m_nIp, 4);
	CUserDisplay::Pager.AddMessageWithNumber(text, { ScriptParams[0], -1, -1, -1, -1, -1 },
		{ (uint16)ScriptParams[1], (uint16)ScriptParams[2], (uint16)ScriptParams[3] });
	return 0;
}

static int8
StartKillFrenzy(CRunningScript *script, int32)
{
	return script->StartKillFrenzy();
}

static int8
ReadKillFrenzyStatus(CRunningScript *script, int32)
{
	ScriptParams[0] = CDarkel::ReadStatus();
	script->StoreParameters(&script->m_nIp, 1);
	return 0;
}

static int8
SqrtCommand(CRunningScript *script, int32)
{
	script->CollectParameters(&script->m_nIp, 1);
	*(float*)&ScriptParams[0] = Sqrt(*(float*)&ScriptParams[0]);
	script->StoreParameters(&script->m_nIp, 1);
	return 0;
}

static int8
LocatePlayerAnyMeansCar2d(CRunningScript *script, int32 command)
{
	script->LocatePlayerCarCommand(command, &script->m_nIp);
	return 0;
}

static int8
LocateCharAnyMeansCar2d(CRunningScript *script, int32 command)
{
	script->LocateCharCarCommand(command, &script->m_nIp);
	return 0;
}

static int8
GenerateRandomFloatInRange(CRunningScript *script, int32)
{
	script->CollectParameters(&script->m_nIp, 2);
	*(float*)&ScriptParams[0] = CGeneral::GetRandomNumberInRange(*(float*)&ScriptParams[0], *(float*)&ScriptParams[1]);
	script->StoreParameters(&script->m_nIp, 1);
	return 0;
}

static int8
GenerateRandomIntInRange(CRunningScript *script, int32)
{
	script->CollectParameters(&script->m_nIp, 2);
	ScriptParams[0] = CGeneral::GetRandomNumberInRange(ScriptParams[0], ScriptParams[1]);
	script->StoreParameters(&script->m_nIp, 1);
	return 0;
}

static int8
LockCarDoors(CRunningScript *script, int32)
{
	script->CollectParameters(&script->m_nIp, 2);
	CVehicle* pVehicle = CPools::GetVehiclePool()->GetAt(ScriptParams[0]);
	script_assert(pVehicle);
	pVehicle->m_nDoorLock = (eCarLock)ScriptParams[1];
	return 0;
}

static int8
ExplodeCar(CRunningScript *script, int32)
{
	script->CollectParameters(&script->m_nIp, 1);
	CVehicle* pVehicle = CPools::GetVehiclePool()->GetAt(ScriptParams[0]);
	script_assert(pVehicle);
	pVehicle->BlowUpCar(nil);
	return 0;
}

static int8
AddExplosion(CRunningScript *script, int32)
{
	script->CollectParameters(&script->m_nIp, 4);
	CExplosion::AddExplosion({ nil, nil }, (eExplosionType)ScriptParams[3], *(CVector*)&ScriptParams[0], 0);
	return 0;
}

static int8
IsCarUpright(CRunningScript *script, int32)
{
	script->CollectParameters(&script->m_nIp, 1);
	CVehicle* pVehicle = CPools::GetVehiclePool()->GetAt(ScriptParams[0]);
	script_assert(pVehicle);
	script->UpdateCompareFlag(pVehicle->GetUp().z >= 0.0f);
	return 0;
}

static int8
TurnCharToFaceChar(CRunningScript *script, int32)
{
	return script->TurnCharToFaceChar();
}

static int8
TurnCharToFacePlayer(CRunningScript *script, int32)
{
	return script->TurnCharToFacePlayer();
}

static int8
TurnPlayerToFaceChar(CRunningScript *script, int32)
{
	return script->TurnPlayerToFaceChar();
}

static int8
SetCharObjGotoCoordOnFoot(CRunningScript *script, int32)
{
	return script->SetCharObjGotoCoordOnFoot();
}

static int8
CreatePickup(CRunningScript *script, int32)
{
	return script->CreatePickup();
}

static int8
HasPickupBeenCollected(CRunningScript *script, int32)
{
	script->CollectParameters(&script->m_nIp, 1);
	script->UpdateCompareFlag(CPickups::IsPickUpPickedUp(ScriptParams[0]) != 0);
	return 0;
}

static int8
RemovePickup(CRunningScript *script, int32)
{
	script->CollectParameters(&script->m_nIp, 1);
	CPickups::RemovePickUp(ScriptParams[0]);
	return 0;
}

static int8
SetTaxiLights(CRunningScript *script, int32)
{
	return script->SetTaxiLights();
}

static int8
PrintBigQ(CRunningScript *script, int32)
{
	wchar* text = CTheScripts::GetTextByKeyFromScript(&script->m_nIp);
	script->CollectParameters(&script->m_nIp, 2);
	CMessages::AddBigMessageQ(text, ScriptParams[0], ScriptParams[1] - 1);
	return 0;
}

static int8
PrintWithNumberBigQ(CRunningScript *script, int32)
{
	return script->PrintWithNumberBigQ();
}

static int8
SetGarage(CRunningScript *script, int32)
{
	return script->SetGarage();
}

static int8
SetGarageWithCarModel(CRunningScript *script, int32)
{
	return script->SetGarageWithCarModel();
}

static int8
SetTargetCarForMissionGarage(CRunningScript *script, int32)
{
	return script->SetTargetCarForMissionGarage();
}

static int8
IsCarInMissionGarage(CRunningScript *script, int32)
{
	script->CollectParameters(&script->m_nIp, 1);
	script->UpdateCompareFlag(CGarages::HasCarBeenDroppedOffYet(ScriptParams[0]));
	return 0;
}

static int8
SetFreeBombs(CRunningScript *script, int32)
{
	script->CollectParameters(&script->m_nIp, 1);
	CGarages::SetFreeBombs(ScriptParams[0] != 0);
	return 0;
}

#if GTA_VERSION <= GTA3_PS2_160
static int8
SetPowerpoint(CRunningScript *script, int32)
{
	script->CollectParameters(&script->m_nIp, 7);
	float f1 = *(float*)&ScriptParams[0];
	float f2 = *(float*)&ScriptParams[1];
	float f3 = *(float*)&ScriptParams[2];
	float f4 = *(float*)&ScriptParams[3];
	float f5 = *(float*)&ScriptParams[4];
	float f6 = *(float*)&ScriptParams[5];
	float temp;

	if (f1 > f4) {
		temp = f1;
		f1 = f4;
		f4 = temp;
	}

	if (f2 > f5) {
		temp = f2;
		f2 = f5;
		f5 = temp;
	}

	if (f3 > f6) {
		temp = f3;
		f3 = f6;
		f6 = temp;
	}

	CPowerPoints::GenerateNewOne(f1, f2, f3, f4, f5, f6, *(uint8*)&ScriptParams[6]);

	return 0;
}

#endif // GTA_VERSION <= GTA3_PS2_160

static int8
SetAllTaxiLights(CRunningScript *script, int32)
{
	script->CollectParameters(&script->m_nIp, 1);
	CAutomobile::SetAllTaxiLights(ScriptParams[0] != 0);
	return 0;
}

static int8
IsCarArmedWithAnyBomb(CRunningScript *script, int32)
{
	return script->IsCarArmedWithAnyBomb();
}

static int8
ApplyBrakesToPlayersCar(CRunningScript *script, int32)
{
	script->CollectParameters(&script->m_nIp, 2);
	CPad::GetPad(ScriptParams[0])->bApplyBrakes = (ScriptParams[1] != 0);
	return 0;
}

static int8
SetPlayerHealth(CRunningScript *script, int32)
{
	return script->SetPlayerHealth();
}

static int8
SetCharHealth(CRunningScript *script, int32)
{
	return script->SetCharHealth();
}

static int8
SetCarHealth(CRunningScript *script, int32)
{
	return script->SetCarHealth();
}

static int8
GetPlayerHealth(CRunningScript *script, int32)
{
	script->CollectParameters(&script->m_nIp, 1);
	CPed* pPed = CWorld::Players[ScriptParams[0]].m_pPed;
	script_assert(pPed);
	ScriptParams[0] = pPed->m_fHealth; // correct cast float to int
	script->StoreParameters(&script->m_nIp, 1);
	return 0;
}

static int8
GetCharHealth(CRunningScript *script, int32)
{
	return script->GetCharHealth();
}

static int8
GetCarHealth(CRunningScript *script, int32)
{
	return script->GetCarHealth();
}

static int8
IsCarArmedWithBomb(CRunningScript *script, int32)
{
	return script->IsCarArmedWithBomb();
}

static int8
ChangeCarColour(CRunningScript *script, int32)
{
	return script->ChangeCarColour();
}

static int8
SwitchPedRoadsOn(CRunningScript *script, int32)
{
	return script->SwitchPedRoadsOn();
}

static int8
SwitchPedRoadsOff(CRunningScript *script, int32)
{
	return script->SwitchPedRoadsOff();
}

static int8
CharLookAtCharAlways(CRunningScript *script, int32)
{
	return script->CharLookAtCharAlways();
}

static int8
CharLookAtPlayerAlways(CRunningScript *script, int32)
{
	return script->CharLookAtPlayerAlways();
}

static int8
PlayerLookAtCharAlways(CRunningScript *script, int32)
{
	return script->PlayerLookAtCharAlways();
}

static int8
StopCharLooking(CRunningScript *script, int32)
{
	return script->StopCharLooking();
}

static int8
StopPlayerLooking(CRunningScript *script, int32)
{
	return script->StopPlayerLooking();
}

static int8
SwitchHelicopter(CRunningScript *script, int32)
{
	script->CollectParameters(&script->m_nIp, 1);
	CHeli::ActivateHeli(ScriptParams[0] != 0);
	return 0;

	//case COMMAND_SET_GANG_ATTITUDE:
	//case COMMAND_SET_GANG_GANG_ATTITUDE:
	//case COMMAND_SET_GANG_PLAYER_ATTITUDE:
	//case COMMAND_SET_GANG_PED_MODELS:
}

static int8
SetGangCarModel(CRunningScript *script, int32)
{
	script->CollectParameters(&script->m_nIp, 2);
	CGangs::SetGangVehicleModel(ScriptParams[0], ScriptParams[1]);
	return 0;
}

static int8
SetGangWeapons(CRunningScript *script, int32)
{
	script->CollectParameters(&script->m_nIp, 3);
	CGangs::SetGangWeapons(ScriptParams[0], (eWeaponType)ScriptParams[1], (eWeaponType)ScriptParams[2]);
	return 0;
}

static int8
SetCharObjRunToArea(CRunningScript *script, int32)
{
	script->CollectParameters(&script->m_nIp, 5);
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
	pPed->SetObjective(OBJECTIVE_RUN_TO_AREA, pos, radius);
	return 0;
}

static int8
SetCharObjRunToCoord(CRunningScript *script, int32)
{
	return script->SetCharObjRunToCoord();
}

static int8
IsPlayerTouchingObjectOnFoot(CRunningScript *script, int32)
{
	return script->CheckPlayerTouchingObjectOnFoot();
}

static int8
IsCharTouchingObjectOnFoot(CRunningScript *script, int32)
{
	return script->CheckCharTouchingObjectOnFoot();
}

static int8
LoadSpecialCharacter(CRunningScript *script, int32)
{
	return script->LoadSpecialCharacter();
}

static int8
HasSpecialCharacterLoaded(CRunningScript *script, int32)
{
	script->CollectParameters(&script->m_nIp, 1);
	script->UpdateCompareFlag(CStreaming::HasSpecialCharLoaded(ScriptParams[0] - 1));
	return 0;
}

static int8
FlashCar(CRunningScript *script, int32)
{
	script->CollectParameters(&script->m_nIp, 2);
	CVehicle* pVehicle = CPools::GetVehiclePool()->GetAt(ScriptParams[0]);
	script_assert(pVehicle);
	pVehicle->bHasBlip = (ScriptParams[1] != 0);
	return 0;
}

static int8
FlashChar(CRunningScript *script, int32)
{
	script->CollectParameters(&script->m_nIp, 2);
	CPed* pPed = CPools::GetPedPool()->GetAt(ScriptParams[0]);
	script_assert(pPed);
	pPed->bHasBlip = (ScriptParams[1] != 0);
	return 0;
}

static int8
FlashObject(CRunningScript *script, int32)
{
	script->CollectParameters(&script->m_nIp, 2);
	CObject* pObject = CPools::GetObjectPool()->GetAt(ScriptParams[0]);
	script_assert(pObject);
	pObject->bHasBlip = (ScriptParams[1] != 0);
	return 0;
}

static int8
IsPlayerInRemoteMode(CRunningScript *script, int32)
{
	script->CollectParameters(&script->m_nIp, 1);
	script->UpdateCompareFlag(CWorld::Players[ScriptParams[0]].IsPlayerInRemoteMode());
	return 0;
}

static int8
ArmCarWithBomb(CRunningScript *script, int32)
{
	return script->ArmCarWithBomb();
}

static int8
SetCharPersonality(CRunningScript *script, int32)
{
	script->CollectParameters(&script->m_nIp, 2);
	CPed* pPed = CPools::GetPedPool()->GetAt(ScriptParams[0]);
	script_assert(pPed);
	pPed->SetPedStats((ePedStats)ScriptParams[1]);
	return 0;
}

static int8
SetCutsceneOffset(CRunningScript *script, int32)
{
	script->CollectParameters(&script->m_nIp, 3);
	CCutsceneMgr::SetCutsceneOffset(*(CVector*)&ScriptParams[0]);
	return 0;
}

static int8
SetAnimGroupForChar(CRunningScript *script, int32)
{
	script->CollectParameters(&script->m_nIp, 2);
	CPed* pPed = CPools::GetPedPool()->GetAt(ScriptParams[0]);
	script_assert(pPed);
	pPed->m_animGroup = (AssocGroupId)ScriptParams[1];
	return 0;
}

static int8
SetAnimGroupForPlayer(CRunningScript *script, int32)
{
	script->CollectParameters(&script->m_nIp, 2);
	CPed* pPed = CWorld::Players[ScriptParams[0]].m_pPed;
	script_assert(pPed);
	pPed->m_animGroup = (AssocGroupId)ScriptParams[1];
	return 0;
}

static int8
RequestModel(CRunningScript *script, int32)
{
	script->CollectParameters(&script->m_nIp, 1);
	int model = GetModelFromParam(ScriptParams[0]);
	CStreaming::RequestModel(model, STREAMFLAGS_DEPENDENCY | STREAMFLAGS_NOFADE | STREAMFLAGS_SCRIPTOWNED);
	return 0;
}

static int8
HasModelLoaded(CRunningScript *script, int32)
{
	script->CollectParameters(&script->m_nIp, 1);
	int model = GetModelFromParam(ScriptParams[0]);
	script->UpdateCompareFlag(CStreaming::HasModelLoaded(model));
	return 0;
}

static int8
MarkModelAsNoLongerNeeded(CRunningScript *script, int32)
{
	script->CollectParameters(&script->m_nIp, 1);
	int model = GetModelFromParam(ScriptParams[0]);
	CStreaming::SetMissionDoesntRequireModel(model);
	return 0;
}

static int8
GrabPhone(CRunningScript *script, int32)
{
	script->CollectParameters(&script->m_nIp, 2);
	ScriptParams[0] = gPhoneInfo.GrabPhone(*(float*)&ScriptParams[0], *(float*)&ScriptParams[1]);
	script->StoreParameters(&script->m_nIp, 1);
	return 0;
}

static int8
SetRepeatedPhoneMessage(CRunningScript *script, int32)
{
	script->CollectParameters(&script->m_nIp, 1);
	wchar* text = CTheScripts::GetTextByKeyFromScript(&script->m_nIp);
	gPhoneInfo.SetPhoneMessage_Repeatedly(ScriptParams[0], { text, nil, nil, nil, nil, nil });
	return 0;
}

static int8
SetPhoneMessage(CRunningScript *script, int32)
{
	script->CollectParameters(&script->m_nIp, 1);
	wchar* text = CTheScripts::GetTextByKeyFromScript(&script->m_nIp);
	gPhoneInfo.SetPhoneMessage_JustOnce(ScriptParams[0], { text, nil, nil, nil, nil, nil });
	return 0;
}

static int8
HasPhoneDisplayedMessage(CRunningScript *script, int32)
{
	script->CollectParameters(&script->m_nIp, 1);
	script->UpdateCompareFlag(gPhoneInfo.HasMessageBeenDisplayed(ScriptParams[0]));
	return 0;
}

static int8
TurnPhoneOff(CRunningScript *script, int32)
{
	script->CollectParameters(&script->m_nIp, 1);
	gPhoneInfo.SetPhoneMessage_JustOnce(ScriptParams[0], { nil, nil, nil, nil, nil, nil });
	return 0;
}

static int8
DrawCorona(CRunningScript *script, int32)
{
	return script->DrawCorona();
}

static int8
DrawLight(CRunningScript *script, int32)
{
	return script->DrawLight();
}

static int8
StoreWeather(CRunningScript *script, int32)
{
	CWeather::StoreWeatherState();
	return 0;
}

static int8
RestoreWeather(CRunningScript *script, int32)
{
	CWeather::RestoreWeatherState();
	return 0;
}

static int8
StoreClock(CRunningScript *script, int32)
{
	CClock::StoreClock();
	return 0;
}

static int8
RestoreClock(CRunningScript *script, int32)
{
	CClock::RestoreClock();
	return 0;
}

static int8
RestartCriticalMission(CRunningScript *script, int32)
{
	return script->RestartCriticalMission();
}

static int8
IsPlayerPlaying(CRunningScript *script, int32)
{
	script->CollectParameters(&script->m_nIp, 1);
	script->UpdateCompareFlag(CWorld::Players[ScriptParams[0]].m_WBState == WBSTATE_PLAYING);
	return 0;
}

#ifdef GTA_SCRIPT_COLLECTIVE
static int8
SetCollObjNoObj(CRunningScript *script, int32)
{
	script->CollectParameters(&script->m_nIp, 1);
	CTheScripts::SetObjectiveForAllPedsInCollective(ScriptParams[0], OBJECTIVE_NONE);
	return 0;
}

#endif

struct CommandHandler
{
	int32 command;
	int8 (*run)(CRunningScript *script, int32 command);
};

static const CommandHandler Handlers[] = {
	{ COMMAND_IS_CAR_UPSIDEDOWN, IsCarUpsidedown },
	{ COMMAND_GET_PLAYER_CHAR, GetPlayerChar },
	{ COMMAND_CANCEL_OVERRIDE_RESTART, CancelOverrideRestart },
	{ COMMAND_SET_POLICE_IGNORE_PLAYER, SetPoliceIgnorePlayer },
	{ COMMAND_ADD_PAGER_MESSAGE_WITH_NUMBER, AddPagerMessageWithNumber },
	{ COMMAND_START_KILL_FRENZY, StartKillFrenzy },
	{ COMMAND_READ_KILL_FRENZY_STATUS, ReadKillFrenzyStatus },
	{ COMMAND_SQRT, SqrtCommand },
	{ COMMAND_LOCATE_PLAYER_ANY_MEANS_CAR_2D, LocatePlayerAnyMeansCar2d },
	{ COMMAND_LOCATE_PLAYER_ON_FOOT_CAR_2D, LocatePlayerAnyMeansCar2d },
	{ COMMAND_LOCATE_PLAYER_IN_CAR_CAR_2D, LocatePlayerAnyMeansCar2d },
	{ COMMAND_LOCATE_PLAYER_ANY_MEANS_CAR_3D, LocatePlayerAnyMeansCar2d },
	{ COMMAND_LOCATE_PLAYER_ON_FOOT_CAR_3D, LocatePlayerAnyMeansCar2d },
	{ COMMAND_LOCATE_PLAYER_IN_CAR_CAR_3D, LocatePlayerAnyMeansCar2d },
	{ COMMAND_LOCATE_CHAR_ANY_MEANS_CAR_2D, LocateCharAnyMeansCar2d },
	{ COMMAND_LOCATE_CHAR_ON_FOOT_CAR_2D, LocateCharAnyMeansCar2d },
	{ COMMAND_LOCATE_CHAR_IN_CAR_CAR_2D, LocateCharAnyMeansCar2d },
	{ COMMAND_LOCATE_CHAR_ANY_MEANS_CAR_3D, LocateCharAnyMeansCar2d },
	{ COMMAND_LOCATE_CHAR_ON_FOOT_CAR_3D, LocateCharAnyMeansCar2d },
	{ COMMAND_LOCATE_CHAR_IN_CAR_CAR_3D, LocateCharAnyMeansCar2d },
	{ COMMAND_GENERATE_RANDOM_FLOAT_IN_RANGE, GenerateRandomFloatInRange },
	{ COMMAND_GENERATE_RANDOM_INT_IN_RANGE, GenerateRandomIntInRange },
	{ COMMAND_LOCK_CAR_DOORS, LockCarDoors },
	{ COMMAND_EXPLODE_CAR, ExplodeCar },
	{ COMMAND_ADD_EXPLOSION, AddExplosion },
	{ COMMAND_IS_CAR_UPRIGHT, IsCarUpright },
	{ COMMAND_TURN_CHAR_TO_FACE_CHAR, TurnCharToFaceChar },
	{ COMMAND_TURN_CHAR_TO_FACE_PLAYER, TurnCharToFacePlayer },
	{ COMMAND_TURN_PLAYER_TO_FACE_CHAR, TurnPlayerToFaceChar },
	{ COMMAND_SET_CHAR_OBJ_GOTO_COORD_ON_FOOT, SetCharObjGotoCoordOnFoot },
	/* Not implemented*/
	//case COMMAND_SET_CHAR_OBJ_GOTO_COORD_IN_CAR:
	{ COMMAND_CREATE_PICKUP, CreatePickup },
	{ COMMAND_HAS_PICKUP_BEEN_COLLECTED, HasPickupBeenCollected },
	{ COMMAND_REMOVE_PICKUP, RemovePickup },
	{ COMMAND_SET_TAXI_LIGHTS, SetTaxiLights },
	{ COMMAND_PRINT_BIG_Q, PrintBigQ },
	{ COMMAND_PRINT_WITH_NUMBER_BIG_Q, PrintWithNumberBigQ },
	{ COMMAND_SET_GARAGE, SetGarage },
	{ COMMAND_SET_GARAGE_WITH_CAR_MODEL, SetGarageWithCarModel },
	{ COMMAND_SET_TARGET_CAR_FOR_MISSION_GARAGE, SetTargetCarForMissionGarage },
	{ COMMAND_IS_CAR_IN_MISSION_GARAGE, IsCarInMissionGarage },
	{ COMMAND_SET_FREE_BOMBS, SetFreeBombs },
#if GTA_VERSION <= GTA3_PS2_160
	{ COMMAND_SET_POWERPOINT, SetPowerpoint },
#endif // GTA_VERSION <= GTA3_PS2_160
	{ COMMAND_SET_ALL_TAXI_LIGHTS, SetAllTaxiLights },
	{ COMMAND_IS_CAR_ARMED_WITH_ANY_BOMB, IsCarArmedWithAnyBomb },
	{ COMMAND_APPLY_BRAKES_TO_PLAYERS_CAR, ApplyBrakesToPlayersCar },
	{ COMMAND_SET_PLAYER_HEALTH, SetPlayerHealth },
	{ COMMAND_SET_CHAR_HEALTH, SetCharHealth },
	{ COMMAND_SET_CAR_HEALTH, SetCarHealth },
	{ COMMAND_GET_PLAYER_HEALTH, GetPlayerHealth },
	{ COMMAND_GET_CHAR_HEALTH, GetCharHealth },
	{ COMMAND_GET_CAR_HEALTH, GetCarHealth },
	{ COMMAND_IS_CAR_ARMED_WITH_BOMB, IsCarArmedWithBomb },
	{ COMMAND_CHANGE_CAR_COLOUR, ChangeCarColour },
	{ COMMAND_SWITCH_PED_ROADS_ON, SwitchPedRoadsOn },
	{ COMMAND_SWITCH_PED_ROADS_OFF, SwitchPedRoadsOff },
	{ COMMAND_CHAR_LOOK_AT_CHAR_ALWAYS, CharLookAtCharAlways },
	{ COMMAND_CHAR_LOOK_AT_PLAYER_ALWAYS, CharLookAtPlayerAlways },
	{ COMMAND_PLAYER_LOOK_AT_CHAR_ALWAYS, PlayerLookAtCharAlways },
	{ COMMAND_STOP_CHAR_LOOKING, StopCharLooking },
	{ COMMAND_STOP_PLAYER_LOOKING, StopPlayerLooking },
	{ COMMAND_SWITCH_HELICOPTER, SwitchHelicopter },
	{ COMMAND_SET_GANG_CAR_MODEL, SetGangCarModel },
	{ COMMAND_SET_GANG_WEAPONS, SetGangWeapons },
	{ COMMAND_SET_CHAR_OBJ_RUN_TO_AREA, SetCharObjRunToArea },
	{ COMMAND_SET_CHAR_OBJ_RUN_TO_COORD, SetCharObjRunToCoord },
	{ COMMAND_IS_PLAYER_TOUCHING_OBJECT_ON_FOOT, IsPlayerTouchingObjectOnFoot },
	{ COMMAND_IS_CHAR_TOUCHING_OBJECT_ON_FOOT, IsCharTouchingObjectOnFoot },
	{ COMMAND_LOAD_SPECIAL_CHARACTER, LoadSpecialCharacter },
	{ COMMAND_HAS_SPECIAL_CHARACTER_LOADED, HasSpecialCharacterLoaded },
	{ COMMAND_FLASH_CAR, FlashCar },
	{ COMMAND_FLASH_CHAR, FlashChar },
	{ COMMAND_FLASH_OBJECT, FlashObject },
	{ COMMAND_IS_PLAYER_IN_REMOTE_MODE, IsPlayerInRemoteMode },
	{ COMMAND_ARM_CAR_WITH_BOMB, ArmCarWithBomb },
	{ COMMAND_SET_CHAR_PERSONALITY, SetCharPersonality },
	{ COMMAND_SET_CUTSCENE_OFFSET, SetCutsceneOffset },
	{ COMMAND_SET_ANIM_GROUP_FOR_CHAR, SetAnimGroupForChar },
	{ COMMAND_SET_ANIM_GROUP_FOR_PLAYER, SetAnimGroupForPlayer },
	{ COMMAND_REQUEST_MODEL, RequestModel },
	{ COMMAND_HAS_MODEL_LOADED, HasModelLoaded },
	{ COMMAND_MARK_MODEL_AS_NO_LONGER_NEEDED, MarkModelAsNoLongerNeeded },
	{ COMMAND_GRAB_PHONE, GrabPhone },
	{ COMMAND_SET_REPEATED_PHONE_MESSAGE, SetRepeatedPhoneMessage },
	{ COMMAND_SET_PHONE_MESSAGE, SetPhoneMessage },
	{ COMMAND_HAS_PHONE_DISPLAYED_MESSAGE, HasPhoneDisplayedMessage },
	{ COMMAND_TURN_PHONE_OFF, TurnPhoneOff },
	{ COMMAND_DRAW_CORONA, DrawCorona },
	{ COMMAND_DRAW_LIGHT, DrawLight },
	{ COMMAND_STORE_WEATHER, StoreWeather },
	{ COMMAND_RESTORE_WEATHER, RestoreWeather },
	{ COMMAND_STORE_CLOCK, StoreClock },
	{ COMMAND_RESTORE_CLOCK, RestoreClock },
	{ COMMAND_RESTART_CRITICAL_MISSION, RestartCriticalMission },
	{ COMMAND_IS_PLAYER_PLAYING, IsPlayerPlaying },
#ifdef GTA_SCRIPT_COLLECTIVE
	{ COMMAND_SET_COLL_OBJ_NO_OBJ, SetCollObjNoObj },
#endif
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

int8 CRunningScript::ProcessCommands500To599(int32 command)
{
	return RunCommand(this, command);
}
