#include "common.h"
#include "harness.h"

#include "main.h"
#include "RpAnimBlend.h"
#include "Ped.h"
#include "AnimBlendAssociation.h"
#include "General.h"
#include "Replay.h"
#include "PedPlacement.h"
#include "Automobile.h"
#include "HandlingMgr.h"

CVector vecPedCarDoorAnimOffset;
CVector vecPedCarDoorLoAnimOffset;
CVector vecPedVanRearDoorAnimOffset;
CVector vecPedQuickDraggedOutCarAnimOffset;
CVector vecPedDraggedOutCarAnimOffset;
CVector vecPedTrainDoorAnimOffset;

// This function was mostly duplicate of GetLocalPositionToOpenCarDoor, so I've used it.
CVector
CPed::GetPositionToOpenCarDoor(CVehicle *veh, uint32 component)
{
	CVector localPos;
	CVector vehDoorPos;

	localPos = GetLocalPositionToOpenCarDoor(veh, component, 1.0f);
	vehDoorPos = Multiply3x3(veh->GetMatrix(), localPos) + veh->GetPosition();

/*
	// Not used.
	CVector localVehDoorOffset;

	if (veh->bIsVan && (component == VEHICLE_ENTER_REAR_LEFT || component == VEHICLE_ENTER_REAR_RIGHT)) {
		localVehDoorOffset = vecPedVanRearDoorAnimOffset;
	} else {
		if (veh->bIsLow) {
			localVehDoorOffset = vecPedCarDoorLoAnimOffset;
		} else {
			localVehDoorOffset = vecPedCarDoorAnimOffset;
		}
	}

	vehDoorPosWithoutOffset = Multiply3x3(veh->GetMatrix(), localPos + localVehDoorOffset) + veh->GetPosition();
*/
	return vehDoorPos;
}

static bool
IsPassengerToBeLeftAlone(CPed *ped, CVehicle *veh, CPed *rfPassenger)
{
	return rfPassenger && (rfPassenger->m_leader == ped || rfPassenger->bDontDragMeOutCar ||
		veh->VehicleCreatedBy == MISSION_VEHICLE && ped->m_objective == OBJECTIVE_ENTER_CAR_AS_DRIVER);
}

static bool
IsPassengerAtDoor(CPed *ped, CVehicle *veh)
{
	return ped->m_vehDoor == CAR_DOOR_RF && veh->pPassengers[0]
		|| ped->m_vehDoor == CAR_DOOR_LR && veh->pPassengers[1]
		|| ped->m_vehDoor == CAR_DOOR_RR && veh->pPassengers[2];
}

static bool
CanUseLeftFrontInstead(CVehicle *veh, CVector *enterOffset)
{
	return (veh->m_nGettingInFlags & CAR_DOOR_FLAG_RF) && veh->IsRoomForPedToLeaveCar(CAR_DOOR_LF, enterOffset);
}

static bool
IsSomebodyInTheWay(CPed *ped, CVehicle *veh)
{
	return ped->m_vehDoor == CAR_DOOR_LF && veh->pDriver || IsPassengerAtDoor(ped, veh);
}

static bool
MustUseLeftDoorInstead(CPed *ped, CVehicle *veh, CVector *enterOffset)
{
	CPed *rfPassenger = veh->pPassengers[0];
	return IsPassengerToBeLeftAlone(ped, veh, rfPassenger)
			&& veh->IsRoomForPedToLeaveCar(CAR_DOOR_LF, enterOffset)
		|| CanUseLeftFrontInstead(veh, enterOffset);
}

// Where a ped has to stand to open the front doors
struct FrontDoors
{
	CVector lfPos;
	CVector rfPos;
	CVector *enterOffset;
};

static void
TakeLeftFrontDoor(CPed *ped, CVehicle *veh, const FrontDoors &doors, CVector &posToOpen)
{
	if (veh->IsRoomForPedToLeaveCar(CAR_DOOR_LF, doors.enterOffset)) {
		ped->m_vehDoor = CAR_DOOR_LF;
		posToOpen = doors.lfPos;
	} else if (veh->IsRoomForPedToLeaveCar(CAR_DOOR_RF, doors.enterOffset)) {
		ped->m_vehDoor = CAR_DOOR_RF;
		posToOpen = doors.rfPos;
	}
}

void
CPed::GetNearestDoor(CVehicle *veh, CVector &posToOpen)
{
	CVector *enterOffset = nil;
	if (IsSomebodyInTheWay(this, veh))
	{
		enterOffset = &vecPedQuickDraggedOutCarAnimOffset;
	}

	CVector lfPos = GetPositionToOpenCarDoor(veh, CAR_DOOR_LF);
	CVector rfPos = GetPositionToOpenCarDoor(veh, CAR_DOOR_RF);

	// Left front door is closer
	if ((lfPos - GetPosition()).MagnitudeSqr2D() < (rfPos - GetPosition()).MagnitudeSqr2D()) {

		TakeLeftFrontDoor(this, veh, { lfPos, rfPos, enterOffset }, posToOpen);
	} else {

		if (veh->IsRoomForPedToLeaveCar(CAR_DOOR_RF, enterOffset)) {
			if (MustUseLeftDoorInstead(this, veh, enterOffset)) {

				m_vehDoor = CAR_DOOR_LF;
				posToOpen = lfPos;
			} else {
				m_vehDoor = CAR_DOOR_RF;
				posToOpen = rfPos;
			}
		} else if (veh->IsRoomForPedToLeaveCar(CAR_DOOR_LF, enterOffset)) {
			m_vehDoor = CAR_DOOR_LF;
			posToOpen = lfPos;
		}
	}
}

static bool
CanEnterFrontRightDoor(CVehicle *veh)
{
	return !veh->pPassengers[0]
	       && !(veh->m_nGettingInFlags & CAR_DOOR_FLAG_RF)
	       && veh->IsRoomForPedToLeaveCar(CAR_DOOR_RF, nil);
}

static bool
CanEnterRearLeftDoor(CVehicle *veh)
{
	return !veh->pPassengers[1]
	       && !(veh->m_nGettingInFlags & CAR_DOOR_FLAG_LR)
	       && veh->IsRoomForPedToLeaveCar(CAR_DOOR_LR, nil);
}

static bool
CanEnterRearRightDoor(CVehicle *veh)
{
	return !veh->pPassengers[2]
	       && !(veh->m_nGettingInFlags & CAR_DOOR_FLAG_RR)
	       && veh->IsRoomForPedToLeaveCar(CAR_DOOR_RR, nil);
}

static void
MakeSpaceIfBlocked(CVehicle *veh, bool canEnter)
{
	if (!canEnter)
		veh->ShufflePassengersToMakeSpace();
}

static bool
GetsInBusInFront(CPed *ped, CVehicle *veh, CVector &posToOpen)
{
	switch (veh->GetModelIndex()) {
		case MI_BUS:
			ped->m_vehDoor = CAR_DOOR_RF;
			posToOpen = CPed::GetPositionToOpenCarDoor(veh, CAR_DOOR_RF);
			return true;
		case MI_RHINO:
		default:
			break;
	}
	return false;
}

bool
CPed::GetNearestPassengerDoor(CVehicle *veh, CVector &posToOpen)
{
	CVector rfPos, lrPos, rrPos;
	bool canEnter = false;

	CVehicleModelInfo *vehModel = (CVehicleModelInfo *)CModelInfo::GetModelInfo(veh->GetModelIndex());

	if (GetsInBusInFront(this, veh, posToOpen))
		return true;


	CVector2D rfPosDist(999.0f, 999.0f);
	CVector2D lrPosDist(999.0f, 999.0f);
	CVector2D rrPosDist(999.0f, 999.0f);

	if (CanEnterFrontRightDoor(veh)) {

		rfPos = GetPositionToOpenCarDoor(veh, CAR_DOOR_RF);
		canEnter = true;
		rfPosDist = rfPos - GetPosition();
	}
	if (vehModel->m_numDoors == 4) {
		if (CanEnterRearLeftDoor(veh)) {
			lrPos = GetPositionToOpenCarDoor(veh, CAR_DOOR_LR);
			canEnter = true;
			lrPosDist = lrPos - GetPosition();
		}
		if (CanEnterRearRightDoor(veh)) {
			rrPos = GetPositionToOpenCarDoor(veh, CAR_DOOR_RR);
			canEnter = true;
			rrPosDist = rrPos - GetPosition();
		}

		// When the door we should enter is blocked by some object.
		MakeSpaceIfBlocked(veh, canEnter);
	}

	CVector2D nextToCompare = rfPosDist;
	posToOpen = rfPos;
	m_vehDoor = CAR_DOOR_RF;
	if (lrPosDist.MagnitudeSqr() < nextToCompare.MagnitudeSqr()) {
		m_vehDoor = CAR_DOOR_LR;
		posToOpen = lrPos;
		nextToCompare = lrPosDist;
	}

	if (rrPosDist.MagnitudeSqr() < nextToCompare.MagnitudeSqr()) {
		m_vehDoor = CAR_DOOR_RR;
		posToOpen = rrPos;
	}
	return canEnter;
}

void
CPed::GoToNearestDoor(CVehicle *veh)
{
	CVector posToOpen;
#ifdef REPLAY_HARNESS
	// GetNearestDoor leaves posToOpen unset when neither front door has room, so the
	// ped seeks leftover stack memory. Harness mode zeroes it to stay deterministic;
	// normal play keeps the original behaviour.
	if (CHarness::IsActive())
		posToOpen = CVector(0.0f, 0.0f, 0.0f);
#endif
	GetNearestDoor(veh, posToOpen);
	SetSeek(posToOpen, 0.5f);
	SetMoveState(PEDMOVE_RUN);
}

static void
SetOffsetFromKeyFrame(CAnimBlendSequence *seq, CVector &offset)
{
	KeyFrameTrans *lastFrame = (KeyFrameTrans*)seq->GetKeyFrame(seq->numFrames - 1);
	offset = lastFrame->translation;
}

static void
SetOffsetFromLastFrame(CAnimBlendSequence *seq, CVector &offset)
{
	if (seq->numFrames > 0) {
		if (!seq->HasTranslation())
			offset = CVector(0.0f, 0.0f, 0.0f);
		else {
			SetOffsetFromKeyFrame(seq, offset);
		}
	}
}

void
CPed::SetAnimOffsetForEnterOrExitVehicle(void)
{
	// FIX: If there were no translations on enter anims, there were overflows all over this function.

	CAnimBlendHierarchy *enterAssoc = CAnimManager::GetAnimAssociation(ASSOCGRP_STD, ANIM_STD_JACKEDCAR_LHS)->hierarchy;
	CAnimBlendSequence *seq = enterAssoc->sequences;
	CAnimManager::UncompressAnimation(enterAssoc);
	SetOffsetFromLastFrame(seq, vecPedDraggedOutCarAnimOffset);

	enterAssoc = CAnimManager::GetAnimAssociation(ASSOCGRP_STD, ANIM_STD_CAR_GET_IN_LHS)->hierarchy;
	seq = enterAssoc->sequences;
	CAnimManager::UncompressAnimation(enterAssoc);
	SetOffsetFromLastFrame(seq, vecPedCarDoorAnimOffset);

	enterAssoc = CAnimManager::GetAnimAssociation(ASSOCGRP_STD, ANIM_STD_CAR_GET_IN_LO_LHS)->hierarchy;
	seq = enterAssoc->sequences;
	CAnimManager::UncompressAnimation(enterAssoc);
	SetOffsetFromLastFrame(seq, vecPedCarDoorLoAnimOffset);

	enterAssoc = CAnimManager::GetAnimAssociation(ASSOCGRP_STD, ANIM_STD_QUICKJACKED)->hierarchy;
	seq = enterAssoc->sequences;
	CAnimManager::UncompressAnimation(enterAssoc);
	SetOffsetFromLastFrame(seq, vecPedQuickDraggedOutCarAnimOffset);

	enterAssoc = CAnimManager::GetAnimAssociation(ASSOCGRP_STD, ANIM_STD_VAN_GET_IN_REAR_LHS)->hierarchy;
	seq = enterAssoc->sequences;
	CAnimManager::UncompressAnimation(enterAssoc);
	SetOffsetFromLastFrame(seq, vecPedVanRearDoorAnimOffset);

	enterAssoc = CAnimManager::GetAnimAssociation(ASSOCGRP_STD, ANIM_STD_TRAIN_GETOUT)->hierarchy;
	seq = enterAssoc->sequences;
	CAnimManager::UncompressAnimation(enterAssoc);
	SetOffsetFromLastFrame(seq, vecPedTrainDoorAnimOffset);
}

CVector
CPed::GetPositionToOpenCarDoor(CVehicle *veh, uint32 component, float offset)
{	
	CVector doorPos;
	CMatrix vehMat(veh->GetMatrix());

	doorPos = Multiply3x3(vehMat, GetLocalPositionToOpenCarDoor(veh, component, offset));

	return veh->GetPosition() + doorPos;
}

static bool
IsRearDoorOfVan(CVehicle *veh, uint32 component)
{
	return veh->bIsVan && (component == CAR_DOOR_LR || component == CAR_DOOR_RR);
}

CVector
CPed::GetLocalPositionToOpenCarDoor(CVehicle *veh, uint32 component, float seatPosMult)
{
	CVehicleModelInfo *vehModel; 
	CVector vehDoorPos;
	CVector vehDoorOffset;
	float seatOffset;

	vehModel = (CVehicleModelInfo *)CModelInfo::GetModelInfo(veh->GetModelIndex());
	if (IsRearDoorOfVan(veh, component)) {
		seatOffset = 0.0f;
		vehDoorOffset = vecPedVanRearDoorAnimOffset;
	} else {
		seatOffset = veh->pHandling->fSeatOffsetDistance * seatPosMult;
		if (veh->bLowVehicle) {
			vehDoorOffset = vecPedCarDoorLoAnimOffset;
		} else {
			vehDoorOffset = vecPedCarDoorAnimOffset;
		}
	}

	switch (component) {
		case CAR_DOOR_RF:
			vehDoorPos = vehModel->GetFrontSeatPosn();
			vehDoorPos.x += seatOffset;
			vehDoorOffset.x = -vehDoorOffset.x;
			break;

		case CAR_DOOR_RR:
			vehDoorPos = vehModel->m_positions[CAR_POS_BACKSEAT];
			vehDoorPos.x += seatOffset;
			vehDoorOffset.x = -vehDoorOffset.x;
			break;

		case CAR_DOOR_LF:
			vehDoorPos = vehModel->GetFrontSeatPosn();
			vehDoorPos.x = -(vehDoorPos.x + seatOffset);
			break;

		case CAR_DOOR_LR:
			vehDoorPos = vehModel->m_positions[CAR_POS_BACKSEAT];
			vehDoorPos.x = -(vehDoorPos.x + seatOffset);
			break;

		default:
			vehDoorPos = vehModel->GetFrontSeatPosn();
			vehDoorOffset = CVector(0.0f, 0.0f, 0.0f);
	}
	return vehDoorPos - vehDoorOffset;
}

static bool
CannotSeekBoat(CPed *ped, CVehicle *boat)
{
	return ped->m_nPedState == PED_SEEK_IN_BOAT || boat->pDriver;
}

static bool
MustNotSeekBoat(CPed *ped, CVehicle *boat)
{
	return CannotSeekBoat(ped, boat)
#if defined VC_PED_PORTS || defined FIX_BUGS
		|| !ped->IsPedInControl()
#endif
		;
}

void
CPed::SetSeekBoatPosition(CVehicle *boat)
{
	if (MustNotSeekBoat(this, boat))
		return;

	SetStoredState();
	m_carInObjective = boat;
	m_carInObjective->RegisterReference((CEntity **) &m_carInObjective);
	m_pMyVehicle = boat;
	m_pMyVehicle->RegisterReference((CEntity **) &m_pMyVehicle);
	m_distanceToCountSeekDone = 0.5f;
	SetPedState(PED_SEEK_IN_BOAT);
}

static void
EnterBoatOnArrival(CPed *ped)
{
	if (ped->Seek()) {
		// We arrived to the boat
		ped->m_vehDoor = 0;
		ped->SetEnterCar(ped->m_carInObjective, 0);
	}
}

void
CPed::SeekBoatPosition(void)
{
	if (m_carInObjective && !m_carInObjective->pDriver) {
		CVehicleModelInfo *boatModel = m_carInObjective->GetModelInfo();

		CVector enterOffset;
		enterOffset = boatModel->GetFrontSeatPosn();
		enterOffset.x = 0.0f;
		CMatrix boatMat(m_carInObjective->GetMatrix());
		CVector boatEnterPos = Multiply3x3(boatMat, enterOffset);
		boatEnterPos += m_carInObjective->GetPosition();
		SetMoveState(PEDMOVE_WALK);
		m_vecSeekPos = boatEnterPos;
		EnterBoatOnArrival(this);
	} else
		RestorePreviousState();
}
