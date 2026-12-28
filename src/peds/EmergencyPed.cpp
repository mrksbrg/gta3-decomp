#include "common.h"

#include "EmergencyPed.h"
#include "DMAudio.h"
#include "ModelIndices.h"
#include "Vehicle.h"
#include "Fire.h"
#include "General.h"
#include "CarCtrl.h"
#include "Accident.h"

CEmergencyPed::CEmergencyPed(uint32 type) : CPed(type)
{
	switch (type){
		case PEDTYPE_EMERGENCY:
			SetModelIndex(MI_MEDIC);
			m_pRevivedPed = nil;
			field_1360 = 0;
			break;
		case PEDTYPE_FIREMAN:
			SetModelIndex(MI_FIREMAN);
			m_pRevivedPed = nil;
			break;
		default:
			break;
	}
	m_nEmergencyPedState = EMERGENCY_PED_READY;
	m_pAttendedAccident = nil;
	m_bStartedToCPR = false;
}

bool
CEmergencyPed::InRange(CPed *victim)
{
	if (!m_pMyVehicle)
		return true;

	if ((m_pMyVehicle->GetPosition() - victim->GetPosition()).Magnitude() > 30.0f)
		return false;

	return true;
}

static void
GoToSeekTarget(CEmergencyPed *ped)
{
	switch (ped->m_nPedState) {
		case PED_SEEK_POS:
			ped->Seek();
			break;
		case PED_SEEK_ENTITY:
			if (ped->m_pSeekTarget) {
				ped->m_vecSeekPos = ped->m_pSeekTarget->GetPosition();
				ped->Seek();
			} else {
				ped->ClearSeek();
			}
			break;
		default:
			break;
	}
}

static void
DoEmergencyWork(CEmergencyPed *ped)
{
	switch (ped->m_nPedType) {
		case PEDTYPE_EMERGENCY:
			if (ped->IsPedInControl() || ped->m_nPedState == PED_DRIVING)
				ped->MedicAI();
			break;
		case PEDTYPE_FIREMAN:
			if (ped->IsPedInControl())
				ped->FiremanAI();
			break;
		default:
			return;
	}
}

void
CEmergencyPed::ProcessControl(void)
{
	if (m_nZoneLevel > LEVEL_GENERIC && m_nZoneLevel != CCollision::ms_collisionInMemory)
		return;

	CPed::ProcessControl();
	if (bWasPostponed)
		return;

	if(!DyingOrDead()) {
		GetWeapon()->Update(m_audioEntityId);

		if (IsPedInControl() && m_moved.Magnitude() > 0.0f)
			Avoid();

		GoToSeekTarget(this);

		DoEmergencyWork(this);
	}
}

// This function was buggy and incomplete in both III and VC, firemen had to be in 5.0m range of fire etc. etc.
// Copied some code from MedicAI to make it work.
void
CEmergencyPed::StopPuttingOutFires(void)
{
#ifdef FIX_BUGS
	bIsRunning = false;
	if (m_pAttendedFire)
#endif
		--m_pAttendedFire->m_nFiremenPuttingOut;

	SetPedState(PED_NONE);
	SetWanderPath(CGeneral::GetRandomNumber() & 7);
	m_pAttendedFire = nil;
	m_nEmergencyPedState = EMERGENCY_PED_READY;
	SetMoveState(PEDMOVE_WALK);
}

static void
ExtinguishFire(CEmergencyPed *fireman, CFire *&nearestFire, float &fireDist)
{
	if (!fireman->m_pAttendedFire->m_bIsOngoing)
		fireman->m_nEmergencyPedState = EMERGENCY_PED_STOP;

	// Leftover
	// fireDist = 30.0f;
	nearestFire = gFireManager.FindNearestFire(fireman->GetPosition(), &fireDist);
	if (nearestFire) {
#ifdef FIX_BUGS
		if(nearestFire != fireman->m_pAttendedFire && (nearestFire->m_vecPos - fireman->GetPosition()).Magnitude() < 30.0f)
#endif
			fireman->m_nEmergencyPedState = EMERGENCY_PED_DETERMINE_NEXT_STATE;
	}
	fireman->Say(SOUND_PED_EXTINGUISHING_FIRE);
}

static void
LookForFire(CEmergencyPed *fireman, CFire *&nearestFire, float &fireDist)
{
	nearestFire = gFireManager.FindNearestFire(fireman->GetPosition(), &fireDist);
	if (nearestFire) {
		fireman->SetPedState(PED_NONE);
		fireman->SetSeek(nearestFire->m_vecPos, 1.0f);
		fireman->SetMoveState(PEDMOVE_RUN);
		fireman->m_nEmergencyPedState = EMERGENCY_PED_DETERMINE_NEXT_STATE;
		fireman->m_pAttendedFire = nearestFire;
#ifdef FIX_BUGS
		fireman->bIsRunning = true;
		++nearestFire->m_nFiremenPuttingOut;
#endif
	}
}

static void
GoToNextFire(CEmergencyPed *fireman, CFire *&nearestFire, float &fireDist)
{
	nearestFire = gFireManager.FindNearestFire(fireman->GetPosition(), &fireDist);
	if (nearestFire && nearestFire != fireman->m_pAttendedFire) {
		fireman->SetPedState(PED_NONE);
		fireman->SetSeek(nearestFire->m_vecPos, 1.0f);
		fireman->SetMoveState(PEDMOVE_RUN);
#ifdef FIX_BUGS
		fireman->bIsRunning = true;
		if (fireman->m_pAttendedFire) {
			--fireman->m_pAttendedFire->m_nFiremenPuttingOut;
		}
		++nearestFire->m_nFiremenPuttingOut;
		fireman->m_pAttendedFire = nearestFire;
	} else if (!nearestFire) {
#else
		fireman->m_pAttendedFire = nearestFire;
	} else {
#endif
		fireman->m_nEmergencyPedState = EMERGENCY_PED_STOP;
	}

	// "Extinguish" the fire (Will overwrite the stop decision above if the attended and nearest fires are same)
	if (fireDist < 5.0f) {
		fireman->SetIdle();
		fireman->m_nEmergencyPedState = EMERGENCY_PED_STAND_STILL;
	}
}

void
CEmergencyPed::FiremanAI(void)
{
	float fireDist;
	CFire *nearestFire;

	switch (m_nEmergencyPedState) {
		case EMERGENCY_PED_READY:
			LookForFire(this, nearestFire, fireDist);
			break;
		case EMERGENCY_PED_DETERMINE_NEXT_STATE:
			GoToNextFire(this, nearestFire, fireDist);
			break;
		case EMERGENCY_PED_STAND_STILL:
			ExtinguishFire(this, nearestFire, fireDist);
			break;
		case EMERGENCY_PED_STOP:
			StopPuttingOutFires();
			break;
		default: break;
	}
}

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
IsDriverSeatTaken(CPed *medic)
{
	return medic->m_objective == OBJECTIVE_ENTER_CAR_AS_DRIVER || medic->m_pMyVehicle->pDriver || medic->m_pMyVehicle->m_nGettingInFlags;
}

static bool
IsIdleOutsideAmbulance(CPed *medic)
{
	return medic->m_objective != OBJECTIVE_ENTER_CAR_AS_DRIVER
		&& medic->m_objective != OBJECTIVE_ENTER_CAR_AS_PASSENGER
		&& medic->m_objective != OBJECTIVE_KILL_CHAR_ON_FOOT;
}

static bool
IsNextToAccident(float distToEmergency, CAccident *accident)
{
	return distToEmergency < 1.0f
		|| distToEmergency < 4.5f && accident->m_nMedicsPerformingCPR;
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

static void
FacePatient(CEmergencyPed *medic, CVector &headPos, CVector &midPos)
{
	medic->m_pRevivedPed->m_pedIK.GetComponentPosition(midPos, PED_MID);
	medic->m_pRevivedPed->m_pedIK.GetComponentPosition(headPos, PED_HEAD);
	midPos = (headPos + midPos) * 0.5f;
	medic->m_fRotationDest = CGeneral::GetRadianAngleBetweenPoints(
		midPos.x, midPos.y,
		medic->GetPosition().x, medic->GetPosition().y);
	medic->m_fRotationDest = CGeneral::LimitAngle(medic->m_fRotationDest);
	medic->m_pLookTarget = medic->m_pRevivedPed;
	medic->m_pLookTarget->RegisterReference((CEntity**)&medic->m_pLookTarget);
	medic->TurnBody();
}

static bool
IsStrangerDriving(CPed *driver)
{
	return driver && driver->m_nPedType != PEDTYPE_EMERGENCY;
}

static void
DealWithTakenSeat(CEmergencyPed *medic)
{
	CPed* driver = medic->m_pMyVehicle->pDriver;
	if (IsStrangerDriving(driver) && medic->m_objective != OBJECTIVE_KILL_CHAR_ON_FOOT) {
		medic->SetObjective(OBJECTIVE_KILL_CHAR_ON_FOOT, driver);
	} else if (IsIdleOutsideAmbulance(medic)) {
		medic->SetObjective(OBJECTIVE_ENTER_CAR_AS_PASSENGER, medic->m_pMyVehicle);
	}
}

static void
WaitForAccident(CEmergencyPed *medic)
{
	if (medic->m_pMyVehicle) {
		if (!medic->bInVehicle) {
			if (IsDriverSeatTaken(medic)) {
				DealWithTakenSeat(medic);
			} else {
				medic->SetObjective(OBJECTIVE_ENTER_CAR_AS_DRIVER, medic->m_pMyVehicle);
			}
		}
	} else if (medic->m_nPedState != PED_WANDER_PATH) {
		medic->SetWanderPath(CGeneral::GetRandomNumber() & 7);
	}
}

static void
ComeNearPatient(CEmergencyPed *medic, const float &distToEmergency)
{
	if (medic->m_pRevivedPed->m_pFire) {
		medic->bIsRunning = false;
		medic->SetMoveState(PEDMOVE_STILL);
	} else if (distToEmergency < 4.5f) {
		medic->bIsRunning = false;
		medic->SetMoveState(PEDMOVE_WALK);
		if (IsNextToAccident(distToEmergency, medic->m_pAttendedAccident)) {
			medic->m_nEmergencyPedState = EMERGENCY_PED_START_CPR;
		}
	}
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
RevivePatient(CEmergencyPed *medic)
{
	medic->m_pRevivedPed->m_fHealth = 100.0f;
	medic->m_pRevivedPed->SetPedState(PED_NONE);
	medic->m_pRevivedPed->m_nLastPedState = PED_WANDER_PATH;
	medic->m_pRevivedPed->SetGetUp();
	medic->m_pRevivedPed->bUsesCollision = true;
	medic->m_pRevivedPed->SetMoveState(PEDMOVE_WALK);
	medic->m_pRevivedPed->RestartNonPartialAnims();
	medic->m_pRevivedPed->bIsPedDieAnimPlaying = false;
	medic->m_pRevivedPed->bKnockedUpIntoAir = false;
	medic->m_pRevivedPed->m_pCollidingEntity = nil;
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

void
CEmergencyPed::DetermineNextState(CAccident *&nearestAccident, float &distToEmergency, CVector &headPos, CVector &midPos)
{
	nearestAccident = gAccidentManager.FindNearestAccident(GetPosition(), &distToEmergency);
	if (nearestAccident) {
		if (nearestAccident != m_pAttendedAccident || m_nPedState != PED_SEEK_POS) {
			m_pRevivedPed = nearestAccident->m_pVictim;
			m_pRevivedPed->RegisterReference((CEntity**)&m_pRevivedPed);
			if (!InRange(m_pRevivedPed)) {
				m_nEmergencyPedState = EMERGENCY_PED_STOP;
				return;
			}
			m_pRevivedPed->m_pedIK.GetComponentPosition(midPos, PED_MID);
			m_pRevivedPed->m_pedIK.GetComponentPosition(headPos, PED_HEAD);
			SetSeek((headPos + midPos) * 0.5f, nearestAccident->m_nMedicsPerformingCPR * 0.5f + 1.0f);
			SetObjective(OBJECTIVE_NONE);
			bIsRunning = true;
			--m_pAttendedAccident->m_nMedicsAttending;
			++nearestAccident->m_nMedicsAttending;
			m_pAttendedAccident = nearestAccident;
		}
	} else {
		m_nEmergencyPedState = EMERGENCY_PED_STOP;
		bIsRunning = false;
	}
	if (distToEmergency < 5.0f) {
		ComeNearPatient(this, distToEmergency);
	}
}

void
CEmergencyPed::FaceToPatient(CVector &headPos, CVector &midPos)
{
	if (IsPatientWell(m_pRevivedPed))
		m_nEmergencyPedState = EMERGENCY_PED_DETERMINE_NEXT_STATE;
	else {
		FacePatient(this, headPos, midPos);

		if (Abs(m_fRotationCur - m_fRotationDest) < DEGTORAD(45.0f))
			m_nEmergencyPedState = EMERGENCY_PED_PERFORM_CPR;
		else
			m_fRotationCur = (m_fRotationCur + m_fRotationDest) * 0.5f;
	}
}

void
CEmergencyPed::PerformCPR(CVector &headPos, CVector &midPos)
{
	if (IsPatientWell(m_pRevivedPed)) {
		m_nEmergencyPedState = EMERGENCY_PED_DETERMINE_NEXT_STATE;
		return;
	}
	FacePatient(this, headPos, midPos);
	if (CTimer::GetTimeInMilliseconds() <= m_lookTimer) {
		SetMoveState(PEDMOVE_STILL);
		return;
	}
	m_nEmergencyPedState = EMERGENCY_PED_STOP_CPR;
	SetPedState(PED_NONE);
	SetMoveState(PEDMOVE_WALK);
	m_pVehicleAnim = nil;
	if (!m_pRevivedPed->bBodyPartJustCameOff) {
		RevivePatient(this);
	}
}

void
CEmergencyPed::LookForAccident(CAccident *&nearestAccident, float &distToEmergency, CVector &headPos, CVector &midPos)
{
	nearestAccident = gAccidentManager.FindNearestAccident(GetPosition(), &distToEmergency);
	field_1360 = 0;
	if (nearestAccident) {
		m_pRevivedPed = nearestAccident->m_pVictim;
		m_pRevivedPed->RegisterReference((CEntity**)&m_pRevivedPed);
		m_pRevivedPed->m_pedIK.GetComponentPosition(midPos, PED_MID);
		m_pRevivedPed->m_pedIK.GetComponentPosition(headPos, PED_HEAD);
		SetSeek((headPos + midPos) * 0.5f, 1.0f);
		SetObjective(OBJECTIVE_NONE);
		bIsRunning = true;
		m_nEmergencyPedState = EMERGENCY_PED_DETERMINE_NEXT_STATE;
		m_pAttendedAccident = nearestAccident;
		++m_pAttendedAccident->m_nMedicsAttending;
	} else {
		WaitForAccident(this);
	}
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
	if (IsPedInControl()) {
		switch (m_nEmergencyPedState) {
			case EMERGENCY_PED_READY:
				LookForAccident(nearestAccident, distToEmergency, headPos, midPos);
				break;
			case EMERGENCY_PED_DETERMINE_NEXT_STATE:
				DetermineNextState(nearestAccident, distToEmergency, headPos, midPos);
				break;
			case EMERGENCY_PED_START_CPR:
				BeginCPR(this);
				break;
			case EMERGENCY_PED_FACE_TO_PATIENT:
				FaceToPatient(headPos, midPos);
				break;
			case EMERGENCY_PED_PERFORM_CPR:
				PerformCPR(headPos, midPos);
				break;
			case EMERGENCY_PED_STOP_CPR:
				m_nEmergencyPedState = EMERGENCY_PED_STOP;
				bIsDucking = true;
				break;
			case EMERGENCY_PED_STAND_STILL:
				StandByPatient(this);
				break;
			case EMERGENCY_PED_STOP:
				EndOperation(this);
				break;
			default: break;
		}
	}
}
