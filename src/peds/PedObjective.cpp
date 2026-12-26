#include "common.h"

#include "main.h"
#include "RpAnimBlend.h"
#include "Ped.h"
#include "AnimBlendAssociation.h"
#include "General.h"
#include "ZoneCull.h"
#include "Pad.h"
#include "Pickups.h"
#include "PedRoutes.h"
#include "CopPed.h"
#include "CarCtrl.h"
#include "CarAI.h"
#include "Zones.h"
#include "Automobile.h"
#include "HandlingMgr.h"
#include "DMAudio.h"
#include "Wanted.h"
#include "PlayerPed.h"
#include "World.h"

static bool
IsObjectiveOver(CPed *ped)
{
	return ped->bObjectiveCompleted
		|| ped->m_objectiveTimer > 0 && CTimer::GetTimeInMilliseconds() > ped->m_objectiveTimer;
}

static bool
CanProcessObjective(CPed *ped)
{
	return ped->m_objective != OBJECTIVE_NONE && (ped->IsPedInControl() || ped->m_nPedState == PED_DRIVING);
}

static bool
CanFleeFromCar(CPed *ped)
{
	return !ped->bInVehicle && ped->m_nPedState != PED_FLEE_ENTITY && ped->m_pMyVehicle;
}

static bool
IsBetterCarToTake(CPed *ped, CVehicle *nearVeh, const CVector &vehDistVec, float closestVehDist)
{
	return vehDistVec.Magnitude() < closestVehDist && ped->m_pedInObjective->m_pMyVehicle != nearVeh
		&& nearVeh->CanPedOpenLocks(ped);
}

static bool
CanReachTargetOnFoot(CPed *ped, bool targetHasVeh)
{
	return !targetHasVeh
		|| targetHasVeh && ped->m_pedInObjective->m_pMyVehicle->CanPedExitCar();
}

static bool
IsLeaderMoving(CPed *ped)
{
	return ped->m_leader && ped->m_leader->m_nMoveState != PEDMOVE_STILL
		&& ped->m_leader->m_nMoveState != PEDMOVE_NONE;
}

static bool
MustLeaveCarToWalk(CPed *ped)
{
	return (ped->m_objective == OBJECTIVE_GOTO_AREA_ON_FOOT || ped->m_objective == OBJECTIVE_RUN_TO_AREA)
		&& ped->InVehicle();
}

static bool
LeavesPlayerToCops(CPed *ped)
{
	return ped->m_pedInObjective->IsPlayer() && ped->CharCreatedBy != MISSION_CHAR
		&& ped->m_nPedType != PEDTYPE_COP && FindPlayerPed()->m_pWanted->m_CurrentCops != 0
		&& !ped->bKindaStayInSamePlace;
}

static void
FindDistanceToTarget(CPed *ped, const CVector &carOrOurPos, CVector &distWithTarget)
{
	CVector targetCarOrHisPos;

	if (ped->m_pedInObjective) {
		if (ped->m_pedInObjective->InVehicle() && ped->m_pedInObjective->m_nPedState != PED_DRAG_FROM_CAR) {
			targetCarOrHisPos = ped->m_pedInObjective->m_pMyVehicle->GetPosition();
		} else {
			targetCarOrHisPos = ped->m_pedInObjective->GetPosition();
		}
		distWithTarget = targetCarOrHisPos - carOrOurPos;
	} else if (ped->m_carInObjective) {
		targetCarOrHisPos = ped->m_carInObjective->GetPosition();
		distWithTarget = targetCarOrHisPos - carOrOurPos;
	}
}

static void
MatchSpeedOfLeader(CPed *ped, float distWithTargetSc)
{
	if (IsLeaderMoving(ped)) {
		if (ped->m_leader->IsPlayer()) {
			if (distWithTargetSc >= 3.0f && FindPlayerPed()->m_fMoveSpeed >= 1.3f)
				ped->SetMoveState(PEDMOVE_RUN);
			else
				ped->SetMoveState(PEDMOVE_WALK);
		} else {
			ped->SetMoveState(ped->m_leader->m_nMoveState);
		}
	} else if (distWithTargetSc <= 3.0f) {
		ped->SetMoveState(PEDMOVE_WALK);
	} else {
		ped->SetMoveState(PEDMOVE_RUN);
	}
}

static void
EndObjective(CPed *ped)
{
	ped->RestorePreviousObjective();
	if (ped->m_objectiveTimer > CTimer::GetTimeInMilliseconds() || !ped->m_objectiveTimer)
		ped->m_objectiveTimer = CTimer::GetTimeInMilliseconds() - 1;

	if (ped->CharCreatedBy != RANDOM_CHAR || ped->bInVehicle) {
		if (ped->IsPedInControl())
			ped->RestorePreviousState();
	} else {
		ped->SetWanderPath(CGeneral::GetRandomNumber() & 7);
	}
	ped->ClearAimFlag();
	ped->ClearLookFlag();
}

static void
StartToRamPlayer(CPed *ped)
{
	if (ped->m_pMyVehicle->pDriver == ped
		&& !ped->m_pMyVehicle->m_nGettingInFlags) {
		ped->m_pMyVehicle->SetStatus(STATUS_PHYSICS);
		ped->m_pMyVehicle->AutoPilot.m_nPrevRouteNode = 0;
		if (ped->m_nPedType == PEDTYPE_COP) {
			ped->m_pMyVehicle->AutoPilot.m_nCruiseSpeed = (FindPlayerPed()->m_pWanted->GetWantedLevel() * 0.1f + 0.6f) * (GAME_SPEED_TO_CARAI_SPEED * ped->m_pMyVehicle->pHandling->Transmission.fMaxCruiseVelocity);
			ped->m_pMyVehicle->AutoPilot.m_nCarMission = CCarAI::FindPoliceCarMissionForWantedLevel();
		} else {
			ped->m_pMyVehicle->AutoPilot.m_nCruiseSpeed = GAME_SPEED_TO_CARAI_SPEED * ped->m_pMyVehicle->pHandling->Transmission.fMaxCruiseVelocity * 0.8f;
			ped->m_pMyVehicle->AutoPilot.m_nCarMission = MISSION_RAMPLAYER_FARAWAY;
		}
		ped->m_pMyVehicle->AutoPilot.m_nDrivingStyle = DRIVINGSTYLE_AVOID_CARS;
	}
}

static void
WalkAlongside(CPed *ped, const CVector &posToGo, const CVector &distWithTarget)
{
	ped->SetSeek(posToGo, 1.0f);
	if (distWithTarget.Magnitude() <= 3.0f) {
		ped->SetSeek(posToGo, 1.0f);
		if (ped->m_pedInObjective->m_nMoveState != PEDMOVE_STILL)
			ped->SetMoveState(ped->m_pedInObjective->m_nMoveState);
	} else {
		ped->SetSeek(posToGo, 1.0f);
		ped->SetMoveState(PEDMOVE_RUN);
	}
}

static void
FindFreePassengerDoor(CPed *ped, bool &foundSeat)
{
	if (ped->m_carInObjective->pPassengers[0] || ped->m_carInObjective->m_nGettingInFlags & CAR_DOOR_FLAG_RF) {
		if (ped->m_carInObjective->pPassengers[1] || ped->m_carInObjective->m_nGettingInFlags & CAR_DOOR_FLAG_LR) {
			if (ped->m_carInObjective->pPassengers[2] || ped->m_carInObjective->m_nGettingInFlags & CAR_DOOR_FLAG_RR) {
				foundSeat = false;
			} else {
				ped->m_vehDoor = CAR_DOOR_RR;
				foundSeat = true;
			}
		} else {
			ped->m_vehDoor = CAR_DOOR_LR;
			foundSeat = true;
		}
	} else {
		ped->m_vehDoor = CAR_DOOR_RF;
		foundSeat = true;
	}
}

static void
SeekRoutePointOverPathNodes(CPed *ped, CVector &bestCoords)
{
	ped->m_vecSeekPos = ped->m_nextRoutePointPos;

	if (!ped->m_pNextPathNode)
		ped->FindBestCoordsFromNodes(ped->m_vecSeekPos, &bestCoords);

	if (ped->m_pNextPathNode)
		ped->m_vecSeekPos = ped->m_pNextPathNode->GetPosition();
}

static void
PlaceStolenCar(CPed *ped, CAutomobile *newVeh)
{
	newVeh->m_nDoorLock = CARLOCK_UNLOCKED;
	CWorld::Add(newVeh);
	ped->m_pMyVehicle = newVeh;
	if (ped->m_pMyVehicle) {
		ped->m_pMyVehicle->RegisterReference((CEntity **) &ped->m_pMyVehicle);
		ped->m_pMyVehicle->AutoPilot.m_nCruiseSpeed = 0;
		ped->SetObjective(OBJECTIVE_ENTER_CAR_AS_DRIVER, ped->m_pMyVehicle);
	}
}

static void
RunAfterLeader(CPed *ped, float distWithTargetSc)
{
	if (distWithTargetSc >= 5.0f) {
		if (ped->m_leader && ped->m_leader->m_nMoveState == PEDMOVE_SPRINT)
			ped->SetMoveState(PEDMOVE_SPRINT);
		else
			ped->SetMoveState(PEDMOVE_RUN);
	} else {
		MatchSpeedOfLeader(ped, distWithTargetSc);
	}
}

static void
EndObjectiveIfOver(CPed *ped)
{
	if (IsObjectiveOver(ped)) {
		EndObjective(ped);
	}
}

static void
StayCloseToPed(CPed *ped, float distWithTargetSc, float safeDistance)
{
	if (distWithTargetSc <= safeDistance) {
		ped->bScriptObjectiveCompleted = true;
		if (ped->m_nPedState != PED_ATTACK) {
			ped->SetIdle();
			ped->m_pLookTarget = ped->m_pedInObjective;
			ped->m_pLookTarget->RegisterReference((CEntity **) &ped->m_pLookTarget);
			ped->TurnBody();
		}
		if (distWithTargetSc > 2.0f)
			ped->SetMoveState(ped->m_pedInObjective->m_nMoveState);
		else
			ped->SetMoveState(PEDMOVE_STILL);
	} else {
		ped->SetSeek(ped->m_pedInObjective, safeDistance);
		RunAfterLeader(ped, distWithTargetSc);
	}
}

static void
FleeOnFoot(CPed *ped)
{
	if (ped->InVehicle()) {
		ped->SetObjective(OBJECTIVE_LEAVE_CAR, ped->m_pMyVehicle);
		ped->bFleeAfterExitingCar = true;
	} else if (ped->m_nPedState != PED_FLEE_POS) {
		CVector2D fleePos = ped->GetPosition();
		ped->SetFlee(fleePos, 10000);
		ped->bUsePedNodeSeek = true;
		ped->m_pNextPathNode = nil;
	}
}

static void
FleeFromChar(CPed *ped)
{
	int time;
	if (ped->m_objective == OBJECTIVE_FLEE_CHAR_ON_FOOT_ALWAYS)
		time = 0;
	else
		time = 6000;

	ped->SetFindPathAndFlee(ped->m_pedInObjective, time);
}

static void
GoToRoutePoint(CPed *ped, CVector &distWithTarget)
{
	distWithTarget = ped->m_nextRoutePointPos - ped->GetPosition();
	distWithTarget.z = 0.0f;
	if (sq(ped->m_distanceToCountSeekDone) >= distWithTarget.MagnitudeSqr()) {
		ped->bObjectiveCompleted = true;
		ped->bScriptObjectiveCompleted = true;
		ped->SetMoveState(PEDMOVE_STILL);
	} else if (CTimer::GetTimeInMilliseconds() > ped->m_nPedStateTimer || ped->m_nPedState != PED_SEEK_POS) {
		if (ped->bUsePedNodeSeek) {
			CVector bestCoords(0.0f, 0.0f, 0.0f);
			SeekRoutePointOverPathNodes(ped, bestCoords);
		}
		ped->SetSeek(ped->m_vecSeekPos, ped->m_distanceToCountSeekDone);
	}
}

static void
FollowRoute(CPed *ped)
{
	if (ped->HaveReachedNextPointOnRoute(1.0f)) {
		int nextPoint = ped->GetNextPointOnRoute();
		ped->m_nextRoutePointPos = CRouteNode::GetPointPosition(nextPoint);
	} else {
		ped->SetSeek(ped->m_nextRoutePointPos, 0.8f);
	}
}

static void
StopSoliciting(CPed *ped)
{
	if (!ped->bInVehicle) {
		ped->SetObjective(OBJECTIVE_NONE);
		ped->SetWanderPath(CGeneral::GetRandomNumber() & 7);
		ped->m_objectiveTimer = CTimer::GetTimeInMilliseconds() + 10000;
		if (ped->IsPedInControl())
			ped->m_pMyVehicle = nil;
	}
}

static void
SeekOrLeaveSolicitedCar(CPed *ped)
{
	if (ped->m_objectiveTimer <= CTimer::GetTimeInMilliseconds()) {
		StopSoliciting(ped);
	} else {
		if (ped->m_nPedState != PED_FLEE_ENTITY && ped->m_nPedState != PED_SOLICIT)
			ped->SetSeekCar(ped->m_carInObjective, 0);
	}
}

static void
GiveUpVehicle(CPed *ped)
{
	ped->RestorePreviousObjective();
	ped->RestorePreviousState();
	if (ped->IsPedInControl())
		ped->m_pMyVehicle = nil;
}

static void
SolicitVehicle(CPed *ped)
{
	if (ped->m_carInObjective) {
		SeekOrLeaveSolicitedCar(ped);
	} else {
		GiveUpVehicle(ped);
	}
}

static void
HailTaxi(CPed *ped)
{
	if (!RpAnimBlendClumpGetAssociation(ped->GetClump(), ANIM_STD_HAILTAXI) && CTimer::GetTimeInMilliseconds() > ped->m_nWaitTimer) {
		ped->Say(SOUND_PED_TAXI_WAIT);
		CAnimManager::BlendAnimation(ped->GetClump(), ASSOCGRP_STD, ANIM_STD_HAILTAXI, 4.0f);
		ped->m_nWaitTimer = CTimer::GetTimeInMilliseconds() + 2000;
	}
}

static bool
CanClearObjective(CPed *ped)
{
	return ped->bClearObjective && (ped->IsPedInControl() || ped->m_nPedState == PED_DRIVING);
}

static CVehicle *
FindCarToHuntWith(CPed *ped)
{
	float closestVehDist = 60.0f;
	int16 lastVehicle;
	CEntity* vehicles[8];
	CWorld::FindObjectsInRange(ped->GetPosition(), 25.0f, true, &lastVehicle, 6, vehicles, false, true, false, false, false);
	CVehicle *foundVeh = nil;
	for(int i = 0; i < lastVehicle; i++) {
		CVehicle *nearVeh = (CVehicle*)vehicles[i];
		/*
		Not used.
		CVector vehSpeed = nearVeh->GetSpeed();
		CVector ourSpeed = GetSpeed();
		*/
		CVector vehDistVec = nearVeh->GetPosition() - ped->GetPosition();
		if (IsBetterCarToTake(ped, nearVeh, vehDistVec, closestVehDist)) {

			foundVeh = nearVeh;
			closestVehDist = vehDistVec.Magnitude();
		}
	}
	return foundVeh;
}

static void
GetNewCarOffScreen(CPed *ped)
{
	CVector ourPos = ped->GetPosition();
	int closestNode = ThePaths.FindNodeClosestToCoors(ourPos, PATH_CAR, 20.0f);
	if (closestNode >= 0) {
		int16 colliding;
		CWorld::FindObjectsKindaColliding(
			ThePaths.m_pathNodes[closestNode].GetPosition(), 10.0f, true, &colliding, 2, nil, false, true, true, false, false);
		if (!colliding) {
			CZoneInfo zoneInfo;
			int chosenCarClass;
			CTheZones::GetZoneInfoForTimeOfDay(&ourPos, &zoneInfo);
			int chosenModel = CCarCtrl::ChooseModel(&zoneInfo, &ourPos, &chosenCarClass);
			CAutomobile *newVeh = new CAutomobile(chosenModel, RANDOM_VEHICLE);
			if (newVeh) {
			    newVeh->GetMatrix().GetPosition() = ThePaths.m_pathNodes[closestNode].GetPosition();
			    newVeh->GetMatrix().GetPosition().z += 4.0f;
				newVeh->SetHeading(DEGTORAD(200.0f));
				newVeh->SetStatus(STATUS_ABANDONED);
				PlaceStolenCar(ped, newVeh);
			}
		}
	}
}

static void
GetInAtFreeSeat(CPed *ped)
{
	bool foundSeat = false;
	FindFreePassengerDoor(ped, foundSeat);
	for (int i = 2; i < ped->m_carInObjective->m_nNumMaxPassengers; ++i) {
		if (!ped->m_carInObjective->pPassengers[i] && !(ped->m_carInObjective->m_nGettingInFlags & CAR_DOOR_FLAG_RF)) {
			ped->m_vehDoor = CAR_DOOR_RF;
			foundSeat = true;
		}
	}
	if (foundSeat) {
		ped->SetPosition(ped->GetPositionToOpenCarDoor(ped->m_carInObjective, ped->m_vehDoor));
		ped->SetEnterCar(ped->m_carInObjective, ped->m_vehDoor);
	}
}

static CVehicle *
FindCarToTravelWith(CPed *ped)
{
	float closestVehDist = SQR(60.0f);
	int16 lastVehicle;
	CEntity* vehicles[8];
	CWorld::FindObjectsInRange(ped->GetPosition(), 25.0f, true, &lastVehicle, 6, vehicles, false, true, false, false, false);
	CVehicle* foundVeh = nil;
	for (int i = 0; i < lastVehicle; i++) {
		CVehicle* nearVeh = (CVehicle*)vehicles[i];
		/*
		Not used.
		CVector vehSpeed = nearVeh->GetSpeed();
		CVector ourSpeed = GetSpeed();
		*/
		CVector vehDistVec = nearVeh->GetPosition() - ped->GetPosition();
		if (vehDistVec.MagnitudeSqr() < closestVehDist
			&& ped->m_pedInObjective->m_pMyVehicle != nearVeh)
		{
			foundVeh = nearVeh;
			closestVehDist = vehDistVec.MagnitudeSqr();
		}
	}
	return foundVeh;
}

static void
HuntInCar(CPed *ped, const CVector &distWithTarget)
{
	if (distWithTarget.Magnitude() >= 20.0f
		|| ped->m_pMyVehicle->m_vecMoveSpeed.MagnitudeSqr() >= sq(0.02f)) {
		StartToRamPlayer(ped);
	} else {
		bool targetHasVeh = ped->m_pedInObjective->bInVehicle;
		if (CanReachTargetOnFoot(ped, targetHasVeh)) {
			ped->m_pMyVehicle->AutoPilot.m_nCruiseSpeed = 0;
			ped->m_pMyVehicle->AutoPilot.m_nCarMission = MISSION_NONE;
			ped->SetObjective(OBJECTIVE_LEAVE_CAR, ped->m_pMyVehicle);
		}
	}
}

static void
GetCarToHuntWith(CPed *ped)
{
	if (ped->m_pMyVehicle) {
		ped->m_pMyVehicle->AutoPilot.m_nCruiseSpeed = 0;
		ped->SetObjective(OBJECTIVE_ENTER_CAR_AS_DRIVER, ped->m_pMyVehicle);
	} else {
		CVehicle *foundVeh = FindCarToHuntWith(ped);
		ped->m_pMyVehicle = foundVeh;
		if (ped->m_pMyVehicle) {
			ped->m_pMyVehicle->RegisterReference((CEntity **) &ped->m_pMyVehicle);
			ped->m_pMyVehicle->AutoPilot.m_nCruiseSpeed = 0;
			ped->SetObjective(OBJECTIVE_ENTER_CAR_AS_DRIVER, ped->m_pMyVehicle);
		} else if (!ped->GetIsOnScreen()) {
			GetNewCarOffScreen(ped);
		}
	}
}

static void
EnterCarAfterWaiting(CPed *ped)
{
	if (ped->m_objectiveTimer && ped->m_objectiveTimer < CTimer::GetTimeInMilliseconds()) {
		if (!ped->EnteringCar()) {
			GetInAtFreeSeat(ped);
		}
		ped->m_objectiveTimer = 0;
	}
}
static void
GetCarToTravelWith(CPed *ped)
{
	CVehicle *foundVeh = FindCarToTravelWith(ped);
	ped->m_pMyVehicle = foundVeh;
	if (ped->m_pMyVehicle) {
		ped->m_pMyVehicle->RegisterReference((CEntity **) &ped->m_pMyVehicle);
		ped->m_pMyVehicle->AutoPilot.m_nCruiseSpeed = 0;
		ped->SetObjective(OBJECTIVE_ENTER_CAR_AS_DRIVER, ped->m_pMyVehicle);
	}
}

static void
GoToChar(CPed *ped, const CVector &distWithTarget)
{
	float safeDistance = 2.0f;
	if (ped->m_pedInObjective->bInVehicle)
		safeDistance = 3.0f;

	float distWithTargetSc = distWithTarget.Magnitude();
	if (ped->m_nPedStateTimer < CTimer::GetTimeInMilliseconds()) {
		StayCloseToPed(ped, distWithTargetSc, safeDistance);
	}
}

static void
DriveToArea(CPed *ped, const CVector &distWithTarget)
{
	CCarAI::GetCarToGoToCoors(ped->m_pMyVehicle, &ped->m_nextRoutePointPos);
	CCarCtrl::RegisterVehicleOfInterest(ped->m_pMyVehicle);
	if (distWithTarget.MagnitudeSqr() < sq(20.0f)) {
		ped->m_pMyVehicle->AutoPilot.m_nCruiseSpeed = 0;
		ped->ForceStoredObjective(OBJECTIVE_GOTO_AREA_ANY_MEANS);
		ped->SetObjective(OBJECTIVE_LEAVE_CAR, ped->m_pMyVehicle);
	}
}

static bool
HuntsByCar(CPed *ped, const CVector &distWithTarget)
{
	if (LeavesPlayerToCops(ped)) {

		ped->SetObjective(OBJECTIVE_FLEE_ON_FOOT_TILL_SAFE);
		return true;
	}
	if (ped->InVehicle()) {
		HuntInCar(ped, distWithTarget);
		return true;
	}
	if (distWithTarget.Magnitude() > 30.0f && !ped->bKindaStayInSamePlace) {
		GetCarToHuntWith(ped);
		return true;
	}
	return false;
}

static bool
GivesUpRide(CPed *ped)
{
	if (!ped->bInVehicle && ped->m_carInObjective->m_nNumPassengers >= ped->m_carInObjective->m_nNumMaxPassengers) {
		GiveUpVehicle(ped);

		return true;
	}

	if (ped->m_prevObjective == OBJECTIVE_HAIL_TAXI && !((CAutomobile*)ped->m_carInObjective)->bTaxiLight) {
		ped->RestorePreviousObjective();
		ped->ClearObjective();
		ped->SetWanderPath(CGeneral::GetRandomNumber() & 7);
		ped->bIsRunning = false;
		return true;
	}
	return false;
}

static bool
TravelsByCar(CPed *ped, const CVector &distWithTarget)
{
	if (ped->InVehicle()) {
		DriveToArea(ped, distWithTarget);
		return true;
	}
	if (distWithTarget.Magnitude() > 30.0f) {
		if (ped->m_pMyVehicle) {
			ped->m_pMyVehicle->AutoPilot.m_nCruiseSpeed = 0;
		} else {
			GetCarToTravelWith(ped);
		}
		return true;
	}
	return false;
}

#ifdef VC_PED_PORTS
static void
DieInCar(CPed *ped)
{
	if (ped->m_pMyVehicle->IsBoat())
		ped->SetExitBoat(ped->m_pMyVehicle);
	else if (ped->m_pMyVehicle->bIsBus)
		ped->SetExitCar(ped->m_pMyVehicle, 0);
	else {
		eCarNodes doorNode = CAR_DOOR_LF;
		if (ped->m_pMyVehicle->pDriver != ped) {
			if (ped->m_pMyVehicle->pPassengers[0] == ped) {
				doorNode = CAR_DOOR_RF;
			} else if (ped->m_pMyVehicle->pPassengers[1] == ped) {
				doorNode = CAR_DOOR_LR;
			} else if (ped->m_pMyVehicle->pPassengers[2] == ped) {
				doorNode = CAR_DOOR_RR;
			}
		}
		ped->SetBeingDraggedFromCar(ped->m_pMyVehicle, doorNode, false);
	}
}
#endif

static void
LeaveCarOrFlee(CPed *ped)
{
	if (ped->InVehicle()) {
		if (ped->m_nPedState == PED_DRIVING)
			ped->SetObjective(OBJECTIVE_LEAVE_CAR, ped->m_pMyVehicle);
	} else if (ped->m_nPedState != PED_FLEE_ENTITY) {
		FleeFromChar(ped);
	}
}

static void
WalkToArea(CPed *ped, CVector &distWithTarget)
{
	if (MustLeaveCarToWalk(ped)) {
		ped->SetObjective(OBJECTIVE_LEAVE_CAR, ped->m_pMyVehicle);
	} else {
		GoToRoutePoint(ped, distWithTarget);
	}
}

static void
GoToIceCreamVan(CPed *ped)
{
	if (ped->m_carInObjective) {
		if (ped->m_nPedState != PED_FLEE_ENTITY && ped->m_nPedState != PED_BUY_ICECREAM)
			ped->SetSeekCar(ped->m_carInObjective, 0);
	} else {
		GiveUpVehicle(ped);
	}
}

static void
WalkInFormation(CPed *ped, const CVector &carOrOurPos, CVector &distWithTarget)
{
	if (ped->m_pedInObjective) {
		CVector posToGo = ped->GetFormationPosition();
		distWithTarget = posToGo - carOrOurPos;
		WalkAlongside(ped, posToGo, distWithTarget);
	} else {
		ped->SetObjective(OBJECTIVE_NONE);
	}
}

static void
GoToCharIfAny(CPed *ped, const CVector &distWithTarget)
{
	if (ped->m_pedInObjective) {
		GoToChar(ped, distWithTarget);
	} else {
		ped->SetObjective(OBJECTIVE_NONE);
	}
}

static bool
HuntsByCarIfAnyTarget(CPed *ped, const CVector &distWithTarget)
{
	if (ped->m_pedInObjective) {
		if (HuntsByCar(ped, distWithTarget))
			return true;
	} else {
		ped->ClearLookFlag();
		ped->bObjectiveCompleted = true;
	}
	return false;
}

static bool
FindOwnPosition(CPed *ped, CVector &carOrOurPos)
{
	if (ped->bInVehicle) {
		if (!ped->m_pMyVehicle) {
			ped->bInVehicle = false;
			return false;
		}
		carOrOurPos = ped->m_pMyVehicle->GetPosition();
	} else {
		carOrOurPos = ped->GetPosition();
	}
	return true;
}

static void
ClearObjectiveInTime(CPed *ped)
{
	if (CanClearObjective(ped)) {
		ped->ClearObjective();
		ped->bClearObjective = false;
	}
}

#ifdef VC_PED_PORTS
static bool
StaysInVehicle(CPed *ped)
{
	return ped->m_nPedState != PED_EXIT_CAR && ped->m_nPedState != PED_DRAG_FROM_CAR && ped->m_nPedState != PED_EXIT_TRAIN;
}

static void
DieInCarInTime(CPed *ped)
{
	if (CTimer::GetTimeInMilliseconds() > ped->m_leaveCarTimer) {
		if (ped->InVehicle()) {
			if (StaysInVehicle(ped)) {
				DieInCar(ped);
			}
		}
	}
}
#endif

static bool
GivesUpRideOrWaits(CPed *ped)
{
	if (ped->m_carInObjective) {
		if (GivesUpRide(ped))
			return true;
		EnterCarAfterWaiting(ped);
	}
	return false;
}

void
CPed::ProcessObjective(void)
{
	ClearObjectiveInTime(this);
	UpdateFromLeader();

	CVector carOrOurPos;
	CVector distWithTarget;

	if (!CanProcessObjective(this))
		return;

	if (!FindOwnPosition(this, carOrOurPos))
		return;


	FindDistanceToTarget(this, carOrOurPos, distWithTarget);

	switch (m_objective) {
		case OBJECTIVE_NONE:
		case OBJECTIVE_GUARD_AREA:
		case OBJECTIVE_FOLLOW_CAR_IN_CAR:
		case OBJECTIVE_FIRE_AT_OBJECT_FROM_VEHICLE:
		case OBJECTIVE_DESTROY_OBJECT:
		case OBJECTIVE_GOTO_AREA_IN_CAR:
		case OBJECTIVE_FOLLOW_CAR_ON_FOOT_WITH_OFFSET:
		case OBJECTIVE_SET_LEADER:
			break;
		case OBJECTIVE_WAIT_ON_FOOT:
			SetIdle();
			m_objective = OBJECTIVE_NONE;
			SetMoveState(PEDMOVE_STILL);
			break;
		case OBJECTIVE_FLEE_ON_FOOT_TILL_SAFE:
			FleeOnFoot(this);
			break;
		case OBJECTIVE_GUARD_SPOT:
			StandGuardAtSpot(distWithTarget);
			break;
		case OBJECTIVE_WAIT_IN_CAR:
			SetPedState(PED_DRIVING);
			break;
		case OBJECTIVE_WAIT_IN_CAR_THEN_GET_OUT:
			SetPedState(PED_DRIVING);
			break;
		case OBJECTIVE_KILL_CHAR_ANY_MEANS:
		{
			if (HuntsByCarIfAnyTarget(this, distWithTarget))
				break;
		}
		case OBJECTIVE_KILL_CHAR_ON_FOOT:
			if (!KillOnFoot(distWithTarget))
				return;
			break;
		case OBJECTIVE_FLEE_CHAR_ON_FOOT_TILL_SAFE:
		case OBJECTIVE_FLEE_CHAR_ON_FOOT_ALWAYS:
		{
			LeaveCarOrFlee(this);
			break;
		}
		case OBJECTIVE_GOTO_CHAR_ON_FOOT:
		{
			GoToCharIfAny(this, distWithTarget);
			break;
		}
		case OBJECTIVE_FOLLOW_CHAR_IN_FORMATION:
		{
			WalkInFormation(this, carOrOurPos, distWithTarget);
			break;
		}
		case OBJECTIVE_ENTER_CAR_AS_PASSENGER:
		{
			if (GivesUpRideOrWaits(this))
				break;
			// fall through
		}
		case OBJECTIVE_ENTER_CAR_AS_DRIVER:
			if (!EnterCarAsDriver(distWithTarget))
				return;
			break;
		case OBJECTIVE_DESTROY_CAR:
			DestroyCar(distWithTarget);
			break;
		case OBJECTIVE_GOTO_AREA_ANY_MEANS:
		{
			distWithTarget = m_nextRoutePointPos - GetPosition();
			distWithTarget.z = 0.0f;
			if (TravelsByCar(this, distWithTarget))
				break;
			// fall through
		}
		case OBJECTIVE_GOTO_AREA_ON_FOOT:
		case OBJECTIVE_RUN_TO_AREA:
		{
			WalkToArea(this, distWithTarget);

			break;
		}
		case OBJECTIVE_GUARD_ATTACK:
			GuardAgainstIntruder(distWithTarget);
			break;
		case OBJECTIVE_FOLLOW_ROUTE:
			FollowRoute(this);
			break;
		case OBJECTIVE_SOLICIT_VEHICLE:
			SolicitVehicle(this);
			break;
		case OBJECTIVE_HAIL_TAXI:
			HailTaxi(this);
			break;
		case OBJECTIVE_CATCH_TRAIN:
			CatchTrain();
			break;
		case OBJECTIVE_BUY_ICE_CREAM:
			GoToIceCreamVan(this);
			break;
		case OBJECTIVE_STEAL_ANY_CAR:
			StealAnyCar();
			break;
		case OBJECTIVE_MUG_CHAR:
			if (!MugVictim(distWithTarget))
				return;
			break;
		case OBJECTIVE_FLEE_CAR:
			if (CanFleeFromCar(this)) {
				RestorePreviousObjective();
				SetFlee(m_pMyVehicle, 6000);
				break;
			}
			// fall through
		case OBJECTIVE_LEAVE_CAR:
			LeaveCarWhenAllowed();
			break;
#ifdef VC_PED_PORTS
		case OBJECTIVE_LEAVE_CAR_AND_DIE:
		{
			DieInCarInTime(this);
			break;
		}
#endif
	}
	EndObjectiveIfOver(this);
}
