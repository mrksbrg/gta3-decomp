#include "common.h"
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

void
CPed::SetSeekCar(CVehicle *car, uint32 doorNode)
{
	if (m_nPedState == PED_SEEK_CAR)
		return;

#ifdef VC_PED_PORTS
	if (!CanSetPedState() || m_nPedState == PED_DRIVING)
		return;
#endif

	SetStoredState();
	m_pSeekTarget = car;
	m_pSeekTarget->RegisterReference((CEntity**) &m_pSeekTarget);
	m_carInObjective = car;
	m_carInObjective->RegisterReference((CEntity**) &m_carInObjective);
	m_pMyVehicle = car;
	m_pMyVehicle->RegisterReference((CEntity**) &m_pMyVehicle);
	// m_pSeekTarget->RegisterReference((CEntity**) &m_pSeekTarget);
	m_vehDoor = doorNode;
	m_distanceToCountSeekDone = 0.5f;
	SetPedState(PED_SEEK_CAR);

}

static bool
IsSeatAtDoorTaken(CVehicle *veh, uint32 door)
{
	return door == CAR_DOOR_LF && veh->pDriver || door == CAR_DOOR_RF && veh->pPassengers[0]
		|| door == CAR_DOOR_LR && veh->pPassengers[1] || door == CAR_DOOR_RR && veh->pPassengers[2];
}

static bool
MustPullSomebodyOut(CPed *ped, CVehicle *veh)
{
	return !veh->bIsBus && (!ped->m_leader || ped->m_leader != veh->pDriver) &&
		IsSeatAtDoorTaken(veh, ped->m_vehDoor);
}

static bool
IsAtWrongDoorToDrive(CPed *ped)
{
	return ped->m_objective == OBJECTIVE_ENTER_CAR_AS_DRIVER && ped->m_vehDoor != CAR_DOOR_LF;
}

static void
EnterOrJackCar(CPed *ped, CVehicle *veh)
{
	if (MustPullSomebodyOut(ped, veh)) {
		ped->SetCarJack(veh);
		if (IsAtWrongDoorToDrive(ped))
			veh->pDriver->bFleeAfterExitingCar = true;
	} else {
		ped->SetEnterCar(veh, ped->m_vehDoor);
	}
}

static bool
IsFrontPassengerInWay(CPed *ped, CVehicle *veh)
{
	return ped->m_vehDoor == CAR_DOOR_RF && veh->pPassengers[0];
}

static void
EnterAbandonedCar(CPed *ped, CVehicle *veh)
{
	if (IsFrontPassengerInWay(ped, veh)) {
		if (veh->pPassengers[0]->bDontDragMeOutCar) {
			if (ped->IsPlayer())
				ped->SetEnterCar(veh, ped->m_vehDoor);
		} else {
			ped->SetCarJack(veh);
		}
	} else {
		ped->SetEnterCar(veh, ped->m_vehDoor);
	}
}

static void
GiveUpSeekingCar(CPed *ped, CVehicle *veh)
{
	ped->RestorePreviousState();
	if (ped->IsPlayer()) {
		ped->ClearObjective();
	} else if (ped->CharCreatedBy == RANDOM_CHAR) {
		ped->m_carJackTimer = CTimer::GetTimeInMilliseconds() + 30000;
	}
	ped->SetMoveState(PEDMOVE_STILL);
	TheCamera.ClearPlayerWeaponMode();
	CCarCtrl::RemoveFromInterestingVehicleList(veh);
}

static bool
HasDoorAsPassenger(CPed *ped)
{
	return ped->m_vehDoor && ped->m_objective != OBJECTIVE_ENTER_CAR_AS_DRIVER;
}

static void
FindDoorToOpen(CPed *ped, CVehicle *veh, CVector &dest)
{
	if (HasDoorAsPassenger(ped)) {
		if (ped->IsRoomToBeCarJacked()) {
			dest = ped->GetPositionToOpenCarDoor(veh, ped->m_vehDoor);
		} else if (ped->m_nPedType == PEDTYPE_COP) {
			dest = ped->GetPositionToOpenCarDoor(veh, CAR_DOOR_RF);
		} else {
			ped->SetMoveState(PEDMOVE_STILL);
		}
	} else
		ped->GetNearestDoor(veh, dest);
}

static void
UpdateEnteringSeekedCar(CPed *ped, CVehicle *veh, float distToDestSqr)
{
	if (distToDestSqr >= 1.0f)
		ped->bCanPedEnterSeekedCar = false;
	else if (2.0f * veh->GetColModel()->boundingBox.max.x > distToDestSqr)
		ped->bCanPedEnterSeekedCar = true;

	if (veh->m_nGettingInFlags & GetCarDoorFlag(ped->m_vehDoor))
		ped->bVehEnterDoorIsBlocked = true;
	else
		ped->bVehEnterDoorIsBlocked = false;
}

static bool
IsAtHeightOf(const CVector &pos, const CVector &dest)
{
	return 1.5f + pos.z > dest.z && pos.z - 0.5f < dest.z;
}

#ifdef VC_PED_PORTS
static bool
IsCarDriving(CVehicle *veh)
{
	return Abs(veh->m_vecMoveSpeed.x) > 0.01f || Abs(veh->m_vecMoveSpeed.y) > 0.01f;
}
#endif

static void
SetPaceToCar(CPed *ped, CVehicle *vehToSeek, float distToDestSqr)
{
#ifndef VC_PED_PORTS
	if (ped->bIsRunning)
		ped->SetMoveState(PEDMOVE_RUN);
#else
	if (ped->bIsRunning ||
		vehToSeek->pDriver && distToDestSqr > sq(2.0f) && IsCarDriving(vehToSeek))
		ped->SetMoveState(PEDMOVE_RUN);
#endif
	else if (distToDestSqr < sq(2.0f))
		ped->SetMoveState(PEDMOVE_WALK);
}

static void
EnterCarByStatus(CPed *ped, CVehicle *vehToSeek)
{
	switch (vehToSeek->GetStatus()) {
		case STATUS_PLAYER:
		case STATUS_SIMPLE:
		case STATUS_PHYSICS:
		case STATUS_PLAYER_DISABLED:
			EnterOrJackCar(ped, vehToSeek);
			break;
		case STATUS_ABANDONED:
			EnterAbandonedCar(ped, vehToSeek);
			break;
		case STATUS_WRECKED:
			ped->SetIdle();
			break;
		default:
			return;
	}
}

static void
ActAtCarDoor(CPed *ped, CVehicle *vehToSeek)
{
	vehToSeek->SetIsStatic(false);
	if (ped->m_objective == OBJECTIVE_SOLICIT_VEHICLE) {
		ped->SetSolicit(1000);
	} else if (ped->m_objective == OBJECTIVE_BUY_ICE_CREAM) {
		ped->SetBuyIceCream();
	} else if (vehToSeek->m_nNumGettingIn < vehToSeek->m_nNumMaxPassengers + 1
		&& vehToSeek->CanPedEnterCar()) {

		EnterCarByStatus(ped, vehToSeek);
	} else {
		ped->RestorePreviousState();
	}
}

static void
EnterReachedVehicle(CPed *ped, CVehicle *vehToSeek)
{
	if (vehToSeek->IsTrain()) {
		ped->SetEnterTrain(vehToSeek, ped->m_vehDoor);
	} else {
		ped->m_fRotationCur = ped->m_fRotationDest;
		if (!ped->bVehEnterDoorIsBlocked) {
			ActAtCarDoor(ped, vehToSeek);
		} else {
			ped->SetMoveState(PEDMOVE_STILL);
		}
	}
}

static void
RestoreObjectiveAndState(CPed *ped)
{
	ped->RestorePreviousObjective();
	ped->RestorePreviousState();
}

static bool
FindDoorOfTrain(CPed *ped, CVehicle *vehToSeek, CVector &dest)
{
	if (vehToSeek->GetStatus() != STATUS_TRAIN_NOT_MOVING) {
		RestoreObjectiveAndState(ped);
		return true;
	}
	if (!ped->GetNearestTrainDoor(vehToSeek, dest)) {
		RestoreObjectiveAndState(ped);
		return true;
	}
	return false;
}

static bool
FindDoorOfPassenger(CPed *ped, CVehicle *vehToSeek, CVector &dest)
{
	if (!ped->GetNearestPassengerDoor(vehToSeek, dest)) {
		if (vehToSeek->m_nNumPassengers == vehToSeek->m_nNumMaxPassengers) {
			RestoreObjectiveAndState(ped);
		} else {
			ped->SetMoveState(PEDMOVE_STILL);
		}
		ped->bVehEnterDoorIsBlocked = true;
		return true;
	}
	ped->bVehEnterDoorIsBlocked = false;
	return false;
}

static bool
SeekDoorAsPassenger(CPed *ped, CVehicle *vehToSeek, CVector &dest)
{
	if (ped->m_carJackTimer > CTimer::GetTimeInMilliseconds()) {
		ped->SetMoveState(PEDMOVE_STILL);
		return true;
	}
	if (vehToSeek->GetModelIndex() == MI_COACH) {
		ped->GetNearestDoor(vehToSeek, dest);
		return false;
	}
	if (vehToSeek->IsTrain())
		return FindDoorOfTrain(ped, vehToSeek, dest);
	return FindDoorOfPassenger(ped, vehToSeek, dest);
}

static bool
IsCarOutOfReach(CPed *ped, CVehicle *vehToSeek)
{
#ifdef FIX_BUGS
	return (!ped->IsPlayer() && ped->CharCreatedBy != MISSION_CHAR) || vehToSeek->VehicleCreatedBy != MISSION_VEHICLE || vehToSeek->pDriver || !vehToSeek->CanPedOpenLocks(ped);
#else
	return (!ped->IsPlayer() && ped->CharCreatedBy != MISSION_CHAR) || vehToSeek->VehicleCreatedBy != MISSION_VEHICLE || vehToSeek->pDriver;
#endif
}

static bool
IsNoDoorFound(const CVector &dest)
{
	return dest.x == 0.0f && dest.y == 0.0f;
}

static void
GoToCar(CPed *ped, CVehicle *vehToSeek, CVector &dest)
{
	bool foundBetterPosToSeek = ped->PossiblyFindBetterPosToSeekCar(&dest, vehToSeek);
	ped->m_vecSeekPos = dest;
	float distToDestSqr = (ped->m_vecSeekPos - ped->GetPosition()).MagnitudeSqr();
	SetPaceToCar(ped, vehToSeek, distToDestSqr);

	UpdateEnteringSeekedCar(ped, vehToSeek, distToDestSqr);

	// Arrived to the car
	if (!ped->Seek())
		return;

	if (!foundBetterPosToSeek && IsAtHeightOf(ped->GetPosition(), dest)) {
		EnterReachedVehicle(ped, vehToSeek);
	}
}

// returns true when the ped has nothing more to seek
static bool
SeekDoor(CPed *ped, CVehicle *vehToSeek, CVector &dest)
{
	if (ped->m_objective != OBJECTIVE_ENTER_CAR_AS_PASSENGER) {
		FindDoorToOpen(ped, vehToSeek, dest);
		return false;
	}
	return SeekDoorAsPassenger(ped, vehToSeek, dest);
}

void
CPed::SeekCar(void)
{
	CVehicle *vehToSeek = m_carInObjective;
	CVector dest(0.0f, 0.0f, 0.0f);
	if (!vehToSeek) {
		RestorePreviousState();
		return;
	}

	if (SeekDoor(this, vehToSeek, dest))
		return;

	if (IsNoDoorFound(dest)) {
		if (IsCarOutOfReach(this, vehToSeek)) {
			GiveUpSeekingCar(this, vehToSeek);
			return;
		}
		dest = vehToSeek->GetPosition();
		if (bCollidedWithMyVehicle) {
			WarpPedIntoCar(m_pMyVehicle);
			return;
		}
	}
	GoToCar(this, vehToSeek, dest);
}

static bool
IsBetterThanOwnCar(CPed *ped, CVehicle *veh, int bestPriceYet)
{
	return veh != ped->m_pMyVehicle && bestPriceYet < veh->pHandling->nMonetaryValue;
}

static bool
IsTooBusyToLookAtCars(CPed *ped)
{
	return !ped->IsPedInControl() && ped->m_nPedState != PED_DRIVING;
}

static bool
IsGoodCarFound(int16 numVehicles, int bestPrice)
{
	return numVehicles > 0 && bestPrice > 40000;
}

void
CPed::LookForSexyCars(void)
{
	CEntity *vehicles[8];
	CVehicle *veh;
	int foundVehId = 0;
	int bestPriceYet = 0;
	int16 lastVehicle;

	if (IsTooBusyToLookAtCars(this))
		return;

	if (m_lookTimer < CTimer::GetTimeInMilliseconds()) {
		CWorld::FindObjectsInRange(GetPosition(), 10.0f, true, &lastVehicle, 6, vehicles, false, true, false, false, false);

		for (int vehId = 0; vehId < lastVehicle; vehId++) {
			veh = (CVehicle*)vehicles[vehId];
			if (IsBetterThanOwnCar(this, veh, bestPriceYet)) {
				foundVehId = vehId;
				bestPriceYet = veh->pHandling->nMonetaryValue;
			}
		}
		if (IsGoodCarFound(lastVehicle, bestPriceYet))
			SetLookFlag(vehicles[foundVehId], false);

		m_lookTimer = CTimer::GetTimeInMilliseconds() + 10000;
	}
}

static void
HeadToCorner(CVector &foundPos, bool &foundIt, const CVector &corner)
{
	foundPos = corner;
	foundIt = true;
}

struct CornersOfCar
{
	CVector leftRearPos;
	CVector rightRearPos;
	CVector leftFrontPos;
	CVector rightFrontPos;
	bool canHeadToLr;
	bool canHeadToRr;
	bool canHeadToLf;
	bool canHeadToRf;
};

// The corners of a car, the one to try first in front
struct CornersInOrder
{
	bool canHeadToFirst;
	bool canHeadToSecond;
	bool canHeadToThird;
	bool canHeadToFourth;
	CVector firstPos;
	CVector secondPos;
	CVector thirdPos;
	CVector fourthPos;
};

static void
HeadToFirstFreeCorner(const CornersInOrder &ordered, CVector &foundPos, bool &foundIt)
{
	if (ordered.canHeadToFirst) {
		HeadToCorner(foundPos, foundIt, ordered.firstPos);
	} else if (ordered.canHeadToSecond) {
		HeadToCorner(foundPos, foundIt, ordered.secondPos);
	} else if (ordered.canHeadToThird) {
		HeadToCorner(foundPos, foundIt, ordered.thirdPos);
	} else if (ordered.canHeadToFourth) {
		HeadToCorner(foundPos, foundIt, ordered.fourthPos);
	}
}

static void
ChooseCornerForRightRearDoor(const CornersOfCar &corners, CVector &foundPos, bool &foundIt)
{
	HeadToFirstFreeCorner({ corners.canHeadToRr, corners.canHeadToRf, corners.canHeadToLr, corners.canHeadToLf,
		corners.rightRearPos, corners.rightFrontPos, corners.leftRearPos, corners.leftFrontPos }, foundPos, foundIt);
}

static void
ChooseCornerForRightFrontDoor(const CornersOfCar &corners, CVector &foundPos, bool &foundIt)
{
	if (corners.canHeadToRf) {
		HeadToCorner(foundPos, foundIt, corners.rightFrontPos);
	} else if (corners.canHeadToRr) {
		HeadToCorner(foundPos, foundIt, corners.rightRearPos);
	} else if (corners.canHeadToLf) {
		HeadToCorner(foundPos, foundIt, corners.leftFrontPos);
	} else if (corners.canHeadToLr) {
		HeadToCorner(foundPos, foundIt, corners.leftRearPos);
	}
}

static void
ChooseCornerForLeftFrontDoor(const CornersOfCar &corners, CVector &foundPos, bool &foundIt)
{
	if (corners.canHeadToLf) {
		HeadToCorner(foundPos, foundIt, corners.leftFrontPos);
	} else if (corners.canHeadToLr) {
		HeadToCorner(foundPos, foundIt, corners.leftRearPos);
	} else if (corners.canHeadToRf) {
		HeadToCorner(foundPos, foundIt, corners.rightFrontPos);
	} else if (corners.canHeadToRr) {
		HeadToCorner(foundPos, foundIt, corners.rightRearPos);
	}
}

static void
ChooseCornerForLeftRearDoor(const CornersOfCar &corners, CVector &foundPos, bool &foundIt)
{
	if (corners.canHeadToLr) {
		HeadToCorner(foundPos, foundIt, corners.leftRearPos);
	} else if (corners.canHeadToLf) {
		HeadToCorner(foundPos, foundIt, corners.leftFrontPos);
	} else if (corners.canHeadToRr) {
		HeadToCorner(foundPos, foundIt, corners.rightRearPos);
	} else if (corners.canHeadToRf) {
		HeadToCorner(foundPos, foundIt, corners.rightFrontPos);
	}
}

static void
ChooseCorner(CPed *ped, const CornersOfCar &corners, CVector &foundPos, bool &foundIt)
{
	// Only order of conditions are different among enterTypes.
	if (ped->m_vehDoor == CAR_DOOR_RR) {
		ChooseCornerForRightRearDoor(corners, foundPos, foundIt);
	} else if(ped->m_vehDoor == CAR_DOOR_RF) {
		ChooseCornerForRightFrontDoor(corners, foundPos, foundIt);
	} else if (ped->m_vehDoor == CAR_DOOR_LF) {
		ChooseCornerForLeftFrontDoor(corners, foundPos, foundIt);
	} else if (ped->m_vehDoor == CAR_DOOR_LR) {
		ChooseCornerForLeftRearDoor(corners, foundPos, foundIt);
	}
}

bool
CPed::PossiblyFindBetterPosToSeekCar(CVector *pos, CVehicle *veh)
{
	bool foundIt = false;

	CVector helperPos = GetPosition();
	helperPos.z = pos->z - 0.5f;

	CVector foundPos = *pos;
	foundPos.z -= 0.5f;

	// If there is another car between target car and us.
	if (CWorld::TestSphereAgainstWorld((foundPos + helperPos) / 2.0f, 0.25f, veh, false, true, false, false, false, false)) {

		CColModel *vehCol = veh->GetModelInfo()->GetColModel();
		CVector *colMin = &vehCol->boundingBox.min;
		CVector *colMax = &vehCol->boundingBox.max;

		CVector leftRearPos = CVector(colMin->x - 0.5f, colMin->y - 0.5f, 0.0f);
		CVector rightRearPos = CVector(0.5f + colMax->x, colMin->y - 0.5f, 0.0f);
		CVector leftFrontPos = CVector(colMin->x - 0.5f, 0.5f + colMax->y, 0.0f);
		CVector rightFrontPos = CVector(0.5f + colMax->x, 0.5f + colMax->y, 0.0f);

		leftRearPos = veh->GetMatrix() * leftRearPos;
		rightRearPos = veh->GetMatrix() * rightRearPos;
		leftFrontPos = veh->GetMatrix() * leftFrontPos;
		rightFrontPos = veh->GetMatrix() * rightFrontPos;

		// Makes helperPos veh-ped distance vector.
		helperPos -= veh->GetPosition();

		// ?!? I think it's absurd to use this unless another function like SeekCar finds next pos. with it and we're trying to simulate it's behaviour.
		// On every run it returns another pos. for ped, with same distance to the veh.
		// Sequence of positions are not guaranteed, it depends on global pos. (So sometimes it returns positions to make ped draw circle, sometimes don't)
		helperPos = veh->GetMatrix() * helperPos;

		float vehForwardHeading = veh->GetForward().Heading();

		// I'm absolutely not sure about these namings.
		// NTVF = needed turn if we're looking to vehicle front and wanna look to...

		float potentialLrHeading = Atan2(leftRearPos.x - helperPos.x, leftRearPos.y - helperPos.y);
		float NTVF_LR = CGeneral::LimitRadianAngle(potentialLrHeading - vehForwardHeading);

		float potentialRrHeading = Atan2(rightRearPos.x - helperPos.x, rightRearPos.y - helperPos.y);
		float NTVF_RR = CGeneral::LimitRadianAngle(potentialRrHeading - vehForwardHeading);

		float potentialLfHeading = Atan2(leftFrontPos.x - helperPos.x, leftFrontPos.y - helperPos.y);
		float NTVF_LF = CGeneral::LimitRadianAngle(potentialLfHeading - vehForwardHeading);

		float potentialRfHeading = Atan2(rightFrontPos.x - helperPos.x, rightFrontPos.y - helperPos.y);
		float NTVF_RF = CGeneral::LimitRadianAngle(potentialRfHeading - vehForwardHeading);

		bool canHeadToLr = NTVF_LR <= -PI || NTVF_LR >= -HALFPI;

		bool canHeadToRr = NTVF_RR <= HALFPI || NTVF_RR >= PI;

		bool canHeadToLf = NTVF_LF >= 0.0f || NTVF_LF <= -HALFPI;

		bool canHeadToRf = NTVF_RF <= 0.0f || NTVF_RF >= HALFPI;

		ChooseCorner(this, { leftRearPos, rightRearPos, leftFrontPos, rightFrontPos, canHeadToLr, canHeadToRr, canHeadToLf, canHeadToRf }, foundPos, foundIt);
	}
	if (!foundIt)
		return false;

	helperPos = GetPosition() - foundPos;
	helperPos.z = 0.0f;
	if (helperPos.MagnitudeSqr() <= sq(0.5f))
		return false;

	pos->x = foundPos.x;
	pos->y = foundPos.y;
	return true;
}
