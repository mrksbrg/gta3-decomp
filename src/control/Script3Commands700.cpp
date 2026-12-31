#include "common.h"

#include "Script.h"
#include "ScriptCommands.h"
#include "Boat.h"
#include "CarCtrl.h"
#include "Cranes.h"
#include "CutsceneMgr.h"
#include "Fire.h"
#include "General.h"
#include "Garages.h"
#include "Messages.h"
#include "Pickups.h"
#include "Population.h"
#include "Pools.h"
#include "ProjectileInfo.h"
#include "Stats.h"
#include "Streaming.h"
#include "WaterLevel.h"
#include "Zones.h"
#include "Wanted.h"
#include "Script3Commands700Helpers.h"

static void
PutOnGroundIfNoHeight(CVector &pos)
{
	if (pos.z <= MAP_Z_LOW_LIMIT)
		pos.z = CWorld::FindGroundZForCoord(pos.x, pos.y);
}

static void
PutPickupAboveGroundIfNoHeight(CVector &pos)
{
	if (pos.z <= MAP_Z_LOW_LIMIT)
		pos.z = CWorld::FindGroundZForCoord(pos.x, pos.y) + PICKUP_PLACEMENT_OFFSET;
}

static int8
SetSwatRequired(CRunningScript *script, int32)
{
	script->CollectParameters(&script->m_nIp, 1);
	FindPlayerPed()->m_pWanted->m_bSwatRequired = (ScriptParams[0] != 0);
	return 0;
}

static int8
SetFbiRequired(CRunningScript *script, int32)
{
	script->CollectParameters(&script->m_nIp, 1);
	FindPlayerPed()->m_pWanted->m_bFbiRequired = (ScriptParams[0] != 0);
	return 0;
}

static int8
SetArmyRequired(CRunningScript *script, int32)
{
	script->CollectParameters(&script->m_nIp, 1);
	FindPlayerPed()->m_pWanted->m_bArmyRequired = (ScriptParams[0] != 0);
	return 0;
}

static int8
IsCarInWater(CRunningScript *script, int32)
{
	return script->IsCarInWater();
}

static int8
GetClosestCharNode(CRunningScript *script, int32)
{
	return script->GetClosestCharNode();
}

static int8
GetClosestCarNode(CRunningScript *script, int32)
{
	return script->GetClosestCarNode();
}

static int8
CarGotoCoordinatesAccurate(CRunningScript *script, int32)
{
	return script->CarGotoCoordinatesAccurate();
}

static int8
StartPacmanRace(CRunningScript *script, int32)
{
	script->CollectParameters(&script->m_nIp, 1);
	CPacManPickups::StartPacManRace(ScriptParams[0]);
	return 0;
}

static int8
StartPacmanRecord(CRunningScript *script, int32)
{
	CPacManPickups::StartPacManRecord();
	return 0;
}

static int8
GetNumberOfPowerPillsEaten(CRunningScript *script, int32)
{
	ScriptParams[0] = CPacManPickups::QueryPowerPillsEatenInRace();
	script->StoreParameters(&script->m_nIp, 1);
	return 0;
}

static int8
ClearPacman(CRunningScript *script, int32)
{
	CPacManPickups::CleanUpPacManStuff();
	return 0;
}

static int8
StartPacmanScramble(CRunningScript *script, int32)
{
	script->CollectParameters(&script->m_nIp, 5);
	CVector pos = *(CVector*)&ScriptParams[0];
	PutOnGroundIfNoHeight(pos);
	CPacManPickups::StartPacManScramble(pos, *(float*)&ScriptParams[3], ScriptParams[4]);
	return 0;
}

static int8
GetNumberOfPowerPillsCarried(CRunningScript *script, int32)
{
	ScriptParams[0] = CPacManPickups::QueryPowerPillsCarriedByPlayer();
	script->StoreParameters(&script->m_nIp, 1);
	return 0;
}

static int8
ClearNumberOfPowerPillsCarried(CRunningScript *script, int32)
{
	CPacManPickups::ResetPowerPillsCarriedByPlayer();
	return 0;
}

static int8
IsCarOnScreen(CRunningScript *script, int32)
{
	script->CollectParameters(&script->m_nIp, 1);
	CVehicle* pVehicle = CPools::GetVehiclePool()->GetAt(ScriptParams[0]);
	script_assert(pVehicle);
	script->UpdateCompareFlag(IsEntityOnScreen(pVehicle));
	return 0;
}

static int8
IsCharOnScreen(CRunningScript *script, int32)
{
	script->CollectParameters(&script->m_nIp, 1);
	CPed* pPed = CPools::GetPedPool()->GetAt(ScriptParams[0]);
	script_assert(pPed);
	script->UpdateCompareFlag(IsEntityOnScreen(pPed));
	return 0;
}

static int8
IsObjectOnScreen(CRunningScript *script, int32)
{
	script->CollectParameters(&script->m_nIp, 1);
	CObject* pObject = CPools::GetObjectPool()->GetAt(ScriptParams[0]);
	script_assert(pObject);
	script->UpdateCompareFlag(IsEntityOnScreen(pObject));
	return 0;
}

static int8
GosubFile(CRunningScript *script, int32)
{
	return script->GosubFile();
}

static int8
GetGroundZFor3dCoord(CRunningScript *script, int32)
{
	return script->GetGroundZFor3DCoord();
}

static int8
StartScriptFire(CRunningScript *script, int32)
{
	script->CollectParameters(&script->m_nIp, 3);
	CVector pos = *(CVector*)&ScriptParams[0];
	PutOnGroundIfNoHeight(pos);
	ScriptParams[0] = gFireManager.StartScriptFire(pos, nil, 0.8f, 1);
	script->StoreParameters(&script->m_nIp, 1);
	return 0;
}

static int8
IsScriptFireExtinguished(CRunningScript *script, int32)
{
	script->CollectParameters(&script->m_nIp, 1);
	script->UpdateCompareFlag(gFireManager.IsScriptFireExtinguish(ScriptParams[0]));
	return 0;
}

static int8
RemoveScriptFire(CRunningScript *script, int32)
{
	script->CollectParameters(&script->m_nIp, 1);
	gFireManager.RemoveScriptFire(ScriptParams[0]);
	return 0;
}

static int8
SetComedyControls(CRunningScript *script, int32)
{
	script->CollectParameters(&script->m_nIp, 2);
	CVehicle* pVehicle = CPools::GetVehiclePool()->GetAt(ScriptParams[0]);
	script_assert(pVehicle);
	pVehicle->bComedyControls = (ScriptParams[1] != 0);
	return 0;
}

static int8
BoatGotoCoords(CRunningScript *script, int32)
{
	return script->BoatGotoCoords();
}

static int8
BoatStop(CRunningScript *script, int32)
{
	return script->BoatStop();
}

static int8
IsPlayerShootingInArea(CRunningScript *script, int32)
{
	script->CollectParameters(&script->m_nIp, 6);
	CPed* pPed = CWorld::Players[ScriptParams[0]].m_pPed;
	script_assert(pPed);
	CheckShootingInArea(script, pPed);
	return 0;
}

static int8
IsCharShootingInArea(CRunningScript *script, int32)
{
	script->CollectParameters(&script->m_nIp, 6);
	CPed* pPed = CPools::GetPedPool()->GetAt(ScriptParams[0]);
	script_assert(pPed);
	CheckShootingInArea(script, pPed);
	return 0;
}

static int8
IsCurrentPlayerWeapon(CRunningScript *script, int32)
{
	script->CollectParameters(&script->m_nIp, 2);
	CPed* pPed = CWorld::Players[ScriptParams[0]].m_pPed;
	script_assert(pPed);
	script->UpdateCompareFlag(ScriptParams[1] == pPed->m_weapons[pPed->m_currentWeapon].m_eWeaponType);
	return 0;
}

static int8
IsCurrentCharWeapon(CRunningScript *script, int32)
{
	script->CollectParameters(&script->m_nIp, 2);
	CPed* pPed = CPools::GetPedPool()->GetAt(ScriptParams[0]);
	script_assert(pPed);
	script->UpdateCompareFlag(ScriptParams[1] == pPed->m_weapons[pPed->m_currentWeapon].m_eWeaponType);
	return 0;
}

static int8
ClearNumberOfPowerPillsEaten(CRunningScript *script, int32)
{
	CPacManPickups::ResetPowerPillsEatenInRace();
	return 0;
}

static int8
AddPowerPill(CRunningScript *script, int32)
{
	script->CollectParameters(&script->m_nIp, 3);
	CVector pos = *(CVector*)&ScriptParams[0];
	PutOnGroundIfNoHeight(pos);
	CPacManPickups::GenerateOnePMPickUp(pos);
	return 0;
}

static int8
SetBoatCruiseSpeed(CRunningScript *script, int32)
{
	return script->SetBoatCruiseSpeed();
}

static int8
GetRandomCharInArea(CRunningScript *script, int32)
{
	return script->GetRandomCharInArea();
}

static int8
GetRandomCharInZone(CRunningScript *script, int32)
{
	return script->GetRandomCharInZone();
}

static int8
IsPlayerInTaxi(CRunningScript *script, int32)
{
	return script->IsPlayerInTaxi();
}

static int8
IsPlayerShooting(CRunningScript *script, int32)
{
	script->CollectParameters(&script->m_nIp, 1);
	CPed* pPed = CWorld::Players[ScriptParams[0]].m_pPed;
	script_assert(pPed);
	script->UpdateCompareFlag(pPed->bIsShooting);
	return 0;
}

static int8
IsCharShooting(CRunningScript *script, int32)
{
	script->CollectParameters(&script->m_nIp, 1);
	CPed* pPed = CPools::GetPedPool()->GetAt(ScriptParams[0]);
	script_assert(pPed);
	script->UpdateCompareFlag(pPed->bIsShooting);
	return 0;
}

static int8
CreateMoneyPickup(CRunningScript *script, int32)
{
	return script->CreateMoneyPickup();
}

static int8
SetCharAccuracy(CRunningScript *script, int32)
{
	script->CollectParameters(&script->m_nIp, 2);
	CPed* pPed = CPools::GetPedPool()->GetAt(ScriptParams[0]);
	script_assert(pPed);
	pPed->m_wepAccuracy = ScriptParams[1];
	return 0;
}

static int8
GetCarSpeed(CRunningScript *script, int32)
{
	return script->GetCarSpeed();
}

static int8
LoadCutscene(CRunningScript *script, int32)
{
	return script->LoadCutscene();
}

static int8
CreateCutsceneObject(CRunningScript *script, int32)
{
	return script->CreateObjectForCutscene();
}

static int8
SetCutsceneAnim(CRunningScript *script, int32)
{
	return script->SetAnimOfCutsceneObject();
}

static int8
StartCutscene(CRunningScript *script, int32)
{
	CCutsceneMgr::ms_cutsceneLoadStatus = 1;
	return 0;
}

static int8
GetCutsceneTime(CRunningScript *script, int32)
{
	ScriptParams[0] = CCutsceneMgr::GetCutsceneTimeInMilleseconds();
	script->StoreParameters(&script->m_nIp, 1);
	return 0;
}

static int8
HasCutsceneFinished(CRunningScript *script, int32)
{
	script->UpdateCompareFlag(CCutsceneMgr::HasCutsceneFinished());
	return 0;
}

static int8
ClearCutscene(CRunningScript *script, int32)
{
	CCutsceneMgr::DeleteCutsceneData();
	return 0;
}

static int8
RestoreCameraJumpcut(CRunningScript *script, int32)
{
	TheCamera.RestoreWithJumpCut();
	return 0;
}

static int8
CreateCollectable1(CRunningScript *script, int32)
{
	script->CollectParameters(&script->m_nIp, 3);
	CVector pos = *(CVector*)&ScriptParams[0];
	PutPickupAboveGroundIfNoHeight(pos);
	CPickups::GenerateNewOne(pos, MI_COLLECTABLE1, PICKUP_COLLECTABLE1, 0);
	return 0;
}

static int8
SetCollectable1Total(CRunningScript *script, int32)
{
	script->CollectParameters(&script->m_nIp, 1);
	CWorld::Players[CWorld::PlayerInFocus].m_nTotalPackages = ScriptParams[0];
	return 0;
}

static int8
IsProjectileInArea(CRunningScript *script, int32)
{
	CheckForProjectileInArea(script);
	return 0;
}

static int8
DestroyProjectilesInArea(CRunningScript *script, int32)
{
	script->CollectParameters(&script->m_nIp, 6);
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
	script->UpdateCompareFlag(CProjectileInfo::IsProjectileInRange({ infX, supX, infY, supY, infZ, supZ }, true));
	if (CTheScripts::DbgFlag)
		CTheScripts::DrawDebugCube({ infX, infY, infZ, supX, supY, supZ });
	return 0;
}

static int8
DropMine(CRunningScript *script, int32)
{
	script->CollectParameters(&script->m_nIp, 3);
	CVector pos = *(CVector*)&ScriptParams[0];
	PutPickupAboveGroundIfNoHeight(pos);
	CPickups::GenerateNewOne(pos, MI_CARMINE, PICKUP_MINE_INACTIVE, 0);
	return 0;
}

static int8
DropNauticalMine(CRunningScript *script, int32)
{
	script->CollectParameters(&script->m_nIp, 3);
	CVector pos = *(CVector*)&ScriptParams[0];
	PutPickupAboveGroundIfNoHeight(pos);
	CPickups::GenerateNewOne(pos, MI_NAUTICALMINE, PICKUP_MINE_INACTIVE, 0);
	return 0;
}

static int8
IsCharModel(CRunningScript *script, int32)
{
	script->CollectParameters(&script->m_nIp, 2);
	CPed* pPed = CPools::GetPedPool()->GetAt(ScriptParams[0]);
	script_assert(pPed);
	script->UpdateCompareFlag(ScriptParams[1] == pPed->GetModelIndex());
	return 0;
}

static int8
LoadSpecialModel(CRunningScript *script, int32)
{
	return script->LoadSpecialModel();
}

static int8
CreateCutsceneHead(CRunningScript *script, int32)
{
	return script->CreateCutsceneHead();
}

static int8
SetCutsceneHeadAnim(CRunningScript *script, int32)
{
	return script->SetCutsceneHeadAnim();
}

static int8
SinCommand(CRunningScript *script, int32)
{
	script->CollectParameters(&script->m_nIp, 1);
	*(float*)&ScriptParams[0] = Sin(DEGTORAD(*(float*)&ScriptParams[0]));
	script->StoreParameters(&script->m_nIp, 1);
	return 0;
}

static int8
CosCommand(CRunningScript *script, int32)
{
	script->CollectParameters(&script->m_nIp, 1);
	*(float*)&ScriptParams[0] = Cos(DEGTORAD(*(float*)&ScriptParams[0]));
	script->StoreParameters(&script->m_nIp, 1);
	return 0;
}

static int8
GetCarForwardX(CRunningScript *script, int32)
{
	script->CollectParameters(&script->m_nIp, 1);
	CVehicle* pVehicle = CPools::GetVehiclePool()->GetAt(ScriptParams[0]);
	float forwardX = pVehicle->GetForward().x / pVehicle->GetForward().Magnitude2D();
	*(float*)&ScriptParams[0] = forwardX;
	script->StoreParameters(&script->m_nIp, 1);
	return 0;
}

static int8
GetCarForwardY(CRunningScript *script, int32)
{
	script->CollectParameters(&script->m_nIp, 1);
	CVehicle* pVehicle = CPools::GetVehiclePool()->GetAt(ScriptParams[0]);
	float forwardY = pVehicle->GetForward().y / pVehicle->GetForward().Magnitude2D();
	*(float*)&ScriptParams[0] = forwardY;
	script->StoreParameters(&script->m_nIp, 1);
	return 0;
}

static int8
ChangeGarageType(CRunningScript *script, int32)
{
	script->CollectParameters(&script->m_nIp, 2);
	CGarages::ChangeGarageType(ScriptParams[0], ScriptParams[1], 0);
	return 0;
}

static int8
ActivateCrusherCrane(CRunningScript *script, int32)
{
	return script->ActivateCrusherCrane();
}

static int8
PrintWith2Numbers(CRunningScript *script, int32)
{
	wchar* text = CTheScripts::GetTextByKeyFromScript(&script->m_nIp);
	script->CollectParameters(&script->m_nIp, 4);
	CMessages::AddMessageWithNumber(text, ScriptParams[2], ScriptParams[3], { ScriptParams[0], ScriptParams[1], -1, -1, -1, -1 });
	return 0;
}

static int8
PrintWith2NumbersNow(CRunningScript *script, int32)
{
	wchar* text = CTheScripts::GetTextByKeyFromScript(&script->m_nIp);
	script->CollectParameters(&script->m_nIp, 4);
	CMessages::AddMessageJumpQWithNumber(text, ScriptParams[2], ScriptParams[3], { ScriptParams[0], ScriptParams[1], -1, -1, -1, -1 });
	return 0;
}

static int8
PrintWith2NumbersSoon(CRunningScript *script, int32)
{
	wchar* text = CTheScripts::GetTextByKeyFromScript(&script->m_nIp);
	script->CollectParameters(&script->m_nIp, 4);
	CMessages::AddMessageSoonWithNumber(text, ScriptParams[2], ScriptParams[3], { ScriptParams[0], ScriptParams[1], -1, -1, -1, -1 });
	return 0;
}

static int8
PrintWith3Numbers(CRunningScript *script, int32)
{
	wchar* text = CTheScripts::GetTextByKeyFromScript(&script->m_nIp);
	script->CollectParameters(&script->m_nIp, 5);
	CMessages::AddMessageWithNumber(text, ScriptParams[3], ScriptParams[4], { ScriptParams[0], ScriptParams[1], ScriptParams[2], -1, -1, -1 });
	return 0;
}

static int8
PrintWith3NumbersNow(CRunningScript *script, int32)
{
	wchar* text = CTheScripts::GetTextByKeyFromScript(&script->m_nIp);
	script->CollectParameters(&script->m_nIp, 5);
	CMessages::AddMessageJumpQWithNumber(text, ScriptParams[3], ScriptParams[4], { ScriptParams[0], ScriptParams[1], ScriptParams[2], -1, -1, -1 });
	return 0;
}

static int8
PrintWith3NumbersSoon(CRunningScript *script, int32)
{
	wchar* text = CTheScripts::GetTextByKeyFromScript(&script->m_nIp);
	script->CollectParameters(&script->m_nIp, 5);
	CMessages::AddMessageSoonWithNumber(text, ScriptParams[3], ScriptParams[4], { ScriptParams[0], ScriptParams[1], ScriptParams[2], -1, -1, -1 });
	return 0;
}

static int8
PrintWith4Numbers(CRunningScript *script, int32)
{
	wchar* text = CTheScripts::GetTextByKeyFromScript(&script->m_nIp);
	script->CollectParameters(&script->m_nIp, 6);
	CMessages::AddMessageWithNumber(text, ScriptParams[4], ScriptParams[5], { ScriptParams[0], ScriptParams[1], ScriptParams[2], ScriptParams[3], -1, -1 });
	return 0;
}

static int8
PrintWith4NumbersNow(CRunningScript *script, int32)
{
	wchar* text = CTheScripts::GetTextByKeyFromScript(&script->m_nIp);
	script->CollectParameters(&script->m_nIp, 6);
	CMessages::AddMessageJumpQWithNumber(text, ScriptParams[4], ScriptParams[5], { ScriptParams[0], ScriptParams[1], ScriptParams[2], ScriptParams[3], -1, -1 });
	return 0;
}

static int8
PrintWith4NumbersSoon(CRunningScript *script, int32)
{
	wchar* text = CTheScripts::GetTextByKeyFromScript(&script->m_nIp);
	script->CollectParameters(&script->m_nIp, 6);
	CMessages::AddMessageSoonWithNumber(text, ScriptParams[4], ScriptParams[5], { ScriptParams[0], ScriptParams[1], ScriptParams[2], ScriptParams[3], -1, -1 });
	return 0;
}

static int8
PrintWith5Numbers(CRunningScript *script, int32)
{
	wchar* text = CTheScripts::GetTextByKeyFromScript(&script->m_nIp);
	script->CollectParameters(&script->m_nIp, 7);
	CMessages::AddMessageWithNumber(text, ScriptParams[5], ScriptParams[6], { ScriptParams[0], ScriptParams[1], ScriptParams[2], ScriptParams[3], ScriptParams[4], -1 });
	return 0;
}

static int8
PrintWith5NumbersNow(CRunningScript *script, int32)
{
	wchar* text = CTheScripts::GetTextByKeyFromScript(&script->m_nIp);
	script->CollectParameters(&script->m_nIp, 7);
	CMessages::AddMessageJumpQWithNumber(text, ScriptParams[5], ScriptParams[6], { ScriptParams[0], ScriptParams[1], ScriptParams[2], ScriptParams[3], ScriptParams[4], -1 });
	return 0;
}

static int8
PrintWith5NumbersSoon(CRunningScript *script, int32)
{
	wchar* text = CTheScripts::GetTextByKeyFromScript(&script->m_nIp);
	script->CollectParameters(&script->m_nIp, 7);
	CMessages::AddMessageSoonWithNumber(text, ScriptParams[5], ScriptParams[6], { ScriptParams[0], ScriptParams[1], ScriptParams[2], ScriptParams[3], ScriptParams[4], -1 });
	return 0;
}

static int8
PrintWith6Numbers(CRunningScript *script, int32)
{
	wchar* text = CTheScripts::GetTextByKeyFromScript(&script->m_nIp);
	script->CollectParameters(&script->m_nIp, 8);
	CMessages::AddMessageWithNumber(text, ScriptParams[6], ScriptParams[7], { ScriptParams[0], ScriptParams[1], ScriptParams[2], ScriptParams[3], ScriptParams[4], ScriptParams[5] });
	return 0;
}

static int8
PrintWith6NumbersNow(CRunningScript *script, int32)
{
	wchar* text = CTheScripts::GetTextByKeyFromScript(&script->m_nIp);
	script->CollectParameters(&script->m_nIp, 8);
	CMessages::AddMessageJumpQWithNumber(text, ScriptParams[6], ScriptParams[7], { ScriptParams[0], ScriptParams[1], ScriptParams[2], ScriptParams[3], ScriptParams[4], ScriptParams[5] });
	return 0;
}

static int8
PrintWith6NumbersSoon(CRunningScript *script, int32)
{
	wchar* text = CTheScripts::GetTextByKeyFromScript(&script->m_nIp);
	script->CollectParameters(&script->m_nIp, 8);
	CMessages::AddMessageSoonWithNumber(text, ScriptParams[6], ScriptParams[7], { ScriptParams[0], ScriptParams[1], ScriptParams[2], ScriptParams[3], ScriptParams[4], ScriptParams[5] });
	return 0;
}

static int8
SetCharObjFollowCharInFormation(CRunningScript *script, int32)
{
	return script->SetCharObjFollowCharInFormation();
}

static int8
PlayerMadeProgress(CRunningScript *script, int32)
{
	script->CollectParameters(&script->m_nIp, 1);
	CStats::ProgressMade += ScriptParams[0];
	return 0;
}

static int8
SetProgressTotal(CRunningScript *script, int32)
{
	script->CollectParameters(&script->m_nIp, 1);
	CStats::TotalProgressInGame = ScriptParams[0];
	return 0;
}

static int8
RegisterJumpDistance(CRunningScript *script, int32)
{
	script->CollectParameters(&script->m_nIp, 1);
	CStats::MaximumJumpDistance = Max(CStats::MaximumJumpDistance, *(float*)&ScriptParams[0]);
	return 0;
}

static int8
RegisterJumpHeight(CRunningScript *script, int32)
{
	script->CollectParameters(&script->m_nIp, 1);
	CStats::MaximumJumpHeight = Max(CStats::MaximumJumpHeight, *(float*)&ScriptParams[0]);
	return 0;
}

static int8
RegisterJumpFlips(CRunningScript *script, int32)
{
	script->CollectParameters(&script->m_nIp, 1);
	CStats::MaximumJumpFlips = Max(CStats::MaximumJumpFlips, ScriptParams[0]);
	return 0;
}

static int8
RegisterJumpSpins(CRunningScript *script, int32)
{
	script->CollectParameters(&script->m_nIp, 1);
	CStats::MaximumJumpSpins = Max(CStats::MaximumJumpSpins, ScriptParams[0]);
	return 0;
}

static int8
RegisterJumpStunt(CRunningScript *script, int32)
{
	script->CollectParameters(&script->m_nIp, 1);
	CStats::BestStuntJump = Max(CStats::BestStuntJump, ScriptParams[0]);
	return 0;
}

static int8
RegisterUniqueJumpFound(CRunningScript *script, int32)
{
	++CStats::NumberOfUniqueJumpsFound;
	return 0;
}

static int8
SetUniqueJumpsTotal(CRunningScript *script, int32)
{
	script->CollectParameters(&script->m_nIp, 1);
	CStats::TotalNumberOfUniqueJumps = ScriptParams[0];
	return 0;
}

static int8
RegisterPassengerDroppedOffTaxi(CRunningScript *script, int32)
{
	++CStats::PassengersDroppedOffWithTaxi;
	return 0;
}

static int8
RegisterMoneyMadeTaxi(CRunningScript *script, int32)
{
	script->CollectParameters(&script->m_nIp, 1);
	CStats::MoneyMadeWithTaxi += ScriptParams[0];
	return 0;
}

static int8
RegisterMissionGiven(CRunningScript *script, int32)
{
	++CStats::MissionsGiven;
	return 0;
}

static int8
RegisterMissionPassedCommand(CRunningScript *script, int32)
{
	RegisterMissionPassed(script);
	return 0;
}

static int8
SetCharRunning(CRunningScript *script, int32)
{
	return script->SetCharRunning();
}

static int8
RemoveAllScriptFires(CRunningScript *script, int32)
{
	gFireManager.RemoveAllScriptFires();
	return 0;
}

static int8
IsFirstCarColour(CRunningScript *script, int32)
{
	script->CollectParameters(&script->m_nIp, 2);
	CVehicle* pVehicle = CPools::GetVehiclePool()->GetAt(ScriptParams[0]);
	script_assert(pVehicle);
	script->UpdateCompareFlag(pVehicle->m_currentColour1 == ScriptParams[1]);
	return 0;
}

static int8
IsSecondCarColour(CRunningScript *script, int32)
{
	script->CollectParameters(&script->m_nIp, 2);
	CVehicle* pVehicle = CPools::GetVehiclePool()->GetAt(ScriptParams[0]);
	script_assert(pVehicle);
	script->UpdateCompareFlag(pVehicle->m_currentColour2 == ScriptParams[1]);
	return 0;
}

static int8
HasCharBeenDamagedByWeapon(CRunningScript *script, int32)
{
	CheckCharDamagedByWeapon(script);
	return 0;
}

static int8
HasCarBeenDamagedByWeapon(CRunningScript *script, int32)
{
	CheckCarDamagedByWeapon(script);
	return 0;
}

static int8
IsCharInCharsGroup(CRunningScript *script, int32)
{
	return script->IsCharInCharsGroup();
}

struct CommandHandler
{
	int32 command;
	int8 (*run)(CRunningScript *script, int32 command);
};

static const CommandHandler Handlers[] = {
	{ COMMAND_SET_SWAT_REQUIRED, SetSwatRequired },
	{ COMMAND_SET_FBI_REQUIRED, SetFbiRequired },
	{ COMMAND_SET_ARMY_REQUIRED, SetArmyRequired },
	{ COMMAND_IS_CAR_IN_WATER, IsCarInWater },
	{ COMMAND_GET_CLOSEST_CHAR_NODE, GetClosestCharNode },
	{ COMMAND_GET_CLOSEST_CAR_NODE, GetClosestCarNode },
	{ COMMAND_CAR_GOTO_COORDINATES_ACCURATE, CarGotoCoordinatesAccurate },
	{ COMMAND_START_PACMAN_RACE, StartPacmanRace },
	{ COMMAND_START_PACMAN_RECORD, StartPacmanRecord },
	{ COMMAND_GET_NUMBER_OF_POWER_PILLS_EATEN, GetNumberOfPowerPillsEaten },
	{ COMMAND_CLEAR_PACMAN, ClearPacman },
	{ COMMAND_START_PACMAN_SCRAMBLE, StartPacmanScramble },
	{ COMMAND_GET_NUMBER_OF_POWER_PILLS_CARRIED, GetNumberOfPowerPillsCarried },
	{ COMMAND_CLEAR_NUMBER_OF_POWER_PILLS_CARRIED, ClearNumberOfPowerPillsCarried },
	{ COMMAND_IS_CAR_ON_SCREEN, IsCarOnScreen },
	{ COMMAND_IS_CHAR_ON_SCREEN, IsCharOnScreen },
	{ COMMAND_IS_OBJECT_ON_SCREEN, IsObjectOnScreen },
	{ COMMAND_GOSUB_FILE, GosubFile },
	{ COMMAND_GET_GROUND_Z_FOR_3D_COORD, GetGroundZFor3dCoord },
	{ COMMAND_START_SCRIPT_FIRE, StartScriptFire },
	{ COMMAND_IS_SCRIPT_FIRE_EXTINGUISHED, IsScriptFireExtinguished },
	{ COMMAND_REMOVE_SCRIPT_FIRE, RemoveScriptFire },
	{ COMMAND_SET_COMEDY_CONTROLS, SetComedyControls },
	{ COMMAND_BOAT_GOTO_COORDS, BoatGotoCoords },
	{ COMMAND_BOAT_STOP, BoatStop },
	{ COMMAND_IS_PLAYER_SHOOTING_IN_AREA, IsPlayerShootingInArea },
	{ COMMAND_IS_CHAR_SHOOTING_IN_AREA, IsCharShootingInArea },
	{ COMMAND_IS_CURRENT_PLAYER_WEAPON, IsCurrentPlayerWeapon },
	{ COMMAND_IS_CURRENT_CHAR_WEAPON, IsCurrentCharWeapon },
	{ COMMAND_CLEAR_NUMBER_OF_POWER_PILLS_EATEN, ClearNumberOfPowerPillsEaten },
	{ COMMAND_ADD_POWER_PILL, AddPowerPill },
	{ COMMAND_SET_BOAT_CRUISE_SPEED, SetBoatCruiseSpeed },
	{ COMMAND_GET_RANDOM_CHAR_IN_AREA, GetRandomCharInArea },
	{ COMMAND_GET_RANDOM_CHAR_IN_ZONE, GetRandomCharInZone },
	{ COMMAND_IS_PLAYER_IN_TAXI, IsPlayerInTaxi },
	{ COMMAND_IS_PLAYER_SHOOTING, IsPlayerShooting },
	{ COMMAND_IS_CHAR_SHOOTING, IsCharShooting },
	{ COMMAND_CREATE_MONEY_PICKUP, CreateMoneyPickup },
	{ COMMAND_SET_CHAR_ACCURACY, SetCharAccuracy },
	{ COMMAND_GET_CAR_SPEED, GetCarSpeed },
	{ COMMAND_LOAD_CUTSCENE, LoadCutscene },
	{ COMMAND_CREATE_CUTSCENE_OBJECT, CreateCutsceneObject },
	{ COMMAND_SET_CUTSCENE_ANIM, SetCutsceneAnim },
	{ COMMAND_START_CUTSCENE, StartCutscene },
	{ COMMAND_GET_CUTSCENE_TIME, GetCutsceneTime },
	{ COMMAND_HAS_CUTSCENE_FINISHED, HasCutsceneFinished },
	{ COMMAND_CLEAR_CUTSCENE, ClearCutscene },
	{ COMMAND_RESTORE_CAMERA_JUMPCUT, RestoreCameraJumpcut },
	{ COMMAND_CREATE_COLLECTABLE1, CreateCollectable1 },
	{ COMMAND_SET_COLLECTABLE1_TOTAL, SetCollectable1Total },
	{ COMMAND_IS_PROJECTILE_IN_AREA, IsProjectileInArea },
	{ COMMAND_DESTROY_PROJECTILES_IN_AREA, DestroyProjectilesInArea },
	{ COMMAND_DROP_MINE, DropMine },
	{ COMMAND_DROP_NAUTICAL_MINE, DropNauticalMine },
	{ COMMAND_IS_CHAR_MODEL, IsCharModel },
	{ COMMAND_LOAD_SPECIAL_MODEL, LoadSpecialModel },
	{ COMMAND_CREATE_CUTSCENE_HEAD, CreateCutsceneHead },
	{ COMMAND_SET_CUTSCENE_HEAD_ANIM, SetCutsceneHeadAnim },
	{ COMMAND_SIN, SinCommand },
	{ COMMAND_COS, CosCommand },
	{ COMMAND_GET_CAR_FORWARD_X, GetCarForwardX },
	{ COMMAND_GET_CAR_FORWARD_Y, GetCarForwardY },
	{ COMMAND_CHANGE_GARAGE_TYPE, ChangeGarageType },
	{ COMMAND_ACTIVATE_CRUSHER_CRANE, ActivateCrusherCrane },
	{ COMMAND_PRINT_WITH_2_NUMBERS, PrintWith2Numbers },
	{ COMMAND_PRINT_WITH_2_NUMBERS_NOW, PrintWith2NumbersNow },
	{ COMMAND_PRINT_WITH_2_NUMBERS_SOON, PrintWith2NumbersSoon },
	{ COMMAND_PRINT_WITH_3_NUMBERS, PrintWith3Numbers },
	{ COMMAND_PRINT_WITH_3_NUMBERS_NOW, PrintWith3NumbersNow },
	{ COMMAND_PRINT_WITH_3_NUMBERS_SOON, PrintWith3NumbersSoon },
	{ COMMAND_PRINT_WITH_4_NUMBERS, PrintWith4Numbers },
	{ COMMAND_PRINT_WITH_4_NUMBERS_NOW, PrintWith4NumbersNow },
	{ COMMAND_PRINT_WITH_4_NUMBERS_SOON, PrintWith4NumbersSoon },
	{ COMMAND_PRINT_WITH_5_NUMBERS, PrintWith5Numbers },
	{ COMMAND_PRINT_WITH_5_NUMBERS_NOW, PrintWith5NumbersNow },
	{ COMMAND_PRINT_WITH_5_NUMBERS_SOON, PrintWith5NumbersSoon },
	{ COMMAND_PRINT_WITH_6_NUMBERS, PrintWith6Numbers },
	{ COMMAND_PRINT_WITH_6_NUMBERS_NOW, PrintWith6NumbersNow },
	{ COMMAND_PRINT_WITH_6_NUMBERS_SOON, PrintWith6NumbersSoon },
	{ COMMAND_SET_CHAR_OBJ_FOLLOW_CHAR_IN_FORMATION, SetCharObjFollowCharInFormation },
	{ COMMAND_PLAYER_MADE_PROGRESS, PlayerMadeProgress },
	{ COMMAND_SET_PROGRESS_TOTAL, SetProgressTotal },
	{ COMMAND_REGISTER_JUMP_DISTANCE, RegisterJumpDistance },
	{ COMMAND_REGISTER_JUMP_HEIGHT, RegisterJumpHeight },
	{ COMMAND_REGISTER_JUMP_FLIPS, RegisterJumpFlips },
	{ COMMAND_REGISTER_JUMP_SPINS, RegisterJumpSpins },
	{ COMMAND_REGISTER_JUMP_STUNT, RegisterJumpStunt },
	{ COMMAND_REGISTER_UNIQUE_JUMP_FOUND, RegisterUniqueJumpFound },
	{ COMMAND_SET_UNIQUE_JUMPS_TOTAL, SetUniqueJumpsTotal },
	{ COMMAND_REGISTER_PASSENGER_DROPPED_OFF_TAXI, RegisterPassengerDroppedOffTaxi },
	{ COMMAND_REGISTER_MONEY_MADE_TAXI, RegisterMoneyMadeTaxi },
	{ COMMAND_REGISTER_MISSION_GIVEN, RegisterMissionGiven },
	{ COMMAND_REGISTER_MISSION_PASSED, RegisterMissionPassedCommand },
	{ COMMAND_SET_CHAR_RUNNING, SetCharRunning },
	{ COMMAND_REMOVE_ALL_SCRIPT_FIRES, RemoveAllScriptFires },
	{ COMMAND_IS_FIRST_CAR_COLOUR, IsFirstCarColour },
	{ COMMAND_IS_SECOND_CAR_COLOUR, IsSecondCarColour },
	{ COMMAND_HAS_CHAR_BEEN_DAMAGED_BY_WEAPON, HasCharBeenDamagedByWeapon },
	{ COMMAND_HAS_CAR_BEEN_DAMAGED_BY_WEAPON, HasCarBeenDamagedByWeapon },
	{ COMMAND_IS_CHAR_IN_CHARS_GROUP, IsCharInCharsGroup },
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

int8 CRunningScript::ProcessCommands700To799(int32 command)
{
	return RunCommand(this, command);
}
