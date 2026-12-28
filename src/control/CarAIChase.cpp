#include "common.h"

#include "CarAI.h"

#include "CarCtrl.h"
#include "Wanted.h"
#include "Pools.h"
#include "World.h"
#include "ZoneCull.h"
#include "CarAIChase.h"

static void
TurnOnSiren(CVehicle *pVehicle)
{
	if (pVehicle->UsesSiren(pVehicle->GetModelIndex()))
		pVehicle->m_bSirenOrAlarm = true;
}

static void
BackOffFromPlayer(CVehicle *pVehicle)
{
	if (pVehicle->GetHasCollidedWith(FindPlayerVehicle())) {
		if (pVehicle->AutoPilot.m_nTempAction != TEMPACT_TURNLEFT && pVehicle->AutoPilot.m_nTempAction != TEMPACT_TURNRIGHT) {
			if (FindPlayerVehicle()->GetMoveSpeed().Magnitude() < 0.05f) {
				pVehicle->AutoPilot.m_nTempAction = TEMPACT_REVERSE;
				pVehicle->AutoPilot.m_nTimeTempAction = CTimer::GetTimeInMilliseconds() + 800;
			}
			else {
				pVehicle->AutoPilot.m_nTempAction = TEMPACT_REVERSE;
				pVehicle->AutoPilot.m_nTimeTempAction = CTimer::GetTimeInMilliseconds() + 50;
			}
		}
	}
}

static void
GiveUpChase(CVehicle *pVehicle)
{
	CCarCtrl::JoinCarWithRoadSystem(pVehicle);
	pVehicle->AutoPilot.m_nCarMission = MISSION_CRUISE;
	pVehicle->AutoPilot.m_nDrivingStyle = DRIVINGSTYLE_STOP_FOR_CARS;
	pVehicle->m_bSirenOrAlarm = false;
	if (CCullZones::NoPolice())
		pVehicle->AutoPilot.m_nCarMission = MISSION_NONE;
}

static bool
IsChaseOver(CVehicle *pVehicle)
{
	return FindPlayerPed()->m_pWanted->m_bIgnoredByEveryone || pVehicle->bIsLawEnforcer &&
		(FindPlayerPed()->m_pWanted->GetWantedLevel() == 0 || FindPlayerPed()->m_pWanted->m_bIgnoredByCops || CCullZones::NoPolice());
}

static void
CountTimeBlocked(CVehicle *pVehicle)
{
	if (FindPlayerVehicle() && FindPlayerVehicle()->GetMoveSpeed().Magnitude() < 0.05f)
#ifdef FIX_BUGS
		pVehicle->m_nTimeBlocked += CTimer::GetTimeStepInMilliseconds();
#else
		pVehicle->m_nTimeBlocked += 1000.0f / 60.0f * CTimer::GetTimeStep();
#endif
	else
		pVehicle->m_nTimeBlocked = 0;
}

static bool
IsPlayerNotDrivingOn(CVehicle *pVehicle)
{
	return !FindPlayerVehicle() || FindPlayerVehicle()->IsUpsideDown() ||
		FindPlayerVehicle()->GetMoveSpeed().Magnitude() < 0.05f && pVehicle->m_nTimeBlocked > TIME_COPS_WAIT_TO_EXIT_AFTER_STOPPING;
}

static bool
CanOfficersGetOut(CVehicle *pVehicle)
{
	return pVehicle->bIsLawEnforcer &&
		(pVehicle->GetModelIndex() != MI_RHINO || pVehicle->m_randomSeed > 10000) &&
		(FindPlayerCoors() - pVehicle->GetPosition()).Magnitude2D() < 10.0f;
}

static void
StopAndLetOfficersOut(CVehicle *pVehicle)
{
	CCarAI::TellOccupantsToLeaveCar(pVehicle);
	pVehicle->AutoPilot.m_nCruiseSpeed = 0;
	pVehicle->AutoPilot.m_nCarMission = MISSION_NONE;
	if (FindPlayerPed()->m_pWanted->GetWantedLevel() <= 1)
		pVehicle->m_bSirenOrAlarm = false;
}

static bool
CanDriveStraightAtPlayer(CVehicle *pVehicle)
{
	return CCarAI::FindSwitchDistanceClose(pVehicle) > (FindPlayerCoors() - pVehicle->GetPosition()).Magnitude2D() ||
		pVehicle->AutoPilot.m_bIgnorePathfinding;
}

static bool
IsStillNearPlayer(CVehicle *pVehicle)
{
	return CCarAI::FindSwitchDistanceFar(pVehicle) >= (FindPlayerCoors() - pVehicle->GetPosition()).Magnitude2D() ||
		pVehicle->AutoPilot.m_bIgnorePathfinding;
}

static void
ApproachPlayer(CVehicle *pVehicle, eCarMission closeMission)
{
	if (CanDriveStraightAtPlayer(pVehicle)) {
		pVehicle->AutoPilot.m_nCarMission = closeMission;
		TurnOnSiren(pVehicle);
	}
	if (IsChaseOver(pVehicle)) {
		GiveUpChase(pVehicle);
	}
}

void
RamPlayerFromFarAway(CVehicle *pVehicle)
{
	ApproachPlayer(pVehicle, MISSION_RAMPLAYER_CLOSE);
}

static void
LetOfficersOutWhenBlocked(CVehicle *pVehicle)
{
	CountTimeBlocked(pVehicle);
	if (IsPlayerNotDrivingOn(pVehicle)) {
		if (CanOfficersGetOut(pVehicle)) {
			StopAndLetOfficersOut(pVehicle);
		}
	}
}

static void
FollowFromFarAway(CVehicle *pVehicle, eCarMission farMission)
{
	pVehicle->AutoPilot.m_nCarMission = farMission;
	pVehicle->m_bSirenOrAlarm = false;
	pVehicle->m_nCarHornTimer = 0;
}

void
RamPlayerNearby(CVehicle *pVehicle)
{
	if (IsStillNearPlayer(pVehicle)) {
		if (FindPlayerVehicle()) {
			BackOffFromPlayer(pVehicle);
		}
		LetOfficersOutWhenBlocked(pVehicle);
	}
	else if (!CCarCtrl::JoinCarWithRoadSystemGotoCoors(pVehicle, FindPlayerCoors(), true)){
		FollowFromFarAway(pVehicle, MISSION_RAMPLAYER_FARAWAY);
	}
	if (IsChaseOver(pVehicle)){
		GiveUpChase(pVehicle);
	}

	else if (pVehicle->bIsLawEnforcer)
		CCarAI::MellowOutChaseSpeed(pVehicle);
}

void
BlockPlayerFromFarAway(CVehicle *pVehicle)
{
	ApproachPlayer(pVehicle, MISSION_BLOCKPLAYER_CLOSE);
}

void
BlockPlayerNearby(CVehicle *pVehicle)
{
	if (IsStillNearPlayer(pVehicle)) {
		LetOfficersOutWhenBlocked(pVehicle);
	}else if (!CCarCtrl::JoinCarWithRoadSystemGotoCoors(pVehicle, FindPlayerCoors(), true)) {
		FollowFromFarAway(pVehicle, MISSION_BLOCKPLAYER_FARAWAY);
	}
	if (IsChaseOver(pVehicle)) {
		GiveUpChase(pVehicle);
	}
	if (pVehicle->bIsLawEnforcer)
		CCarAI::MellowOutChaseSpeed(pVehicle);
}

void
RamCarFromFarAway(CVehicle *pVehicle)
{
	if (pVehicle->AutoPilot.m_pTargetCar){
		if ((pVehicle->GetPosition() - pVehicle->AutoPilot.m_pTargetCar->GetPosition()).Magnitude2D() < CCarAI::FindSwitchDistanceClose(pVehicle) ||
		  pVehicle->AutoPilot.m_bIgnorePathfinding)
			pVehicle->AutoPilot.m_nCarMission = MISSION_RAMCAR_CLOSE;
	}else{
		pVehicle->AutoPilot.m_nCarMission = MISSION_NONE;
	}
}

static void
ReverseAfterRamming(CVehicle *pVehicle)
{
	if (pVehicle->GetHasCollidedWith(pVehicle->AutoPilot.m_pTargetCar)){
		if (pVehicle->GetMoveSpeed().Magnitude() < 0.04f){
			pVehicle->AutoPilot.m_nTempAction = TEMPACT_REVERSE;
			pVehicle->AutoPilot.m_nTimeTempAction = CTimer::GetTimeInMilliseconds() + 800;
		}
	}
}

void
RamCarNearby(CVehicle *pVehicle)
{
	if (pVehicle->AutoPilot.m_pTargetCar){
		if
#ifdef FIX_BUGS
		    (FindPlayerVehicle() == pVehicle->AutoPilot.m_pTargetCar &&
#endif
			(IsChaseOver(pVehicle))
#ifdef FIX_BUGS
			)
#endif
		{
			GiveUpChase(pVehicle);
		}
		if ((pVehicle->AutoPilot.m_pTargetCar->GetPosition() - pVehicle->GetPosition()).Magnitude2D() <= CCarAI::FindSwitchDistanceFar(pVehicle) ||
		  pVehicle->AutoPilot.m_bIgnorePathfinding){
			ReverseAfterRamming(pVehicle);
		}else{
			pVehicle->AutoPilot.m_nCarMission = MISSION_RAMCAR_FARAWAY;
			CCarCtrl::JoinCarWithRoadSystem(pVehicle);
		}
	}else{
		pVehicle->AutoPilot.m_nCarMission = MISSION_NONE;
	}
}

static bool
CanDriveStraightAtTarget(CVehicle *pVehicle)
{
	return (pVehicle->AutoPilot.m_pTargetCar->GetPosition() - pVehicle->GetPosition()).Magnitude2D() < CCarAI::FindSwitchDistanceClose(pVehicle) ||
		pVehicle->AutoPilot.m_bIgnorePathfinding;
}

void
BlockCarFromFarAway(CVehicle *pVehicle)
{
	if (pVehicle->AutoPilot.m_pTargetCar){
		if (CanDriveStraightAtTarget(pVehicle)){
			pVehicle->AutoPilot.m_nCarMission = MISSION_BLOCKCAR_CLOSE;
			TurnOnSiren(pVehicle);
		}
	}else{
		pVehicle->AutoPilot.m_nCarMission = MISSION_NONE;
	}
}

void
BlockCarNearby(CVehicle *pVehicle)
{
	if (pVehicle->AutoPilot.m_pTargetCar){
		if ((pVehicle->AutoPilot.m_pTargetCar->GetPosition() - pVehicle->GetPosition()).Magnitude2D() > CCarAI::FindSwitchDistanceFar(pVehicle) &&
		  !pVehicle->AutoPilot.m_bIgnorePathfinding){
			FollowFromFarAway(pVehicle, MISSION_BLOCKCAR_FARAWAY);
			CCarCtrl::JoinCarWithRoadSystem(pVehicle);
		}
	}else{
		pVehicle->AutoPilot.m_nCarMission = MISSION_NONE;
	}
}

static bool
MayJoinChase(CVehicle *pVehicle)
{
	return pVehicle->bIsLawEnforcer && FindPlayerPed()->m_pWanted->GetWantedLevel() > 0 && !CCullZones::NoPolice();
}

void
JoinChase(CVehicle *pVehicle)
{
	if (MayJoinChase(pVehicle)){
		if (ABS(FindPlayerCoors().x - pVehicle->GetPosition().x) > 10.0f ||
		  ABS(FindPlayerCoors().y - pVehicle->GetPosition().y) > 10.0f){
			pVehicle->AutoPilot.m_nCruiseSpeed = CCarAI::FindPoliceCarSpeedForWantedLevel(pVehicle);
			pVehicle->SetStatus(STATUS_PHYSICS);
			pVehicle->AutoPilot.m_nCarMission = 
				CCarAI::FindPoliceCarMissionForWantedLevel();
			pVehicle->AutoPilot.m_nTempAction = TEMPACT_NONE;
			pVehicle->AutoPilot.m_nDrivingStyle = DRIVINGSTYLE_AVOID_CARS;
		}else if (pVehicle->AutoPilot.m_nCarMission == MISSION_CRUISE){
			pVehicle->SetStatus(STATUS_PHYSICS);
			StopAndLetOfficersOut(pVehicle);
		}
	}
}
