#include "common.h"
#include "ValueTable.h"
#include "main.h"
#include "Pools.h"
#include "Particle.h"
#include "RpAnimBlend.h"
#include "Bones.h"
#include "Ped.h"
#include "AnimBlendAssociation.h"
#include "Fire.h"
#include "DMAudio.h"
#include "General.h"
#include "VisibilityPlugins.h"
#include "HandlingMgr.h"
#include "Replay.h"
#include "Radar.h"
#include "PedPlacement.h"
#include "Shadows.h"
#include "Weather.h"
#include "ZoneCull.h"
#include "Population.h"
#include "Pad.h"
#include "Phones.h"
#include "TrafficLights.h"
#include "CopPed.h"
#include "Script.h"
#include "CarCtrl.h"
#include "Garages.h"
#include "WaterLevel.h"
#include "Timecycle.h"
#include "ParticleObject.h"
#include "Floater.h"
#include "Range2D.h"
#include "Wanted.h"
#include "SaveBuf.h"

static bool
IsIdleWithoutObjective(CPed *ped)
{
	return ped->m_objective == OBJECTIVE_NONE && ped->CharCreatedBy != MISSION_CHAR && ped->m_nPedState == PED_IDLE && !ped->IsPlayer();
}

static void
PayProstitute(CPed *prostitute, CVehicle *veh)
{
	if (veh->pDriver) {
		if (veh->pDriver->IsPlayer() && prostitute->CharCreatedBy == RANDOM_CHAR) {
			CWorld::Players[CWorld::PlayerInFocus].m_nNextSexMoneyUpdateTime = 0;
			CWorld::Players[CWorld::PlayerInFocus].m_nNextSexFrequencyUpdateTime = 0;
			CWorld::Players[CWorld::PlayerInFocus].m_pHooker = nil;
			CWorld::Players[CWorld::PlayerInFocus].m_nMoney -= 100;
			if (CWorld::Players[CWorld::PlayerInFocus].m_nMoney < 0)
				CWorld::Players[CWorld::PlayerInFocus].m_nMoney = 0;
		}
	}
}

static void
LeaveSeat(CPed *ped, CVehicle *veh)
{
	if (veh->pDriver == ped) {
		veh->RemoveDriver();
#ifndef FIX_BUGS // RemoveDriver does it anyway
		veh->SetStatus(STATUS_ABANDONED);
#endif
		if (veh->m_nDoorLock == CARLOCK_LOCKED_INITIALLY)
			veh->m_nDoorLock = CARLOCK_UNLOCKED;
		if (ped->m_nPedType == PEDTYPE_COP && veh->IsLawEnforcementVehicle())
			veh->ChangeLawEnforcerState(false);
	} else {
		veh->RemovePassenger(ped);
	}
}

static void
FleeFromCar(CPed *ped, CVehicle *veh)
{
	ped->bFleeAfterExitingCar = false;
	ped->SetFlee(veh->GetPosition(), 12000);
	ped->bUsePedNodeSeek = true;
	ped->m_pNextPathNode = nil;
	if (CGeneral::GetRandomNumber() & 1 || ped->m_pedStats->m_fear > 70) {
		ped->SetMoveState(PEDMOVE_SPRINT);
		ped->Say(SOUND_PED_FLEE_SPRINT);
	} else {
		ped->SetMoveState(PEDMOVE_RUN);
		ped->Say(SOUND_PED_FLEE_RUN);
	}
}

static bool
WillStealCarBack(CPed *ped)
{
	return !(CGeneral::GetRandomNumber() & 1)
		&& ped->m_nPedType != PEDTYPE_COP
		&& (!ped->m_pedInObjective->IsPlayer() || !CTheScripts::IsPlayerOnAMission());
}

static void
GoAfterCarJacker(CPed *ped, CVehicle *veh)
{
	if (ped->m_pedInObjective) {
		if (WillStealCarBack(ped)) {
			ped->ClearObjective();
			ped->SetObjective(OBJECTIVE_ENTER_CAR_AS_DRIVER, veh);
		}
		ped->m_leaveCarTimer = CTimer::GetTimeInMilliseconds() + 1500;
	}
	int waitTime = 1500;
	ped->SetWaitState(WAITSTATE_PLAYANIM_COWER, &waitTime);
	ped->SetMoveState(PEDMOVE_RUN);
}

static void
WanderAwayFromCar(CPed *ped)
{
	ped->SetWanderPath(CGeneral::GetRandomNumberInRange(0.0f, 8.0f));
	ped->bWanderPathAfterExitingCar = false;
	if (ped->m_nPedType == PEDTYPE_PROSTITUTE)
		ped->SetObjectiveTimer(30000);
	ped->m_nLastPedState = PED_NONE;
}

static void
ChooseWhatToDoOutside(CPed *ped, CVehicle *veh, bool &startedToRun)
{
	if (ped->bFleeAfterExitingCar && veh) {
		FleeFromCar(ped, veh);
		startedToRun = true;

		// This is not a good way to do this...
		ped->m_nLastPedState = PED_WANDER_PATH;

	} else if (ped->bWanderPathAfterExitingCar) {
		WanderAwayFromCar(ped);

	} else if (ped->bGonnaKillTheCarJacker) {

		// Kill objective is already given at this point.
		ped->bGonnaKillTheCarJacker = false;
		GoAfterCarJacker(ped, veh);
		startedToRun = true;
	} else if (IsIdleWithoutObjective(ped)) {
		ped->SetWanderPath(CGeneral::GetRandomNumberInRange(0.0f, 8.0f));
	}
}

static bool
IsUprightBus(CVehicle *veh)
{
	return veh->bIsBus && !veh->IsUpsideDown() && !veh->IsOnItsSide();
}

static void
LeaveVehicle(CPed *ped, CVehicle *veh)
{
	if (ped->m_nPedType == PEDTYPE_PROSTITUTE) {
		PayProstitute(ped, veh);
	}
	veh->m_nGettingOutFlags &= ~GetCarDoorFlag(ped->m_vehDoor);
	LeaveSeat(ped, veh);

	if (IsUprightBus(veh)) {
		float angleAfterExit;
		if (ped->m_vehDoor == CAR_DOOR_LF) {
			angleAfterExit = HALFPI + veh->GetForward().Heading();
		} else {
			angleAfterExit = veh->GetForward().Heading() - HALFPI;
		}
		ped->SetHeading(angleAfterExit);
		ped->m_fRotationDest = angleAfterExit;
		ped->m_fRotationCur = angleAfterExit;
		if (!ped->bBusJacked)
			ped->SetMoveState(PEDMOVE_WALK);
	}
	if (CGarages::IsPointWithinAnyGarage(ped->GetPosition()))
		veh->bLightsOn = false;
}

static void
WalkOnAfterExit(CPed *ped, bool startedToRun)
{
	// It's a shame...
#ifdef FIX_BUGS
	int createdBy = ped->CharCreatedBy;
#else
	int createdBy = !ped->CharCreatedBy;
#endif

	if (createdBy == MISSION_CHAR && !startedToRun)
		ped->SetMoveState(PEDMOVE_WALK);
}

static void
EndLeaveCarObjective(CPed *ped)
{
	if (ped->m_objective == OBJECTIVE_LEAVE_CAR)
		ped->RestorePreviousObjective();
#ifdef VC_PED_PORTS
	else if (ped->m_objective == OBJECTIVE_LEAVE_CAR_AND_DIE) {
		ped->m_fHealth = 0.0f;
		ped->SetDie(ANIM_STD_HIT_FLOOR, 4.0f, 0.5f);
	}
#endif
}

static void
FallFromJackedBus(CPed *ped)
{
	if (ped->bBusJacked) {
		ped->SetFall(1500, ANIM_STD_HIGHIMPACT_BACK, false);
		ped->bBusJacked = false;
	}
}

static bool
LacksRoomToLeaveCar(CPed *ped, CVehicle *veh)
{
	return veh && veh->IsCar() && !veh->IsRoomForPedToLeaveCar(ped->m_vehDoor, nil);
}

static void
ActAfterExit(CPed *ped, CVehicle *&veh, bool &startedToRun)
{
	if (ped->m_nPedType == PEDTYPE_COP)
		ped->SetIdle();
	else
		ped->RestorePreviousState();

	veh = ped->m_pMyVehicle;
	ChooseWhatToDoOutside(ped, veh, startedToRun);
}

static void
StandOutsideCar(CPed *ped, CAnimBlendAssociation *animAssoc)
{
	if (animAssoc)
		animAssoc->blendDelta = -1000.0f;

	ped->RestartNonPartialAnims();
	ped->m_pVehicleAnim = nil;
	CVector posFromZ = ped->GetPosition();
	CPedPlacement::FindZCoorForPed(&posFromZ);
	ped->m_vecMoveSpeed = CVector(0.0f, 0.0f, 0.0f);
	ped->SetPosition(posFromZ);
	CVehicle *veh = ped->m_pMyVehicle;
	if (veh) {
		LeaveVehicle(ped, veh);
	}
}

void
CPed::PedSetOutCarCB(CAnimBlendAssociation *animAssoc, void *arg)
{
	CPed *ped = (CPed*)arg;

	CVehicle *veh = ped->m_pMyVehicle;

	bool startedToRun = false;
	ped->bUsesCollision = true;
	ped->m_actionX = 0.0f;
	ped->m_actionY = 0.0f;
	ped->bVehExitWillBeInstant = false;
	if (veh && veh->IsBoat())
		ped->ApplyMoveSpeed();

	EndLeaveCarObjective(ped);

	ped->bInVehicle = false;
	if (LacksRoomToLeaveCar(ped, veh)) {
		ped->PositionPedOutOfCollision();
	}

	if (ped->m_nPedState == PED_EXIT_CAR) {
		ActAfterExit(ped, veh, startedToRun);
	}
#ifdef VC_PED_PORTS
	else {
		ped->m_nPedState = PED_IDLE;
	}
#endif

	StandOutsideCar(ped, animAssoc);

	if (ped->IsPlayer())
		AudioManager.PlayerJustLeftCar();

	ped->ReplaceWeaponWhenExitingVehicle();

	ped->bOnBoat = false;
	FallFromJackedBus(ped);
	ped->m_nStoredMoveState = PEDMOVE_NONE;
	if (!ped->IsPlayer()) {
		WalkOnAfterExit(ped, startedToRun);
	}
}

static void
PlayGetUpAfterDrag(CPed *ped, CAnimBlendAssociation *dragAssoc, CAnimBlendAssociation *quickJackedAssoc)
{
	if (quickJackedAssoc) {
		dragAssoc->SetDeleteCallback(CPed::PedSetQuickDraggedOutCarPositionCB, ped);
	} else {
		dragAssoc->SetDeleteCallback(CPed::PedSetDraggedOutCarPositionCB, ped);
		if (ped->CanSetPedState())
			CAnimManager::BlendAnimation(ped->GetClump(), ASSOCGRP_STD, ANIM_STD_GET_UP, 1000.0f);
	}
}

static void
LeaveSeatAfterDrag(CPed *ped, CVehicle *vehicle)
{
	if (vehicle->pDriver == ped) {
		vehicle->RemoveDriver();
		if (vehicle->m_nDoorLock == CARLOCK_LOCKED_INITIALLY)
			vehicle->m_nDoorLock = CARLOCK_UNLOCKED;

		if (ped->m_nPedType == PEDTYPE_COP && vehicle->IsLawEnforcementVehicle())
			vehicle->ChangeLawEnforcerState(false);
	} else {
		vehicle->RemovePassenger(ped);
	}
}

void
CPed::PedSetDraggedOutCarCB(CAnimBlendAssociation *dragAssoc, void *arg)
{
	CAnimBlendAssociation *quickJackedAssoc;
	CVehicle *vehicle; 
	CPed *ped = (CPed*)arg;

	quickJackedAssoc = RpAnimBlendClumpGetAssociation(ped->GetClump(), ANIM_STD_QUICKJACKED);
	if (ped->m_nPedState != PED_ARRESTED) {
		ped->m_nLastPedState = PED_NONE;
		if (dragAssoc)
			dragAssoc->blendDelta = -1000.0f;
	}
	ped->RestartNonPartialAnims();
	ped->m_pVehicleAnim = nil;
	ped->m_pSeekTarget = nil;
	vehicle = ped->m_pMyVehicle;

	if (vehicle) {
		vehicle->m_nGettingOutFlags &= ~GetCarDoorFlag(ped->m_vehDoor);

		LeaveSeatAfterDrag(ped, vehicle);
	}
	ped->bInVehicle = false;
	if (ped->IsPlayer())
		AudioManager.PlayerJustLeftCar();

#ifdef VC_PED_PORTS
	if (ped->m_objective == OBJECTIVE_LEAVE_CAR_AND_DIE) {
		dragAssoc->SetDeleteCallback(PedSetDraggedOutCarPositionCB, ped);
		ped->m_fHealth = 0.0f;
		ped->SetDie(ANIM_STD_HIT_FLOOR, 1000.0f, 0.5f);
		return;
	}
#endif

	PlayGetUpAfterDrag(ped, dragAssoc, quickJackedAssoc);

	ped->ReplaceWeaponWhenExitingVehicle();

	ped->m_nStoredMoveState = PEDMOVE_NONE;
	ped->bVehExitWillBeInstant = false;
}

static bool
IsRandomPedStealingCar(CPed *ped)
{
	return ped->m_objective == OBJECTIVE_ENTER_CAR_AS_DRIVER && ped->CharCreatedBy == RANDOM_CHAR
			&& ped != FindPlayerPed() && ped->m_nPedType != PEDTYPE_EMERGENCY;
}

static bool
IsPlayerInOrdinaryCar(CPed *ped, CVehicle *veh)
{
	return ped->IsPlayer() && !CCarCtrl::IsThisVehicleInteresting(veh) && veh->VehicleCreatedBy != MISSION_VEHICLE;
}

static void
StartServiceInCar(CPed *prostitute, CVehicle *veh)
{
	if (veh->pDriver) {
		if (veh->pDriver->IsPlayer() && prostitute->CharCreatedBy == RANDOM_CHAR) {
			CWorld::Players[CWorld::PlayerInFocus].m_nSexFrequency = 1000;
			CWorld::Players[CWorld::PlayerInFocus].m_nNextSexMoneyUpdateTime = CTimer::GetTimeInMilliseconds() + 1000;
			CWorld::Players[CWorld::PlayerInFocus].m_nNextSexFrequencyUpdateTime = CTimer::GetTimeInMilliseconds() + 3000;
			CWorld::Players[CWorld::PlayerInFocus].m_pHooker = (CCivilianPed*)prostitute;
		}
	}
}

static void
TakeWheelOfBoat(CPed *ped, CVehicle *veh)
{
	if (ped->IsPlayer()) {
#if defined VC_PED_PORTS || defined FIX_BUGS
		CCarCtrl::RegisterVehicleOfInterest(veh);
#endif
		if (veh->GetStatus() == STATUS_SIMPLE) {
			veh->m_vecMoveSpeed = CVector(0.0f, 0.0f, -0.00001f);
			veh->m_vecTurnSpeed = CVector(0.0f, 0.0f, 0.0f);
		}
		veh->SetStatus(STATUS_PLAYER);
		AudioManager.PlayerJustGotInCar();
	}
	veh->SetDriver(ped);
	if (!veh->bEngineOn)
		veh->bEngineOn = true;

	ped->SetPedState(PED_DRIVING);
	ped->StopNonPartialAnims();
}

static void
StopSimpleCar(CVehicle *veh)
{
	if (veh->GetStatus() == STATUS_SIMPLE) {
		veh->m_vecMoveSpeed = CVector(0.0f, 0.0f, 0.0f);
		veh->m_vecTurnSpeed = CVector(0.0f, 0.0f, 0.0f);
	}
}

static void
TakeOverCar(CPed *ped, CVehicle *veh)
{
	if (ped->IsPlayer()) {
		if (ped->m_objective == OBJECTIVE_ENTER_CAR_AS_DRIVER) {
			StopSimpleCar(veh);
			veh->SetStatus(STATUS_PLAYER);
		}
		AudioManager.PlayerJustGotInCar();
	} else if (ped->m_objective == OBJECTIVE_ENTER_CAR_AS_DRIVER) {
		StopSimpleCar(veh);
		veh->SetStatus(STATUS_PHYSICS);
	}
}

static void
SendOutPassengers(CVehicle *veh)
{
	for (int i = 0; i < veh->m_nNumMaxPassengers; ++i) {
		CPed *passenger = veh->pPassengers[i];
		if (passenger && passenger->CharCreatedBy == RANDOM_CHAR) {
			passenger->SetObjective(OBJECTIVE_LEAVE_CAR, veh);
#ifdef VC_PED_PORTS
			passenger->m_leaveCarTimer = CTimer::GetTimeInMilliseconds();
#endif
		}
	}
}

static bool
IsFinishedInCar(eObjective objective)
{
	return objective == OBJECTIVE_RUN_TO_AREA || objective == OBJECTIVE_GOTO_CHAR_ON_FOOT || objective == OBJECTIVE_KILL_CHAR_ON_FOOT;
}

static void
ForgetFinishedObjective(CPed *ped)
{
	if (IsFinishedInCar(ped->m_prevObjective))
		ped->m_prevObjective = OBJECTIVE_NONE;

	ped->RestorePreviousObjective();
}

static void
TakePassengerSeat(CPed *ped, CVehicle *veh)
{
	if (veh->bIsBus) {
		veh->AddPassenger(ped);
	} else {
		switch (ped->m_vehDoor) {
			case CAR_DOOR_RF:
				veh->AddPassenger(ped, 0);
				break;
			case CAR_DOOR_RR:
				veh->AddPassenger(ped, 2);
				break;
			case CAR_DOOR_LR:
				veh->AddPassenger(ped, 1);
				break;
			default:
				veh->AddPassenger(ped);
			break;
		}
	}
}

static void
TakeCarOutOfService(CVehicle *car)
{
	if (car->bIsAmbulanceOnDuty) {
		car->bIsAmbulanceOnDuty = false;
		--CCarCtrl::NumAmbulancesOnDuty;
	}
	if (car->bIsFireTruckOnDuty) {
		car->bIsFireTruckOnDuty = false;
		--CCarCtrl::NumFiretrucksOnDuty;
	}
}

static void
DriveOffInStolenCar(CVehicle *veh)
{
	CCarCtrl::JoinCarWithRoadSystem(veh);
	veh->AutoPilot.m_nCarMission = MISSION_CRUISE;
	veh->AutoPilot.m_nTempAction = TEMPACT_NONE;
	veh->AutoPilot.m_nDrivingStyle = DRIVINGSTYLE_AVOID_CARS;
	veh->AutoPilot.m_nCruiseSpeed = 25;
}

static void
ClaimCarForPlayer(CPed *ped, CVehicle *veh)
{
	CCarCtrl::RegisterVehicleOfInterest(veh);

	if (!veh->bHasBeenOwnedByPlayer && veh->VehicleCreatedBy != MISSION_VEHICLE)
		CEventList::RegisterEvent(EVENT_STEAL_CAR, { EVENT_ENTITY_VEHICLE, veh }, ped, 1500);

	veh->bHasBeenOwnedByPlayer = true;
}

static void
PlaySitAnimation(CPed *ped, CVehicle *veh)
{
	if (veh->pDriver == ped) {
		if (veh->bLowVehicle) {
			ped->m_pVehicleAnim = CAnimManager::BlendAnimation(ped->GetClump(),	ASSOCGRP_STD, ANIM_STD_CAR_SIT_LO, 100.0f);
		} else {
			ped->m_pVehicleAnim = CAnimManager::BlendAnimation(ped->GetClump(), ASSOCGRP_STD, ANIM_STD_CAR_SIT, 100.0f);
		}
	} else if (veh->bLowVehicle) {
		ped->m_pVehicleAnim = CAnimManager::BlendAnimation(ped->GetClump(), ASSOCGRP_STD, ANIM_STD_CAR_SIT_P_LO, 100.0f);
	} else {
		ped->m_pVehicleAnim = CAnimManager::BlendAnimation(ped->GetClump(), ASSOCGRP_STD, ANIM_STD_CAR_SIT_P, 100.0f);
	}
}

static void
BecomePassenger(CPed *ped, CVehicle *veh)
{
	TakePassengerSeat(ped, veh);
	ped->SetPedState(PED_DRIVING);
	ForgetFinishedObjective(ped);
#ifdef VC_PED_PORTS
	if(veh->pDriver && ped->CharCreatedBy == RANDOM_CHAR)
		veh->AutoPilot.m_nCruiseSpeed = 17;
#endif
}

#ifdef VC_PED_PORTS
static void
TakeOutLeavingDriver(CVehicle *veh, CPed *driver)
{
	if (driver->CharCreatedBy == MISSION_CHAR) {
		CPed::PedSetOutCarCB(nil, veh->pDriver);
		if (driver->m_pMyVehicle) {
			driver->PositionPedOutOfCollision();
		} else {
			driver->m_pMyVehicle = veh;
			driver->PositionPedOutOfCollision();
			driver->m_pMyVehicle = nil;
		}
		veh->pDriver = nil;
	} else {
		driver->SetDead();
		driver->FlagToDestroyWhenNextProcessed();
		veh->pDriver = nil;
	}
}
#endif

static void
TakeCarOffDuty(CVehicle *veh)
{
	if (veh->VehicleCreatedBy == PARKED_VEHICLE) {
		veh->VehicleCreatedBy = RANDOM_VEHICLE;
		++CCarCtrl::NumRandomCars;
		--CCarCtrl::NumParkedCars;
	}
	if (veh->bIsAmbulanceOnDuty) {
		veh->bIsAmbulanceOnDuty = false;
		--CCarCtrl::NumAmbulancesOnDuty;
	}
	if (veh->bIsFireTruckOnDuty) {
		veh->bIsFireTruckOnDuty = false;
		--CCarCtrl::NumFiretrucksOnDuty;
	}
}

static void
BecomeDriver(CPed *ped, CVehicle *veh)
{
	veh->SetDriver(ped);
	TakeCarOffDuty(veh);
	if (ped->m_nPedType == PEDTYPE_COP && veh->IsLawEnforcementVehicle())
		veh->ChangeLawEnforcerState(true);

	if (!veh->bEngineOn) {
		veh->bEngineOn = true;
		DMAudio.PlayOneShot(veh->m_audioEntityId, SOUND_CAR_ENGINE_START, 1.0f);
	}
	if (IsRandomPedStealingCar(ped)) {

		DriveOffInStolenCar(veh);
	}
	ped->SetPedState(PED_DRIVING);
	if (ped->m_objective == OBJECTIVE_ENTER_CAR_AS_DRIVER) {

		ForgetFinishedObjective(ped);
	}
}

static const ValueRow<eObjective, bool> KeptObjectives[] = {
	{ OBJECTIVE_KILL_CHAR_ON_FOOT, true },
	{ OBJECTIVE_KILL_CHAR_ANY_MEANS, true },
	{ OBJECTIVE_LEAVE_CAR, true },
	{ OBJECTIVE_FOLLOW_CAR_IN_CAR, true },
	{ OBJECTIVE_GOTO_AREA_ANY_MEANS, true },
	{ OBJECTIVE_GOTO_AREA_ON_FOOT, true },
	{ OBJECTIVE_RUN_TO_AREA, true },
};

static bool
KeepsItsObjective(CPed *ped)
{
	return FindValue<eObjective, bool>(KeptObjectives, ped->m_objective, false);
}

static void
ForgetObjectiveOfEntering(CPed *ped)
{
	if (!KeepsItsObjective(ped))
		ped->SetObjective(OBJECTIVE_NONE);
}

static void
EndGettingIn(CPed *ped, CVehicle *veh)
{
	if (veh->m_nNumGettingIn)
		--veh->m_nNumGettingIn;

	if (ped->IsPlayer() && ((CPlayerPed*)ped)->m_bAdrenalineActive)
		((CPlayerPed*)ped)->ClearAdrenaline();
}

static void
FreeCarDoor(CPed *ped, CVehicle *veh)
{
	veh->m_nGettingInFlags &= ~GetCarDoorFlag(ped->m_vehDoor);

	if (veh->bIsBus && !veh->m_nGettingInFlags)
		((CAutomobile*)veh)->SetBusDoorTimer(1000, 1);
}

static void
PrepareCarForPed(CPed *ped, CVehicle *veh)
{
	if (ped->m_pVehicleAnim)
		ped->m_pVehicleAnim->blendDelta = -1000.0f;

	ped->bDoBloodyFootprints = false;
	if (veh->m_nAlarmState == -1)
		veh->m_nAlarmState = 15000;
}

static bool
IsTakingWheel(CPed *ped)
{
	return ped->m_objective == OBJECTIVE_ENTER_CAR_AS_DRIVER || ped->m_nPedState == PED_CARJACK;
}

static bool
HasCarJacked(CPed *ped)
{
	return ped->m_objective == OBJECTIVE_ENTER_CAR_AS_DRIVER
#if defined VC_PED_PORTS || defined FIX_BUGS
		|| ped->m_nPedState == PED_CARJACK
#endif
		;
}

static void
EndCarJacking(CPed *ped, CVehicle *veh)
{
	if (HasCarJacked(ped))
		veh->bIsBeingCarJacked = false;
}

static void
ClaimCarIfOrdinary(CPed *ped, CVehicle *veh)
{
#ifndef FIX_BUGS
	if (IsPlayerInOrdinaryCar(ped, veh)) {
#else
	if (ped->IsPlayer() && veh->VehicleCreatedBy != MISSION_VEHICLE) {
#endif
		ClaimCarForPlayer(ped, veh);
	}
}

#ifdef VC_PED_PORTS
static bool
IsLeavingDriverInTheWay(CPed *ped, CPed *driver, CVehicle *veh)
{
	return driver && driver->m_nPedState == PED_DRIVING && !veh->bIsBus && driver->m_objective == OBJECTIVE_LEAVE_CAR
		&& (ped->m_objective == OBJECTIVE_ENTER_CAR_AS_DRIVER || ped->m_nPedState == PED_CARJACK);
}
#endif

static void
TakeSeat(CPed *ped, CVehicle *veh)
{
	if (IsTakingWheel(ped)) {
		BecomeDriver(ped, veh);

	} else if (ped->m_objective == OBJECTIVE_ENTER_CAR_AS_PASSENGER) {
		BecomePassenger(ped, veh);
	}
}

#if !defined VC_PED_PORTS && !defined FIX_BUGS
static void
EnterAsPassenger(CPed *ped, CVehicle *veh)
{
	if (ped->m_nPedState == PED_CARJACK) {
		veh->AddPassenger(ped, 0);
		ped->SetPedState(PED_DRIVING);
		ped->RestorePreviousObjective();
		ped->SetObjective(OBJECTIVE_LEAVE_CAR, veh);
	} else if (veh->pDriver && ped->CharCreatedBy == RANDOM_CHAR) {
		veh->AutoPilot.m_nCruiseSpeed = 17;
	}
}
#endif

#ifdef VC_PED_PORTS
static bool
MustQuitForDriver(CPed *ped, CPed *driver)
{
	return !ped->IsPlayer() && (ped->CharCreatedBy != MISSION_CHAR || driver->IsPlayer());
}
#endif

static void
StartRide(CPed *ped, CVehicle *veh)
{
	if (ped->m_nPedType == PEDTYPE_PROSTITUTE) {
		StartServiceInCar(ped, veh);
	}
	EndCarJacking(ped, veh);

	EndGettingIn(ped, veh);
}

static void
SitDown(CPed *ped, CVehicle *veh)
{
	PlaySitAnimation(ped, veh);
	
	ped->StopNonPartialAnims();
	if (veh->bIsBus)
		ped->bRenderPedInCar = false;
}

static bool
CannotRide(CPed *ped)
{
	return !ped->IsNotInWreckedVehicle() || ped->DyingOrDead();
}

static void
ClearSeatsForPed(CPed *ped, CVehicle *veh)
{
	if (ped->m_objective == OBJECTIVE_ENTER_CAR_AS_DRIVER) {
		SendOutPassengers(veh);
	}
	// This shouldn't happen at all. Passengers can't enter with PED_CARJACK. Even though they did, we shouldn't call AddPassenger in here and SetDriver in below.
#if !defined VC_PED_PORTS && !defined FIX_BUGS
	else if (ped->m_objective == OBJECTIVE_ENTER_CAR_AS_PASSENGER) {
		EnterAsPassenger(ped, veh);
	}
#endif
}

void
CPed::PedSetInCarCB(CAnimBlendAssociation *animAssoc, void *arg)
{
	CPed *ped = (CPed*)arg;

	CVehicle *veh = ped->m_pMyVehicle;

	// Pointless code
	if (!veh)
		return;

#ifdef VC_PED_PORTS
	// Situation of entering car as a driver while there is already a driver exiting atm.
	CPed *driver = veh->pDriver;
	if (IsLeavingDriverInTheWay(ped, driver, veh)) {

		if (MustQuitForDriver(ped, driver)) {
			ped->QuitEnteringCar();
			return;
		}
		TakeOutLeavingDriver(veh, driver);
	}
#endif

	if (CannotRide(ped))
		return;

	ped->bInVehicle = true;
	StartRide(ped, veh);

	if (veh->IsBoat()) {
		TakeWheelOfBoat(ped, veh);
		return;
	}

	PrepareCarForPed(ped, veh);

	TakeOverCar(ped, veh);
	
	ClearSeatsForPed(ped, veh);

	TakeSeat(ped, veh);

	FreeCarDoor(ped, veh);

	ForgetObjectiveOfEntering(ped);

	SitDown(ped, veh);

	// FIX: RegisterVehicleOfInterest not just registers the vehicle, but also updates register time. So remove the IsThisVehicleInteresting check.
	ClaimCarIfOrdinary(ped, veh);
	ped->bChangedSeat = true;
}

static bool
IsMovingInCar(CPed *ped)
{
	return RpAnimBlendClumpGetAssociation(ped->GetClump(), ANIM_STD_CAR_GET_IN_LHS)
		|| RpAnimBlendClumpGetAssociation(ped->GetClump(), ANIM_STD_CAR_GET_IN_LO_LHS)
		|| RpAnimBlendClumpGetAssociation(ped->GetClump(), ANIM_STD_CAR_CLOSE_DOOR_LHS)
		|| RpAnimBlendClumpGetAssociation(ped->GetClump(), ANIM_STD_CAR_CLOSE_DOOR_LO_LHS)
		|| RpAnimBlendClumpGetAssociation(ped->GetClump(), ANIM_STD_CAR_SHUFFLE_RHS)
		|| RpAnimBlendClumpGetAssociation(ped->GetClump(), ANIM_STD_CAR_SHUFFLE_LO_RHS);
}

static bool
IsMovingInVanOrCoach(CPed *ped)
{
	return RpAnimBlendClumpGetAssociation(ped->GetClump(), ANIM_STD_VAN_CLOSE_DOOR_REAR_LHS)
		|| RpAnimBlendClumpGetAssociation(ped->GetClump(), ANIM_STD_VAN_CLOSE_DOOR_REAR_RHS)
		|| RpAnimBlendClumpGetAssociation(ped->GetClump(), ANIM_STD_VAN_GET_IN_REAR_LHS)
		|| RpAnimBlendClumpGetAssociation(ped->GetClump(), ANIM_STD_VAN_GET_IN_REAR_RHS)
		|| RpAnimBlendClumpGetAssociation(ped->GetClump(), ANIM_STD_COACH_GET_IN_LHS)
		|| RpAnimBlendClumpGetAssociation(ped->GetClump(), ANIM_STD_COACH_GET_IN_RHS);
}

static bool
IsChangingSeat(CPed *ped)
{
	return IsMovingInCar(ped) || IsMovingInVanOrCoach(ped);
}

static CVector
GetSeatPosition(CPed *ped, CVehicleModelInfo *vehModel)
{
	CVector seatPos;
	if (ped->m_pMyVehicle->pDriver == ped) {
		seatPos = vehModel->GetFrontSeatPosn();
		if (!ped->m_pMyVehicle->IsBoat() && ped->m_pMyVehicle->m_vehType != VEHICLE_TYPE_BIKE)
			seatPos.x = -seatPos.x;

	} else if (ped->m_pMyVehicle->pPassengers[0] == ped) {
		seatPos = vehModel->GetFrontSeatPosn();
	} else if (ped->m_pMyVehicle->pPassengers[1] == ped) {
		seatPos = vehModel->m_positions[CAR_POS_BACKSEAT];
		seatPos.x = -seatPos.x;
	} else if (ped->m_pMyVehicle->pPassengers[2] == ped) {
		seatPos = vehModel->m_positions[CAR_POS_BACKSEAT];
	} else {
		seatPos = vehModel->GetFrontSeatPosn();
	}
	return seatPos;
}

static void
TurnToSeatInVan(CPed *ped, CMatrix &newMat)
{
	CMatrix tempMat;
	if (ped->m_pMyVehicle->pPassengers[1] == ped) {
		ped->m_fRotationCur = ped->m_pMyVehicle->GetForward().Heading() - HALFPI;
		tempMat.SetTranslate(0.0f, 0.0f, 0.0f);
		tempMat.RotateZ(-HALFPI);
		newMat = newMat * tempMat;
	} else if (ped->m_pMyVehicle->pPassengers[2] == ped) {
		ped->m_fRotationCur = ped->m_pMyVehicle->GetForward().Heading() + HALFPI;
		tempMat.SetTranslate(0.0f, 0.0f, 0.0f);
		tempMat.RotateZ(HALFPI);
		newMat = newMat * tempMat;
	} else {
		ped->m_fRotationCur = ped->m_pMyVehicle->GetForward().Heading();
	}
}

void
CPed::SetPedPositionInCar(void)
{
	if (CReplay::IsPlayingBack())
		return;

	if (bChangedSeat) {
		if (IsChangingSeat(this)) {
			LineUpPedWithCar(LINE_UP_TO_CAR_START);
			bChangedSeat = false;
			return;
		}
	}
	CVehicleModelInfo *vehModel = (CVehicleModelInfo *)CModelInfo::GetModelInfo(m_pMyVehicle->GetModelIndex());
	CMatrix newMat(m_pMyVehicle->GetMatrix());
	CVector seatPos = GetSeatPosition(this, vehModel);
	newMat.GetPosition() += Multiply3x3(newMat, seatPos);
	// Already done below (SetTranslate(0.0f, 0.0f, 0.0f))
	// tempMat.SetUnity();

	// Rear seats on vans don't face to front, so rotate them HALFPI.
	if (m_pMyVehicle->bIsVan) {
		TurnToSeatInVan(this, newMat);
	} else {
		m_fRotationCur = m_pMyVehicle->GetForward().Heading();
	}
	SetMatrix(newMat);
}

static void
ClaimFreeSeat(CPed *ped, CVehicle *car)
{
	for (int i = 0; i < 4; i++) {
		if (!car->pPassengers[i]) {
			car->pPassengers[i] = ped;
			car->pPassengers[i]->RegisterReference((CEntity **) &car->pPassengers[i]);
			break;
		}
	}
}

void
CPed::WarpPedIntoCar(CVehicle *car)
{
	bInVehicle = true;
	m_pMyVehicle = car;
	m_pMyVehicle->RegisterReference((CEntity **) &m_pMyVehicle);
	m_carInObjective = car;
	m_carInObjective->RegisterReference((CEntity **) &m_carInObjective);
	SetPedState(PED_DRIVING);
	bUsesCollision = false;
	bIsInTheAir = false;
	bVehExitWillBeInstant = true;
	if (m_objective == OBJECTIVE_ENTER_CAR_AS_DRIVER) {
		car->SetDriver(this);
		car->pDriver->RegisterReference((CEntity **) &car->pDriver);

	} else if (m_objective == OBJECTIVE_ENTER_CAR_AS_PASSENGER) {
		ClaimFreeSeat(this, car);
	} else
		return;

	if (IsPlayer()) {
		car->SetStatus(STATUS_PLAYER);
		AudioManager.PlayerJustGotInCar();
		CCarCtrl::RegisterVehicleOfInterest(car);
	} else {
		car->SetStatus(STATUS_PHYSICS);
	}

	CWorld::Remove(this);
	SetPosition(car->GetPosition());
	CWorld::Add(this);

	TakeCarOutOfService(car);
	if (!car->bEngineOn) {
		car->bEngineOn = true;
		DMAudio.PlayOneShot(car->m_audioEntityId, SOUND_CAR_ENGINE_START, 1.0f);
	}

#ifdef VC_PED_PORTS
	RpAnimBlendClumpSetBlendDeltas(GetClump(), ASSOC_PARTIAL, -1000.0f);

	// VC uses AddInCarAnims but we don't have that
	m_pVehicleAnim = CAnimManager::BlendAnimation(GetClump(), ASSOCGRP_STD, car->GetDriverAnim(), 100.0f);
	RemoveWeaponWhenEnteringVehicle();
#else
	if (car->IsBoat()) {
#ifndef FIX_BUGS
		m_pVehicleAnim = CAnimManager::BlendAnimation(GetClump(), ASSOCGRP_STD, ANIM_STD_BOAT_DRIVE, 100.0f);
#else
		m_pVehicleAnim = CAnimManager::BlendAnimation(GetClump(), ASSOCGRP_STD, car->GetDriverAnim(), 100.0f);
#endif
		CWeaponInfo *ourWeapon = CWeaponInfo::GetWeaponInfo(GetWeapon()->m_eWeaponType);
		RemoveWeaponModel(ourWeapon->m_nModelId);
	} else {
		// Because we can use Uzi for drive by
		RemoveWeaponWhenEnteringVehicle();

		if (car->bLowVehicle)
			m_pVehicleAnim = CAnimManager::BlendAnimation(GetClump(), ASSOCGRP_STD, ANIM_STD_CAR_SIT_LO, 100.0f);
		else
			m_pVehicleAnim = CAnimManager::BlendAnimation(GetClump(), ASSOCGRP_STD, ANIM_STD_CAR_SIT, 100.0f);
	}
#endif

	StopNonPartialAnims();
	if (car->bIsBus)
		bRenderPedInCar = false;

	bChangedSeat = true;
}
