#include "common.h"

#include "CarAI.h"

#include "Accident.h"
#include "AutoPilot.h"
#include "CarCtrl.h"
#include "General.h"
#include "HandlingMgr.h"
#include "ModelIndices.h"
#include "PlayerPed.h"
#include "Wanted.h"
#include "DMAudio.h"
#include "Fire.h"
#include "Pools.h"
#include "Timer.h"
#include "TrafficLights.h"
#include "Vehicle.h"
#include "World.h"
#include "ZoneCull.h"
#include "CarAIChase.h"

#define DISTANCE_TO_SWITCH_DISTANCE_GOTO 20.0f

float CCarAI::FindSwitchDistanceClose(CVehicle* pVehicle)
{
	return 30.0f;
}

float CCarAI::FindSwitchDistanceFarNormalVehicle(CVehicle* pVehicle)
{
	return FindSwitchDistanceClose(pVehicle) + 5.0f;
}

float CCarAI::FindSwitchDistanceFar(CVehicle* pVehicle)
{
	if (pVehicle->bIsLawEnforcer)
		return 50.0f;
	return FindSwitchDistanceFarNormalVehicle(pVehicle);
}

static bool
IsOnMission(CVehicle *pVehicle)
{
	return pVehicle->AutoPilot.m_nCarMission != MISSION_NONE &&
		  pVehicle->AutoPilot.m_nCarMission != MISSION_CRUISE || pVehicle->VehicleCreatedBy == MISSION_VEHICLE;
}

static bool
WantsToGetSomewhere(CVehicle *pVehicle)
{
	return pVehicle->AutoPilot.m_nCarMission != MISSION_STOP_FOREVER &&
		pVehicle->AutoPilot.m_nCruiseSpeed != 0 &&
		(pVehicle->VehicleCreatedBy != RANDOM_VEHICLE || pVehicle->AutoPilot.m_nCarMission != MISSION_CRUISE);
}

static void
WaitForPlayerBehind(CVehicle *pVehicle)
{
	if (FindPlayerSpeed().Magnitude() > 0.1f){
		if (DotProduct2D(FindPlayerVehicle()->GetForward(), pVehicle->GetForward()) > 0.0f){
			CVector2D dist = pVehicle->GetPosition() - FindPlayerCoors();
			CVector2D speed = FindPlayerSpeed();
			if (0.5f * dist.Magnitude() * speed.Magnitude() < DotProduct2D(dist, speed)){
				if ((FindPlayerCoors() - pVehicle->GetPosition()).Magnitude() > 12.0f){
					pVehicle->AutoPilot.m_nTempAction = TEMPACT_WAIT;
					pVehicle->AutoPilot.m_nTimeTempAction = CTimer::GetTimeInMilliseconds() + 500;
				}
			}
		}
	}
}

static bool
IsChasingCar(CVehicle *pVehicle)
{
	return pVehicle->AutoPilot.m_nCarMission == MISSION_BLOCKCAR_FARAWAY ||
		pVehicle->AutoPilot.m_nCarMission == MISSION_RAMPLAYER_FARAWAY ||
		pVehicle->AutoPilot.m_nCarMission == MISSION_BLOCKPLAYER_CLOSE ||
		pVehicle->AutoPilot.m_nCarMission == MISSION_RAMPLAYER_CLOSE;
}

static void
DriveOnWithoutSiren(CVehicle *pVehicle)
{
	CCarCtrl::JoinCarWithRoadSystem(pVehicle);
	pVehicle->AutoPilot.m_nCarMission = MISSION_CRUISE;
	pVehicle->m_bSirenOrAlarm = false;
	pVehicle->AutoPilot.m_nCruiseSpeed = 17;
}

static void
StopAmbulance(CVehicle *pVehicle)
{
	float distance = 30.0f;
	if (gAccidentManager.FindNearestAccident(pVehicle->AutoPilot.m_vecDestinationCoors, &distance)){
		CCarAI::TellOccupantsToLeaveCar(pVehicle);
		pVehicle->AutoPilot.m_nCarMission = MISSION_STOP_FOREVER;
	}else{
		DriveOnWithoutSiren(pVehicle);
		if (pVehicle->bIsAmbulanceOnDuty){
			pVehicle->bIsAmbulanceOnDuty = false;
			--CCarCtrl::NumAmbulancesOnDuty;
		}
	}
}

static void
StopFireTruck(CVehicle *pVehicle)
{
	float distance = 30.0f;
	if (gFireManager.FindNearestFire(pVehicle->AutoPilot.m_vecDestinationCoors, &distance)) {
		CCarAI::TellOccupantsToLeaveCar(pVehicle);
		pVehicle->AutoPilot.m_nCarMission = MISSION_STOP_FOREVER;
	}
	else {
		DriveOnWithoutSiren(pVehicle);
		if (pVehicle->bIsFireTruckOnDuty) {
			pVehicle->bIsFireTruckOnDuty = false;
			--CCarCtrl::NumFiretrucksOnDuty;
		}
	}
}

static bool
ShouldTakeRoads(CVehicle *pVehicle, float distance)
{
	return distance > CCarAI::FindSwitchDistanceFarNormalVehicle(pVehicle) &&
		!pVehicle->AutoPilot.m_bIgnorePathfinding && (CTimer::GetFrameCounter() & 7) == 0;
}

static void
TakeRoads(CVehicle *pVehicle, eCarMission straightMission, eCarMission roadMission)
{
	pVehicle->AutoPilot.m_nTempAction = TEMPACT_NONE;
	pVehicle->AutoPilot.m_nCarMission = (CCarCtrl::JoinCarWithRoadSystemGotoCoors(pVehicle, pVehicle->AutoPilot.m_vecDestinationCoors, true)) ?
		straightMission : roadMission;
}

static void
DriveStraightToPlace(CVehicle *pVehicle)
{
	float distance = (pVehicle->AutoPilot.m_vecDestinationCoors - pVehicle->GetPosition()).Magnitude2D();
	if ((pVehicle->bIsAmbulanceOnDuty || pVehicle->bIsFireTruckOnDuty) && distance < 20.0f)
		pVehicle->AutoPilot.m_nCarMission = MISSION_EMERGENCYVEHICLE_STOP;
	if (distance < 5.0f){
		pVehicle->AutoPilot.m_nCarMission = MISSION_NONE;
		pVehicle->AutoPilot.m_nTempAction = TEMPACT_NONE;
	}
	else if (ShouldTakeRoads(pVehicle, distance)){
		TakeRoads(pVehicle, MISSION_GOTOCOORDS_STRAIGHT, MISSION_GOTOCOORDS);
	}
}

static void
StopEmergencyVehicle(CVehicle *pVehicle)
{
	if (pVehicle->GetMoveSpeed().Magnitude2D() < 0.01f){
		if (pVehicle->bIsAmbulanceOnDuty){
			StopAmbulance(pVehicle);
		}
		if (pVehicle->bIsFireTruckOnDuty) {
			StopFireTruck(pVehicle);
		}
	}
}

static void
DriveStraightToExactPlace(CVehicle *pVehicle)
{
	float distance = (pVehicle->AutoPilot.m_vecDestinationCoors - pVehicle->GetPosition()).Magnitude2D();
	if (distance < 1.0f) {
		pVehicle->AutoPilot.m_nCarMission = MISSION_NONE;
		pVehicle->AutoPilot.m_nTempAction = TEMPACT_NONE;
	}
	else if (ShouldTakeRoads(pVehicle, distance)) {
		TakeRoads(pVehicle, MISSION_GOTO_COORDS_STRAIGHT_ACCURATE, MISSION_GOTOCOORDS_ACCURATE);
	}
}

static void
ReverseAndHonk(CVehicle *pVehicle)
{
	pVehicle->AutoPilot.m_nTempAction = TEMPACT_REVERSE;
	if (IsOnMission(pVehicle))
		pVehicle->AutoPilot.m_nTimeTempAction = CTimer::GetTimeInMilliseconds() + 1500;
	else
		pVehicle->AutoPilot.m_nTimeTempAction = CTimer::GetTimeInMilliseconds() + 750;
	pVehicle->AutoPilot.m_nAntiReverseTimer = CTimer::GetTimeInMilliseconds();
	if (pVehicle->VehicleCreatedBy == RANDOM_VEHICLE)
		pVehicle->AutoPilot.m_nDrivingStyle = Max(DRIVINGSTYLE_AVOID_CARS, pVehicle->AutoPilot.m_nDrivingStyle);
	pVehicle->PlayCarHorn();
}

static void
ReverseWhenStuck(CVehicle *pVehicle, float flatSpeed)
{
	if (pVehicle->GetStatus() == STATUS_PHYSICS && pVehicle->AutoPilot.m_nTempAction == TEMPACT_NONE){
		if (pVehicle->AutoPilot.m_nCarMission != MISSION_NONE){
			if (WantsToGetSomewhere(pVehicle)){
				if (pVehicle->AutoPilot.m_nDrivingStyle != DRIVINGSTYLE_STOP_FOR_CARS
					) {
					if (CTimer::GetTimeInMilliseconds() - pVehicle->m_nLastTimeCollided > 500)
						pVehicle->AutoPilot.m_nAntiReverseTimer = CTimer::GetTimeInMilliseconds();
					if (flatSpeed < SQR(0.018f) && CTimer::GetTimeInMilliseconds() - pVehicle->AutoPilot.m_nAntiReverseTimer > 2000){
						ReverseAndHonk(pVehicle);
					}
				}
			}
		}
	}
}

static void
LeaveJamAfterLongWait(CVehicle *pVehicle)
{
	if ((pVehicle->m_randomSeed & 7) == 0){
		if (CTimer::GetTimeInMilliseconds() - pVehicle->AutoPilot.m_nTimeToStartMission > 30000 &&
		  CTimer::GetPreviousTimeInMilliseconds() - pVehicle->AutoPilot.m_nTimeToStartMission <= 30000 &&
		  pVehicle->AutoPilot.m_nCarMission == MISSION_CRUISE &&
		  !CTrafficLights::ShouldCarStopForBridge(pVehicle)){
			pVehicle->SetStatus(STATUS_PHYSICS);
			CCarCtrl::SwitchVehicleToRealPhysics(pVehicle);
			pVehicle->AutoPilot.m_nDrivingStyle = DRIVINGSTYLE_AVOID_CARS;
			pVehicle->AutoPilot.m_nTempAction = TEMPACT_REVERSE;
			pVehicle->AutoPilot.m_nTimeTempAction = CTimer::GetTimeInMilliseconds() + 400;
		}
	}
}

static void
LetFasterPlayerCatchUp(CVehicle *pVehicle)
{
	if (pVehicle->AutoPilot.m_nTempAction == TEMPACT_NONE){
		switch (pVehicle->AutoPilot.m_nCarMission){
		case MISSION_RAMPLAYER_FARAWAY:
		case MISSION_RAMPLAYER_CLOSE:
		case MISSION_BLOCKPLAYER_FARAWAY:
		case MISSION_BLOCKPLAYER_CLOSE:
			if (FindPlayerVehicle() && FindPlayerSpeed().Magnitude() > pVehicle->GetMoveSpeed().Magnitude()){
				WaitForPlayerBehind(pVehicle);
			}
			break;
		default: break;
		}
	}
}

static void
WaitNearPlayerToKill(CVehicle *pVehicle)
{
	if (pVehicle->pDriver && pVehicle->pDriver->m_objective == OBJECTIVE_KILL_CHAR_ANY_MEANS){
		if ((pVehicle->GetPosition() - FindPlayerCoors()).Magnitude() < 15.0f){
			if (!FindPlayerVehicle() || pVehicle->GetHasCollidedWith(FindPlayerVehicle())){
				pVehicle->AutoPilot.m_nTempAction = TEMPACT_WAIT;
				pVehicle->AutoPilot.m_nTimeTempAction = CTimer::GetTimeInMilliseconds() + 3000;
			}
		}
	}
}

void CCarAI::UpdateCarAI(CVehicle* pVehicle)
{
	if (pVehicle->bIsLawEnforcer){
		if (IsChasingCar(pVehicle))
			pVehicle->AutoPilot.m_nCruiseSpeed = FindPoliceCarSpeedForWantedLevel(pVehicle);
	}
	switch (pVehicle->GetStatus()){
	case STATUS_PLAYER:
	case STATUS_PLAYER_PLAYBACKFROMBUFFER:
	case STATUS_TRAIN_MOVING:
	case STATUS_TRAIN_NOT_MOVING:
	case STATUS_HELI:
	case STATUS_PLANE:
	case STATUS_PLAYER_REMOTE:
	case STATUS_PLAYER_DISABLED:
		break;
	case STATUS_SIMPLE:
	case STATUS_PHYSICS:
		switch (pVehicle->AutoPilot.m_nCarMission) {
		case MISSION_RAMPLAYER_FARAWAY:
			RamPlayerFromFarAway(pVehicle);
			break;
		case MISSION_RAMPLAYER_CLOSE:
			RamPlayerNearby(pVehicle);
			break;
		case MISSION_BLOCKPLAYER_FARAWAY:
			BlockPlayerFromFarAway(pVehicle);
			break;
		case MISSION_BLOCKPLAYER_CLOSE:
			BlockPlayerNearby(pVehicle);
			break;
		case MISSION_GOTOCOORDS:
			if ((pVehicle->AutoPilot.m_vecDestinationCoors - pVehicle->GetPosition()).Magnitude2D() < DISTANCE_TO_SWITCH_DISTANCE_GOTO ||
			  pVehicle->AutoPilot.m_bIgnorePathfinding)
				pVehicle->AutoPilot.m_nCarMission = MISSION_GOTOCOORDS_STRAIGHT;
			break;
		case MISSION_GOTOCOORDS_STRAIGHT:
			DriveStraightToPlace(pVehicle);
			break;
		case MISSION_EMERGENCYVEHICLE_STOP:
			StopEmergencyVehicle(pVehicle);
			break;
		case MISSION_GOTOCOORDS_ACCURATE:
			if ((pVehicle->AutoPilot.m_vecDestinationCoors - pVehicle->GetPosition()).Magnitude2D() < 20.0f ||
			  pVehicle->AutoPilot.m_bIgnorePathfinding)
				pVehicle->AutoPilot.m_nCarMission = MISSION_GOTO_COORDS_STRAIGHT_ACCURATE;
			break;
		case MISSION_GOTO_COORDS_STRAIGHT_ACCURATE:
			DriveStraightToExactPlace(pVehicle);
			break;
		case MISSION_RAMCAR_FARAWAY:
			RamCarFromFarAway(pVehicle);
			break;
		case MISSION_RAMCAR_CLOSE:
			RamCarNearby(pVehicle);
			break;
		case MISSION_BLOCKCAR_FARAWAY:
			BlockCarFromFarAway(pVehicle);
			break;
		case MISSION_BLOCKCAR_CLOSE:
			BlockCarNearby(pVehicle);
			break;
		default:
			JoinChase(pVehicle);
			break;
		}
		break;
	case STATUS_ABANDONED:
	case STATUS_WRECKED:
		pVehicle->AutoPilot.m_nCarMission = MISSION_NONE;
		pVehicle->AutoPilot.m_nCruiseSpeed = 0;
		break;
	}
	float flatSpeed = pVehicle->GetMoveSpeed().MagnitudeSqr2D();
	if (flatSpeed > SQR(0.018f)){
		pVehicle->AutoPilot.m_nTimeToStartMission = CTimer::GetTimeInMilliseconds();
		pVehicle->AutoPilot.m_nAntiReverseTimer = CTimer::GetTimeInMilliseconds();
	}
	ReverseWhenStuck(pVehicle, flatSpeed);
	LeaveJamAfterLongWait(pVehicle);
	if (pVehicle->GetUp().z < -0.7f){
		pVehicle->AutoPilot.m_nTempAction = TEMPACT_WAIT;
		pVehicle->AutoPilot.m_nTimeTempAction = CTimer::GetTimeInMilliseconds() + 1000;
	}
	LetFasterPlayerCatchUp(pVehicle);
	WaitNearPlayerToKill(pVehicle);
	if (pVehicle->m_bSirenOrAlarm){
		if ((uint8)(pVehicle->m_randomSeed ^ CGeneral::GetRandomNumber()) == 0xAD)
			pVehicle->m_nCarHornTimer = 45;
	}
}

void CCarAI::CarHasReasonToStop(CVehicle* pVehicle)
{
	pVehicle->AutoPilot.m_nAntiReverseTimer = CTimer::GetTimeInMilliseconds();
}

float CCarAI::GetCarToGoToCoors(CVehicle* pVehicle, CVector* pTarget)
{
	if (pVehicle->AutoPilot.m_nCarMission != MISSION_GOTOCOORDS && pVehicle->AutoPilot.m_nCarMission != MISSION_GOTOCOORDS_STRAIGHT){
		pVehicle->AutoPilot.m_nDrivingStyle = DRIVINGSTYLE_AVOID_CARS;
		pVehicle->AutoPilot.m_nTempAction = TEMPACT_NONE;
		pVehicle->AutoPilot.m_nCruiseSpeed = 20;
		pVehicle->AutoPilot.m_nAntiReverseTimer = CTimer::GetTimeInMilliseconds();
		pVehicle->SetStatus(STATUS_PHYSICS);
		pVehicle->AutoPilot.m_nCarMission = (CCarCtrl::JoinCarWithRoadSystemGotoCoors(pVehicle, *pTarget, false)) ?
			MISSION_GOTOCOORDS_STRAIGHT : MISSION_GOTOCOORDS;
	}else if (Abs(pTarget->x - pVehicle->AutoPilot.m_vecDestinationCoors.x) > 2.0f ||
	  Abs(pTarget->y - pVehicle->AutoPilot.m_vecDestinationCoors.y) > 2.0f){
		pVehicle->AutoPilot.m_vecDestinationCoors = *pTarget;
	}
	return (pVehicle->GetPosition() - *pTarget).Magnitude2D();
}

void CCarAI::TellCarToRamOtherCar(CVehicle* pVehicle, CVehicle* pTarget)
{
	pVehicle->AutoPilot.m_pTargetCar = pTarget;
	pTarget->RegisterReference((CEntity**)&pVehicle->AutoPilot.m_pTargetCar);
	pVehicle->AutoPilot.m_nCarMission = MISSION_RAMCAR_FARAWAY;
	pVehicle->bEngineOn = true;
	pVehicle->AutoPilot.m_nCruiseSpeed = Max(6, pVehicle->AutoPilot.m_nCruiseSpeed);
}

void CCarAI::TellCarToBlockOtherCar(CVehicle* pVehicle, CVehicle* pTarget)
{
	pVehicle->AutoPilot.m_pTargetCar = pTarget;
	pTarget->RegisterReference((CEntity**)&pVehicle->AutoPilot.m_pTargetCar);
	pVehicle->AutoPilot.m_nCarMission = MISSION_BLOCKCAR_FARAWAY;
	pVehicle->bEngineOn = true;
	pVehicle->AutoPilot.m_nCruiseSpeed = Max(6, pVehicle->AutoPilot.m_nCruiseSpeed);
}
