#include "common.h"

#include "Script.h"
#include "ScriptCommands.h"

#include "Bike.h"
#include "CarCtrl.h"
#include "Cranes.h"
#include "Credits.h"
#include "CutsceneMgr.h"
#include "DMAudio.h"
#include "FileMgr.h"
#include "Fire.h"
#include "Frontend.h"
#include "Garages.h"
#include "General.h"
#ifdef MISSION_REPLAY
#include "GenericGameStorage.h"
#endif
#include "Messages.h"
#include "Pad.h"
#include "Particle.h"
#include "Phones.h"
#include "Population.h"
#include "Pools.h"
#include "Record.h"
#include "Remote.h"
#include "Restart.h"
#include "SpecialFX.h"
#include "Stats.h"
#include "Streaming.h"
#include "Weather.h"
#include "Zones.h"
#include "main.h"

// NB: on PS2 this file did not exist; ProcessCommands1000To1099 was in Script5.cpp and ProcessCommands1100To1199 was only added on PC
// however to avoid redundant copies of code, Script6.cpp is used with PS2 defines

static void
CleanUpAfterMission(CRunningScript *script, int32 handle, uint8 type)
{
	if (script->m_bIsMissionScript)
		CTheScripts::MissionCleanUp.AddEntityToList(handle, type);
}

static void
StartOrEndIntro(void)
{
	if (ScriptParams[0]) {
		CGame::playingIntro = true;
		CStreaming::RemoveCurrentZonesModels();
	} else {
		CGame::playingIntro = false;
		DMAudio.ChangeMusicMode(MUSICMODE_GAME);
		int mi;
		CModelInfo::GetModelInfo("bridgefukb", &mi);
		CStreaming::RequestModel(mi, STREAMFLAGS_DEPENDENCY);
		CStreaming::LoadAllRequestedModels(false);
	}
}

static void
SayScriptSound(CPed *pPed, int32 sound)
{
	switch (sound) {
	case SCRIPT_SOUND_CHUNKY_RUN_SHOUT:
		pPed->Say(SOUND_PED_FLEE_RUN);
		break;
	case SCRIPT_SOUND_SECURITY_GUARD_AWAY_SHOUT:
		pPed->Say(SOUND_PED_FLEE_RUN);
		break;
	case SCRIPT_SOUND_SWAT_PED_SHOUT:
		pPed->Say(SOUND_PED_PURSUIT_SWAT);
		break;
	case SCRIPT_SOUND_AMMUNATION_CHAT_1:
		pPed->Say(SOUND_AMMUNATION_WELCOME_1);
		break;
	case SCRIPT_SOUND_AMMUNATION_CHAT_2:
		pPed->Say(SOUND_AMMUNATION_WELCOME_2);
		break;
	case SCRIPT_SOUND_AMMUNATION_CHAT_3:
		pPed->Say(SOUND_AMMUNATION_WELCOME_3);
		break;
	default:
		break;
	}
}

static void
MarkRoadsBetweenLevels(CRunningScript *script)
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
	ThePaths.MarkRoadsBetweenLevelsInArea({ infX, supX, infY, supY, infZ, supZ });
}

static void
MarkPedRoadsBetweenLevels(CRunningScript *script)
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
	ThePaths.PedMarkRoadsBetweenLevelsInArea({ infX, supX, infY, supY, infZ, supZ });
}

static int8
IsCharInControl(CRunningScript *script, int32)
{
	script->CollectParameters(&script->m_nIp, 1);
	CPed* pPed = CPools::GetPedPool()->GetAt(ScriptParams[0]);
	script->UpdateCompareFlag(pPed->IsPedInControl());
	return 0;
}

static int8
SetGenerateCarsAroundCamera(CRunningScript *script, int32)
{
	script->CollectParameters(&script->m_nIp, 1);
	CCarCtrl::bCarsGeneratedAroundCamera = (ScriptParams[0] != 0);
	return 0;
}

static int8
ClearSmallPrints(CRunningScript *script, int32)
{
	CMessages::ClearSmallMessagesOnly();
	return 0;
}

static int8
HasMilitaryCraneCollectedAllCars(CRunningScript *script, int32)
{
	script->UpdateCompareFlag(CCranes::HaveAllCarsBeenCollectedByMilitaryCrane());
	return 0;
}

static int8
SetUpsidedownCarNotDamaged(CRunningScript *script, int32)
{
	script->CollectParameters(&script->m_nIp, 2);
	CVehicle* pVehicle = CPools::GetVehiclePool()->GetAt(ScriptParams[0]);
	script_assert(pVehicle);
	script_assert(pVehicle->m_vehType == VEHICLE_TYPE_CAR);
	CAutomobile* pCar = (CAutomobile*)pVehicle;
	pCar->bNotDamagedUpsideDown = (ScriptParams[1] != 0);
	return 0;
}

static int8
CanPlayerStartMission(CRunningScript *script, int32)
{
	script->CollectParameters(&script->m_nIp, 1);
	CPlayerPed* pPlayerPed = CWorld::Players[ScriptParams[0]].m_pPed;
	script_assert(pPlayerPed);
	script->UpdateCompareFlag(pPlayerPed->IsPedInControl() || pPlayerPed->m_nPedState == PED_DRIVING);
	return 0;
}

static int8
MakePlayerSafeForCutscene(CRunningScript *script, int32)
{
	script->CollectParameters(&script->m_nIp, 1);
#ifdef MISSION_REPLAY
	AllowMissionReplay = MISSION_RETRY_STAGE_NORMAL;
	SaveGameForPause(SAVE_TYPE_QUICKSAVE_FOR_MISSION_REPLAY);
#endif
	CPlayerInfo* pPlayerInfo = &CWorld::Players[ScriptParams[0]];
	CPad::GetPad(ScriptParams[0])->SetDisablePlayerControls(PLAYERCONTROL_CUTSCENE);
	pPlayerInfo->MakePlayerSafe(true);
	CCutsceneMgr::StartCutsceneProcessing();
	return 0;
}

static int8
UseTextCommands(CRunningScript *script, int32)
{
	script->CollectParameters(&script->m_nIp, 1);
	CTheScripts::UseTextCommands = (ScriptParams[0] != 0) ? 2 : 1;
	return 0;
}

static int8
SetThreatForPedType(CRunningScript *script, int32)
{
	script->CollectParameters(&script->m_nIp, 2);
	CPedType::AddThreat(ScriptParams[0], ScriptParams[1]);
	return 0;
}

static int8
ClearThreatForPedType(CRunningScript *script, int32)
{
	script->CollectParameters(&script->m_nIp, 2);
	CPedType::RemoveThreat(ScriptParams[0], ScriptParams[1]);
	return 0;
}

static int8
GetCarColours(CRunningScript *script, int32)
{
	script->CollectParameters(&script->m_nIp, 1);
	CVehicle* pVehicle = CPools::GetVehiclePool()->GetAt(ScriptParams[0]);
	script_assert(pVehicle);
	ScriptParams[0] = pVehicle->m_currentColour1;
	ScriptParams[1] = pVehicle->m_currentColour2;
	script->StoreParameters(&script->m_nIp, 2);
	return 0;
}

static int8
SetAllCarsCanBeDamaged(CRunningScript *script, int32)
{
	script->CollectParameters(&script->m_nIp, 1);
	CWorld::SetAllCarsCanBeDamaged(ScriptParams[0] != 0);
	if (!ScriptParams[0])
		CWorld::ExtinguishAllCarFiresInArea(FindPlayerCoors(), 4000.0f);
	return 0;
}

static int8
SetCarCanBeDamaged(CRunningScript *script, int32)
{
	return script->SetCarCanBeDamaged();
}

static int8
LoadCollision(CRunningScript *script, int32)
{
	return script->LoadCollision();
}

static int8
GetBodyCastHealth(CRunningScript *script, int32)
{
	ScriptParams[0] = CObject::nBodyCastHealth;
	script->StoreParameters(&script->m_nIp, 1);
	return 0;
}

static int8
SetCharsChatting(CRunningScript *script, int32)
{
	return script->SetCharsChatting();
}

static int8
SetCarStaysInCurrentLevel(CRunningScript *script, int32)
{
	return script->SetCarStaysInCurrentLevel();
}

static int8
SetCharStaysInCurrentLevel(CRunningScript *script, int32)
{
	return script->SetCharStaysInCurrentLevel();
}

static int8
Register4x4OneTime(CRunningScript *script, int32)
{
	script->CollectParameters(&script->m_nIp, 1);
	CStats::Register4x4OneTime(ScriptParams[0]);
	return 0;
}

static int8
Register4x4TwoTime(CRunningScript *script, int32)
{
	script->CollectParameters(&script->m_nIp, 1);
	CStats::Register4x4TwoTime(ScriptParams[0]);
	return 0;
}

static int8
Register4x4ThreeTime(CRunningScript *script, int32)
{
	script->CollectParameters(&script->m_nIp, 1);
	CStats::Register4x4ThreeTime(ScriptParams[0]);
	return 0;
}

static int8
Register4x4MayhemTime(CRunningScript *script, int32)
{
	script->CollectParameters(&script->m_nIp, 1);
	CStats::Register4x4MayhemTime(ScriptParams[0]);
	return 0;
}

static int8
RegisterLifeSaved(CRunningScript *script, int32)
{
	CStats::AnotherLifeSavedWithAmbulance();
	return 0;
}

static int8
RegisterCriminalCaught(CRunningScript *script, int32)
{
	CStats::AnotherCriminalCaught();
	return 0;
}

static int8
RegisterAmbulanceLevel(CRunningScript *script, int32)
{
	script->CollectParameters(&script->m_nIp, 1);
	CStats::RegisterLevelAmbulanceMission(ScriptParams[0]);
	return 0;
}

static int8
RegisterFireExtinguished(CRunningScript *script, int32)
{
	CStats::AnotherFireExtinguished();
	return 0;
}

static int8
TurnPhoneOn(CRunningScript *script, int32)
{
	script->CollectParameters(&script->m_nIp, 1);
	gPhoneInfo.m_aPhones[ScriptParams[0]].m_nState = PHONE_STATE_9;
	return 0;
}

static int8
RegisterLongestDodoFlight(CRunningScript *script, int32)
{
	script->CollectParameters(&script->m_nIp, 1);
	CStats::RegisterLongestFlightInDodo(ScriptParams[0]);
	return 0;
}

static int8
RegisterDefuseBombTime(CRunningScript *script, int32)
{
	script->CollectParameters(&script->m_nIp, 1);
	CStats::RegisterTimeTakenDefuseMission(ScriptParams[0]);
	return 0;
}

static int8
SetTotalNumberOfKillFrenzies(CRunningScript *script, int32)
{
	script->CollectParameters(&script->m_nIp, 1);
	CStats::SetTotalNumberKillFrenzies(ScriptParams[0]);
	return 0;
}

static int8
BlowUpRcBuggy(CRunningScript *script, int32)
{
	CWorld::Players[CWorld::PlayerInFocus].BlowUpRCBuggy();
	return 0;
}

static int8
RemoveCarFromChase(CRunningScript *script, int32)
{
	script->CollectParameters(&script->m_nIp, 1);
	CRecordDataForChase::RemoveCarFromChase(ScriptParams[0]);
	return 0;
}

static int8
IsFrenchGame(CRunningScript *script, int32)
{
	script->UpdateCompareFlag(CGame::frenchGame);
	return 0;
}

static int8
IsGermanGame(CRunningScript *script, int32)
{
	script->UpdateCompareFlag(CGame::germanGame);
	return 0;
}

static int8
ClearMissionAudio(CRunningScript *script, int32)
{
	DMAudio.ClearMissionAudio();
	return 0;
}

static int8
SetFadeInAfterNextArrest(CRunningScript *script, int32)
{
	script->CollectParameters(&script->m_nIp, 1);
	CRestart::bFadeInAfterNextArrest = !!ScriptParams[0];
	return 0;
}

static int8
SetFadeInAfterNextDeath(CRunningScript *script, int32)
{
	script->CollectParameters(&script->m_nIp, 1);
	CRestart::bFadeInAfterNextDeath = !!ScriptParams[0];
	return 0;
}

static int8
SetGangPedModelPreference(CRunningScript *script, int32)
{
	script->CollectParameters(&script->m_nIp, 2);
	CGangs::SetGangPedModelOverride(ScriptParams[0], ScriptParams[1]);
	return 0;
}

static int8
SetCharUsePednodeSeek(CRunningScript *script, int32)
{
	return script->SetCharUsePednodeSeek();
}

static int8
SwitchVehicleWeapons(CRunningScript *script, int32)
{
	script->CollectParameters(&script->m_nIp, 2);
	CVehicle* pVehicle = CPools::GetVehiclePool()->GetAt(ScriptParams[0]);
	script_assert(pVehicle);
	pVehicle->bGunSwitchedOff = !ScriptParams[1];
	return 0;
}

static int8
SetGetOutOfJailFree(CRunningScript *script, int32)
{
	script->CollectParameters(&script->m_nIp, 2);
	CWorld::Players[ScriptParams[0]].m_bGetOutOfJailFree = !!ScriptParams[1];
	return 0;
}

static int8
SetFreeHealthCare(CRunningScript *script, int32)
{
	script->CollectParameters(&script->m_nIp, 2);
	CWorld::Players[ScriptParams[0]].m_bGetOutOfHospitalFree = !!ScriptParams[1];
	return 0;
}

static int8
IsCarDoorClosed(CRunningScript *script, int32)
{
	script->CollectParameters(&script->m_nIp, 2);
	CVehicle* pVehicle = CPools::GetVehiclePool()->GetAt(ScriptParams[0]);
	script_assert(pVehicle);
	script->UpdateCompareFlag(!pVehicle->IsDoorMissing((eDoors)ScriptParams[1]) && pVehicle->IsDoorClosed((eDoors)ScriptParams[1]));
	return 0;
}

static int8
LoadAndLaunchMission(CRunningScript *script, int32)
{
	return 0;
}

static int8
LoadAndLaunchMissionInternal(CRunningScript *script, int32)
{
	return script->LoadAndLaunchMissionInternal();
}

static int8
SetObjectDrawLast(CRunningScript *script, int32)
{
	script->CollectParameters(&script->m_nIp, 2);
	CObject* pObject = CPools::GetObjectPool()->GetAt(ScriptParams[0]);
	script_assert(pObject);
	pObject->bDrawLast = !!ScriptParams[1];
	return 0;
}

static int8
GetAmmoInPlayerWeapon(CRunningScript *script, int32)
{
	return script->GetAmmoInPlayerWeapon();
}

static int8
GetAmmoInCharWeapon(CRunningScript *script, int32)
{
	return script->GetAmmoInCharWeapon();
}

static int8
RegisterKillFrenzyPassed(CRunningScript *script, int32)
{
	CStats::AnotherKillFrenzyPassed();
	return 0;
}

static int8
SetCharSay(CRunningScript *script, int32)
{
	script->CollectParameters(&script->m_nIp, 2);
	CPed* pPed = CPools::GetPedPool()->GetAt(ScriptParams[0]);
	SayScriptSound(pPed, ScriptParams[1]);
	return 0;
}

static int8
SetNearClip(CRunningScript *script, int32)
{
	script->CollectParameters(&script->m_nIp, 1);
	TheCamera.SetNearClipScript(*(float*)&ScriptParams[0]);
	return 0;
}

static int8
SetRadioChannel(CRunningScript *script, int32)
{
	script->CollectParameters(&script->m_nIp, 2);
	DMAudio.SetRadioChannel(ScriptParams[0], ScriptParams[1]);
	return 0;
}

static int8
OverrideHospitalLevel(CRunningScript *script, int32)
{
	script->CollectParameters(&script->m_nIp, 1);
	CRestart::OverrideHospitalLevel = ScriptParams[0];
	return 0;
}

static int8
OverridePoliceStationLevel(CRunningScript *script, int32)
{
	script->CollectParameters(&script->m_nIp, 1);
	CRestart::OverridePoliceStationLevel = ScriptParams[0];
	return 0;
}

static int8
ForceRain(CRunningScript *script, int32)
{
	script->CollectParameters(&script->m_nIp, 1);
	CWeather::bScriptsForceRain = !!ScriptParams[0];
	return 0;
}

static int8
DoesGarageContainCar(CRunningScript *script, int32)
{
	script->CollectParameters(&script->m_nIp, 2);
	CVehicle* pVehicle = CPools::GetVehiclePool()->GetAt(ScriptParams[1]);
	script_assert(pVehicle);
	script->UpdateCompareFlag(CGarages::IsThisCarWithinGarageArea(ScriptParams[0], pVehicle));
	return 0;
}

static int8
SetCarTraction(CRunningScript *script, int32)
{
	return script->SetCarTraction();
}

static int8
AreMeasurementsInMetres(CRunningScript *script, int32)
{
#ifdef USE_MEASUREMENTS_IN_METERS
	script->UpdateCompareFlag(true);
#else
	script->UpdateCompareFlag(false);
#endif
	return 0;
}

static int8
ConvertMetresToFeet(CRunningScript *script, int32)
{
	script->CollectParameters(&script->m_nIp, 1);
	float fMeterValue = *(float*)&ScriptParams[0];
	float fFeetValue = fMeterValue / METERS_IN_FOOT;
	*(float*)&ScriptParams[0] = fFeetValue;
	script->StoreParameters(&script->m_nIp, 1);
	return 0;
}

static int8
MarkRoadsBetweenLevelsCommand(CRunningScript *script, int32)
{
	MarkRoadsBetweenLevels(script);
	return 0;
}

static int8
MarkPedRoadsBetweenLevelsCommand(CRunningScript *script, int32)
{
	MarkPedRoadsBetweenLevels(script);
	return 0;
}

static int8
SetCarAvoidLevelTransitions(CRunningScript *script, int32)
{
	script->CollectParameters(&script->m_nIp, 2);
	CVehicle* pVehicle = CPools::GetVehiclePool()->GetAt(ScriptParams[0]);
	script_assert(pVehicle);
	pVehicle->AutoPilot.m_bStayInCurrentLevel = !!ScriptParams[1];
	return 0;
}

static int8
SetCharAvoidLevelTransitions(CRunningScript *script, int32)
{
	script->CollectParameters(&script->m_nIp, 2);
	CPed* pPed = CPools::GetPedPool()->GetAt(ScriptParams[1]);
	script_assert(pPed);
	// not implemented
	return 0;
}

static int8
IsThreatForPedType(CRunningScript *script, int32)
{
	script->CollectParameters(&script->m_nIp, 2);
	script->UpdateCompareFlag(CPedType::IsThreat(ScriptParams[0], ScriptParams[1]));
	return 0;
}

static int8
ClearAreaOfChars(CRunningScript *script, int32)
{
	return script->ClearAreaOfChars();
}

static int8
SetTotalNumberOfMissions(CRunningScript *script, int32)
{
	script->CollectParameters(&script->m_nIp, 1);
	CStats::SetTotalNumberMissions(ScriptParams[0]);
	return 0;
}

static int8
ConvertMetresToFeetInt(CRunningScript *script, int32)
{
	script->CollectParameters(&script->m_nIp, 1);
	ScriptParams[0] *= FEET_IN_METER;
	script->StoreParameters(&script->m_nIp, 1);
	return 0;
}

static int8
RegisterFastestTime(CRunningScript *script, int32)
{
	script->CollectParameters(&script->m_nIp, 2);
	CStats::RegisterFastestTime(ScriptParams[0], ScriptParams[1]);
	return 0;
}

static int8
RegisterHighestScore(CRunningScript *script, int32)
{
	script->CollectParameters(&script->m_nIp, 2);
	CStats::RegisterHighestScore(ScriptParams[0], ScriptParams[1]);
	return 0;
}

static int8
IsCarPassengerSeatFree(CRunningScript *script, int32)
{
	script->CollectParameters(&script->m_nIp, 2);
	CVehicle* pVehicle = CPools::GetVehiclePool()->GetAt(ScriptParams[0]);
	script_assert(pVehicle);
	script->UpdateCompareFlag(ScriptParams[1] < pVehicle->m_nNumMaxPassengers && pVehicle->pPassengers[ScriptParams[1]] == nil);
	return 0;
}

static int8
GetCharInCarPassengerSeat(CRunningScript *script, int32)
{
	return script->GetCharInCarPassengerSeat();
}

static int8
SetCharIsChrisCriminal(CRunningScript *script, int32)
{
	script->CollectParameters(&script->m_nIp, 2);
	CPed* pPed = CPools::GetPedPool()->GetAt(ScriptParams[0]);
	script_assert(pPed);
	pPed->bChrisCriminal = !!ScriptParams[1];
	return 0;
}

static int8
StartCredits(CRunningScript *script, int32)
{
	CCredits::Start();
	return 0;
}

static int8
StopCredits(CRunningScript *script, int32)
{
	CCredits::Stop();
	return 0;
}

static int8
AreCreditsFinished(CRunningScript *script, int32)
{
	script->UpdateCompareFlag(CCredits::AreCreditsDone());
	return 0;
}

static int8
CreateSingleParticle(CRunningScript *script, int32)
{
	script->CollectParameters(&script->m_nIp, 8);
	CParticle::AddParticle((tParticleType)ScriptParams[0], *(CVector*)&ScriptParams[1],
		*(CVector*)&ScriptParams[4], nil, *(float*)&ScriptParams[7], 0, 0, 0, 0);
	return 0;
}

static int8
SetCharIgnoreLevelTransitions(CRunningScript *script, int32)
{
	return script->SetCharIgnoreLevelTransitions();
}

static int8
GetChaseCar(CRunningScript *script, int32)
{
	script->CollectParameters(&script->m_nIp, 1);
	CVehicle* pVehicle = CRecordDataForChase::TurnChaseCarIntoScriptCar(ScriptParams[0]);
	ScriptParams[0] = CPools::GetVehiclePool()->GetIndex(pVehicle);
	script->StoreParameters(&script->m_nIp, 1);
	CleanUpAfterMission(script, ScriptParams[0], CLEANUP_CAR);
	return 0;
}

static int8
StartBoatFoamAnimation(CRunningScript *script, int32)
{
	CSpecialParticleStuff::StartBoatFoamAnimation();
	return 0;
}

static int8
UpdateBoatFoamAnimation(CRunningScript *script, int32)
{
	script->CollectParameters(&script->m_nIp, 1);
	CObject* pObject = CPools::GetObjectPool()->GetAt(ScriptParams[0]);
	script_assert(pObject);
	CSpecialParticleStuff::UpdateBoatFoamAnimation(&pObject->GetMatrix());
	return 0;
}

static int8
SetMusicDoesFade(CRunningScript *script, int32)
{
	script->CollectParameters(&script->m_nIp, 1);
	TheCamera.m_bIgnoreFadingStuffForMusic = (ScriptParams[0] == 0);
	return 0;
}

static int8
SetIntroIsPlaying(CRunningScript *script, int32)
{
	script->CollectParameters(&script->m_nIp, 1);
	StartOrEndIntro();
	return 0;
}

static int8
SetPlayerHooker(CRunningScript *script, int32)
{
	return script->SetPlayerHooker();
}

static int8
PlayEndOfGameTune(CRunningScript *script, int32)
{
	DMAudio.PlayPreloadedCutSceneMusic();
	return 0;
}

static int8
StopEndOfGameTune(CRunningScript *script, int32)
{
	DMAudio.StopCutSceneMusic();
	DMAudio.ChangeMusicMode(MUSICMODE_GAME);
	return 0;
}

static int8
GetCarModel(CRunningScript *script, int32)
{
	script->CollectParameters(&script->m_nIp, 1);
	CVehicle* pVehicle = CPools::GetVehiclePool()->GetAt(ScriptParams[0]);
	script_assert(pVehicle);
	ScriptParams[0] = pVehicle->GetModelIndex();
	script->StoreParameters(&script->m_nIp, 1);
	return 0;
}

static int8
IsPlayerSittingInCar(CRunningScript *script, int32)
{
	return script->IsPlayerSittingInCar();
}

static int8
IsPlayerSittingInAnyCar(CRunningScript *script, int32)
{
	script->CollectParameters(&script->m_nIp, 1);
	CPlayerPed* pPed = CWorld::Players[ScriptParams[0]].m_pPed;
	script_assert(pPed);
	script->UpdateCompareFlag(pPed->GetPedState() == PED_DRIVING);
	return 0;
}

static int8
SetScriptFireAudio(CRunningScript *script, int32)
{
	script->CollectParameters(&script->m_nIp, 2);
	gFireManager.SetScriptFireAudio(ScriptParams[0], !!ScriptParams[1]);
	return 0;
}

static int8
AreAnyCarCheatsActivated(CRunningScript *script, int32)
{
	script->UpdateCompareFlag(CVehicle::bAllDodosCheat || CVehicle::bCheat3);
	return 0;
}

static int8
SetCharSuffersCriticalHits(CRunningScript *script, int32)
{
	script->CollectParameters(&script->m_nIp, 2);
	CPed* pPed = CPools::GetPedPool()->GetAt(ScriptParams[0]);
	script_assert(pPed);
	pPed->bNoCriticalHits = (ScriptParams[0] == 0);
	return 0;
}

static int8
IsPlayerLiftingAPhone(CRunningScript *script, int32)
{
	script->CollectParameters(&script->m_nIp, 1);
	CPlayerPed* pPed = CWorld::Players[ScriptParams[0]].m_pPed;
	script_assert(pPed);
	script->UpdateCompareFlag(pPed->GetPedState() == PED_MAKE_CALL);
	return 0;
}

static int8
IsCharSittingInCar(CRunningScript *script, int32)
{
	return script->IsCharSittingInCar();
}

static int8
IsCharSittingInAnyCar(CRunningScript *script, int32)
{
	script->CollectParameters(&script->m_nIp, 1);
	CPed* pPed = CPools::GetPedPool()->GetAt(ScriptParams[0]);
	script_assert(pPed);
	script->UpdateCompareFlag(pPed->GetPedState() == PED_DRIVING);
	return 0;
}

static int8
IsPlayerOnFoot(CRunningScript *script, int32)
{
	return script->IsPlayerOnFoot();
}

static int8
IsCharOnFoot(CRunningScript *script, int32)
{
	return script->IsCharOnFoot();
}

#if GTA_VERSION > GTA3_PS2_160

static bool
IsPedLeavingOrInGroup(CPed *pPed)
{
	return pPed->bRemoveFromWorld || pPed->bFadeOut || pPed->bIsLeader || pPed->m_leader;
}

static bool
IsPedAtOtherHeight(CPed *pPed, const CVector &pos)
{
	return pos.z - PED_FIND_Z_OFFSET > pPed->GetPosition().z ||
		pos.z + PED_FIND_Z_OFFSET < pPed->GetPosition().z;
}

static int
FindZoneAndSkipLabel(CRunningScript *script, char *label)
{
	int zone = CTheZones::FindZoneByLabelAndReturnIndex(label);
	if (zone != -1)
		script->m_nIp += KEY_LENGTH_IN_SCRIPT;
	return zone;
}

static void
PutOnGroundIfNoHeight(CVector &pos)
{
	if (pos.z <= MAP_Z_LOW_LIMIT)
		pos.z = CWorld::FindGroundZForCoord(pos.x, pos.y);
}

static CEntity*
FindClosestEntity(CEntity **apEntities, int16 total, const CVector &pos, float range)
{
	CEntity* pClosestEntity = nil;
	float min_dist = 2.0f * range;
	for (int i = 0; i < total; i++) {
		float dist = (apEntities[i]->GetPosition() - pos).Magnitude();
		if (dist < min_dist) {
			min_dist = dist;
			pClosestEntity = apEntities[i];
		}
	}
	return pClosestEntity;
}
#endif

static int8
LoadCollisionWithScreen(CRunningScript *script, int32)
{
	script->CollectParameters(&script->m_nIp, 1);
	CTimer::Stop();
	CGame::currLevel = (eLevelName)ScriptParams[0];
	if (CGame::currLevel != CCollision::ms_collisionInMemory) {
		ISLAND_LOADING_IS(LOW)
		{
			DMAudio.SetEffectsFadeVol(0);
			CPad::StopPadsShaking();
			CCollision::LoadCollisionScreen(CGame::currLevel);
			DMAudio.Service();
		}
		CPopulation::DealWithZoneChange(CCollision::ms_collisionInMemory, CGame::currLevel, false);

		ISLAND_LOADING_IS(LOW)
		{
			CStreaming::RemoveUnusedBigBuildings(CGame::currLevel);
			CStreaming::RemoveUnusedBuildings(CGame::currLevel);
		}
		CCollision::SortOutCollisionAfterLoad();

		ISLAND_LOADING_ISNT(HIGH)
			CStreaming::RequestIslands(CGame::currLevel);

		ISLAND_LOADING_IS(LOW)
			CStreaming::RequestBigBuildings(CGame::currLevel);

		ISLAND_LOADING_ISNT(HIGH)
			CStreaming::LoadAllRequestedModels(true);

		ISLAND_LOADING_IS(LOW)
			DMAudio.SetEffectsFadeVol(127);
	}
	CTimer::Update();
	return 0;
}

static int8
LoadSplashScreen(CRunningScript *script, int32)
{
	char tmp[48];
	CTheScripts::ReadTextLabelFromScript(&script->m_nIp, tmp);
	for (int i = 0; i < KEY_LENGTH_IN_SCRIPT; i++)
		tmp[i] = tolower(tmp[i]);
	script->m_nIp += 8;
	LoadSplash(tmp);
	return 0;
}

static int8
SetCarIgnoreLevelTransitions(CRunningScript *script, int32)
{
	script->CollectParameters(&script->m_nIp, 2);
	CVehicle* pVehicle = CPools::GetVehiclePool()->GetAt(ScriptParams[0]);
	script_assert(pVehicle);
	if (ScriptParams[1])
		pVehicle->m_nZoneLevel = LEVEL_IGNORE;
	else
		pVehicle->m_nZoneLevel = CTheZones::GetLevelFromPosition(&pVehicle->GetPosition());
	return 0;
}

static int8
MakeCraigsCarABitStronger(CRunningScript *script, int32)
{
	script->CollectParameters(&script->m_nIp, 2);
	CVehicle* pVehicle = CPools::GetVehiclePool()->GetAt(ScriptParams[0]);
	script_assert(pVehicle);
	script_assert(pVehicle->m_vehType == VEHICLE_TYPE_CAR);
	CAutomobile* pCar = (CAutomobile*)pVehicle;
	pCar->bMoreResistantToDamage = ScriptParams[1];
	return 0;
}

static int8
SetJamesCarOnPathToPlayer(CRunningScript *script, int32)
{
	script->CollectParameters(&script->m_nIp, 1);
	CVehicle* pVehicle = CPools::GetVehiclePool()->GetAt(ScriptParams[0]);
	script_assert(pVehicle);
	CCarCtrl::JoinCarWithRoadSystemGotoCoors(pVehicle, FindPlayerCoors(), false);
	return 0;
}

static int8
LoadEndOfGameTune(CRunningScript *script, int32)
{
	DMAudio.ChangeMusicMode(MUSICMODE_CUTSCENE);
	printf("Start preload end of game audio\n");
	DMAudio.PreloadCutSceneMusic(STREAMED_SOUND_GAME_COMPLETED);
	printf("End preload end of game audio\n");
	return 0;
}

static int8
EnablePlayerControlCamera(CRunningScript *script, int32)
{
	CPad::GetPad(0)->SetEnablePlayerControls(PLAYERCONTROL_CAMERA);
	return 0;
}

#if GTA_VERSION > GTA3_PS2_160
static int8
SetObjectRotation(CRunningScript *script, int32)
{
	script->CollectParameters(&script->m_nIp, 4);
	CObject* pObject = CPools::GetObjectPool()->GetAt(ScriptParams[0]);
	script_assert(pObject);
	CWorld::Remove(pObject);
	pObject->SetOrientation(
		DEGTORAD(*(float*)&ScriptParams[1]),
		DEGTORAD(*(float*)&ScriptParams[2]),
		DEGTORAD(*(float*)&ScriptParams[3]));
	pObject->GetMatrix().UpdateRW();
	pObject->UpdateRwFrame();
	CWorld::Add(pObject);
	return 0;
}

static int8
GetDebugCameraCoordinates(CRunningScript *script, int32)
{
	*(CVector*)&ScriptParams[0] = TheCamera.Cams[2].Source;
	script->StoreParameters(&script->m_nIp, 3);
	return 0;
}

static int8
GetDebugCameraFrontVector(CRunningScript *script, int32)
{
	*(CVector*)&ScriptParams[0] = TheCamera.Cams[2].Front;
	script->StoreParameters(&script->m_nIp, 3);
	return 0;
}

static int8
IsPlayerTargettingAnyChar(CRunningScript *script, int32)
{
	script->CollectParameters(&script->m_nIp, 1);
	CPlayerPed* pPed = CWorld::Players[ScriptParams[0]].m_pPed;
	script_assert(pPed);
	CEntity* pTarget = pPed->m_pPointGunAt;
	script->UpdateCompareFlag(pTarget && pTarget->IsPed());
	return 0;
}

static int8
IsPlayerTargettingChar(CRunningScript *script, int32)
{
	script->CollectParameters(&script->m_nIp, 2);
	CPlayerPed* pPed = CWorld::Players[ScriptParams[0]].m_pPed;
	script_assert(pPed);
	CPed* pTestedPed = CPools::GetPedPool()->GetAt(ScriptParams[1]);
	script_assert(pTestedPed);
	CEntity* pTarget = pPed->m_pPointGunAt;
	script->UpdateCompareFlag(pTarget && pTarget->IsPed() && pTarget == pTestedPed);
	return 0;
}

static int8
IsPlayerTargettingObject(CRunningScript *script, int32)
{
	script->CollectParameters(&script->m_nIp, 2);
	CPlayerPed* pPed = CWorld::Players[ScriptParams[0]].m_pPed;
	script_assert(pPed);
	CObject* pTestedObject = CPools::GetObjectPool()->GetAt(ScriptParams[1]);
	script_assert(pTestedObject);
	CEntity* pTarget = pPed->m_pPointGunAt;
	script->UpdateCompareFlag(pTarget && pTarget->IsObject() && pTarget == pTestedObject);
	return 0;
}

static int8
TerminateAllScriptsWithThisName(CRunningScript *script, int32)
{
	char tmp[48];
	CTheScripts::ReadTextLabelFromScript(&script->m_nIp, tmp);
	for (int i = 0; i < KEY_LENGTH_IN_SCRIPT; i++)
		tmp[i] = tolower(tmp[i]);
	script->m_nIp += 8;
	CRunningScript* pScript = CTheScripts::pActiveScripts;
	while (pScript) {
		CRunningScript* pNext = pScript->next;
		if (strcmp(pScript->m_abScriptName, tmp) == 0) {
			pScript->RemoveScriptFromList(&CTheScripts::pActiveScripts);
			pScript->AddScriptToList(&CTheScripts::pIdleScripts);
		}
		pScript = pNext;
	}
	return 0;
}

static int8
DisplayTextWithNumber(CRunningScript *script, int32)
{
	script->CollectParameters(&script->m_nIp, 2);
	wchar* text = CTheScripts::GetTextByKeyFromScript(&script->m_nIp);
	CTheScripts::IntroTextLines[CTheScripts::NumberOfIntroTextLinesThisFrame].m_fAtX = *(float*)&ScriptParams[0];
	CTheScripts::IntroTextLines[CTheScripts::NumberOfIntroTextLinesThisFrame].m_fAtY = *(float*)&ScriptParams[1];
	script->CollectParameters(&script->m_nIp, 1);
	CMessages::InsertNumberInString(text, ScriptParams[0], -1, -1, -1, -1, -1,
		CTheScripts::IntroTextLines[CTheScripts::NumberOfIntroTextLinesThisFrame++].m_Text);
	return 0;
}

static int8
DisplayTextWith2Numbers(CRunningScript *script, int32)
{
	script->CollectParameters(&script->m_nIp, 2);
	wchar* text = CTheScripts::GetTextByKeyFromScript(&script->m_nIp);
	CTheScripts::IntroTextLines[CTheScripts::NumberOfIntroTextLinesThisFrame].m_fAtX = *(float*)&ScriptParams[0];
	CTheScripts::IntroTextLines[CTheScripts::NumberOfIntroTextLinesThisFrame].m_fAtY = *(float*)&ScriptParams[1];
	script->CollectParameters(&script->m_nIp, 2);
	CMessages::InsertNumberInString(text, ScriptParams[0], ScriptParams[1], -1, -1, -1, -1,
		CTheScripts::IntroTextLines[CTheScripts::NumberOfIntroTextLinesThisFrame++].m_Text);
	return 0;
}

static int8
FailCurrentMission(CRunningScript *script, int32)
{
	CTheScripts::FailCurrentMission = 2;
	return 0;
}

static int8
GetClosestObjectOfType(CRunningScript *script, int32)
{
	script->CollectParameters(&script->m_nIp, 5);
	CVector pos = *(CVector*)&ScriptParams[0];
	PutOnGroundIfNoHeight(pos);
	float range = *(float*)&ScriptParams[3];
	int mi = ScriptParams[4] < 0 ? CTheScripts::UsedObjectArray[-ScriptParams[4]].index : ScriptParams[4];
	int16 total;
	CEntity* apEntities[16];
	CWorld::FindObjectsOfTypeInRange(mi, pos, range, true, &total, 16, apEntities, false, false, false, true, true);
	CEntity* pClosestEntity = FindClosestEntity(apEntities, total, pos, range);
	if (pClosestEntity && pClosestEntity->IsDummy()) {
		CPopulation::ConvertToRealObject((CDummyObject*)pClosestEntity);
		CWorld::FindObjectsOfTypeInRange(mi, pos, range, true, &total, 16, apEntities, false, false, false, true, true);
		pClosestEntity = FindClosestEntity(apEntities, total, pos, range);
		if (pClosestEntity->IsDummy())
			pClosestEntity = nil;
	}
	if (pClosestEntity) {
		script_assert(pClosestEntity->IsObject());
		CObject* pObject = (CObject*)pClosestEntity;
		pObject->ObjectCreatedBy = MISSION_OBJECT;
		ScriptParams[0] = CPools::GetObjectPool()->GetIndex(pObject);
	} else {
		ScriptParams[0] = -1;
	}
	script->StoreParameters(&script->m_nIp, 1);
	return 0;
}

static int8
PlaceObjectRelativeToObject(CRunningScript *script, int32)
{
	script->CollectParameters(&script->m_nIp, 5);
	CObject* pObject = CPools::GetObjectPool()->GetAt(ScriptParams[0]);
	script_assert(pObject);
	CObject* pTarget = CPools::GetObjectPool()->GetAt(ScriptParams[1]);
	script_assert(pTarget);
	CVector offset = *(CVector*)&ScriptParams[2];
	CPhysical::PlacePhysicalRelativeToOtherPhysical(pTarget, pObject, offset);
	return 0;
}

static int8
SetAllOccupantsOfCarLeaveCar(CRunningScript *script, int32)
{
	script->CollectParameters(&script->m_nIp, 1);
	CVehicle* pVehicle = CPools::GetVehiclePool()->GetAt(ScriptParams[0]);
	script_assert(pVehicle);
	if (pVehicle->pDriver) {
		pVehicle->pDriver->bScriptObjectiveCompleted = false;
		pVehicle->pDriver->SetObjective(OBJECTIVE_LEAVE_CAR, pVehicle);
	}
	for (int i = 0; i < ARRAY_SIZE(pVehicle->pPassengers); i++)
	{
		if (pVehicle->pPassengers[i]) {
			pVehicle->pPassengers[i]->bScriptObjectiveCompleted = false;
			pVehicle->pPassengers[i]->SetObjective(OBJECTIVE_LEAVE_CAR, pVehicle);
		}
	}
	return 0;
}

static int8
SetInterpolationParameters(CRunningScript *script, int32)
{
	script->CollectParameters(&script->m_nIp, 2);
	TheCamera.SetParametersForScriptInterpolation(*(float*)&ScriptParams[0], 50.0f - *(float*)&ScriptParams[0], ScriptParams[1]);
	return 0;
}

static int8
GetClosestCarNodeWithHeadingTowardsPoint(CRunningScript *script, int32)
{
	script->CollectParameters(&script->m_nIp, 5);
	CVector pos = *(CVector*)&ScriptParams[0];
	PutOnGroundIfNoHeight(pos);
	float destX = *(float*)&ScriptParams[3];
	float destY = *(float*)&ScriptParams[4];
	int32 nid = ThePaths.FindNodeClosestToCoors(pos, 0, 999999.9f, true, true);
	CPathNode* pNode = &ThePaths.m_pathNodes[nid];
	*(CVector*)&ScriptParams[0] = pNode->GetPosition();
	*(float*)&ScriptParams[3] = ThePaths.FindNodeOrientationForCarPlacementFacingDestination(nid, destX, destY, true);
	script->StoreParameters(&script->m_nIp, 4);
	return 0;
}

static int8
GetClosestCarNodeWithHeadingAwayPoint(CRunningScript *script, int32)
{
	script->CollectParameters(&script->m_nIp, 5);
	CVector pos = *(CVector*)&ScriptParams[0];
	PutOnGroundIfNoHeight(pos);
	float destX = *(float*)&ScriptParams[3];
	float destY = *(float*)&ScriptParams[4];
	int32 nid = ThePaths.FindNodeClosestToCoors(pos, 0, 999999.9f, true, true);
	CPathNode* pNode = &ThePaths.m_pathNodes[nid];
	*(CVector*)&ScriptParams[0] = pNode->GetPosition();
	*(float*)&ScriptParams[3] = ThePaths.FindNodeOrientationForCarPlacementFacingDestination(nid, destX, destY, false);
	script->StoreParameters(&script->m_nIp, 4);
	return 0;
}

static int8
GetDebugCameraPointAt(CRunningScript *script, int32)
{
	*(CVector*)&ScriptParams[0] = TheCamera.Cams[2].Source + TheCamera.Cams[2].Front;
	script->StoreParameters(&script->m_nIp, 3);
	return 0;
}

static int8
AttachCharToCar(CRunningScript *script, int32)
{
	// empty implementation
	return 0;
}

static int8
DetachCharFromCar(CRunningScript *script, int32)
{
	// empty implementation
	return 0;
}

// for some reason changed in SA
static int8
SetCarChangeLane(CRunningScript *script, int32)
{
	script->CollectParameters(&script->m_nIp, 2);
	CVehicle* pVehicle = CPools::GetVehiclePool()->GetAt(ScriptParams[0]);
	script_assert(pVehicle);
	pVehicle->AutoPilot.m_bStayInFastLane = !ScriptParams[1];
	return 0;
}

static int8
ClearCharLastWeaponDamage(CRunningScript *script, int32)
{
	script->CollectParameters(&script->m_nIp, 1);
	CPed* pPed = CPools::GetPedPool()->GetAt(ScriptParams[0]);
	script_assert(pPed);
	pPed->m_lastWepDam = -1;
	return 0;
}

static int8
ClearCarLastWeaponDamage(CRunningScript *script, int32)
{
	script->CollectParameters(&script->m_nIp, 1);
	CVehicle* pVehicle = CPools::GetVehiclePool()->GetAt(ScriptParams[0]);
	pVehicle->m_nLastWeaponDamage = -1;
	return 0;
}

static int8
GetRandomCopInArea(CRunningScript *script, int32)
{
	script->CollectParameters(&script->m_nIp, 4);
	int ped_handle = -1;
	CVector pos = FindPlayerCoors();
	float x1 = *(float*)&ScriptParams[0];
	float y1 = *(float*)&ScriptParams[1];
	float x2 = *(float*)&ScriptParams[2];
	float y2 = *(float*)&ScriptParams[3];
	int i = CPools::GetPedPool()->GetSize();
	while (--i && ped_handle == -1) {
		CPed* pPed = CPools::GetPedPool()->GetSlot(i);
		if (!pPed)
			continue;
		if (CTheScripts::LastRandomPedId == CPools::GetPedPool()->GetIndex(pPed))
			continue;
		if (pPed->m_nPedType != PEDTYPE_COP)
			continue;
		if (pPed->CharCreatedBy != RANDOM_CHAR)
			continue;
		if (!pPed->IsPedInControl() && pPed->GetPedState() != PED_DRIVING)
			continue;
		if (IsPedLeavingOrInGroup(pPed))
			continue;
		if (!pPed->IsWithinArea(x1, y1, x2, y2))
			continue;
		if (IsPedAtOtherHeight(pPed, pos))
			continue;
		ped_handle = CPools::GetPedPool()->GetIndex(pPed);
		CTheScripts::LastRandomPedId = ped_handle;
		pPed->CharCreatedBy = MISSION_CHAR;
		pPed->bRespondsToThreats = false;
		++CPopulation::ms_nTotalMissionPeds;
		CleanUpAfterMission(script, ped_handle, CLEANUP_CHAR);
	}
	ScriptParams[0] = ped_handle;
	script->StoreParameters(&script->m_nIp, 1);
	return 0;
}

static int8
GetRandomCopInZone(CRunningScript *script, int32)
{
	char zone[KEY_LENGTH_IN_SCRIPT];
	strncpy(zone, (const char*)&CTheScripts::ScriptSpace[script->m_nIp], KEY_LENGTH_IN_SCRIPT);
	int nZone = FindZoneAndSkipLabel(script, zone);
	CZone* pZone = CTheZones::GetZone(nZone);
	int ped_handle = -1;
	CVector pos = FindPlayerCoors();
	int i = CPools::GetPedPool()->GetSize();
	while (--i && ped_handle == -1) {
		CPed* pPed = CPools::GetPedPool()->GetSlot(i);
		if (!pPed)
			continue;
		if (CTheScripts::LastRandomPedId == CPools::GetPedPool()->GetIndex(pPed))
			continue;
		if (pPed->m_nPedType != PEDTYPE_COP)
			continue;
		if (pPed->CharCreatedBy != RANDOM_CHAR)
			continue;
		if (!pPed->IsPedInControl() && pPed->GetPedState() != PED_DRIVING)
			continue;
		if (IsPedLeavingOrInGroup(pPed))
			continue;
		if (!CTheZones::PointLiesWithinZone(&pPed->GetPosition(), pZone))
			continue;
		if (IsPedAtOtherHeight(pPed, pos))
			continue;
		ped_handle = CPools::GetPedPool()->GetIndex(pPed);
		CTheScripts::LastRandomPedId = ped_handle;
		pPed->CharCreatedBy = MISSION_CHAR;
		pPed->bRespondsToThreats = false;
		++CPopulation::ms_nTotalMissionPeds;
		CleanUpAfterMission(script, ped_handle, CLEANUP_CHAR);
	}
	ScriptParams[0] = ped_handle;
	script->StoreParameters(&script->m_nIp, 1);
	return 0;
}

static int8
SetCharObjFleeCar(CRunningScript *script, int32)
{
	script->CollectParameters(&script->m_nIp, 2);
	CPed* pPed = CPools::GetPedPool()->GetAt(ScriptParams[0]);
	script_assert(pPed);
	CVehicle* pVehicle = CPools::GetVehiclePool()->GetAt(ScriptParams[1]);
	script_assert(pVehicle);
	pPed->bScriptObjectiveCompleted = false;
	pPed->SetObjective(OBJECTIVE_FLEE_CAR, pVehicle);
	return 0;
}

static int8
GetDriverOfCar(CRunningScript *script, int32)
{
	script->CollectParameters(&script->m_nIp, 1);
	CVehicle* pVehicle = CPools::GetVehiclePool()->GetAt(ScriptParams[0]);
	script_assert(pVehicle);
	CPed* pDriver = pVehicle->pDriver;
	if (pDriver)
		ScriptParams[0] = CPools::GetPedPool()->GetIndex(pDriver);
	else
		ScriptParams[0] = -1;
	script->StoreParameters(&script->m_nIp, 1);
	return 0;
}

static int8
GetNumberOfFollowers(CRunningScript *script, int32)
{
	script->CollectParameters(&script->m_nIp, 1);
	CPed* pLeader = CPools::GetPedPool()->GetAt(ScriptParams[0]);
	script_assert(pLeader);
	int total = 0;
	int i = CPools::GetPedPool()->GetSize();
	while (--i) {
		CPed* pPed = CPools::GetPedPool()->GetSlot(i);
		if (!pPed)
			continue;
		if (pPed->m_leader == pLeader)
			total++;
	}
	ScriptParams[0] = total;
	script->StoreParameters(&script->m_nIp, 1);
	return 0;
}

static int8
GiveRemoteControlledModelToPlayer(CRunningScript *script, int32)
{
	script->CollectParameters(&script->m_nIp, 6);
	CVector pos = *(CVector*)&ScriptParams[1];
	PutOnGroundIfNoHeight(pos);
	CRemote::GivePlayerRemoteControlledCar(pos.x, pos.y, pos.z, DEGTORAD(*(float*)&ScriptParams[4]), ScriptParams[5]);
	return 0;
}

static int8
GetCurrentPlayerWeapon(CRunningScript *script, int32)
{
	script->CollectParameters(&script->m_nIp, 1);
	CPed* pPed = CWorld::Players[ScriptParams[0]].m_pPed;
	script_assert(pPed);
	ScriptParams[0] = pPed->m_weapons[pPed->m_currentWeapon].m_eWeaponType;
	script->StoreParameters(&script->m_nIp, 1);
	return 0;
}

static int8
GetCurrentCharWeapon(CRunningScript *script, int32)
{
	script->CollectParameters(&script->m_nIp, 1);
	CPed* pPed = CPools::GetPedPool()->GetAt(ScriptParams[0]);
	script_assert(pPed);
	ScriptParams[0] = pPed->m_weapons[pPed->m_currentWeapon].m_eWeaponType;
	script->StoreParameters(&script->m_nIp, 1);
	return 0;
}

static int8
LocateCharAnyMeansObject2d(CRunningScript *script, int32 command)
{
	script->LocateCharObjectCommand(command, &script->m_nIp);
	return 0;
}

// this will be changed in final VC version to a more general SET_TEMP_ACTION
static int8
SetCarHandbrakeTurnLeft(CRunningScript *script, int32)
{
	script->CollectParameters(&script->m_nIp, 2);
	CVehicle* pVehicle = CPools::GetVehiclePool()->GetAt(ScriptParams[0]);
	script_assert(pVehicle);
	pVehicle->AutoPilot.m_nTempAction = TEMPACT_HANDBRAKETURNLEFT;
	pVehicle->AutoPilot.m_nTimeTempAction = CTimer::GetTimeInMilliseconds() + ScriptParams[1];
	return 0;
}

static int8
SetCarHandbrakeTurnRight(CRunningScript *script, int32)
{
	script->CollectParameters(&script->m_nIp, 2);
	CVehicle* pVehicle = CPools::GetVehiclePool()->GetAt(ScriptParams[0]);
	script_assert(pVehicle);
	pVehicle->AutoPilot.m_nTempAction = TEMPACT_HANDBRAKETURNRIGHT;
	pVehicle->AutoPilot.m_nTimeTempAction = CTimer::GetTimeInMilliseconds() + ScriptParams[1];
	return 0;
}

static int8
SetCarHandbrakeStop(CRunningScript *script, int32)
{
	script->CollectParameters(&script->m_nIp, 2);
	CVehicle* pVehicle = CPools::GetVehiclePool()->GetAt(ScriptParams[0]);
	script_assert(pVehicle);
	pVehicle->AutoPilot.m_nTempAction = TEMPACT_HANDBRAKESTRAIGHT;
	pVehicle->AutoPilot.m_nTimeTempAction = CTimer::GetTimeInMilliseconds() + ScriptParams[1];
	return 0;
}

static int8
IsCharOnAnyBike(CRunningScript *script, int32)
{
	script->CollectParameters(&script->m_nIp, 1);
	CPed* pPed = CPools::GetPedPool()->GetAt(ScriptParams[0]);
	script_assert(pPed);
	script->UpdateCompareFlag(pPed->bInVehicle&& pPed->m_pMyVehicle->m_vehType == VEHICLE_TYPE_BIKE);
	return 0;
}

static int8
LocateSniperBullet2d(CRunningScript *script, int32 command)
{
	script->LocateSniperBulletCommand(command, &script->m_nIp);
	return 0;
}

static int8
GetNumberOfSeatsInModel(CRunningScript *script, int32)
{
	script->CollectParameters(&script->m_nIp, 1);
	ScriptParams[0] = CVehicleModelInfo::GetMaximumNumberOfPassengersFromNumberOfDoors(ScriptParams[0]) + 1;
	script->StoreParameters(&script->m_nIp, 1);
	return 0;
}

static int8
IsPlayerOnAnyBike(CRunningScript *script, int32)
{
	script->CollectParameters(&script->m_nIp, 1);
	CPed* pPed = CWorld::Players[ScriptParams[0]].m_pPed;
	script_assert(pPed);
	script->UpdateCompareFlag(pPed->bInVehicle && pPed->m_pMyVehicle->m_vehType == VEHICLE_TYPE_BIKE);
	return 0;
}

static int8
IsCharLyingDown(CRunningScript *script, int32)
{
	script->CollectParameters(&script->m_nIp, 1);
	CPed* pPed = CPools::GetPedPool()->GetAt(ScriptParams[0]);
	script_assert(pPed);
	script->UpdateCompareFlag(pPed->bFallenDown);
	return 0;
}

static int8
CanCharSeeDeadChar(CRunningScript *script, int32)
{
	script->CollectParameters(&script->m_nIp, 2);
	CPed* pPed = CPools::GetPedPool()->GetAt(ScriptParams[0]);
	script_assert(pPed);
	int pedtype = ScriptParams[1];
	bool can = false;
	for (int i = 0; i < pPed->m_numNearPeds; i++) {
		CPed* pTestPed = pPed->m_nearPeds[i];
		if (pTestPed->m_fHealth <= 0.0f && pTestPed->m_nPedType == pedtype && pPed->OurPedCanSeeThisOne(pTestPed))
			can = true;
	}
	script->UpdateCompareFlag(can);
	return 0;
}

static int8
SetEnterCarRangeMultiplier(CRunningScript *script, int32)
{
	script->CollectParameters(&script->m_nIp, 1);
#ifdef FIX_BUGS
	CPed::nEnterCarRangeMultiplier = *(float*)&ScriptParams[0];
#else
	CPed::nEnterCarRangeMultiplier = (float)ScriptParams[0];
#endif
	return 0;
}

#if GTA_VERSION < GTA3_PC_11
static int8
SetThreatReactionRangeMultiplier(CRunningScript *script, int32)
{
	script->CollectParameters(&script->m_nIp, 1);
#ifdef FIX_BUGS
	CPed::nThreatReactionRangeMultiplier = *(float*)&ScriptParams[0];
#else
	CPed::nThreatReactionRangeMultiplier = (float)ScriptParams[0];
#endif
	return 0;
}

#endif

#endif

struct CommandHandler
{
	int32 command;
	int8 (*run)(CRunningScript *script, int32 command);
};

static const CommandHandler Handlers[] = {
	//case COMMAND_FLASH_RADAR_BLIP:
	{ COMMAND_IS_CHAR_IN_CONTROL, IsCharInControl },
	{ COMMAND_SET_GENERATE_CARS_AROUND_CAMERA, SetGenerateCarsAroundCamera },
	{ COMMAND_CLEAR_SMALL_PRINTS, ClearSmallPrints },
	{ COMMAND_HAS_MILITARY_CRANE_COLLECTED_ALL_CARS, HasMilitaryCraneCollectedAllCars },
	{ COMMAND_SET_UPSIDEDOWN_CAR_NOT_DAMAGED, SetUpsidedownCarNotDamaged },
	{ COMMAND_CAN_PLAYER_START_MISSION, CanPlayerStartMission },
	{ COMMAND_MAKE_PLAYER_SAFE_FOR_CUTSCENE, MakePlayerSafeForCutscene },
	{ COMMAND_USE_TEXT_COMMANDS, UseTextCommands },
	{ COMMAND_SET_THREAT_FOR_PED_TYPE, SetThreatForPedType },
	{ COMMAND_CLEAR_THREAT_FOR_PED_TYPE, ClearThreatForPedType },
	{ COMMAND_GET_CAR_COLOURS, GetCarColours },
	{ COMMAND_SET_ALL_CARS_CAN_BE_DAMAGED, SetAllCarsCanBeDamaged },
	{ COMMAND_SET_CAR_CAN_BE_DAMAGED, SetCarCanBeDamaged },
	//case COMMAND_MAKE_PLAYER_UNSAFE:
	{ COMMAND_LOAD_COLLISION, LoadCollision },
	{ COMMAND_GET_BODY_CAST_HEALTH, GetBodyCastHealth },
	{ COMMAND_SET_CHARS_CHATTING, SetCharsChatting },
	//case COMMAND_MAKE_PLAYER_SAFE:
	{ COMMAND_SET_CAR_STAYS_IN_CURRENT_LEVEL, SetCarStaysInCurrentLevel },
	{ COMMAND_SET_CHAR_STAYS_IN_CURRENT_LEVEL, SetCharStaysInCurrentLevel },
	{ COMMAND_REGISTER_4X4_ONE_TIME, Register4x4OneTime },
	{ COMMAND_REGISTER_4X4_TWO_TIME, Register4x4TwoTime },
	{ COMMAND_REGISTER_4X4_THREE_TIME, Register4x4ThreeTime },
	{ COMMAND_REGISTER_4X4_MAYHEM_TIME, Register4x4MayhemTime },
	{ COMMAND_REGISTER_LIFE_SAVED, RegisterLifeSaved },
	{ COMMAND_REGISTER_CRIMINAL_CAUGHT, RegisterCriminalCaught },
	{ COMMAND_REGISTER_AMBULANCE_LEVEL, RegisterAmbulanceLevel },
	{ COMMAND_REGISTER_FIRE_EXTINGUISHED, RegisterFireExtinguished },
	{ COMMAND_TURN_PHONE_ON, TurnPhoneOn },
	{ COMMAND_REGISTER_LONGEST_DODO_FLIGHT, RegisterLongestDodoFlight },
	{ COMMAND_REGISTER_DEFUSE_BOMB_TIME, RegisterDefuseBombTime },
	{ COMMAND_SET_TOTAL_NUMBER_OF_KILL_FRENZIES, SetTotalNumberOfKillFrenzies },
	{ COMMAND_BLOW_UP_RC_BUGGY, BlowUpRcBuggy },
	{ COMMAND_REMOVE_CAR_FROM_CHASE, RemoveCarFromChase },
	{ COMMAND_IS_FRENCH_GAME, IsFrenchGame },
	{ COMMAND_IS_GERMAN_GAME, IsGermanGame },
	{ COMMAND_CLEAR_MISSION_AUDIO, ClearMissionAudio },
	{ COMMAND_SET_FADE_IN_AFTER_NEXT_ARREST, SetFadeInAfterNextArrest },
	{ COMMAND_SET_FADE_IN_AFTER_NEXT_DEATH, SetFadeInAfterNextDeath },
	{ COMMAND_SET_GANG_PED_MODEL_PREFERENCE, SetGangPedModelPreference },
	{ COMMAND_SET_CHAR_USE_PEDNODE_SEEK, SetCharUsePednodeSeek },
	{ COMMAND_SWITCH_VEHICLE_WEAPONS, SwitchVehicleWeapons },
	{ COMMAND_SET_GET_OUT_OF_JAIL_FREE, SetGetOutOfJailFree },
	{ COMMAND_SET_FREE_HEALTH_CARE, SetFreeHealthCare },
	{ COMMAND_IS_CAR_DOOR_CLOSED, IsCarDoorClosed },
	{ COMMAND_LOAD_AND_LAUNCH_MISSION, LoadAndLaunchMission },
	{ COMMAND_LOAD_AND_LAUNCH_MISSION_INTERNAL, LoadAndLaunchMissionInternal },
	{ COMMAND_SET_OBJECT_DRAW_LAST, SetObjectDrawLast },
	{ COMMAND_GET_AMMO_IN_PLAYER_WEAPON, GetAmmoInPlayerWeapon },
	{ COMMAND_GET_AMMO_IN_CHAR_WEAPON, GetAmmoInCharWeapon },
	{ COMMAND_REGISTER_KILL_FRENZY_PASSED, RegisterKillFrenzyPassed },
	{ COMMAND_SET_CHAR_SAY, SetCharSay },
	{ COMMAND_SET_NEAR_CLIP, SetNearClip },
	{ COMMAND_SET_RADIO_CHANNEL, SetRadioChannel },
	{ COMMAND_OVERRIDE_HOSPITAL_LEVEL, OverrideHospitalLevel },
	{ COMMAND_OVERRIDE_POLICE_STATION_LEVEL, OverridePoliceStationLevel },
	{ COMMAND_FORCE_RAIN, ForceRain },
	{ COMMAND_DOES_GARAGE_CONTAIN_CAR, DoesGarageContainCar },
	{ COMMAND_SET_CAR_TRACTION, SetCarTraction },
	{ COMMAND_ARE_MEASUREMENTS_IN_METRES, AreMeasurementsInMetres },
	{ COMMAND_CONVERT_METRES_TO_FEET, ConvertMetresToFeet },
	{ COMMAND_MARK_ROADS_BETWEEN_LEVELS, MarkRoadsBetweenLevelsCommand },
	{ COMMAND_MARK_PED_ROADS_BETWEEN_LEVELS, MarkPedRoadsBetweenLevelsCommand },
	{ COMMAND_SET_CAR_AVOID_LEVEL_TRANSITIONS, SetCarAvoidLevelTransitions },
	{ COMMAND_SET_CHAR_AVOID_LEVEL_TRANSITIONS, SetCharAvoidLevelTransitions },
	{ COMMAND_IS_THREAT_FOR_PED_TYPE, IsThreatForPedType },
	{ COMMAND_CLEAR_AREA_OF_CHARS, ClearAreaOfChars },
	{ COMMAND_SET_TOTAL_NUMBER_OF_MISSIONS, SetTotalNumberOfMissions },
	{ COMMAND_CONVERT_METRES_TO_FEET_INT, ConvertMetresToFeetInt },
	{ COMMAND_REGISTER_FASTEST_TIME, RegisterFastestTime },
	{ COMMAND_REGISTER_HIGHEST_SCORE, RegisterHighestScore },
	//case COMMAND_WARP_CHAR_INTO_CAR_AS_PASSENGER:
	{ COMMAND_IS_CAR_PASSENGER_SEAT_FREE, IsCarPassengerSeatFree },
	{ COMMAND_GET_CHAR_IN_CAR_PASSENGER_SEAT, GetCharInCarPassengerSeat },
	{ COMMAND_SET_CHAR_IS_CHRIS_CRIMINAL, SetCharIsChrisCriminal },
	{ COMMAND_START_CREDITS, StartCredits },
	{ COMMAND_STOP_CREDITS, StopCredits },
	{ COMMAND_ARE_CREDITS_FINISHED, AreCreditsFinished },
	{ COMMAND_CREATE_SINGLE_PARTICLE, CreateSingleParticle },
	{ COMMAND_SET_CHAR_IGNORE_LEVEL_TRANSITIONS, SetCharIgnoreLevelTransitions },
	{ COMMAND_GET_CHASE_CAR, GetChaseCar },
	{ COMMAND_START_BOAT_FOAM_ANIMATION, StartBoatFoamAnimation },
	{ COMMAND_UPDATE_BOAT_FOAM_ANIMATION, UpdateBoatFoamAnimation },
	{ COMMAND_SET_MUSIC_DOES_FADE, SetMusicDoesFade },
	{ COMMAND_SET_INTRO_IS_PLAYING, SetIntroIsPlaying },
	{ COMMAND_SET_PLAYER_HOOKER, SetPlayerHooker },
	{ COMMAND_PLAY_END_OF_GAME_TUNE, PlayEndOfGameTune },
	{ COMMAND_STOP_END_OF_GAME_TUNE, StopEndOfGameTune },
	{ COMMAND_GET_CAR_MODEL, GetCarModel },
	{ COMMAND_IS_PLAYER_SITTING_IN_CAR, IsPlayerSittingInCar },
	{ COMMAND_IS_PLAYER_SITTING_IN_ANY_CAR, IsPlayerSittingInAnyCar },
	{ COMMAND_SET_SCRIPT_FIRE_AUDIO, SetScriptFireAudio },
	{ COMMAND_ARE_ANY_CAR_CHEATS_ACTIVATED, AreAnyCarCheatsActivated },
	{ COMMAND_SET_CHAR_SUFFERS_CRITICAL_HITS, SetCharSuffersCriticalHits },
	{ COMMAND_IS_PLAYER_LIFTING_A_PHONE, IsPlayerLiftingAPhone },
	{ COMMAND_IS_CHAR_SITTING_IN_CAR, IsCharSittingInCar },
	{ COMMAND_IS_CHAR_SITTING_IN_ANY_CAR, IsCharSittingInAnyCar },
	{ COMMAND_IS_PLAYER_ON_FOOT, IsPlayerOnFoot },
	{ COMMAND_IS_CHAR_ON_FOOT, IsCharOnFoot },
#if GTA_VERSION > GTA3_PS2_160
};

static const CommandHandler Handlers2[] = {
#endif
	{ COMMAND_LOAD_COLLISION_WITH_SCREEN, LoadCollisionWithScreen },
	{ COMMAND_LOAD_SPLASH_SCREEN, LoadSplashScreen },
	{ COMMAND_SET_CAR_IGNORE_LEVEL_TRANSITIONS, SetCarIgnoreLevelTransitions },
	{ COMMAND_MAKE_CRAIGS_CAR_A_BIT_STRONGER, MakeCraigsCarABitStronger },
	{ COMMAND_SET_JAMES_CAR_ON_PATH_TO_PLAYER, SetJamesCarOnPathToPlayer },
	{ COMMAND_LOAD_END_OF_GAME_TUNE, LoadEndOfGameTune },
	{ COMMAND_ENABLE_PLAYER_CONTROL_CAMERA, EnablePlayerControlCamera },
#if GTA_VERSION > GTA3_PS2_160
	// These are "beta" VC commands (with bugs)
	{ COMMAND_SET_OBJECT_ROTATION, SetObjectRotation },
	{ COMMAND_GET_DEBUG_CAMERA_COORDINATES, GetDebugCameraCoordinates },
	{ COMMAND_GET_DEBUG_CAMERA_FRONT_VECTOR, GetDebugCameraFrontVector },
	{ COMMAND_IS_PLAYER_TARGETTING_ANY_CHAR, IsPlayerTargettingAnyChar },
	{ COMMAND_IS_PLAYER_TARGETTING_CHAR, IsPlayerTargettingChar },
	{ COMMAND_IS_PLAYER_TARGETTING_OBJECT, IsPlayerTargettingObject },
	{ COMMAND_TERMINATE_ALL_SCRIPTS_WITH_THIS_NAME, TerminateAllScriptsWithThisName },
	{ COMMAND_DISPLAY_TEXT_WITH_NUMBER, DisplayTextWithNumber },
	{ COMMAND_DISPLAY_TEXT_WITH_2_NUMBERS, DisplayTextWith2Numbers },
	{ COMMAND_FAIL_CURRENT_MISSION, FailCurrentMission },
	{ COMMAND_GET_CLOSEST_OBJECT_OF_TYPE, GetClosestObjectOfType },
	{ COMMAND_PLACE_OBJECT_RELATIVE_TO_OBJECT, PlaceObjectRelativeToObject },
	{ COMMAND_SET_ALL_OCCUPANTS_OF_CAR_LEAVE_CAR, SetAllOccupantsOfCarLeaveCar },
	{ COMMAND_SET_INTERPOLATION_PARAMETERS, SetInterpolationParameters },
	{ COMMAND_GET_CLOSEST_CAR_NODE_WITH_HEADING_TOWARDS_POINT, GetClosestCarNodeWithHeadingTowardsPoint },
	{ COMMAND_GET_CLOSEST_CAR_NODE_WITH_HEADING_AWAY_POINT, GetClosestCarNodeWithHeadingAwayPoint },
	{ COMMAND_GET_DEBUG_CAMERA_POINT_AT, GetDebugCameraPointAt },
	{ COMMAND_ATTACH_CHAR_TO_CAR, AttachCharToCar },
	{ COMMAND_DETACH_CHAR_FROM_CAR, DetachCharFromCar },
	{ COMMAND_SET_CAR_CHANGE_LANE, SetCarChangeLane },
	{ COMMAND_CLEAR_CHAR_LAST_WEAPON_DAMAGE, ClearCharLastWeaponDamage },
	{ COMMAND_CLEAR_CAR_LAST_WEAPON_DAMAGE, ClearCarLastWeaponDamage },
	{ COMMAND_GET_RANDOM_COP_IN_AREA, GetRandomCopInArea },
	{ COMMAND_GET_RANDOM_COP_IN_ZONE, GetRandomCopInZone },
	{ COMMAND_SET_CHAR_OBJ_FLEE_CAR, SetCharObjFleeCar },
	{ COMMAND_GET_DRIVER_OF_CAR, GetDriverOfCar },
	{ COMMAND_GET_NUMBER_OF_FOLLOWERS, GetNumberOfFollowers },
	{ COMMAND_GIVE_REMOTE_CONTROLLED_MODEL_TO_PLAYER, GiveRemoteControlledModelToPlayer },
	{ COMMAND_GET_CURRENT_PLAYER_WEAPON, GetCurrentPlayerWeapon },
	{ COMMAND_GET_CURRENT_CHAR_WEAPON, GetCurrentCharWeapon },
	{ COMMAND_LOCATE_CHAR_ANY_MEANS_OBJECT_2D, LocateCharAnyMeansObject2d },
	{ COMMAND_LOCATE_CHAR_ON_FOOT_OBJECT_2D, LocateCharAnyMeansObject2d },
	{ COMMAND_LOCATE_CHAR_IN_CAR_OBJECT_2D, LocateCharAnyMeansObject2d },
	{ COMMAND_LOCATE_CHAR_ANY_MEANS_OBJECT_3D, LocateCharAnyMeansObject2d },
	{ COMMAND_LOCATE_CHAR_ON_FOOT_OBJECT_3D, LocateCharAnyMeansObject2d },
	{ COMMAND_LOCATE_CHAR_IN_CAR_OBJECT_3D, LocateCharAnyMeansObject2d },
	{ COMMAND_SET_CAR_HANDBRAKE_TURN_LEFT, SetCarHandbrakeTurnLeft },
	{ COMMAND_SET_CAR_HANDBRAKE_TURN_RIGHT, SetCarHandbrakeTurnRight },
	{ COMMAND_SET_CAR_HANDBRAKE_STOP, SetCarHandbrakeStop },
	{ COMMAND_IS_CHAR_ON_ANY_BIKE, IsCharOnAnyBike },
	{ COMMAND_LOCATE_SNIPER_BULLET_2D, LocateSniperBullet2d },
	{ COMMAND_LOCATE_SNIPER_BULLET_3D, LocateSniperBullet2d },
	{ COMMAND_GET_NUMBER_OF_SEATS_IN_MODEL, GetNumberOfSeatsInModel },
	{ COMMAND_IS_PLAYER_ON_ANY_BIKE, IsPlayerOnAnyBike },
	{ COMMAND_IS_CHAR_LYING_DOWN, IsCharLyingDown },
	{ COMMAND_CAN_CHAR_SEE_DEAD_CHAR, CanCharSeeDeadChar },
	{ COMMAND_SET_ENTER_CAR_RANGE_MULTIPLIER, SetEnterCarRangeMultiplier },
#if GTA_VERSION < GTA3_PC_11
	{ COMMAND_SET_THREAT_REACTION_RANGE_MULTIPLIER, SetThreatReactionRangeMultiplier },
#endif
#endif
};

template<size_t N>
static int8
RunCommand(const CommandHandler (&handlers)[N], CRunningScript *script, int32 command)
{
	for (const CommandHandler &handler : handlers) {
		if (handler.command == command)
			return handler.run(script, command);
	}
	script_assert(0);
	return -1;
}

int8 CRunningScript::ProcessCommands1000To1099(int32 command)
{
	return RunCommand(Handlers, this, command);
}

#if GTA_VERSION > GTA3_PS2_160
int8 CRunningScript::ProcessCommands1100To1199(int32 command)
{
	return RunCommand(Handlers2, this, command);
}
#endif
