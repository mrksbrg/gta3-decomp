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

#ifdef VC_PED_PORTS
static bool
IsBus(CVehicle *veh)
{
	return veh && veh->IsCar() && veh->bIsBus;
}
#endif

static bool
ShouldFallToGround(CVehicle *veh, bool vehIsUpsideDown)
{
	return !veh->bIsBus || (veh->bIsBus && vehIsUpsideDown);
}

static bool
ShouldSnapToGround(CPed *ped, int vehAnim)
{
	return ped->m_pVehicleAnim && vehAnim != ANIM_STD_VAN_GET_IN_REAR_LHS && vehAnim != ANIM_STD_VAN_CLOSE_DOOR_REAR_LHS && vehAnim != ANIM_STD_VAN_CLOSE_DOOR_REAR_RHS && vehAnim != ANIM_STD_VAN_GET_IN_REAR_RHS;
}

static bool
IsPlayingGetInAnim(CPed *ped, int vehAnim)
{
	return ped->m_pVehicleAnim &&
	       (vehAnim == ANIM_STD_CAR_GET_IN_RHS || vehAnim == ANIM_STD_CAR_GET_IN_LO_RHS || vehAnim == ANIM_STD_CAR_GET_IN_LHS || vehAnim == ANIM_STD_CAR_GET_IN_LO_LHS
	       || vehAnim == ANIM_STD_QUICKJACK || vehAnim == ANIM_STD_VAN_GET_IN_REAR_LHS || vehAnim == ANIM_STD_VAN_GET_IN_REAR_RHS);
}

static void
TurnGraduallyToDest(CPed *ped, CVector &neededPos)
{
	float limitedDest = CGeneral::LimitRadianAngle(ped->m_fRotationDest);
	float timeUntilStateChange = (ped->m_nPedStateTimer - CTimer::GetTimeInMilliseconds())/600.0f;

	if (timeUntilStateChange <= 0.0f) {
		ped->m_vecOffsetSeek.x = 0.0f;
		ped->m_vecOffsetSeek.y = 0.0f;
	}
	ped->m_vecOffsetSeek.z = 0.0f;

	neededPos -= timeUntilStateChange * ped->m_vecOffsetSeek;

	if (PI + ped->m_fRotationCur < limitedDest) {
		limitedDest -= 2 * PI;
	} else if (ped->m_fRotationCur - PI > limitedDest) {
		limitedDest += 2 * PI;
	}
	ped->m_fRotationCur -= (ped->m_fRotationCur - limitedDest) * (1.0f - timeUntilStateChange);
}

static void
FallTowardsGround(CPed *ped, CVector &neededPos, CVector &autoZPos)
{
	float nextZSpeed = ped->m_vecMoveSpeed.z - GRAVITY * CTimer::GetTimeStep();

	// If we're not in ground at next step, apply animation
	if (neededPos.z + nextZSpeed >= autoZPos.z) {
		ped->m_vecMoveSpeed.z = nextZSpeed;
		ped->ApplyMoveSpeed();
		// Removing below line breaks the animation
		neededPos.z = ped->GetPosition().z;
	} else {
		neededPos.z = autoZPos.z;
		ped->m_vecMoveSpeed = CVector(0.0f, 0.0f, 0.0f);
	}
}

static void
FindGroundOrWaterZ(CVehicle *veh, CVector &autoZPos)
{
	if (veh->bIsInWater) {
		if (veh->m_vehType == VEHICLE_TYPE_BOAT && veh->IsUpsideDown())
			autoZPos.z += 1.0f;
	} else {
		CPedPlacement::FindZCoorForPed(&autoZPos);
	}
}

static bool
ShouldSinkSmoothly(CPed *ped, CVector &neededPos, float currentZ, int vehAnim)
{
	return neededPos.z < currentZ && ped->m_pVehicleAnim && vehAnim != ANIM_STD_VAN_CLOSE_DOOR_REAR_LHS && vehAnim != ANIM_STD_VAN_CLOSE_DOOR_REAR_RHS;
}

static bool
IsPlayingSitAnim(CPed *ped)
{
	if (RpAnimBlendClumpGetAssociation(ped->GetClump(), ANIM_STD_CAR_SIT))
		return true;
	if (RpAnimBlendClumpGetAssociation(ped->GetClump(), ANIM_STD_CAR_SIT_LO))
		return true;
	if (RpAnimBlendClumpGetAssociation(ped->GetClump(), ANIM_STD_CAR_SIT_P))
		return true;
	if (RpAnimBlendClumpGetAssociation(ped->GetClump(), ANIM_STD_CAR_SIT_P_LO))
		return true;
	return false;
}

static void
SetRotationAtRightDoor(CPed *ped, CVehicle *veh, bool vehIsUpsideDown)
{
	if (vehIsUpsideDown) {
		ped->m_fRotationDest = -PI + veh->GetForward().Heading();
	} else if (veh->bIsBus) {
		ped->m_fRotationDest = 0.5f * PI + veh->GetForward().Heading();
	} else {
		ped->m_fRotationDest = veh->GetForward().Heading();
	}
}

static void
SetRotationAtLeftDoor(CPed *ped, CVehicle *veh, bool vehIsUpsideDown)
{
	if (vehIsUpsideDown) {
		ped->m_fRotationDest = veh->GetForward().Heading();
	} else if (veh->bIsBus) {
		ped->m_fRotationDest = -0.5f * PI + veh->GetForward().Heading();
	} else {
		ped->m_fRotationDest = veh->GetForward().Heading();
	}
}

static void
SetRotationAtDoor(CPed *ped, bool &vehIsUpsideDown, CVehicle *veh)
{
	if (veh->GetUp().z <= -0.8f)
		vehIsUpsideDown = true;

	if (ped->m_vehDoor == CAR_DOOR_RF || ped->m_vehDoor == CAR_DOOR_RR) {
		SetRotationAtRightDoor(ped, veh, vehIsUpsideDown);
	} else if (ped->m_vehDoor == CAR_DOOR_LF || ped->m_vehDoor == CAR_DOOR_LR) {
		SetRotationAtLeftDoor(ped, veh, vehIsUpsideDown);
	} else {
		// I don't know will this part ever run(maybe boats?), but the game also handles that. I don't know is it intentional.

		if (vehIsUpsideDown) {
			ped->m_fRotationDest = veh->GetForward().Heading();
		} else if (veh->bIsBus) {
			ped->m_fRotationDest = 0.5f * PI + veh->GetForward().Heading();
		} else {
			ped->m_fRotationDest = veh->GetForward().Heading();
		}
	}
}

static void
TurnTowardsCar(CPed *ped, bool stillGettingInOut, CVehicle *veh, CVector &neededPos)
{
	if (CTimer::GetTimeInMilliseconds() < ped->m_nPedStateTimer)
		stillGettingInOut = veh->m_vehType != VEHICLE_TYPE_BOAT || ped->bOnBoat;

	if (!stillGettingInOut) {
		ped->m_fRotationCur = ped->m_fRotationDest;
	} else {
		TurnGraduallyToDest(ped, neededPos);
	}
}

void
CPed::LineUpPedWithCar(PedLineUpPhase phase)
{
	bool vehIsUpsideDown = false;
	bool stillGettingInOut = false;
	int vehAnim;
	float seatPosMult = 0.0f;
	float currentZ;
	float adjustedTimeStep;

	if (CReplay::IsPlayingBack())
		return;

	if (!bChangedSeat && phase != LINE_UP_TO_CAR_2) {
		if (IsPlayingSitAnim(this)) {
			SetPedPositionInCar();
			return;
		}
		bChangedSeat = true;
	}
	if (phase == LINE_UP_TO_CAR_START) {
		m_vecMoveSpeed = CVector(0.0f, 0.0f, 0.0f);
	}
	CVehicle *veh = m_pMyVehicle;

	// Not quite right, IsUpsideDown func. checks for <= -0.9f.
	SetRotationAtDoor(this, vehIsUpsideDown, veh);

	if (!bInVehicle)
		seatPosMult = 1.0f;

#ifdef VC_PED_PORTS
	bool multExtractedFromAnim = false;
	bool multExtractedFromAnimBus = false;
	float zBlend;
#endif
	if (m_pVehicleAnim) {
		vehAnim = m_pVehicleAnim->animId;

		switch (vehAnim) {
			case ANIM_STD_JACKEDCAR_RHS:
			case ANIM_STD_JACKEDCAR_LO_RHS:
			case ANIM_STD_JACKEDCAR_LHS:
			case ANIM_STD_JACKEDCAR_LO_LHS:
			case ANIM_STD_VAN_GET_IN_REAR_LHS:
			case ANIM_STD_VAN_GET_IN_REAR_RHS:
#ifdef VC_PED_PORTS
				multExtractedFromAnim = true;
				zBlend = Max(m_pVehicleAnim->currentTime / m_pVehicleAnim->hierarchy->totalLength - 0.3f, 0.0f) / (1.0f - 0.3f);
				// fall through
#endif
			case ANIM_STD_QUICKJACKED:
			case ANIM_STD_GETOUT_LHS:
			case ANIM_STD_GETOUT_LO_LHS:
			case ANIM_STD_GETOUT_RHS:
			case ANIM_STD_GETOUT_LO_RHS:
#ifdef VC_PED_PORTS
				if (!multExtractedFromAnim) {
					multExtractedFromAnim = true;
					zBlend = Max(m_pVehicleAnim->currentTime / m_pVehicleAnim->hierarchy->totalLength - 0.5f, 0.0f) / (1.0f - 0.5f);
				}
				// fall through
#endif
			case ANIM_STD_CRAWLOUT_LHS:
			case ANIM_STD_CRAWLOUT_RHS:
			case ANIM_STD_VAN_GET_OUT_REAR_LHS:
			case ANIM_STD_VAN_GET_OUT_REAR_RHS:
				seatPosMult = m_pVehicleAnim->currentTime / m_pVehicleAnim->hierarchy->totalLength;
				break;
			case ANIM_STD_CAR_GET_IN_RHS:
			case ANIM_STD_CAR_GET_IN_LHS:
#ifdef VC_PED_PORTS
				if (IsBus(veh)) {
					multExtractedFromAnimBus = true;
					zBlend = Min(m_pVehicleAnim->currentTime / m_pVehicleAnim->hierarchy->totalLength, 0.5f) / 0.5f;
				}
				// fall through
#endif
			case ANIM_STD_QUICKJACK:
			case ANIM_STD_CAR_GET_IN_LO_LHS:
			case ANIM_STD_CAR_GET_IN_LO_RHS:
			case ANIM_STD_BOAT_DRIVE:
				seatPosMult = m_pVehicleAnim->GetTimeLeft() / m_pVehicleAnim->hierarchy->totalLength;
				break;
			case ANIM_STD_CAR_CLOSE_DOOR_LHS:
			case ANIM_STD_CAR_CLOSE_DOOR_LO_LHS:
			case ANIM_STD_CAR_CLOSE_DOOR_RHS:
			case ANIM_STD_CAR_CLOSE_DOOR_LO_RHS:
			case ANIM_STD_CAR_SHUFFLE_RHS:
			case ANIM_STD_CAR_SHUFFLE_LO_RHS:
				seatPosMult = 0.0f;
				break;
			case ANIM_STD_CAR_CLOSE_LHS:
			case ANIM_STD_CAR_CLOSE_RHS:
			case ANIM_STD_COACH_OPEN_LHS:
			case ANIM_STD_COACH_OPEN_RHS:
			case ANIM_STD_COACH_GET_IN_LHS:
			case ANIM_STD_COACH_GET_IN_RHS:
			case ANIM_STD_COACH_GET_OUT_LHS:
				seatPosMult = 1.0f;
				break;
			default:
				break;
		}
	}

	CVector neededPos;

	if (phase == LINE_UP_TO_CAR_2) {
		neededPos = GetPosition();
	} else {
		neededPos = GetPositionToOpenCarDoor(veh, m_vehDoor, seatPosMult);
	}

	CVector autoZPos = neededPos;

	FindGroundOrWaterZ(veh, autoZPos);

	if (phase == LINE_UP_TO_CAR_END || phase == LINE_UP_TO_CAR_2) {
		neededPos.z = GetPosition().z;

		// Getting out
		if (ShouldFallToGround(veh, vehIsUpsideDown)) {
			FallTowardsGround(this, neededPos, autoZPos);
		}
	}

	if (autoZPos.z > neededPos.z) {
#ifdef VC_PED_PORTS
		if (multExtractedFromAnim) {
			neededPos.z += (autoZPos.z - neededPos.z) * zBlend;
		} else {
#endif
			currentZ = GetPosition().z;
			if (ShouldSnapToGround(this, vehAnim)) {
				neededPos.z = autoZPos.z;
				m_vecMoveSpeed = CVector(0.0f, 0.0f, 0.0f);
			} else if (ShouldSinkSmoothly(this, neededPos, currentZ, vehAnim)) {
				adjustedTimeStep = Max(m_pVehicleAnim->timeStep, 0.1f);

				// Smoothly change ped position
				neededPos.z = currentZ - (currentZ - neededPos.z) / (m_pVehicleAnim->GetTimeLeft() / adjustedTimeStep);
			}
#ifdef VC_PED_PORTS
		}
#endif
	} else {
		// We may need to raise up the ped
		if (phase == LINE_UP_TO_CAR_START) {
			currentZ = GetPosition().z;

			if (neededPos.z > currentZ) {
#ifdef VC_PED_PORTS
				if (multExtractedFromAnimBus) {
					neededPos.z = (neededPos.z - currentZ) * zBlend + currentZ;
				} else {
#endif
					if (IsPlayingGetInAnim(this, vehAnim)) {
						adjustedTimeStep = Max(m_pVehicleAnim->timeStep, 0.1f);

						// Smoothly change ped position
						neededPos.z = (neededPos.z - currentZ) / (m_pVehicleAnim->GetTimeLeft() / adjustedTimeStep) + currentZ;
					} else if (EnteringCar()) {
						neededPos.z = Max(currentZ, autoZPos.z);
					}
#ifdef VC_PED_PORTS
				}
#endif
			}
		}
	}

	TurnTowardsCar(this, stillGettingInOut, veh, neededPos);

	if (seatPosMult > 0.2f || vehIsUpsideDown) {
		SetPosition(neededPos);
		SetHeading(m_fRotationCur);
	} else {
		CMatrix vehDoorMat(veh->GetMatrix());
		vehDoorMat.GetPosition() += Multiply3x3(vehDoorMat, GetLocalPositionToOpenCarDoor(veh, m_vehDoor, 0.0f));
		// VC couch anims are inverted, so they're fixing it here.
		GetMatrix() = vehDoorMat;
	}

}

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

void
CPed::GetNearestDoor(CVehicle *veh, CVector &posToOpen)
{
	CVector *enterOffset = nil;
	if (m_vehDoor == CAR_DOOR_LF && veh->pDriver
		|| IsPassengerAtDoor(this, veh))
	{
		enterOffset = &vecPedQuickDraggedOutCarAnimOffset;
	}

	CVector lfPos = GetPositionToOpenCarDoor(veh, CAR_DOOR_LF);
	CVector rfPos = GetPositionToOpenCarDoor(veh, CAR_DOOR_RF);

	// Left front door is closer
	if ((lfPos - GetPosition()).MagnitudeSqr2D() < (rfPos - GetPosition()).MagnitudeSqr2D()) {

		if (veh->IsRoomForPedToLeaveCar(CAR_DOOR_LF, enterOffset)) {
			m_vehDoor = CAR_DOOR_LF;
			posToOpen = lfPos;
		} else if (veh->IsRoomForPedToLeaveCar(CAR_DOOR_RF, enterOffset)) {
			m_vehDoor = CAR_DOOR_RF;
			posToOpen = rfPos;
		}
	} else {

		if (veh->IsRoomForPedToLeaveCar(CAR_DOOR_RF, enterOffset)) {

			CPed *rfPassenger = veh->pPassengers[0];
			if (IsPassengerToBeLeftAlone(this, veh, rfPassenger)
					&& veh->IsRoomForPedToLeaveCar(CAR_DOOR_LF, enterOffset)
				|| CanUseLeftFrontInstead(veh, enterOffset)) {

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

bool
CPed::GetNearestPassengerDoor(CVehicle *veh, CVector &posToOpen)
{
	CVector rfPos, lrPos, rrPos;
	bool canEnter = false;

	CVehicleModelInfo *vehModel = (CVehicleModelInfo *)CModelInfo::GetModelInfo(veh->GetModelIndex());

	switch (veh->GetModelIndex()) {
		case MI_BUS:
			m_vehDoor = CAR_DOOR_RF;
			posToOpen = GetPositionToOpenCarDoor(veh, CAR_DOOR_RF);
			return true;
		case MI_RHINO:
		default:
			break;
	}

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
		if (!canEnter)
			veh->ShufflePassengersToMakeSpace();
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
SetOffsetFromLastFrame(CAnimBlendSequence *seq, CVector &offset)
{
	if (seq->numFrames > 0) {
		if (!seq->HasTranslation())
			offset = CVector(0.0f, 0.0f, 0.0f);
		else {
			KeyFrameTrans *lastFrame = (KeyFrameTrans*)seq->GetKeyFrame(seq->numFrames - 1);
			offset = lastFrame->translation;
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

CVector
CPed::GetLocalPositionToOpenCarDoor(CVehicle *veh, uint32 component, float seatPosMult)
{
	CVehicleModelInfo *vehModel; 
	CVector vehDoorPos;
	CVector vehDoorOffset;
	float seatOffset;

	vehModel = (CVehicleModelInfo *)CModelInfo::GetModelInfo(veh->GetModelIndex());
	if (veh->bIsVan && (component == CAR_DOOR_LR || component == CAR_DOOR_RR)) {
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

void
CPed::SetSeekBoatPosition(CVehicle *boat)
{
	if (CannotSeekBoat(this, boat)
#if defined VC_PED_PORTS || defined FIX_BUGS
		|| !IsPedInControl()
#endif
		)
		return;

	SetStoredState();
	m_carInObjective = boat;
	m_carInObjective->RegisterReference((CEntity **) &m_carInObjective);
	m_pMyVehicle = boat;
	m_pMyVehicle->RegisterReference((CEntity **) &m_pMyVehicle);
	m_distanceToCountSeekDone = 0.5f;
	SetPedState(PED_SEEK_IN_BOAT);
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
		if (Seek()) {
			// We arrived to the boat
			m_vehDoor = 0;
			SetEnterCar(m_carInObjective, 0);
		}
	} else
		RestorePreviousState();
}
