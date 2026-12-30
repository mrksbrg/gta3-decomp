#include "common.h"
#include "EmergencyPed.h"
#include "DMAudio.h"
#include "General.h"
#include "CarCtrl.h"
#include "Accident.h"

static bool
IsThreatenedByPlayer(CPed *medic)
{
	return medic->m_threatEntity && medic->m_threatEntity->IsPed() && ((CPed*)medic->m_threatEntity)->IsPlayer();
}

static bool
IsEnteringVehicle(CPed *ped, CVehicle *vehicle)
{
	return (ped->m_nPedState == PED_SEEK_CAR || ped->m_nPedState == PED_ENTER_CAR)
		&& ped->m_pMyVehicle == vehicle;
}

static bool
IsRevivedOrGone(CPed *revivedPed)
{
	return !revivedPed || revivedPed->m_fHealth > 0.0f || revivedPed->bFadeOut;
}

static bool
IsWaitingInAmbulance(CPed *medic)
{
	return medic->m_pMyVehicle->pDriver == medic && medic->m_nPedState == PED_DRIVING
		&& medic->m_pMyVehicle->AutoPilot.m_nCarMission == MISSION_NONE && !(CGeneral::GetRandomNumber() & 31);
}

static bool
IsMedicEnteringCar(CEmergencyPed *medic)
{
	for (int i = 0; i < medic->m_numNearPeds; ++i) {
		CPed *nearPed = medic->m_nearPeds[i];
		if (nearPed->m_nPedType == PEDTYPE_EMERGENCY) {
			if (IsEnteringVehicle(nearPed, medic->m_pMyVehicle)) {
				return true;
			}
		}
	}
	return false;
}

static void
StartCPR(CEmergencyPed *medic)
{
	medic->m_pRevivedPed->m_bloodyFootprintCountOrDeathTime = CTimer::GetTimeInMilliseconds();
	medic->SetMoveState(PEDMOVE_STILL);
	medic->SetPedState(PED_CPR);
	medic->m_nLastPedState = PED_CPR;
	medic->SetLookFlag(medic->m_pRevivedPed, 0);
	medic->SetLookTimer(500);
	medic->Say(SOUND_PED_HEALING);
	if (medic->m_pAttendedAccident->m_nMedicsPerformingCPR) {
		medic->SetIdle();
		medic->m_nEmergencyPedState = EMERGENCY_PED_STAND_STILL;
	} else {
		medic->m_nEmergencyPedState = EMERGENCY_PED_FACE_TO_PATIENT;
		medic->m_pVehicleAnim = CAnimManager::BlendAnimation(medic->GetClump(), ASSOCGRP_STD, ANIM_MEDIC_CPR, 4.0f);
		medic->bIsDucking = true;
	}
	medic->SetLookTimer(2000);
	++medic->m_pAttendedAccident->m_nMedicsPerformingCPR;
	medic->m_bStartedToCPR = true;
}

static void
DriveOn(CEmergencyPed *medic)
{
	CCarCtrl::JoinCarWithRoadSystem(medic->m_pMyVehicle);
	medic->m_pMyVehicle->AutoPilot.m_nCarMission = MISSION_CRUISE;
	medic->m_pMyVehicle->m_bSirenOrAlarm = false;
	medic->m_pMyVehicle->AutoPilot.m_nCruiseSpeed = 12;
	medic->m_pMyVehicle->AutoPilot.m_nDrivingStyle = DRIVINGSTYLE_SLOW_DOWN_FOR_CARS;
	if (medic->m_pMyVehicle->bIsAmbulanceOnDuty) {
		medic->m_pMyVehicle->bIsAmbulanceOnDuty = false;
		--CCarCtrl::NumAmbulancesOnDuty;
	}
}

static void
EndOperation(CEmergencyPed *medic)
{
	medic->m_bStartedToCPR = false;
	medic->SetPedState(PED_NONE);
	if (medic->m_pAttendedAccident) {
		medic->m_pAttendedAccident->m_pVictim = nil;
		--medic->m_pAttendedAccident->m_nMedicsAttending;
		medic->m_pAttendedAccident = nil;
	}
	medic->SetWanderPath(CGeneral::GetRandomNumber() & 7);
	medic->m_pRevivedPed = nil;
	medic->m_nEmergencyPedState = EMERGENCY_PED_READY;
	medic->SetMoveState(PEDMOVE_WALK);
}

static void
LookForOtherWork(CEmergencyPed *medic)
{
	if (!medic->m_pAttendedAccident->m_pVictim)
		medic->m_nEmergencyPedState = EMERGENCY_PED_DETERMINE_NEXT_STATE;
	if (!medic->m_pAttendedAccident->m_nMedicsPerformingCPR)
		medic->m_nEmergencyPedState = EMERGENCY_PED_DETERMINE_NEXT_STATE;
	if (gAccidentManager.UnattendedAccidents())
		medic->m_nEmergencyPedState = EMERGENCY_PED_DETERMINE_NEXT_STATE;
}

static void
ReactToThreat(CEmergencyPed *medic)
{
	if (((CPed*)medic->m_threatEntity)->GetWeapon()->IsTypeMelee()) {
		medic->SetObjective(OBJECTIVE_KILL_CHAR_ON_FOOT, medic->m_threatEntity);
	} else {
		medic->SetFlee(medic->m_threatEntity, 6000);
		medic->Say(SOUND_PED_FLEE_SPRINT);
	}
}

static bool
IsPatientWell(CPed *patient)
{
	return !patient || patient->m_fHealth > 0.0f;
}

static bool
IsReactingToPlayer(CEmergencyPed *medic)
{
	if (!medic->bInVehicle && medic->IsPedInControl()) {
		medic->ScanForThreats();
		if (IsThreatenedByPlayer(medic)) {
			ReactToThreat(medic);
			return true;
		}
	}
	return false;
}

static void
DriveOnIfNobodyEnters(CEmergencyPed *medic)
{
	bool waitUntilMedicEntersCar = IsMedicEnteringCar(medic);
	if (!waitUntilMedicEntersCar) {
		DriveOn(medic);
	}
}

static void
BeginCPR(CEmergencyPed *medic)
{
	if (IsRevivedOrGone(medic->m_pRevivedPed)) {
		medic->m_nEmergencyPedState = EMERGENCY_PED_DETERMINE_NEXT_STATE;
	} else {
		StartCPR(medic);
	}
}

static void
StandByPatient(CEmergencyPed *medic)
{
	if (IsPatientWell(medic->m_pRevivedPed))
		medic->m_nEmergencyPedState = EMERGENCY_PED_DETERMINE_NEXT_STATE;
	else {
		LookForOtherWork(medic);
	}
}

static bool
IsAccidentNearAmbulance(CEmergencyPed *medic, float &distToEmergency)
{
	return gAccidentManager.FindNearestAccident(medic->m_pMyVehicle->GetPosition(), &distToEmergency)
		&& distToEmergency < 25.0f && medic->m_pMyVehicle->m_vecMoveSpeed.Magnitude() < 0.01f;
}

static void
LeaveOrDriveAmbulance(CEmergencyPed *medic, float &distToEmergency)
{
	if (IsAccidentNearAmbulance(medic, distToEmergency)) {

		medic->m_pMyVehicle->AutoPilot.m_nCarMission = MISSION_NONE;
		medic->SetObjective(OBJECTIVE_LEAVE_CAR, medic->m_pMyVehicle);
		medic->Say(SOUND_PED_LEAVE_VEHICLE);
	} else if (IsWaitingInAmbulance(medic)) {

		DriveOnIfNobodyEnters(medic);
	}
}

static void
WorkInAmbulance(CEmergencyPed *medic, float &distToEmergency)
{
	if (medic->m_pMyVehicle->IsCar() && medic->m_objective != OBJECTIVE_LEAVE_CAR) {
		LeaveOrDriveAmbulance(medic, distToEmergency);
	}
}

static void
TreatPatient(CEmergencyPed *medic, CVector &headPos, CVector &midPos)
{
	switch (medic->m_nEmergencyPedState) {
		case EMERGENCY_PED_START_CPR:
			BeginCPR(medic);
			break;
		case EMERGENCY_PED_FACE_TO_PATIENT:
			medic->FaceToPatient(headPos, midPos);
			break;
		case EMERGENCY_PED_PERFORM_CPR:
			medic->PerformCPR(headPos, midPos);
			break;
		case EMERGENCY_PED_STOP_CPR:
			medic->m_nEmergencyPedState = EMERGENCY_PED_STOP;
			medic->bIsDucking = true;
			break;
		case EMERGENCY_PED_STAND_STILL:
			StandByPatient(medic);
			break;
		case EMERGENCY_PED_STOP:
			EndOperation(medic);
			break;
		default: break;
	}
}

void
CEmergencyPed::MedicAI(void)
{
	float distToEmergency;
	if (IsReactingToPlayer(this))
		return;

	if (InVehicle()) {
		WorkInAmbulance(this, distToEmergency);
	}

	CVector headPos, midPos;
	CAccident *nearestAccident;
	if (!IsPedInControl())
		return;

	switch (m_nEmergencyPedState) {
		case EMERGENCY_PED_READY:
			LookForAccident(nearestAccident, distToEmergency, headPos, midPos);
			break;
		case EMERGENCY_PED_DETERMINE_NEXT_STATE:
			DetermineNextState(nearestAccident, distToEmergency, headPos, midPos);
			break;
		default:
			TreatPatient(this, headPos, midPos);
			break;
	}
}
