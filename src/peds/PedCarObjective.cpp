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
CanFireAtTarget(CPed *ped, CWeaponInfo *wepInfo, float distWithTargetSc, float wepRange)
{
	return ped->m_attackTimer < CTimer::GetTimeInMilliseconds() && wepInfo->m_eWeaponFire != WEAPON_FIRE_MELEE
		&& distWithTargetSc < wepRange;
}

static bool
IsEmptyCarOffScreen(CPed *ped)
{
	return !ped->m_carInObjective->pDriver && !ped->m_carInObjective->GetIsOnScreen() && !ped->GetIsOnScreen();
}

static void
SeekCarOrBoat(CPed *ped)
{
	if (!ped->m_carInObjective->IsBoat() || ped->m_nPedState == PED_SEEK_IN_BOAT) {
		if (ped->m_nPedState != PED_SEEK_CAR)
			ped->SetSeekCar(ped->m_carInObjective, 0);
	} else {
		ped->SetSeekBoatPosition(ped->m_carInObjective);
	}
	if (ped->m_nMoveState == PEDMOVE_STILL && !ped->bVehEnterDoorIsBlocked)
		ped->SetMoveState(PEDMOVE_RUN);
}

static void
RideWithFriend(CPed *ped)
{
	if (ped->m_carInObjective->pDriver->m_nPedType == ped->m_nPedType) {
		ped->SetObjective(OBJECTIVE_ENTER_CAR_AS_PASSENGER, ped->m_carInObjective);
		ped->m_carInObjective->bIsBeingCarJacked = false;
	}
}

static void
RememberClosestCar(CPed *ped, CVehicle *nearVeh, CVehicle *&carToSteal, float &closestCarDist)
{
	if (nearVeh->CanPedOpenLocks(ped)) {
		CVector vehDistVec = ped->GetPosition() - nearVeh->GetPosition();
		float vehDist = vehDistVec.Magnitude();
		if (vehDist < closestCarDist) {
			carToSteal = nearVeh;
			closestCarDist = vehDist;
		}
	}
}

static void
StealNearestCar(CPed *ped)
{
	CVehicle *carToSteal = nil;
	float closestCarDist = ENTER_CAR_MAX_DIST;
	CVector pos = ped->GetPosition();
	int16 lastVehicle;
	CEntity *vehicles[8];

	// NB: This should've been ENTER_CAR_MAX_DIST actually, and is fixed in VC.
	CWorld::FindObjectsInRange(pos, { CHECK_NEARBY_THINGS_MAX_DIST, true, &lastVehicle, 6, vehicles }, { false, true, false, false, false });
	for(int i = 0; i < lastVehicle; i++) {
		CVehicle *nearVeh = (CVehicle*)vehicles[i];
		if (nearVeh->VehicleCreatedBy != MISSION_VEHICLE) {
			if (nearVeh->m_vecMoveSpeed.Magnitude() <= 0.1f) {
				RememberClosestCar(ped, nearVeh, carToSteal, closestCarDist);
			}
		}
	}
	if (carToSteal) {
		ped->SetObjective(OBJECTIVE_ENTER_CAR_AS_DRIVER, carToSteal);
		ped->m_carJackTimer = CTimer::GetTimeInMilliseconds() + 5000;
	} else {
		ped->RestorePreviousObjective();
		ped->RestorePreviousState();
	}
}

static CVehicle *
FindNearestTrain(CPed *ped)
{
	CVehicle* trainToEnter = nil;
	float closestCarDist = CHECK_NEARBY_THINGS_MAX_DIST;
	CVector pos = ped->GetPosition();
	int16 lastVehicle;
	CEntity* vehicles[8];

	CWorld::FindObjectsInRange(pos, { 10.0f, true, &lastVehicle, 6, vehicles }, { false, true, false, false, false });
	for (int i = 0; i < lastVehicle; i++) {
		CVehicle* nearVeh = (CVehicle*)vehicles[i];
		if (nearVeh->IsTrain()) {
			CVector vehDistVec = ped->GetPosition() - nearVeh->GetPosition();
			float vehDist = vehDistVec.Magnitude();
			if (vehDist < closestCarDist && ped->m_pedInObjective->m_pMyVehicle != nearVeh)
			{
				trainToEnter = nearVeh;
				closestCarDist = vehDist;
			}
		}
	}
	return trainToEnter;
}

static void
ForgetCar(CPed *ped)
{
	ped->RestorePreviousObjective();
	ped->RestorePreviousState();
	if (ped->IsPedInControl())
		ped->m_pMyVehicle = nil;
}

static bool
MayForgetCar(CPed *ped)
{
	return ped->CharCreatedBy != MISSION_CHAR || ped->m_prevObjective == OBJECTIVE_KILL_CHAR_ANY_MEANS
#ifdef VC_PED_PORTS
		|| ped->IsPlayer() && !CPad::GetPad(0)->ArePlayerControlsDisabled()
#endif
		;
}

static void
GiveUpFarCar(CPed *ped)
{
	if (IsEmptyCarOffScreen(ped))
		ped->WarpPedToNearEntityOffScreen(ped->m_carInObjective);

	if (MayForgetCar(ped)) {
		ForgetCar(ped);
	} else {
		ped->SetIdle();
		ped->SetMoveState(PEDMOVE_STILL);
	}
}

static void
ShootAtCarToDestroy(CPed *ped, CWeaponInfo *wepInfo, float distWithTargetSc)
{
	// I hope so
	CVector ourHead = ped->GetMatrix() * CVector(0.5f, 0.0f, 0.6f);
	CVector maxShotPos = ped->m_carInObjective->GetPosition() - ourHead;
	maxShotPos *= wepInfo->m_fRange / maxShotPos.Magnitude();
	maxShotPos += ourHead;

	CColPoint foundCol;
	CEntity *foundEnt;

	CWorld::bIncludeDeadPeds = true;
	CWorld::ProcessLineOfSight(ourHead, maxShotPos, { &foundCol, &foundEnt, true, true, true, true, false, true }, false);
	CWorld::bIncludeDeadPeds = false;
	if (foundEnt == ped->m_carInObjective) {
		ped->SetAttack(ped->m_carInObjective);
		ped->SetWeaponLockOnTarget(ped->m_carInObjective);
		ped->SetShootTimer(CGeneral::GetRandomNumberInRange(500, 2000));
		if (distWithTargetSc > 10.0f && !ped->bKindaStayInSamePlace) {
			ped->SetAttackTimer(CGeneral::GetRandomNumberInRange(2000, 5000));
		} else {
			ped->SetAttackTimer(CGeneral::GetRandomNumberInRange(50, 300));
			ped->SetMoveState(PEDMOVE_STILL);
		}
	}
}

static void
FinishEnteringCar(CPed *ped)
{
#ifdef VC_PED_PORTS
	if (ped->bInVehicle && ped->m_pMyVehicle != ped->m_carInObjective) {
		ped->SetExitCar(ped->m_pMyVehicle, 0);
	} else
#endif
	{
		ped->bObjectiveCompleted = true;
		ped->bScriptObjectiveCompleted = true;
		ped->RestorePreviousState();
	}
}

static void
RideWithOtherHunter(CPed *ped)
{
	if (ped->m_carInObjective->pDriver
#ifdef VC_PED_PORTS
		&& !ped->IsPlayer()
#endif
		) {
		if (ped->m_carInObjective->pDriver->m_objective == OBJECTIVE_KILL_CHAR_ANY_MEANS && ped->m_carInObjective->pDriver != ped->m_pedInObjective) {
			ped->SetObjective(OBJECTIVE_ENTER_CAR_AS_PASSENGER, ped->m_carInObjective);
			ped->m_carInObjective->bIsBeingCarJacked = false;
		}
	}
}

static bool
HasDriverToRideWith(CPed *ped)
{
	return ped->m_carInObjective->pDriver
#ifdef VC_PED_PORTS
		&& (ped->CharCreatedBy != MISSION_CHAR || ped->m_carInObjective->pDriver->CharCreatedBy != RANDOM_CHAR)
#endif
		;
}

static void
RideAlongIfDriven(CPed *ped)
{
	if (HasDriverToRideWith(ped)) {
		RideWithFriend(ped);
	}
}

static bool
AttacksOnFoot(CPed *ped, const CVector &distWithTarget)
{
	if (ped->m_prevObjective == OBJECTIVE_KILL_CHAR_ANY_MEANS) {
		if (distWithTarget.Magnitude() < 20.0f) {
			ped->RestorePreviousObjective();
			ped->RestorePreviousState();
			return true;
		}
		if (ped->m_objective == OBJECTIVE_ENTER_CAR_AS_DRIVER) {
			RideWithOtherHunter(ped);
		}
	} else if (ped->m_objective != OBJECTIVE_ENTER_CAR_AS_PASSENGER) {
		RideAlongIfDriven(ped);
	}
	return false;
}

static void
GiveUpCarTooFarAway(CPed *ped, CVector &distWithTarget)
{
	distWithTarget = ped->m_carInObjective->GetPosition() - ped->GetPosition();
	if (!ped->bInVehicle) {
		if (ped->nEnterCarRangeMultiplier * ENTER_CAR_MAX_DIST < distWithTarget.Magnitude()) {
			GiveUpFarCar(ped);
		}
	}
}

static void
GiveUpCarOutOfReach(CPed *ped, CVector &distWithTarget)
{
	if (ped->m_carInObjective && ped->m_carInObjective->m_fHealth > 0.0f) {
		GiveUpCarTooFarAway(ped, distWithTarget);
	} else if (!ped->bInVehicle) {
		ForgetCar(ped);
	}
}

static bool
GivesUpCarOnItsRoof(CPed *ped)
{
	if (ped->m_carInObjective->IsUpsideDown() && ped->m_carInObjective->m_vehType != VEHICLE_TYPE_BIKE) {
		ped->RestorePreviousObjective();
		ped->RestorePreviousState();
		return true;
	}
	return false;
}

static bool
GoToCarToDrive(CPed *ped, CVector &distWithTarget)
{
	if (AttacksOnFoot(ped, distWithTarget))
		return false;
	if (GivesUpCarOnItsRoof(ped))
		return false;
	SeekCarOrBoat(ped);

	GiveUpCarOutOfReach(ped, distWithTarget);
	return true;
}

bool
CPed::EnterCarAsDriver(CVector &distWithTarget)
{
	if (!m_carInObjective || bInVehicle) {
		FinishEnteringCar(this);
		return true;
	}

	if (m_leaveCarTimer > CTimer::GetTimeInMilliseconds()) {
		SetMoveState(PEDMOVE_STILL);
		return true;
	}
	if (IsPedInControl()) {
		if (!GoToCarToDrive(this, distWithTarget))
			return false;
	}

	return true;
}

void
CPed::DestroyCar(const CVector &distWithTarget)
{
	if (!m_carInObjective) {
		ClearLookFlag();
		bObjectiveCompleted = true;
		return;
	}
	float distWithTargetSc = distWithTarget.Magnitude();
	CWeaponInfo *wepInfo = CWeaponInfo::GetWeaponInfo(GetWeapon()->m_eWeaponType);
	float wepRange = wepInfo->m_fRange;
	m_pLookTarget = m_carInObjective;
	m_pLookTarget->RegisterReference((CEntity **) &m_pLookTarget);

	m_pSeekTarget = m_carInObjective;
	m_pSeekTarget->RegisterReference((CEntity**) &m_pSeekTarget);

	TurnBody();
	if (m_carInObjective->m_fHealth <= 0.0f) {
		ClearLookFlag();
		bScriptObjectiveCompleted = true;
		return;
	}

	if (CanFireAtTarget(this, wepInfo, distWithTargetSc, wepRange)) {

		ShootAtCarToDestroy(this, wepInfo, distWithTargetSc);
	} else if (m_nPedState != PED_ATTACK && !bKindaStayInSamePlace) {

		float safeDistance;
		if (wepRange <= 5.0f)
			safeDistance = 3.0f;
		else
			safeDistance = wepRange * 0.25f;

		SetSeek(m_carInObjective, safeDistance);
		SetMoveState(PEDMOVE_RUN);
	}
	SetLookFlag(m_carInObjective, false);
	TurnBody();
}

void
CPed::CatchTrain(void)
{
	if (m_carInObjective) {
		SetObjective(OBJECTIVE_ENTER_CAR_AS_PASSENGER, m_carInObjective);
	} else {
		CVehicle *trainToEnter = FindNearestTrain(this);
		if (trainToEnter) {
			m_carInObjective = trainToEnter;
			m_carInObjective->RegisterReference((CEntity **) &m_carInObjective);
		}
	}
}

void
CPed::StealAnyCar(void)
{
	if (bInVehicle) {
		bScriptObjectiveCompleted = true;
		RestorePreviousObjective();
	} else if (m_carJackTimer < CTimer::GetTimeInMilliseconds()) {
		StealNearestCar(this);
	}
}
