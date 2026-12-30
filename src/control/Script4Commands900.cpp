#include "common.h"

#include "Script.h"
#include "ScriptCommands.h"
#include "AnimBlendAssociation.h"
#include "CarCtrl.h"
#include "Cranes.h"
#include "DMAudio.h"
#include "Frontend.h"
#include "Garages.h"
#include "General.h"
#include "Heli.h"
#include "Hud.h"
#include "Messages.h"
#include "ParticleObject.h"
#include "PedRoutes.h"
#include "Phones.h"
#include "Pickups.h"
#include "Plane.h"
#include "Pools.h"
#include "Population.h"
#include "Radar.h"
#include "RpAnimBlend.h"
#include "Rubbish.h"
#include "SpecialFX.h"
#include "Stats.h"
#include "Streaming.h"
#include "TxdStore.h"
#include "User.h"
#include "World.h"
#include "Zones.h"
#include "Wanted.h"

static void
PutOnGroundIfNoHeight(CVector &pos)
{
	if (pos.z <= MAP_Z_LOW_LIMIT)
		pos.z = CWorld::FindGroundZForCoord(pos.x, pos.y);
}

static void
ClearAreaOfCars(void)
{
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
	CWorld::ClearCarsFromArea({ infX, infY, infZ, supX, supY, supZ });
}

static void
LoadScriptTextures(const char *str)
{
	int slot = CTxdStore::FindTxdSlot("script");
	if (slot == -1)
		slot = CTxdStore::AddTxdSlot("script");
	CTxdStore::LoadTxd(slot, str);
	CTxdStore::AddRef(slot);
}

static void
MakeLowerCase(char *str)
{
	for (int i = 0; i < KEY_LENGTH_IN_SCRIPT; i++)
		str[i] = tolower(str[i]);
}

static int8
PrintStringInStringNow(CRunningScript *script, int32)
{
	wchar* source = CTheScripts::GetTextByKeyFromScript(&script->m_nIp);
	wchar* pstr = CTheScripts::GetTextByKeyFromScript(&script->m_nIp);
	script->CollectParameters(&script->m_nIp, 2);
	CMessages::AddMessageJumpQWithString(source, ScriptParams[0], ScriptParams[1], pstr);
	return 0;
}

static int8
Set5RepeatedPhoneMessages(CRunningScript *script, int32)
{
	return script->Set5RepeatedPhoneMessages();
}

static int8
Set5PhoneMessages(CRunningScript *script, int32)
{
	return script->Set5PhoneMessages();
}

static int8
Set6RepeatedPhoneMessages(CRunningScript *script, int32)
{
	return script->Set6RepeatedPhoneMessages();
}

static int8
Set6PhoneMessages(CRunningScript *script, int32)
{
	return script->Set6PhoneMessages();
}

static int8
IsPointObscuredByAMissionEntity(CRunningScript *script, int32)
{
	return script->IsPointObscuredByAMissionEntity();
}

static int8
LoadAllModelsNow(CRunningScript *script, int32)
{
	return script->LoadAllModelsNow();
}

static int8
AddToObjectVelocity(CRunningScript *script, int32)
{
	script->CollectParameters(&script->m_nIp, 4);
	CObject* pObject = CPools::GetObjectPool()->GetAt(ScriptParams[0]);
	script_assert(pObject);
	pObject->SetMoveSpeed(pObject->GetMoveSpeed() + METERS_PER_SECOND_TO_GAME_SPEED * *(CVector*)&ScriptParams[1]);
	return 0;
}

static int8
DrawSprite(CRunningScript *script, int32)
{
	return script->DrawSprite();
}

static int8
DrawRect(CRunningScript *script, int32)
{
	script->CollectParameters(&script->m_nIp, 8);
	CTheScripts::IntroRectangles[CTheScripts::NumberOfIntroRectanglesThisFrame].m_bIsUsed = true;
	CTheScripts::IntroRectangles[CTheScripts::NumberOfIntroRectanglesThisFrame].m_nTextureId = -1;
	CTheScripts::IntroRectangles[CTheScripts::NumberOfIntroRectanglesThisFrame].m_sRect = CRect(
		*(float*)&ScriptParams[0], *(float*)&ScriptParams[1], *(float*)&ScriptParams[0] + *(float*)&ScriptParams[2], *(float*)&ScriptParams[1] + *(float*)&ScriptParams[3]);
	CTheScripts::IntroRectangles[CTheScripts::NumberOfIntroRectanglesThisFrame].m_sColor = CRGBA(ScriptParams[4], ScriptParams[5], ScriptParams[6], ScriptParams[7]);
	CTheScripts::NumberOfIntroRectanglesThisFrame++;
	return 0;
}

static int8
LoadSprite(CRunningScript *script, int32)
{
	char str[52];
	script->CollectParameters(&script->m_nIp, 1);
	strncpy(str, (char*)&CTheScripts::ScriptSpace[script->m_nIp], KEY_LENGTH_IN_SCRIPT);
	MakeLowerCase(str);
	script->m_nIp += KEY_LENGTH_IN_SCRIPT;
	int slot = CTxdStore::FindTxdSlot("script");
	CTxdStore::PushCurrentTxd();
	CTxdStore::SetCurrentTxd(slot);
	CTheScripts::ScriptSprites[ScriptParams[0] - 1].SetTexture(str);
	CTxdStore::PopCurrentTxd();
	return 0;
}

static int8
LoadTextureDictionary(CRunningScript *script, int32)
{
	char str[52];
	strcpy(str, "models\\");
	strncpy(str + sizeof("models\\"), (char*)&CTheScripts::ScriptSpace[script->m_nIp], KEY_LENGTH_IN_SCRIPT);
	strcat(str, ".txd");
	script->m_nIp += KEY_LENGTH_IN_SCRIPT;
	LoadScriptTextures(str);
	return 0;
}

static int8
RemoveTextureDictionary(CRunningScript *script, int32)
{
	return script->RemoveTextureDictionary();
}

static int8
SetObjectDynamic(CRunningScript *script, int32)
{
	return script->SetObjectDynamic();
}

static int8
SetCharAnimSpeed(CRunningScript *script, int32)
{
	return script->SetCharAnimSpeed();
}

static int8
PlayMissionPassedTune(CRunningScript *script, int32)
{
	script->CollectParameters(&script->m_nIp, 1);
	DMAudio.ChangeMusicMode(MUSICMODE_FRONTEND);
	DMAudio.PlayFrontEndTrack(ScriptParams[0] + STREAMED_SOUND_MISSION_COMPLETED - 1, FALSE);
	return 0;
}

static int8
ClearArea(CRunningScript *script, int32)
{
	script->CollectParameters(&script->m_nIp, 5);
	CVector pos = *(CVector*)&ScriptParams[0];
	PutOnGroundIfNoHeight(pos);
	CWorld::ClearExcitingStuffFromArea(pos, *(float*)&ScriptParams[3], ScriptParams[4]);
	return 0;
}

static int8
FreezeOnscreenTimer(CRunningScript *script, int32)
{
	script->CollectParameters(&script->m_nIp, 1);
	CUserDisplay::OnscnTimer.m_bDisabled = ScriptParams[0] != 0;
	return 0;
}

static int8
SwitchCarSiren(CRunningScript *script, int32)
{
	return script->SwitchCarSiren();
}

static int8
SwitchPedRoadsOnAngled(CRunningScript *script, int32)
{
	script->CollectParameters(&script->m_nIp, 7);
	ThePaths.SwitchRoadsInAngledArea({ *(float*)&ScriptParams[0], *(float*)&ScriptParams[1], *(float*)&ScriptParams[2],
		*(float*)&ScriptParams[3], *(float*)&ScriptParams[4], *(float*)&ScriptParams[5], *(float*)&ScriptParams[6] }, 0, 1);
	return 0;
}

static int8
SwitchPedRoadsOffAngled(CRunningScript *script, int32)
{
	return script->SwitchPedRoadsOffAngled();
}

static int8
SwitchRoadsOnAngled(CRunningScript *script, int32)
{
	script->CollectParameters(&script->m_nIp, 7);
	ThePaths.SwitchRoadsInAngledArea({ *(float*)&ScriptParams[0], *(float*)&ScriptParams[1], *(float*)&ScriptParams[2],
		*(float*)&ScriptParams[3], *(float*)&ScriptParams[4], *(float*)&ScriptParams[5], *(float*)&ScriptParams[6] }, 1, 1);
	return 0;
}

static int8
SwitchRoadsOffAngled(CRunningScript *script, int32)
{
	script->CollectParameters(&script->m_nIp, 7);
	ThePaths.SwitchRoadsInAngledArea({ *(float*)&ScriptParams[0], *(float*)&ScriptParams[1], *(float*)&ScriptParams[2],
		*(float*)&ScriptParams[3], *(float*)&ScriptParams[4], *(float*)&ScriptParams[5], *(float*)&ScriptParams[6] }, 1, 0);
	return 0;
}

static int8
SetCarWatertight(CRunningScript *script, int32)
{
	script->CollectParameters(&script->m_nIp, 2);
	CVehicle* pVehicle = CPools::GetVehiclePool()->GetAt(ScriptParams[0]);
	script_assert(pVehicle);
	script_assert(pVehicle->m_vehType == VEHICLE_TYPE_CAR);
	CAutomobile* pCar = (CAutomobile*)pVehicle;
	pCar->bWaterTight = ScriptParams[1] != 0;
	return 0;
}

static int8
AddMovingParticleEffect(CRunningScript *script, int32)
{
	return script->AddMovingParticleEffect();
}

static int8
SetCharCantBeDraggedOut(CRunningScript *script, int32)
{
	return script->SetCharCantBeDraggedOut();
}

static int8
TurnCarToFaceCoord(CRunningScript *script, int32)
{
	return script->TurnCarToFaceCoord();
}

static int8
IsCraneLiftingCar(CRunningScript *script, int32)
{
	script->CollectParameters(&script->m_nIp, 3);
	CVehicle* pVehicle = CPools::GetVehiclePool()->GetAt(ScriptParams[2]);
	script->UpdateCompareFlag(CCranes::IsThisCarPickedUp(*(float*)&ScriptParams[0], *(float*)&ScriptParams[1], pVehicle));
	return 0;
}

static int8
DrawSphere(CRunningScript *script, int32)
{
	script->CollectParameters(&script->m_nIp, 4);
	CVector pos = *(CVector*)&ScriptParams[0];
	PutOnGroundIfNoHeight(pos);
	C3dMarkers::PlaceMarkerSet(CMarkerName((uintptr)script + script->m_nIp, MARKERTYPE_CYLINDER), pos, *(float*)&ScriptParams[3],
		{ SPHERE_MARKER_R, SPHERE_MARKER_G, SPHERE_MARKER_B, SPHERE_MARKER_A,
		SPHERE_MARKER_PULSE_PERIOD, SPHERE_MARKER_PULSE_FRACTION, 0 });
	return 0;
}

static int8
SetCarStatus(CRunningScript *script, int32)
{
	script->CollectParameters(&script->m_nIp, 2);
	CVehicle* pVehicle = CPools::GetVehiclePool()->GetAt(ScriptParams[0]);
	script_assert(pVehicle);
	pVehicle->SetStatus(ScriptParams[1]);
	return 0;
}

static int8
IsCharMale(CRunningScript *script, int32)
{
	return script->IsCharMale();
}

static int8
ScriptName(CRunningScript *script, int32)
{
	char str[52];
	strncpy(str, (char*)&CTheScripts::ScriptSpace[script->m_nIp], KEY_LENGTH_IN_SCRIPT);
	MakeLowerCase(str);
	script->m_nIp += KEY_LENGTH_IN_SCRIPT;
	strncpy(script->m_abScriptName, str, KEY_LENGTH_IN_SCRIPT);
	return 0;
}

static int8
ChangeGarageTypeWithCarModel(CRunningScript *script, int32)
{
	script->CollectParameters(&script->m_nIp, 3);
	CGarages::ChangeGarageType(ScriptParams[0], ScriptParams[1], ScriptParams[2]);
	return 0;
}

static int8
FindDrugPlaneCoordinates(CRunningScript *script, int32)
{
	*(CVector*)&ScriptParams[0] = CPlane::FindDrugPlaneCoordinates();
	script->StoreParameters(&script->m_nIp, 3);
	return 0;
}

static int8
SaveIntToDebugFile(CRunningScript *script, int32)
{
	// TODO: implement something here
	script->CollectParameters(&script->m_nIp, 1);
	return 0;
}

static int8
SaveFloatToDebugFile(CRunningScript *script, int32)
{
	script->CollectParameters(&script->m_nIp, 1);
	return 0;
}

static int8
SaveNewlineToDebugFile(CRunningScript *script, int32)
{
	return 0;
}

static int8
PoliceRadioMessage(CRunningScript *script, int32)
{
	script->CollectParameters(&script->m_nIp, 3);
	DMAudio.PlaySuspectLastSeen(*(float*)&ScriptParams[0], *(float*)&ScriptParams[1], *(float*)&ScriptParams[2]);
	return 0;
}

static int8
SetCarStrong(CRunningScript *script, int32)
{
	script->CollectParameters(&script->m_nIp, 2);
	CVehicle* pVehicle = CPools::GetVehiclePool()->GetAt(ScriptParams[0]);
	script_assert(pVehicle);
	pVehicle->bTakeLessDamage = ScriptParams[1] != 0;
	return 0;
}

static int8
RemoveRoute(CRunningScript *script, int32)
{
	script->CollectParameters(&script->m_nIp, 1);
	CRouteNode::RemoveRoute(ScriptParams[0]);
	return 0;
}

static int8
SwitchRubbish(CRunningScript *script, int32)
{
	script->CollectParameters(&script->m_nIp, 1);
	CRubbish::SetVisibility(ScriptParams[0] != 0);;
	return 0;
}

static int8
RemoveParticleEffectsInArea(CRunningScript *script, int32)
{
	return script->RemoveParticleEffectsInArea();
}

static int8
SwitchStreaming(CRunningScript *script, int32)
{
	script->CollectParameters(&script->m_nIp, 1);
	CStreaming::ms_disableStreaming = ScriptParams[0] == 0;
	return 0;
}

static int8
IsGarageOpen(CRunningScript *script, int32)
{
	script->CollectParameters(&script->m_nIp, 1);
	script->UpdateCompareFlag(CGarages::IsGarageOpen(ScriptParams[0]));
	return 0;
}

static int8
IsGarageClosed(CRunningScript *script, int32)
{
	script->CollectParameters(&script->m_nIp, 1);
	script->UpdateCompareFlag(CGarages::IsGarageClosed(ScriptParams[0]));
	return 0;
}

static int8
StartCatalinaHeli(CRunningScript *script, int32)
{
	CHeli::StartCatalinaFlyBy();
	return 0;
}

static int8
CatalinaHeliTakeOff(CRunningScript *script, int32)
{
	CHeli::CatalinaTakeOff();
	return 0;
}

static int8
RemoveCatalinaHeli(CRunningScript *script, int32)
{
	CHeli::RemoveCatalinaHeli();
	return 0;
}

static int8
HasCatalinaHeliBeenShotDown(CRunningScript *script, int32)
{
	script->UpdateCompareFlag(CHeli::HasCatalinaBeenShotDown());
	return 0;
}

static int8
SwapNearestBuildingModel(CRunningScript *script, int32)
{
	return script->SwapNearestBuildingModel();
}

static int8
SwitchWorldProcessing(CRunningScript *script, int32)
{
	script->CollectParameters(&script->m_nIp, 1);
	CWorld::bProcessCutsceneOnly = ScriptParams[0] == 0;
	return 0;
}

static int8
RemoveAllPlayerWeapons(CRunningScript *script, int32)
{
	script->CollectParameters(&script->m_nIp, 1);
	CPed* pPed = CWorld::Players[ScriptParams[0]].m_pPed;
	script_assert(pPed);
	pPed->ClearWeapons();
	return 0;
}

static int8
GrabCatalinaHeli(CRunningScript *script, int32)
{
	return script->GrabCatalinaHeli();
}

static int8
ClearAreaOfCarsCommand(CRunningScript *script, int32)
{
	script->CollectParameters(&script->m_nIp, 6);
	ClearAreaOfCars();
	return 0;
}

static int8
SetRotatingGarageDoor(CRunningScript *script, int32)
{
	script->CollectParameters(&script->m_nIp, 1);
	CGarages::SetGarageDoorToRotate(ScriptParams[0]);
	return 0;
}

static int8
AddSphere(CRunningScript *script, int32)
{
	script->CollectParameters(&script->m_nIp, 4);
	CVector pos = *(CVector*)&ScriptParams[0];
	PutOnGroundIfNoHeight(pos);
	float radius = *(float*)&ScriptParams[3];
	CTheScripts::GetActualScriptSphereIndex(script->CollectNextParameterWithoutIncreasingPC(script->m_nIp));
	ScriptParams[0] = CTheScripts::AddScriptSphere((uintptr)script + script->m_nIp, pos, radius);
	script->StoreParameters(&script->m_nIp, 1);
	return 0;
}

static int8
RemoveSphere(CRunningScript *script, int32)
{
	script->CollectParameters(&script->m_nIp, 1);
	CTheScripts::RemoveScriptSphere(ScriptParams[0]);
	return 0;
}

static int8
CatalinaHeliFlyAway(CRunningScript *script, int32)
{
	CHeli::MakeCatalinaHeliFlyAway();
	return 0;
}

static int8
SetEveryoneIgnorePlayer(CRunningScript *script, int32)
{
	return script->SetEveryoneIgnorePlayer();
}

static int8
StoreCarCharIsInNoSave(CRunningScript *script, int32)
{
	return script->StoreCarCharIsInNoSave();
}

static int8
StoreCarPlayerIsInNoSave(CRunningScript *script, int32)
{
	return script->StoreCarPlayerIsInNoSave();
}

static int8
IsPhoneDisplayingMessage(CRunningScript *script, int32)
{
	script->CollectParameters(&script->m_nIp, 1);
	script->UpdateCompareFlag(gPhoneInfo.IsMessageBeingDisplayed(ScriptParams[0]));
	return 0;
}

static int8
DisplayOnscreenTimerWithString(CRunningScript *script, int32)
{
	char onscreen_str[KEY_LENGTH_IN_SCRIPT];
	script_assert(CTheScripts::ScriptSpace[script->m_nIp++] == ARGUMENT_GLOBALVAR);
	uint16 var = CTheScripts::Read2BytesFromScript(&script->m_nIp);
	wchar* text = TheText.Get((char*)&CTheScripts::ScriptSpace[script->m_nIp]); // ???
	strncpy(onscreen_str, (char*)&CTheScripts::ScriptSpace[script->m_nIp], KEY_LENGTH_IN_SCRIPT);
	script->m_nIp += KEY_LENGTH_IN_SCRIPT;
	CUserDisplay::OnscnTimer.AddClock(var, onscreen_str);
	return 0;
}

static int8
DisplayOnscreenCounterWithString(CRunningScript *script, int32)
{
	char onscreen_str[KEY_LENGTH_IN_SCRIPT];
	script_assert(CTheScripts::ScriptSpace[script->m_nIp++] == ARGUMENT_GLOBALVAR);
	uint16 var = CTheScripts::Read2BytesFromScript(&script->m_nIp);
	script->CollectParameters(&script->m_nIp, 1);
	wchar* text = TheText.Get((char*)&CTheScripts::ScriptSpace[script->m_nIp]); // ???
	strncpy(onscreen_str, (char*)&CTheScripts::ScriptSpace[script->m_nIp], KEY_LENGTH_IN_SCRIPT);
	script->m_nIp += KEY_LENGTH_IN_SCRIPT;
	CUserDisplay::OnscnTimer.AddCounter(var, ScriptParams[0], onscreen_str);
	return 0;
}

static int8
CreateRandomCarForCarPark(CRunningScript *script, int32)
{
	return script->CreateRandomCarForCarPark();
}

static int8
IsCollisionInMemory(CRunningScript *script, int32)
{
	script->CollectParameters(&script->m_nIp, 1);
	script->UpdateCompareFlag(CCollision::ms_collisionInMemory == ScriptParams[0]);
	return 0;
}

static int8
SetWantedMultiplier(CRunningScript *script, int32)
{
	script->CollectParameters(&script->m_nIp, 1);
	FindPlayerPed()->m_pWanted->m_fCrimeSensitivity = *(float*)&ScriptParams[0];
	return 0;
}

static int8
SetCameraInFrontOfPlayer(CRunningScript *script, int32)
{
	TheCamera.SetCameraDirectlyInFrontForFollowPed_CamOnAString();
	return 0;
}

static int8
IsCarVisiblyDamaged(CRunningScript *script, int32)
{
	script->CollectParameters(&script->m_nIp, 1);
	CVehicle* pVehicle = CPools::GetVehiclePool()->GetAt(ScriptParams[0]);
	script_assert(pVehicle);
	script->UpdateCompareFlag(pVehicle->bIsDamaged);
	return 0;
}

static int8
DoesObjectExist(CRunningScript *script, int32)
{
	script->CollectParameters(&script->m_nIp, 1);
	script->UpdateCompareFlag(CPools::GetObjectPool()->GetAt(ScriptParams[0]));
	return 0;
}

static int8
LoadScene(CRunningScript *script, int32)
{
	return script->LoadSceneAtPosition();
}

static int8
AddStuckCarCheck(CRunningScript *script, int32)
{
	script->CollectParameters(&script->m_nIp, 3);
	CVehicle* pVehicle = CPools::GetVehiclePool()->GetAt(ScriptParams[0]);
	script_assert(pVehicle);
	CTheScripts::StuckCars.AddCarToCheck(ScriptParams[0], *(float*)&ScriptParams[1], ScriptParams[2]);
	return 0;
}

static int8
RemoveStuckCarCheck(CRunningScript *script, int32)
{
	script->CollectParameters(&script->m_nIp, 1);
	CTheScripts::StuckCars.RemoveCarFromCheck(ScriptParams[0]);
	return 0;
}

static int8
IsCarStuck(CRunningScript *script, int32)
{
	script->CollectParameters(&script->m_nIp, 1);
	script->UpdateCompareFlag(CTheScripts::StuckCars.HasCarBeenStuckForAWhile(ScriptParams[0]));
	return 0;
}

static int8
LoadMissionAudio(CRunningScript *script, int32)
{
	char str[52];
	strncpy(str, (char*)&CTheScripts::ScriptSpace[script->m_nIp], KEY_LENGTH_IN_SCRIPT);
	MakeLowerCase(str);
	script->m_nIp += KEY_LENGTH_IN_SCRIPT;
	DMAudio.PreloadMissionAudio(str);
	return 0;
}

static int8
HasMissionAudioLoaded(CRunningScript *script, int32)
{
	script->UpdateCompareFlag(DMAudio.GetMissionAudioLoadingStatus() == 1);
	return 0;
}

static int8
PlayMissionAudio(CRunningScript *script, int32)
{
	DMAudio.PlayLoadedMissionAudio();
	return 0;
}

static int8
HasMissionAudioFinished(CRunningScript *script, int32)
{
	script->UpdateCompareFlag(DMAudio.IsMissionAudioSampleFinished());
	return 0;
}

static int8
GetClosestCarNodeWithHeading(CRunningScript *script, int32)
{
	script->CollectParameters(&script->m_nIp, 3);
	CVector pos = *(CVector*)&ScriptParams[0];
	PutOnGroundIfNoHeight(pos);
	int node = ThePaths.FindNodeClosestToCoors(pos, 0, 999999.9f, true, true);
	*(CVector*)&ScriptParams[0] = ThePaths.m_pathNodes[node].GetPosition();
	*(float*)&ScriptParams[3] = ThePaths.FindNodeOrientationForCarPlacement(node);
	script->StoreParameters(&script->m_nIp, 4);
	return 0;
}

static int8
HasImportGarageSlotBeenFilled(CRunningScript *script, int32)
{
	script->CollectParameters(&script->m_nIp, 2);
	script->UpdateCompareFlag(CGarages::HasImportExportGarageCollectedThisCar(ScriptParams[0], ScriptParams[1] - 1));
	return 0;
}

static int8
ClearThisPrint(CRunningScript *script, int32)
{
	wchar* text = CTheScripts::GetTextByKeyFromScript(&script->m_nIp);
	CMessages::ClearThisPrint(text);
	return 0;
}

static int8
ClearThisBigPrint(CRunningScript *script, int32)
{
	wchar* text = CTheScripts::GetTextByKeyFromScript(&script->m_nIp);
	CMessages::ClearThisBigPrint(text);
	return 0;
}

static int8
SetMissionAudioPosition(CRunningScript *script, int32)
{
	script->CollectParameters(&script->m_nIp, 3);
	CVector pos = *(CVector*)&ScriptParams[0];
	DMAudio.SetMissionAudioLocation(pos.x, pos.y, pos.z);
	return 0;
}

static int8
ActivateSaveMenu(CRunningScript *script, int32)
{
	FrontEndMenuManager.m_bSaveMenuActive = true;
	return 0;
}

static int8
HasSaveGameFinished(CRunningScript *script, int32)
{
	script->UpdateCompareFlag(!FrontEndMenuManager.m_bMenuActive);
	return 0;
}

static int8
NoSpecialCameraForThisGarage(CRunningScript *script, int32)
{
	script->CollectParameters(&script->m_nIp, 1);
	CGarages::SetLeaveCameraForThisGarage(ScriptParams[0]);
	return 0;
}

static int8
AddBlipForPickupOld(CRunningScript *script, int32)
{
	script->CollectParameters(&script->m_nIp, 3);
	CObject* pObject = CPickups::aPickUps[CPickups::GetActualPickupIndex(ScriptParams[0])].m_pObject;
	CRadar::GetActualBlipArrayIndex(script->CollectNextParameterWithoutIncreasingPC(script->m_nIp));
	ScriptParams[0] = CRadar::SetEntityBlip(BLIP_OBJECT, CPools::GetObjectPool()->GetIndex(pObject), ScriptParams[1], (eBlipDisplay)ScriptParams[2]);
	script->StoreParameters(&script->m_nIp, 1);
	return 0;
}

static int8
AddBlipForPickup(CRunningScript *script, int32)
{
	script->CollectParameters(&script->m_nIp, 1);
	CObject* pObject = CPickups::aPickUps[CPickups::GetActualPickupIndex(ScriptParams[0])].m_pObject;
	CRadar::GetActualBlipArrayIndex(script->CollectNextParameterWithoutIncreasingPC(script->m_nIp));
	int handle = CRadar::SetEntityBlip(BLIP_OBJECT, CPools::GetObjectPool()->GetIndex(pObject), 6, BLIP_DISPLAY_BOTH);
	CRadar::ChangeBlipScale(handle, 3);
	ScriptParams[0] = handle;
	script->StoreParameters(&script->m_nIp, 1);
	return 0;
}

static int8
AddSpriteBlipForPickup(CRunningScript *script, int32)
{
	script->CollectParameters(&script->m_nIp, 2);
	CObject* pObject = CPickups::aPickUps[CPickups::GetActualPickupIndex(ScriptParams[0])].m_pObject;
	CRadar::GetActualBlipArrayIndex(script->CollectNextParameterWithoutIncreasingPC(script->m_nIp));
	int handle = CRadar::SetEntityBlip(BLIP_OBJECT, CPools::GetObjectPool()->GetIndex(pObject), 6, BLIP_DISPLAY_BOTH);
	CRadar::SetBlipSprite(handle, ScriptParams[1]);
	ScriptParams[0] = handle;
	script->StoreParameters(&script->m_nIp, 1);
	return 0;
}

static int8
SetPedDensityMultiplier(CRunningScript *script, int32)
{
	script->CollectParameters(&script->m_nIp, 1);
	CPopulation::PedDensityMultiplier = *(float*)&ScriptParams[0];
	return 0;
}

static int8
ForceRandomPedType(CRunningScript *script, int32)
{
	script->CollectParameters(&script->m_nIp, 1);
	CPopulation::m_AllRandomPedsThisType = ScriptParams[0];
	return 0;
}

static int8
SetTextDrawBeforeFade(CRunningScript *script, int32)
{
	script->CollectParameters(&script->m_nIp, 1);
	CTheScripts::IntroTextLines[CTheScripts::NumberOfIntroTextLinesThisFrame].m_bTextBeforeFade = ScriptParams[0] != 0;
	return 0;
}

static int8
GetCollectable1sCollected(CRunningScript *script, int32)
{
	ScriptParams[0] = CWorld::Players[CWorld::PlayerInFocus].m_nCollectedPackages;
	script->StoreParameters(&script->m_nIp, 1);
	return 0;
}

static int8
RegisterElBurroTime(CRunningScript *script, int32)
{
	script->CollectParameters(&script->m_nIp, 1);
	CStats::RegisterElBurroTime(ScriptParams[0]);
	return 0;
}

static int8
SetSpritesDrawBeforeFade(CRunningScript *script, int32)
{
	script->CollectParameters(&script->m_nIp, 1);
	CTheScripts::IntroRectangles[CTheScripts::NumberOfIntroRectanglesThisFrame].m_bBeforeFade = ScriptParams[0] != 0;
	return 0;
}

static int8
SetTextRightJustify(CRunningScript *script, int32)
{
	script->CollectParameters(&script->m_nIp, 1);
	CTheScripts::IntroTextLines[CTheScripts::NumberOfIntroTextLinesThisFrame].m_bRightJustify = ScriptParams[0] != 0;
	return 0;
}

static int8
PrintHelp(CRunningScript *script, int32)
{
	return script->PrintHelp();
}

static int8
ClearHelp(CRunningScript *script, int32)
{
	CHud::SetHelpMessage(nil, false);
	return 0;
}

static int8
FlashHudObject(CRunningScript *script, int32)
{
	script->CollectParameters(&script->m_nIp, 1);
	CHud::m_ItemToFlash = ScriptParams[0];
	return 0;
}

struct CommandHandler
{
	int32 command;
	int8 (*run)(CRunningScript *script, int32 command);
};

static const CommandHandler Handlers[] = {
	{ COMMAND_PRINT_STRING_IN_STRING_NOW, PrintStringInStringNow },
	//case COMMAND_PRINT_STRING_IN_STRING_SOON:
	{ COMMAND_SET_5_REPEATED_PHONE_MESSAGES, Set5RepeatedPhoneMessages },
	{ COMMAND_SET_5_PHONE_MESSAGES, Set5PhoneMessages },
	{ COMMAND_SET_6_REPEATED_PHONE_MESSAGES, Set6RepeatedPhoneMessages },
	{ COMMAND_SET_6_PHONE_MESSAGES, Set6PhoneMessages },
	{ COMMAND_IS_POINT_OBSCURED_BY_A_MISSION_ENTITY, IsPointObscuredByAMissionEntity },
	{ COMMAND_LOAD_ALL_MODELS_NOW, LoadAllModelsNow },
	{ COMMAND_ADD_TO_OBJECT_VELOCITY, AddToObjectVelocity },
	{ COMMAND_DRAW_SPRITE, DrawSprite },
	{ COMMAND_DRAW_RECT, DrawRect },
	{ COMMAND_LOAD_SPRITE, LoadSprite },
	{ COMMAND_LOAD_TEXTURE_DICTIONARY, LoadTextureDictionary },
	{ COMMAND_REMOVE_TEXTURE_DICTIONARY, RemoveTextureDictionary },
	{ COMMAND_SET_OBJECT_DYNAMIC, SetObjectDynamic },
	{ COMMAND_SET_CHAR_ANIM_SPEED, SetCharAnimSpeed },
	{ COMMAND_PLAY_MISSION_PASSED_TUNE, PlayMissionPassedTune },
	{ COMMAND_CLEAR_AREA, ClearArea },
	{ COMMAND_FREEZE_ONSCREEN_TIMER, FreezeOnscreenTimer },
	{ COMMAND_SWITCH_CAR_SIREN, SwitchCarSiren },
	{ COMMAND_SWITCH_PED_ROADS_ON_ANGLED, SwitchPedRoadsOnAngled },
	{ COMMAND_SWITCH_PED_ROADS_OFF_ANGLED, SwitchPedRoadsOffAngled },
	{ COMMAND_SWITCH_ROADS_ON_ANGLED, SwitchRoadsOnAngled },
	{ COMMAND_SWITCH_ROADS_OFF_ANGLED, SwitchRoadsOffAngled },
	{ COMMAND_SET_CAR_WATERTIGHT, SetCarWatertight },
	{ COMMAND_ADD_MOVING_PARTICLE_EFFECT, AddMovingParticleEffect },
	{ COMMAND_SET_CHAR_CANT_BE_DRAGGED_OUT, SetCharCantBeDraggedOut },
	{ COMMAND_TURN_CAR_TO_FACE_COORD, TurnCarToFaceCoord },
	{ COMMAND_IS_CRANE_LIFTING_CAR, IsCraneLiftingCar },
	{ COMMAND_DRAW_SPHERE, DrawSphere },
	{ COMMAND_SET_CAR_STATUS, SetCarStatus },
	{ COMMAND_IS_CHAR_MALE, IsCharMale },
	{ COMMAND_SCRIPT_NAME, ScriptName },
	{ COMMAND_CHANGE_GARAGE_TYPE_WITH_CAR_MODEL, ChangeGarageTypeWithCarModel },
	{ COMMAND_FIND_DRUG_PLANE_COORDINATES, FindDrugPlaneCoordinates },
	{ COMMAND_SAVE_INT_TO_DEBUG_FILE, SaveIntToDebugFile },
	{ COMMAND_SAVE_FLOAT_TO_DEBUG_FILE, SaveFloatToDebugFile },
	{ COMMAND_SAVE_NEWLINE_TO_DEBUG_FILE, SaveNewlineToDebugFile },
	{ COMMAND_POLICE_RADIO_MESSAGE, PoliceRadioMessage },
	{ COMMAND_SET_CAR_STRONG, SetCarStrong },
	{ COMMAND_REMOVE_ROUTE, RemoveRoute },
	{ COMMAND_SWITCH_RUBBISH, SwitchRubbish },
	{ COMMAND_REMOVE_PARTICLE_EFFECTS_IN_AREA, RemoveParticleEffectsInArea },
	{ COMMAND_SWITCH_STREAMING, SwitchStreaming },
	{ COMMAND_IS_GARAGE_OPEN, IsGarageOpen },
	{ COMMAND_IS_GARAGE_CLOSED, IsGarageClosed },
	{ COMMAND_START_CATALINA_HELI, StartCatalinaHeli },
	{ COMMAND_CATALINA_HELI_TAKE_OFF, CatalinaHeliTakeOff },
	{ COMMAND_REMOVE_CATALINA_HELI, RemoveCatalinaHeli },
	{ COMMAND_HAS_CATALINA_HELI_BEEN_SHOT_DOWN, HasCatalinaHeliBeenShotDown },
	{ COMMAND_SWAP_NEAREST_BUILDING_MODEL, SwapNearestBuildingModel },
	{ COMMAND_SWITCH_WORLD_PROCESSING, SwitchWorldProcessing },
	{ COMMAND_REMOVE_ALL_PLAYER_WEAPONS, RemoveAllPlayerWeapons },
	{ COMMAND_GRAB_CATALINA_HELI, GrabCatalinaHeli },
	{ COMMAND_CLEAR_AREA_OF_CARS, ClearAreaOfCarsCommand },
	{ COMMAND_SET_ROTATING_GARAGE_DOOR, SetRotatingGarageDoor },
	{ COMMAND_ADD_SPHERE, AddSphere },
	{ COMMAND_REMOVE_SPHERE, RemoveSphere },
	{ COMMAND_CATALINA_HELI_FLY_AWAY, CatalinaHeliFlyAway },
	{ COMMAND_SET_EVERYONE_IGNORE_PLAYER, SetEveryoneIgnorePlayer },
	{ COMMAND_STORE_CAR_CHAR_IS_IN_NO_SAVE, StoreCarCharIsInNoSave },
	{ COMMAND_STORE_CAR_PLAYER_IS_IN_NO_SAVE, StoreCarPlayerIsInNoSave },
	{ COMMAND_IS_PHONE_DISPLAYING_MESSAGE, IsPhoneDisplayingMessage },
	{ COMMAND_DISPLAY_ONSCREEN_TIMER_WITH_STRING, DisplayOnscreenTimerWithString },
	{ COMMAND_DISPLAY_ONSCREEN_COUNTER_WITH_STRING, DisplayOnscreenCounterWithString },
	{ COMMAND_CREATE_RANDOM_CAR_FOR_CAR_PARK, CreateRandomCarForCarPark },
	{ COMMAND_IS_COLLISION_IN_MEMORY, IsCollisionInMemory },
	{ COMMAND_SET_WANTED_MULTIPLIER, SetWantedMultiplier },
	{ COMMAND_SET_CAMERA_IN_FRONT_OF_PLAYER, SetCameraInFrontOfPlayer },
	{ COMMAND_IS_CAR_VISIBLY_DAMAGED, IsCarVisiblyDamaged },
	{ COMMAND_DOES_OBJECT_EXIST, DoesObjectExist },
	{ COMMAND_LOAD_SCENE, LoadScene },
	{ COMMAND_ADD_STUCK_CAR_CHECK, AddStuckCarCheck },
	{ COMMAND_REMOVE_STUCK_CAR_CHECK, RemoveStuckCarCheck },
	{ COMMAND_IS_CAR_STUCK, IsCarStuck },
	{ COMMAND_LOAD_MISSION_AUDIO, LoadMissionAudio },
	{ COMMAND_HAS_MISSION_AUDIO_LOADED, HasMissionAudioLoaded },
	{ COMMAND_PLAY_MISSION_AUDIO, PlayMissionAudio },
	{ COMMAND_HAS_MISSION_AUDIO_FINISHED, HasMissionAudioFinished },
	{ COMMAND_GET_CLOSEST_CAR_NODE_WITH_HEADING, GetClosestCarNodeWithHeading },
	{ COMMAND_HAS_IMPORT_GARAGE_SLOT_BEEN_FILLED, HasImportGarageSlotBeenFilled },
	{ COMMAND_CLEAR_THIS_PRINT, ClearThisPrint },
	{ COMMAND_CLEAR_THIS_BIG_PRINT, ClearThisBigPrint },
	{ COMMAND_SET_MISSION_AUDIO_POSITION, SetMissionAudioPosition },
	{ COMMAND_ACTIVATE_SAVE_MENU, ActivateSaveMenu },
	{ COMMAND_HAS_SAVE_GAME_FINISHED, HasSaveGameFinished },
	{ COMMAND_NO_SPECIAL_CAMERA_FOR_THIS_GARAGE, NoSpecialCameraForThisGarage },
	{ COMMAND_ADD_BLIP_FOR_PICKUP_OLD, AddBlipForPickupOld },
	{ COMMAND_ADD_BLIP_FOR_PICKUP, AddBlipForPickup },
	{ COMMAND_ADD_SPRITE_BLIP_FOR_PICKUP, AddSpriteBlipForPickup },
	{ COMMAND_SET_PED_DENSITY_MULTIPLIER, SetPedDensityMultiplier },
	{ COMMAND_FORCE_RANDOM_PED_TYPE, ForceRandomPedType },
	{ COMMAND_SET_TEXT_DRAW_BEFORE_FADE, SetTextDrawBeforeFade },
	{ COMMAND_GET_COLLECTABLE1S_COLLECTED, GetCollectable1sCollected },
	{ COMMAND_REGISTER_EL_BURRO_TIME, RegisterElBurroTime },
	{ COMMAND_SET_SPRITES_DRAW_BEFORE_FADE, SetSpritesDrawBeforeFade },
	{ COMMAND_SET_TEXT_RIGHT_JUSTIFY, SetTextRightJustify },
	{ COMMAND_PRINT_HELP, PrintHelp },
	{ COMMAND_CLEAR_HELP, ClearHelp },
	{ COMMAND_FLASH_HUD_OBJECT, FlashHudObject },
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

int8 CRunningScript::ProcessCommands900To999(int32 command)
{
	return RunCommand(this, command);
}
