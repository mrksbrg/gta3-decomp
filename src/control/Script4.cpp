#include "common.h"

#include "Script.h"
#include "ScriptCommands.h"

#include "AnimBlendAssociation.h"
#include "BulletInfo.h"
#include "CarAI.h"
#include "CarCtrl.h"
#include "CivilianPed.h"
#include "Cranes.h"
#include "DMAudio.h"
#include "Darkel.h"
#include "Explosion.h"
#include "Fire.h"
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
#include "Record.h"
#include "RpAnimBlend.h"
#include "Rubbish.h"
#include "SpecialFX.h"
#include "Stats.h"
#include "Streaming.h"
#include "TxdStore.h"
#include "User.h"
#include "WaterLevel.h"
#include "World.h"
#include "Zones.h"
#include "Wanted.h"

static void
RequestSpecialModelForPed(CRunningScript *runningScript)
{
	CPed* pPed = CPools::GetPedPool()->GetAt(ScriptParams[0]);
	script_assert(pPed);
	char name[KEY_LENGTH_IN_SCRIPT];
	CTheScripts::ReadTextLabelFromScript(&runningScript->m_nIp, name);
	for (int i = 0; i < KEY_LENGTH_IN_SCRIPT; i++)
		name[i] = tolower(name[i]);
	int mi = pPed->GetModelIndex();
	pPed->DeleteRwObject();
	if (pPed->IsPlayer())
		mi = 0;
	CStreaming::RequestSpecialModel(mi, name, STREAMFLAGS_DEPENDENCY | STREAMFLAGS_SCRIPTOWNED);
	runningScript->m_nIp += KEY_LENGTH_IN_SCRIPT;
	CWorld::Remove(pPed);
}

static void
TurnIntoMissionCar(CVehicle* pVehicle)
{
	pVehicle->VehicleCreatedBy = MISSION_VEHICLE;
	++CCarCtrl::NumMissionCars;
	--CCarCtrl::NumRandomCars;
}

static bool
IsCarToTakeInZone(CVehicle* pVehicle, CZone* pZone)
{
	if (!pVehicle)
		return false;
	if (ScriptParams[0] != pVehicle->GetModelIndex() && ScriptParams[0] >= 0)
		return false;
	if (pVehicle->VehicleCreatedBy != RANDOM_VEHICLE)
		return false;
	if (!CTheZones::PointLiesWithinZone(&pVehicle->GetPosition(), pZone))
		return false;
	return true;
}

int8 CRunningScript::GetRandomCarOfTypeInZone()
{
	char zone[KEY_LENGTH_IN_SCRIPT];
	CTheScripts::ReadTextLabelFromScript(&m_nIp, zone);
	int zone_id = CTheZones::FindZoneByLabelAndReturnIndex(zone);
	if (zone_id != -1)
		m_nIp += KEY_LENGTH_IN_SCRIPT;
	CZone* pZone = CTheZones::GetZone(zone_id);
	CollectParameters(&m_nIp, 1);
	int handle = -1;
	uint32 i = CPools::GetVehiclePool()->GetSize();
	while (i--) {
		CVehicle* pVehicle = CPools::GetVehiclePool()->GetSlot(i);
		if (!IsCarToTakeInZone(pVehicle, pZone))
			continue;
		handle = CPools::GetVehiclePool()->GetIndex(pVehicle);
		TurnIntoMissionCar(pVehicle);
		if (m_bIsMissionScript)
			CTheScripts::MissionCleanUp.AddEntityToList(handle, CLEANUP_CAR);
	}
	ScriptParams[0] = handle;
	StoreParameters(&m_nIp, 1);
	return 0;
}

int8 CRunningScript::SetZoneGroup()
{
	char zone[KEY_LENGTH_IN_SCRIPT];
	CTheScripts::ReadTextLabelFromScript(&m_nIp, zone);
	m_nIp += KEY_LENGTH_IN_SCRIPT;
	CollectParameters(&m_nIp, 2);
	int zone_id = CTheZones::FindZoneByLabelAndReturnIndex(zone);
	if (zone_id < 0) {
		printf("Couldn't find zone - %s\n", zone);
		return 0;
	}
	CTheZones::SetPedGroup(zone_id, ScriptParams[0], ScriptParams[1]);
	return 0;
}

static int8
IsCharInPlayersGroup(CRunningScript *script, int32)
{
	return script->IsCharInPlayersGroup();
}

static int8
ExplodeCharHead(CRunningScript *script, int32)
{
	return script->ExplodeCharHead();
}

static int8
ExplodePlayerHead(CRunningScript *script, int32)
{
	return script->ExplodePlayerHead();
}

static int8
AnchorBoat(CRunningScript *script, int32)
{
	script->CollectParameters(&script->m_nIp, 2);
	CBoat* pBoat = (CBoat*)CPools::GetVehiclePool()->GetAt(ScriptParams[0]);
	script_assert(pBoat && pBoat->m_vehType == VEHICLE_TYPE_BOAT);
	pBoat->m_bIsAnchored = (ScriptParams[1] != 0);
	return 0;
}

static int8
SetZoneGroup(CRunningScript *script, int32)
{
	return script->SetZoneGroup();
}

static int8
StartCarFire(CRunningScript *script, int32)
{
	return script->StartCarFire();
}

static int8
StartCharFire(CRunningScript *script, int32)
{
	return script->StartCharFire();
}

static int8
GetRandomCarOfTypeInArea(CRunningScript *script, int32)
{
	return script->GetRandomCarOfTypeInArea();
}

static int8
GetRandomCarOfTypeInZone(CRunningScript *script, int32)
{
	return script->GetRandomCarOfTypeInZone();
}

static int8
HasResprayHappened(CRunningScript *script, int32)
{
	script->CollectParameters(&script->m_nIp, 1);
	script->UpdateCompareFlag(CGarages::HasResprayHappened(ScriptParams[0]));
	return 0;
}

static int8
SetCameraZoom(CRunningScript *script, int32)
{
	return script->SetCameraZoom();
}

static int8
CreatePickupWithAmmo(CRunningScript *script, int32)
{
	return script->CreatePickupWithAmmo();
}

static int8
SetCarRamCar(CRunningScript *script, int32)
{
	return script->SetCarRamCar();
}

static int8
SetCarBlockCar(CRunningScript *script, int32)
{
	return script->SetCarBlockCar();
}

static int8
GiveCharObjective(CRunningScript *script, eObjective objective)
{
	script->CollectParameters(&script->m_nIp, 1);
	CPed* pPed = CPools::GetPedPool()->GetAt(ScriptParams[0]);
	script_assert(pPed);
	pPed->bScriptObjectiveCompleted = false;
	pPed->SetObjective(objective);
	return 0;
}

static int8
SetCharObjCatchTrain(CRunningScript *script, int32)
{
	return GiveCharObjective(script, OBJECTIVE_CATCH_TRAIN);
}

#ifdef GTA_SCRIPT_COLLECTIVE
static int8
SetCollObjCatchTrain(CRunningScript *script, int32)
{
	script->CollectParameters(&script->m_nIp, 1);
	CTheScripts::SetObjectiveForAllPedsInCollective(ScriptParams[0], OBJECTIVE_CATCH_TRAIN);
	return 0;
}

#endif

static int8
SetPlayerNeverGetsTired(CRunningScript *script, int32)
{
	script->CollectParameters(&script->m_nIp, 2);
	CPlayerInfo* pPlayer = &CWorld::Players[ScriptParams[0]];
	pPlayer->m_bInfiniteSprint = (ScriptParams[1] != 0);
	return 0;
}

static int8
SetPlayerFastReload(CRunningScript *script, int32)
{
	script->CollectParameters(&script->m_nIp, 2);
	CPlayerInfo* pPlayer = &CWorld::Players[ScriptParams[0]];
	pPlayer->m_bFastReload = (ScriptParams[1] != 0);
	return 0;
}

static int8
SetCharBleeding(CRunningScript *script, int32)
{
	script->CollectParameters(&script->m_nIp, 2);
	CPed* pPed = CPools::GetPedPool()->GetAt(ScriptParams[0]);
	script_assert(pPed);
	pPed->bPedIsBleeding = (ScriptParams[1] != 0);
	return 0;
}

static int8
SetCarFunnySuspension(CRunningScript *script, int32)
{
	script->CollectParameters(&script->m_nIp, 2);
	CVehicle* pVehicle = CPools::GetVehiclePool()->GetAt(ScriptParams[0]);
	script_assert(pVehicle);
	// no action
	return 0;
}

static int8
SetCarBigWheels(CRunningScript *script, int32)
{
	return script->SetCarBigWheels();
}

static int8
SetFreeResprays(CRunningScript *script, int32)
{
	script->CollectParameters(&script->m_nIp, 1);
	CGarages::SetFreeResprays(ScriptParams[0] != 0);
	return 0;
}

static int8
SetPlayerVisible(CRunningScript *script, int32)
{
	script->CollectParameters(&script->m_nIp, 2);
	CPed* pPed = CWorld::Players[ScriptParams[0]].m_pPed;
	script_assert(pPed);
	pPed->bIsVisible = (ScriptParams[1] != 0);
	return 0;
}

static int8
SetCharVisible(CRunningScript *script, int32)
{
	script->CollectParameters(&script->m_nIp, 2);
	CPed* pPed = CPools::GetPedPool()->GetAt(ScriptParams[0]);
	script_assert(pPed);
	pPed->bIsVisible = (ScriptParams[1] != 0);
	return 0;
}

static int8
SetCarVisible(CRunningScript *script, int32)
{
	script->CollectParameters(&script->m_nIp, 2);
	CVehicle* pVehicle = CPools::GetVehiclePool()->GetAt(ScriptParams[0]);
	script_assert(pVehicle);
	pVehicle->bIsVisible = (ScriptParams[1] != 0);
	return 0;
}

static int8
IsAreaOccupied(CRunningScript *script, int32)
{
	return script->IsAreaOccupied();
}

static int8
StartDrugRun(CRunningScript *script, int32)
{
	CPlane::CreateIncomingCesna();
	return 0;
}

static int8
HasDrugRunBeenCompleted(CRunningScript *script, int32)
{
	script->UpdateCompareFlag(CPlane::HasCesnaLanded());
	return 0;
}

static int8
HasDrugPlaneBeenShotDown(CRunningScript *script, int32)
{
	script->UpdateCompareFlag(CPlane::HasCesnaBeenDestroyed());
	return 0;
}

static int8
SavePlayerFromFires(CRunningScript *script, int32)
{
	script->CollectParameters(&script->m_nIp, 1);
	gFireManager.ExtinguishPoint(CWorld::Players[ScriptParams[0]].GetPos(), 3.0f);
	return 0;
}

static int8
DisplayText(CRunningScript *script, int32)
{
	return script->DisplayText();
}

static int8
SetTextScale(CRunningScript *script, int32)
{
	script->CollectParameters(&script->m_nIp, 2);
	CTheScripts::IntroTextLines[CTheScripts::NumberOfIntroTextLinesThisFrame].m_fScaleX = *(float*)&ScriptParams[0];
	CTheScripts::IntroTextLines[CTheScripts::NumberOfIntroTextLinesThisFrame].m_fScaleY = *(float*)&ScriptParams[1];
	return 0;
}

static int8
SetTextColour(CRunningScript *script, int32)
{
	script->CollectParameters(&script->m_nIp, 4);
	CTheScripts::IntroTextLines[CTheScripts::NumberOfIntroTextLinesThisFrame].m_sColor =
		CRGBA(ScriptParams[0], ScriptParams[1], ScriptParams[2], ScriptParams[3]);
	return 0;
}

static int8
SetTextJustify(CRunningScript *script, int32)
{
	script->CollectParameters(&script->m_nIp, 1);
	CTheScripts::IntroTextLines[CTheScripts::NumberOfIntroTextLinesThisFrame].m_bJustify = (ScriptParams[0] != 0);
	return 0;
}

static int8
SetTextCentre(CRunningScript *script, int32)
{
	script->CollectParameters(&script->m_nIp, 1);
	CTheScripts::IntroTextLines[CTheScripts::NumberOfIntroTextLinesThisFrame].m_bCentered = (ScriptParams[0] != 0);
	return 0;
}

static int8
SetTextWrapx(CRunningScript *script, int32)
{
	script->CollectParameters(&script->m_nIp, 1);
	CTheScripts::IntroTextLines[CTheScripts::NumberOfIntroTextLinesThisFrame].m_fWrapX = *(float*)&ScriptParams[0];
	return 0;
}

static int8
SetTextCentreSize(CRunningScript *script, int32)
{
	script->CollectParameters(&script->m_nIp, 1);
	CTheScripts::IntroTextLines[CTheScripts::NumberOfIntroTextLinesThisFrame].m_fCenterSize = *(float*)&ScriptParams[0];
	return 0;
}

static int8
SetTextBackground(CRunningScript *script, int32)
{
	script->CollectParameters(&script->m_nIp, 1);
	CTheScripts::IntroTextLines[CTheScripts::NumberOfIntroTextLinesThisFrame].m_bBackground = (ScriptParams[0] != 0);
	return 0;
}

static int8
SetTextBackgroundColour(CRunningScript *script, int32)
{
	script->CollectParameters(&script->m_nIp, 4);
	CTheScripts::IntroTextLines[CTheScripts::NumberOfIntroTextLinesThisFrame].m_sBackgroundColor =
		CRGBA(ScriptParams[0], ScriptParams[1], ScriptParams[2], ScriptParams[3]);
	return 0;
}

static int8
SetTextBackgroundOnlyText(CRunningScript *script, int32)
{
	script->CollectParameters(&script->m_nIp, 1);
	CTheScripts::IntroTextLines[CTheScripts::NumberOfIntroTextLinesThisFrame].m_bBackgroundOnly = (ScriptParams[0] != 0);
	return 0;
}

static int8
SetTextProportional(CRunningScript *script, int32)
{
	script->CollectParameters(&script->m_nIp, 1);
	CTheScripts::IntroTextLines[CTheScripts::NumberOfIntroTextLinesThisFrame].m_bTextProportional = (ScriptParams[0] != 0);
	return 0;
}

static int8
SetTextFont(CRunningScript *script, int32)
{
	script->CollectParameters(&script->m_nIp, 1);
	CTheScripts::IntroTextLines[CTheScripts::NumberOfIntroTextLinesThisFrame].m_nFont = ScriptParams[0];
	return 0;
}

static int8
IndustrialPassed(CRunningScript *script, int32)
{
	CStats::IndustrialPassed = true;
	DMAudio.PlayRadioAnnouncement(STREAMED_SOUND_ANNOUNCE_COMMERCIAL_OPEN);
	return 0;
}

static int8
CommercialPassed(CRunningScript *script, int32)
{
	CStats::CommercialPassed = true;
	DMAudio.PlayRadioAnnouncement(STREAMED_SOUND_ANNOUNCE_SUBURBAN_OPEN);
	return 0;
}

static int8
SuburbanPassed(CRunningScript *script, int32)
{
	CStats::SuburbanPassed = true;
	return 0;
}

static int8
RotateObject(CRunningScript *script, int32)
{
	CMatrix tmp_matrix;
	return script->RotateObject(tmp_matrix);
}

static int8
SlideObject(CRunningScript *script, int32)
{
	CMatrix tmp_matrix;
	return script->SlideObject(tmp_matrix);
}

static int8
RemoveCharElegantly(CRunningScript *script, int32)
{
	return script->RemoveCharElegantly();
}

static int8
SetCharStayInSamePlace(CRunningScript *script, int32)
{
	script->CollectParameters(&script->m_nIp, 2);
	CPed* pPed = CPools::GetPedPool()->GetAt(ScriptParams[0]);
	script_assert(pPed);
	pPed->bKindaStayInSamePlace = (ScriptParams[1] != 0);
	return 0;
}

static int8
IsNastyGame(CRunningScript *script, int32)
{
	script->UpdateCompareFlag(CGame::nastyGame);
	return 0;
}

static int8
UndressChar(CRunningScript *script, int32)
{
	script->CollectParameters(&script->m_nIp, 1);
	RequestSpecialModelForPed(script);
	return 0;
}

static int8
DressChar(CRunningScript *script, int32)
{
	return script->DressChar();
}

static int8
StartChaseScene(CRunningScript *script, int32)
{
	script->CollectParameters(&script->m_nIp, 1);
	CTimer::Suspend();
	CStreaming::DeleteAllRwObjects();
	CRecordDataForChase::StartChaseScene(*(float*)&ScriptParams[0]);
	CTimer::Resume();
	return 0;
}

static int8
StopChaseScene(CRunningScript *script, int32)
{
	CRecordDataForChase::CleanUpChaseScene();
	return 0;
}

static int8
IsExplosionInArea(CRunningScript *script, int32)
{
	return script->IsExplosionInArea();
}

static int8
IsExplosionInZone(CRunningScript *script, int32)
{
	return script->IsExplosionInZone();
}

static int8
StartDrugDropOff(CRunningScript *script, int32)
{
	CPlane::CreateDropOffCesna();
	return 0;
}

static int8
HasDropOffPlaneBeenShotDown(CRunningScript *script, int32)
{
	script->UpdateCompareFlag(CPlane::HasDropOffCesnaBeenShotDown());
	return 0;
}

static int8
FindDropOffPlaneCoordinates(CRunningScript *script, int32)
{
	CVector pos = CPlane::FindDropOffCesnaCoordinates();
	*(CVector*)&ScriptParams[0] = pos;
	script->StoreParameters(&script->m_nIp, 3);
	return 0;
}

static int8
CreateFloatingPackage(CRunningScript *script, int32)
{
	return script->CreateFloatingPackage();
}

static int8
PlaceObjectRelativeToCar(CRunningScript *script, int32)
{
	return script->PlaceObjectRelativeToCar();
}

static int8
MakeObjectTargettable(CRunningScript *script, int32)
{
	return script->MakeScriptObjectTargettable();
}

static int8
AddArmourToPlayer(CRunningScript *script, int32)
{
	script->CollectParameters(&script->m_nIp, 2);
	CPlayerPed* pPlayerPed = CWorld::Players[ScriptParams[0]].m_pPed;
	script_assert(pPlayerPed);
	pPlayerPed->m_fArmour = Clamp(pPlayerPed->m_fArmour + ScriptParams[1], 0.0f, 100.0f);
	return 0;
}

static int8
AddArmourToChar(CRunningScript *script, int32)
{
	script->CollectParameters(&script->m_nIp, 2);
	CPed* pPed = CPools::GetPedPool()->GetAt(ScriptParams[0]);
	script_assert(pPed);
	pPed->m_fArmour = Clamp(pPed->m_fArmour + ScriptParams[1], 0.0f, 100.0f);
	return 0;
}

static int8
OpenGarage(CRunningScript *script, int32)
{
	script->CollectParameters(&script->m_nIp, 1);
	CGarages::OpenGarage(ScriptParams[0]);
	return 0;
}

static int8
CloseGarage(CRunningScript *script, int32)
{
	script->CollectParameters(&script->m_nIp, 1);
	CGarages::CloseGarage(ScriptParams[0]);
	return 0;
}

static int8
WarpCharFromCarToCoord(CRunningScript *script, int32)
{
	return script->WarpCharFromCarToCoord();
}

static int8
SetVisibilityOfClosestObjectOfType(CRunningScript *script, int32)
{
	return script->SetVisibilityOfClosestObjectOfType();
}

static int8
HasCharSpottedChar(CRunningScript *script, int32)
{
	return script->HasCharSpottedChar();
}

static int8
SetCharObjHailTaxi(CRunningScript *script, int32)
{
	return GiveCharObjective(script, OBJECTIVE_HAIL_TAXI);
}

static int8
HasObjectBeenDamaged(CRunningScript *script, int32)
{
	script->CollectParameters(&script->m_nIp, 1);
	CObject* pObject = CPools::GetObjectPool()->GetAt(ScriptParams[0]);
	script_assert(pObject);
	script->UpdateCompareFlag(pObject->bRenderDamaged || !pObject->bIsVisible);
	return 0;
}

static int8
StartKillFrenzyHeadshot(CRunningScript *script, int32)
{
	wchar* text = CTheScripts::GetTextByKeyFromScript(&script->m_nIp);
	script->CollectParameters(&script->m_nIp, 8);
	CDarkel::StartFrenzy({ (eWeaponType)ScriptParams[0], ScriptParams[1], (uint16)ScriptParams[2] },
		{ ScriptParams[3], ScriptParams[4], ScriptParams[5], ScriptParams[6] },
		text,
		{ ScriptParams[7] != 0, true });
	return 0;
}

static int8
ActivateMilitaryCrane(CRunningScript *script, int32)
{
	return script->ActivateMilitaryCrane();
}

static int8
WarpPlayerIntoCar(CRunningScript *script, int32)
{
	return script->WarpPlayerIntoCar();
}

static int8
WarpCharIntoCar(CRunningScript *script, int32)
{
	return script->WarpCharIntoCar();
}

static int8
PrintWith2NumbersBig(CRunningScript *script, int32)
{
	wchar* text = CTheScripts::GetTextByKeyFromScript(&script->m_nIp);
	script->CollectParameters(&script->m_nIp, 4);
	CMessages::AddBigMessageWithNumber(text, ScriptParams[2], ScriptParams[3] - 1, { ScriptParams[0], ScriptParams[1], -1, -1, -1, -1 });
	return 0;
}

static int8
PrintWith3NumbersBig(CRunningScript *script, int32)
{
	wchar* text = CTheScripts::GetTextByKeyFromScript(&script->m_nIp);
	script->CollectParameters(&script->m_nIp, 5);
	CMessages::AddBigMessageWithNumber(text, ScriptParams[3], ScriptParams[4] - 1, { ScriptParams[0], ScriptParams[1], ScriptParams[2], -1, -1, -1 });
	return 0;
}

static int8
PrintWith4NumbersBig(CRunningScript *script, int32)
{
	wchar* text = CTheScripts::GetTextByKeyFromScript(&script->m_nIp);
	script->CollectParameters(&script->m_nIp, 6);
	CMessages::AddBigMessageWithNumber(text, ScriptParams[4], ScriptParams[5] - 1, { ScriptParams[0], ScriptParams[1], ScriptParams[2], ScriptParams[3], -1, -1 });
	return 0;
}

static int8
PrintWith5NumbersBig(CRunningScript *script, int32)
{
	wchar* text = CTheScripts::GetTextByKeyFromScript(&script->m_nIp);
	script->CollectParameters(&script->m_nIp, 7);
	CMessages::AddBigMessageWithNumber(text, ScriptParams[5], ScriptParams[6] - 1, { ScriptParams[0], ScriptParams[1], ScriptParams[2], ScriptParams[3], ScriptParams[4], -1 });
	return 0;
}

static int8
PrintWith6NumbersBig(CRunningScript *script, int32)
{
	wchar* text = CTheScripts::GetTextByKeyFromScript(&script->m_nIp);
	script->CollectParameters(&script->m_nIp, 8);
	CMessages::AddBigMessageWithNumber(text, ScriptParams[6], ScriptParams[7] - 1, { ScriptParams[0], ScriptParams[1], ScriptParams[2], ScriptParams[3], ScriptParams[4], ScriptParams[5] });
	return 0;
}

static int8
SetCharWaitState(CRunningScript *script, int32)
{
	script->CollectParameters(&script->m_nIp, 3);
	CPed* pPed = CPools::GetPedPool()->GetAt(ScriptParams[0]);
	script_assert(pPed);
	pPed->SetWaitState((eWaitState)ScriptParams[1], ScriptParams[2] >= 0 ? &ScriptParams[2] : nil);
	return 0;
}

static int8
SetCameraBehindPlayer(CRunningScript *script, int32)
{
	TheCamera.SetCameraDirectlyBehindForFollowPed_CamOnAString();
	return 0;
}

static int8
SetMotionBlur(CRunningScript *script, int32)
{
	script->CollectParameters(&script->m_nIp, 1);
	TheCamera.SetMotionBlur(CMotionBlurColour(0, 0, 0, 0), ScriptParams[0]);
	return 0;
}

static int8
PrintStringInString(CRunningScript *script, int32)
{
	wchar* text = CTheScripts::GetTextByKeyFromScript(&script->m_nIp);
	wchar* string = CTheScripts::GetTextByKeyFromScript(&script->m_nIp);
	script->CollectParameters(&script->m_nIp, 2);
	CMessages::AddMessageWithString(text, ScriptParams[0], ScriptParams[1], string);
	return 0;
}

static int8
CreateRandomChar(CRunningScript *script, int32)
{
	return script->CreateRandomChar();
}

static int8
SetCharObjStealAnyCar(CRunningScript *script, int32)
{
	return script->SetCharObjStealAnyCar();
}

static int8
Set2RepeatedPhoneMessages(CRunningScript *script, int32)
{
	script->CollectParameters(&script->m_nIp, 1);
	wchar* text1 = CTheScripts::GetTextByKeyFromScript(&script->m_nIp);
	wchar* text2 = CTheScripts::GetTextByKeyFromScript(&script->m_nIp);
	gPhoneInfo.SetPhoneMessage_Repeatedly(ScriptParams[0], { text1, text2, nil, nil, nil, nil });
	return 0;
}

static int8
Set2PhoneMessages(CRunningScript *script, int32)
{
	script->CollectParameters(&script->m_nIp, 1);
	wchar* text1 = CTheScripts::GetTextByKeyFromScript(&script->m_nIp);
	wchar* text2 = CTheScripts::GetTextByKeyFromScript(&script->m_nIp);
	gPhoneInfo.SetPhoneMessage_JustOnce(ScriptParams[0], { text1, text2, nil, nil, nil, nil });
	return 0;
}

static int8
Set3RepeatedPhoneMessages(CRunningScript *script, int32)
{
	return script->Set3RepeatedPhoneMessages();
}

static int8
Set3PhoneMessages(CRunningScript *script, int32)
{
	return script->Set3PhoneMessages();
}

static int8
Set4RepeatedPhoneMessages(CRunningScript *script, int32)
{
	return script->Set4RepeatedPhoneMessages();
}

static int8
Set4PhoneMessages(CRunningScript *script, int32)
{
	return script->Set4PhoneMessages();
}

static int8
IsSniperBulletInArea(CRunningScript *script, int32)
{
	return script->IsSniperBulletInArea();
}

static int8
GivePlayerDetonator(CRunningScript *script, int32)
{
	CGarages::GivePlayerDetonator();
	return 0;
}

#ifdef GTA_SCRIPT_COLLECTIVE
static int8
SetCollObjStealAnyCar(CRunningScript *script, int32)
{
	script->CollectParameters(&script->m_nIp, 1);
	CTheScripts::SetObjectiveForAllPedsInCollective(ScriptParams[0], OBJECTIVE_STEAL_ANY_CAR);
	return 0;
}

#endif

static int8
SetObjectVelocity(CRunningScript *script, int32)
{
	script->CollectParameters(&script->m_nIp, 4);
	CObject* pObject = CPools::GetObjectPool()->GetAt(ScriptParams[0]);
	script_assert(pObject);
	pObject->SetMoveSpeed(*(CVector*)&ScriptParams[1] * METERS_PER_SECOND_TO_GAME_SPEED);
	return 0;
}

static int8
SetObjectCollision(CRunningScript *script, int32)
{
	script->CollectParameters(&script->m_nIp, 2);
	CObject* pObject = CPools::GetObjectPool()->GetAt(ScriptParams[0]);
	script_assert(pObject);
	pObject->bUsesCollision = (ScriptParams[1] != 0);
	return 0;
}

static int8
IsIcecreamJingleOn(CRunningScript *script, int32)
{
	return script->IsIcecreamJingleOn();
}

struct CommandHandler
{
	int32 command;
	int8 (*run)(CRunningScript *script, int32 command);
};

static const CommandHandler Handlers[] = {
	{ COMMAND_IS_CHAR_IN_PLAYERS_GROUP, IsCharInPlayersGroup },
	{ COMMAND_EXPLODE_CHAR_HEAD, ExplodeCharHead },
	{ COMMAND_EXPLODE_PLAYER_HEAD, ExplodePlayerHead },
	{ COMMAND_ANCHOR_BOAT, AnchorBoat },
	{ COMMAND_SET_ZONE_GROUP, SetZoneGroup },
	{ COMMAND_START_CAR_FIRE, StartCarFire },
	{ COMMAND_START_CHAR_FIRE, StartCharFire },
	{ COMMAND_GET_RANDOM_CAR_OF_TYPE_IN_AREA, GetRandomCarOfTypeInArea },
	{ COMMAND_GET_RANDOM_CAR_OF_TYPE_IN_ZONE, GetRandomCarOfTypeInZone },
	{ COMMAND_HAS_RESPRAY_HAPPENED, HasResprayHappened },
	{ COMMAND_SET_CAMERA_ZOOM, SetCameraZoom },
	{ COMMAND_CREATE_PICKUP_WITH_AMMO, CreatePickupWithAmmo },
	{ COMMAND_SET_CAR_RAM_CAR, SetCarRamCar },
	{ COMMAND_SET_CAR_BLOCK_CAR, SetCarBlockCar },
	{ COMMAND_SET_CHAR_OBJ_CATCH_TRAIN, SetCharObjCatchTrain },
#ifdef GTA_SCRIPT_COLLECTIVE
	{ COMMAND_SET_COLL_OBJ_CATCH_TRAIN, SetCollObjCatchTrain },
#endif
	{ COMMAND_SET_PLAYER_NEVER_GETS_TIRED, SetPlayerNeverGetsTired },
	{ COMMAND_SET_PLAYER_FAST_RELOAD, SetPlayerFastReload },
	{ COMMAND_SET_CHAR_BLEEDING, SetCharBleeding },
	{ COMMAND_SET_CAR_FUNNY_SUSPENSION, SetCarFunnySuspension },
	{ COMMAND_SET_CAR_BIG_WHEELS, SetCarBigWheels },
	{ COMMAND_SET_FREE_RESPRAYS, SetFreeResprays },
	{ COMMAND_SET_PLAYER_VISIBLE, SetPlayerVisible },
	{ COMMAND_SET_CHAR_VISIBLE, SetCharVisible },
	{ COMMAND_SET_CAR_VISIBLE, SetCarVisible },
	{ COMMAND_IS_AREA_OCCUPIED, IsAreaOccupied },
	{ COMMAND_START_DRUG_RUN, StartDrugRun },
	{ COMMAND_HAS_DRUG_RUN_BEEN_COMPLETED, HasDrugRunBeenCompleted },
	{ COMMAND_HAS_DRUG_PLANE_BEEN_SHOT_DOWN, HasDrugPlaneBeenShotDown },
	{ COMMAND_SAVE_PLAYER_FROM_FIRES, SavePlayerFromFires },
	{ COMMAND_DISPLAY_TEXT, DisplayText },
	{ COMMAND_SET_TEXT_SCALE, SetTextScale },
	{ COMMAND_SET_TEXT_COLOUR, SetTextColour },
	{ COMMAND_SET_TEXT_JUSTIFY, SetTextJustify },
	{ COMMAND_SET_TEXT_CENTRE, SetTextCentre },
	{ COMMAND_SET_TEXT_WRAPX, SetTextWrapx },
	{ COMMAND_SET_TEXT_CENTRE_SIZE, SetTextCentreSize },
	{ COMMAND_SET_TEXT_BACKGROUND, SetTextBackground },
	{ COMMAND_SET_TEXT_BACKGROUND_COLOUR, SetTextBackgroundColour },
	{ COMMAND_SET_TEXT_BACKGROUND_ONLY_TEXT, SetTextBackgroundOnlyText },
	{ COMMAND_SET_TEXT_PROPORTIONAL, SetTextProportional },
	{ COMMAND_SET_TEXT_FONT, SetTextFont },
	{ COMMAND_INDUSTRIAL_PASSED, IndustrialPassed },
	{ COMMAND_COMMERCIAL_PASSED, CommercialPassed },
	{ COMMAND_SUBURBAN_PASSED, SuburbanPassed },
	{ COMMAND_ROTATE_OBJECT, RotateObject },
	{ COMMAND_SLIDE_OBJECT, SlideObject },
	{ COMMAND_REMOVE_CHAR_ELEGANTLY, RemoveCharElegantly },
	{ COMMAND_SET_CHAR_STAY_IN_SAME_PLACE, SetCharStayInSamePlace },
	{ COMMAND_IS_NASTY_GAME, IsNastyGame },
	{ COMMAND_UNDRESS_CHAR, UndressChar },
	{ COMMAND_DRESS_CHAR, DressChar },
	{ COMMAND_START_CHASE_SCENE, StartChaseScene },
	{ COMMAND_STOP_CHASE_SCENE, StopChaseScene },
	{ COMMAND_IS_EXPLOSION_IN_AREA, IsExplosionInArea },
	{ COMMAND_IS_EXPLOSION_IN_ZONE, IsExplosionInZone },
	{ COMMAND_START_DRUG_DROP_OFF, StartDrugDropOff },
	{ COMMAND_HAS_DROP_OFF_PLANE_BEEN_SHOT_DOWN, HasDropOffPlaneBeenShotDown },
	{ COMMAND_FIND_DROP_OFF_PLANE_COORDINATES, FindDropOffPlaneCoordinates },
	{ COMMAND_CREATE_FLOATING_PACKAGE, CreateFloatingPackage },
	{ COMMAND_PLACE_OBJECT_RELATIVE_TO_CAR, PlaceObjectRelativeToCar },
	{ COMMAND_MAKE_OBJECT_TARGETTABLE, MakeObjectTargettable },
	{ COMMAND_ADD_ARMOUR_TO_PLAYER, AddArmourToPlayer },
	{ COMMAND_ADD_ARMOUR_TO_CHAR, AddArmourToChar },
	{ COMMAND_OPEN_GARAGE, OpenGarage },
	{ COMMAND_CLOSE_GARAGE, CloseGarage },
	{ COMMAND_WARP_CHAR_FROM_CAR_TO_COORD, WarpCharFromCarToCoord },
	{ COMMAND_SET_VISIBILITY_OF_CLOSEST_OBJECT_OF_TYPE, SetVisibilityOfClosestObjectOfType },
	{ COMMAND_HAS_CHAR_SPOTTED_CHAR, HasCharSpottedChar },
	{ COMMAND_SET_CHAR_OBJ_HAIL_TAXI, SetCharObjHailTaxi },
	{ COMMAND_HAS_OBJECT_BEEN_DAMAGED, HasObjectBeenDamaged },
	{ COMMAND_START_KILL_FRENZY_HEADSHOT, StartKillFrenzyHeadshot },
	{ COMMAND_ACTIVATE_MILITARY_CRANE, ActivateMilitaryCrane },
	{ COMMAND_WARP_PLAYER_INTO_CAR, WarpPlayerIntoCar },
	{ COMMAND_WARP_CHAR_INTO_CAR, WarpCharIntoCar },
	//case COMMAND_SWITCH_CAR_RADIO:
	//case COMMAND_SET_AUDIO_STREAM:
	{ COMMAND_PRINT_WITH_2_NUMBERS_BIG, PrintWith2NumbersBig },
	{ COMMAND_PRINT_WITH_3_NUMBERS_BIG, PrintWith3NumbersBig },
	{ COMMAND_PRINT_WITH_4_NUMBERS_BIG, PrintWith4NumbersBig },
	{ COMMAND_PRINT_WITH_5_NUMBERS_BIG, PrintWith5NumbersBig },
	{ COMMAND_PRINT_WITH_6_NUMBERS_BIG, PrintWith6NumbersBig },
	{ COMMAND_SET_CHAR_WAIT_STATE, SetCharWaitState },
	{ COMMAND_SET_CAMERA_BEHIND_PLAYER, SetCameraBehindPlayer },
	{ COMMAND_SET_MOTION_BLUR, SetMotionBlur },
	{ COMMAND_PRINT_STRING_IN_STRING, PrintStringInString },
	{ COMMAND_CREATE_RANDOM_CHAR, CreateRandomChar },
	{ COMMAND_SET_CHAR_OBJ_STEAL_ANY_CAR, SetCharObjStealAnyCar },
	{ COMMAND_SET_2_REPEATED_PHONE_MESSAGES, Set2RepeatedPhoneMessages },
	{ COMMAND_SET_2_PHONE_MESSAGES, Set2PhoneMessages },
	{ COMMAND_SET_3_REPEATED_PHONE_MESSAGES, Set3RepeatedPhoneMessages },
	{ COMMAND_SET_3_PHONE_MESSAGES, Set3PhoneMessages },
	{ COMMAND_SET_4_REPEATED_PHONE_MESSAGES, Set4RepeatedPhoneMessages },
	{ COMMAND_SET_4_PHONE_MESSAGES, Set4PhoneMessages },
	{ COMMAND_IS_SNIPER_BULLET_IN_AREA, IsSniperBulletInArea },
	{ COMMAND_GIVE_PLAYER_DETONATOR, GivePlayerDetonator },
#ifdef GTA_SCRIPT_COLLECTIVE
	{ COMMAND_SET_COLL_OBJ_STEAL_ANY_CAR, SetCollObjStealAnyCar },
#endif
	{ COMMAND_SET_OBJECT_VELOCITY, SetObjectVelocity },
	{ COMMAND_SET_OBJECT_COLLISION, SetObjectCollision },
	{ COMMAND_IS_ICECREAM_JINGLE_ON, IsIcecreamJingleOn },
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

int8 CRunningScript::ProcessCommands800To899(int32 command)
{
	return RunCommand(this, command);
}
