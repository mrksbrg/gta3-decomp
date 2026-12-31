#include "common.h"

#include "GameLogic.h"
#include "Clock.h"
#include "Stats.h"
#include "Pickups.h"
#include "Timer.h"
#include "Streaming.h"
#include "CutsceneMgr.h"
#include "World.h"
#include "PlayerPed.h"
#include "Wanted.h"
#include "Camera.h"
#include "Messages.h"
#include "CarCtrl.h"
#include "Restart.h"
#include "Pad.h"
#include "References.h"
#include "Fire.h"
#include "Script.h"
#include "Garages.h"
#include "screendroplets.h"

uint8 CGameLogic::ActivePlayers;

void
CGameLogic::InitAtStartOfGame()
{
	ActivePlayers = 1;
}

void
CGameLogic::PassTime(uint32 time)
{
	int32 minutes, hours, days;

	minutes = time + CClock::GetMinutes();
	hours = CClock::GetHours();

	for (; minutes >= 60; minutes -= 60)
		hours++;

	if (hours > 23) {
		days = CStats::DaysPassed;
		for (; hours >= 24; hours -= 24)
			days++;
		CStats::DaysPassed = days;
	}

	CClock::SetGameClock(hours, minutes);
	CPickups::PassTime(time * 1000);
}

void 
CGameLogic::SortOutStreamingAndMemory(const CVector &pos)
{
	CTimer::Stop();
	CStreaming::FlushRequestList();
	CStreaming::DeleteRwObjectsAfterDeath(pos);
	CStreaming::RemoveUnusedModelsInLoadedList();
	CGame::DrasticTidyUpMemory(true);
	CStreaming::LoadScene(pos);
	CTimer::Update();
}

static int
GetBustedFine(int wantedLevel)
{
	int takeMoney;

	switch (wantedLevel) {
	case 0:
	case 1:
		takeMoney = 100;
		break;
	case 2:
		takeMoney = 200;
		break;
	case 3:
		takeMoney = 400;
		break;
	case 4:
		takeMoney = 600;
		break;
	case 5:
		takeMoney = 900;
		break;
	case 6:
		takeMoney = 1500;
		break;
	}
	return takeMoney;
}

static void
RemovePlayerFromVehicle(CPlayerInfo &pPlayerInfo)
{
	if (!pPlayerInfo.m_pPed->bInVehicle)
		return;

	CVehicle *pVehicle = pPlayerInfo.m_pPed->m_pMyVehicle;
	if (pVehicle != nil) {
		if (pVehicle->pDriver == pPlayerInfo.m_pPed) {
			pVehicle->pDriver = nil;
			if (pVehicle->GetStatus() != STATUS_WRECKED)
				pVehicle->SetStatus(STATUS_ABANDONED);
		} else
			pVehicle->RemovePassenger(pPlayerInfo.m_pPed);
	}
}

static void
ClearSurroundings(CPlayerInfo &pPlayerInfo)
{
	CEventList::Initialise();
#ifdef SCREEN_DROPLETS
	ScreenDroplets::Initialise();
#endif
	CMessages::ClearMessages();
	CCarCtrl::ClearInterestingVehicleList();
	CWorld::ClearExcitingStuffFromArea(pPlayerInfo.GetPos(), 4000.0f, 1);
}

static void
ResetCameraAndControls(void)
{
	TheCamera.m_fCamShakeForce = 0.0f;
	TheCamera.SetMotionBlur(CMotionBlurColour(0, 0, 0, 0), MOTION_BLUR_NONE);
	CPad::GetPad(0)->StopShaking(0);
	CReferences::RemoveReferencesToPlayer();
	CCarCtrl::CountDownToCarsAtStart = 2;
	CPad::GetPad(CWorld::PlayerInFocus)->DisablePlayerControls = PLAYERCONTROL_ENABLED;
}

static bool
IsTimeToFadeOut(CPlayerInfo &pPlayerInfo)
{
#ifdef MISSION_REPLAY
	return (CTimer::GetTimeInMilliseconds() - pPlayerInfo.m_nWBTime > AddExtraDeathDelay() + 0x800) && (CTimer::GetPreviousTimeInMilliseconds() - pPlayerInfo.m_nWBTime <= AddExtraDeathDelay() + 0x800);
#else
	return (CTimer::GetTimeInMilliseconds() - pPlayerInfo.m_nWBTime > 0x800) && (CTimer::GetPreviousTimeInMilliseconds() - pPlayerInfo.m_nWBTime <= 0x800);
#endif
}

static bool
IsTimeToRestart(CPlayerInfo &pPlayerInfo)
{
#ifdef MISSION_REPLAY
	return CTimer::GetTimeInMilliseconds() - pPlayerInfo.m_nWBTime >= AddExtraDeathDelay() + 0x1000;
#else
	return CTimer::GetTimeInMilliseconds() - pPlayerInfo.m_nWBTime >= 0x1000;
#endif
}

static void
TakeMoneyAndWeapons(CPlayerInfo &pPlayerInfo, bool &bGetOutFree, int32 takeMoney)
{
	if (bGetOutFree) {
		bGetOutFree = false;
	} else {
		pPlayerInfo.m_nMoney = Max(0, pPlayerInfo.m_nMoney - takeMoney);
		pPlayerInfo.m_pPed->ClearWeapons();
	}
}

static void
FadeOutInTime(CPlayerInfo &pPlayerInfo, uint8 brightness)
{
	if (IsTimeToFadeOut(pPlayerInfo)) {
		TheCamera.SetFadeColour(brightness, brightness, brightness);
		TheCamera.Fade(2.0f, FADE_OUT);
	}
}

static void
RestartLater(CPlayerInfo &pPlayerInfo, const CVector &vecRestartPos, float fRestartFloat)
{
	CRestart::OverrideHospitalLevel = LEVEL_GENERIC;
	CRestart::OverridePoliceStationLevel = LEVEL_GENERIC;
	CGameLogic::PassTime(720);
	CGameLogic::RestorePlayerStuffDuringResurrection(pPlayerInfo.m_pPed, vecRestartPos, fRestartFloat);
}

static void
FadeInAfterRestart(bool &bFadeIn, uint8 brightness)
{
	if (bFadeIn) {
		TheCamera.SetFadeColour(brightness, brightness, brightness);
		TheCamera.Fade(4.0f, FADE_IN);
	} else bFadeIn = true;
}

static void
CheckForDeathOrArrest(CPlayerInfo &pPlayerInfo)
{
	if (pPlayerInfo.m_pPed->m_nPedState == PED_DEAD) {
		pPlayerInfo.m_pPed->ClearAdrenaline();
		pPlayerInfo.KillPlayer();
	}
	if (pPlayerInfo.m_pPed->m_nPedState == PED_ARRESTED) {
		pPlayerInfo.m_pPed->ClearAdrenaline();
		pPlayerInfo.ArrestPlayer();
	}
}

static void
RestartAfterDeath(CPlayerInfo &pPlayerInfo)
{
	CVector vecRestartPos;
	float fRestartFloat;
	if (IsTimeToRestart(pPlayerInfo)) {
		pPlayerInfo.m_WBState = WBSTATE_PLAYING;
		TakeMoneyAndWeapons(pPlayerInfo, pPlayerInfo.m_bGetOutOfHospitalFree, 1000);

		RemovePlayerFromVehicle(pPlayerInfo);
		ClearSurroundings(pPlayerInfo);
		CRestart::FindClosestHospitalRestartPoint(pPlayerInfo.GetPos(), &vecRestartPos, &fRestartFloat);
		RestartLater(pPlayerInfo, vecRestartPos, fRestartFloat);
		CGameLogic::SortOutStreamingAndMemory(pPlayerInfo.GetPos());
		ResetCameraAndControls();
		FadeInAfterRestart(CRestart::bFadeInAfterNextDeath, 200);
	}
}

static void
RestartAfterFailedMission(CPlayerInfo &pPlayerInfo)
{
	CVector vecRestartPos;
	float fRestartFloat;
	if (IsTimeToRestart(pPlayerInfo)) {
		pPlayerInfo.m_WBState = WBSTATE_PLAYING;
		RemovePlayerFromVehicle(pPlayerInfo);
		ClearSurroundings(pPlayerInfo);
		CRestart::FindClosestPoliceRestartPoint(pPlayerInfo.GetPos(), &vecRestartPos, &fRestartFloat);
		CRestart::OverridePoliceStationLevel = LEVEL_GENERIC;
		CRestart::OverrideHospitalLevel = LEVEL_GENERIC;
		CGameLogic::RestorePlayerStuffDuringResurrection(pPlayerInfo.m_pPed, vecRestartPos, fRestartFloat);
		CGameLogic::SortOutStreamingAndMemory(pPlayerInfo.GetPos());
		ResetCameraAndControls();
		TheCamera.SetFadeColour(0, 0, 0);
		TheCamera.Fade(4.0f, FADE_IN);
	}
}

void
CGameLogic::Update()
{
	CVector vecRestartPos;
	float fRestartFloat;

	if (CCutsceneMgr::IsCutsceneProcessing()) return;

	CPlayerInfo &pPlayerInfo = CWorld::Players[CWorld::PlayerInFocus];
	switch (pPlayerInfo.m_WBState) {
	case WBSTATE_PLAYING:
		CheckForDeathOrArrest(pPlayerInfo);
		break;
	case WBSTATE_WASTED:
		FadeOutInTime(pPlayerInfo, 200);

		RestartAfterDeath(pPlayerInfo);
		break;
	case WBSTATE_BUSTED:
		FadeOutInTime(pPlayerInfo, 0);
		if (IsTimeToRestart(pPlayerInfo)) {
			pPlayerInfo.m_WBState = WBSTATE_PLAYING;
			int takeMoney = GetBustedFine(pPlayerInfo.m_pPed->m_pWanted->GetWantedLevel());
			TakeMoneyAndWeapons(pPlayerInfo, pPlayerInfo.m_bGetOutOfJailFree, takeMoney);

			RemovePlayerFromVehicle(pPlayerInfo);
			ClearSurroundings(pPlayerInfo);
			CRestart::FindClosestPoliceRestartPoint(pPlayerInfo.GetPos(), &vecRestartPos, &fRestartFloat);
			RestartLater(pPlayerInfo, vecRestartPos, fRestartFloat);
			pPlayerInfo.m_pPed->ClearWeapons();
			SortOutStreamingAndMemory(pPlayerInfo.GetPos());
			ResetCameraAndControls();
			FadeInAfterRestart(CRestart::bFadeInAfterNextArrest, 0);
		}
		break;
	case WBSTATE_FAILED_CRITICAL_MISSION:
		FadeOutInTime(pPlayerInfo, 0);
		RestartAfterFailedMission(pPlayerInfo);
		break;
	case 4:
		return;
	}
}

void
CGameLogic::RestorePlayerStuffDuringResurrection(CPlayerPed *pPlayerPed, CVector pos, float angle)
{
	pPlayerPed->m_fHealth = 100.0f;
	pPlayerPed->m_fArmour = 0.0f;
	pPlayerPed->bIsVisible = true;
	pPlayerPed->m_bloodyFootprintCountOrDeathTime = 0;
	pPlayerPed->bDoBloodyFootprints = false;
	pPlayerPed->ClearAdrenaline();
	pPlayerPed->m_fCurrentStamina = pPlayerPed->m_fMaxStamina;
	if (pPlayerPed->m_pFire)
		pPlayerPed->m_pFire->Extinguish();
	pPlayerPed->bInVehicle = false;
	pPlayerPed->m_pMyVehicle = nil;
	pPlayerPed->m_pVehicleAnim = nil;
	pPlayerPed->m_pWanted->Reset();
	pPlayerPed->RestartNonPartialAnims();
	pPlayerPed->GetPlayerInfoForThisPlayerPed()->MakePlayerSafe(false);
	pPlayerPed->bRemoveFromWorld = false;
	pPlayerPed->ClearWeaponTarget();
	pPlayerPed->SetInitialState();
	CCarCtrl::ClearInterestingVehicleList();

	pos.z += 1.0f;
	pPlayerPed->Teleport(pos);
	pPlayerPed->SetMoveSpeed(CVector(0.0f, 0.0f, 0.0f));

	pPlayerPed->m_fRotationCur = DEGTORAD(angle);
	pPlayerPed->m_fRotationDest = pPlayerPed->m_fRotationCur;
	pPlayerPed->SetHeading(pPlayerPed->m_fRotationCur);
	CTheScripts::ClearSpaceForMissionEntity(pos, pPlayerPed);
	CWorld::ClearExcitingStuffFromArea(pos, 4000.0, 1);
	pPlayerPed->RestoreHeadingRate();
	TheCamera.SetCameraDirectlyInFrontForFollowPed_CamOnAString();
	CReferences::RemoveReferencesToPlayer();
	CGarages::PlayerArrestedOrDied();
	CStats::CheckPointReachedUnsuccessfully();
	CWorld::Remove(pPlayerPed);
	CWorld::Add(pPlayerPed);
}
