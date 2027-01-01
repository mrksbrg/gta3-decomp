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
ShouldSnapToGround(CPed *ped, const int &vehAnim)
{
	return ped->m_pVehicleAnim && vehAnim != ANIM_STD_VAN_GET_IN_REAR_LHS && vehAnim != ANIM_STD_VAN_CLOSE_DOOR_REAR_LHS && vehAnim != ANIM_STD_VAN_CLOSE_DOOR_REAR_RHS && vehAnim != ANIM_STD_VAN_GET_IN_REAR_RHS;
}

static bool
IsPlayingGetInAnim(CPed *ped, const int &vehAnim)
{
	return ped->m_pVehicleAnim &&
	       (vehAnim == ANIM_STD_CAR_GET_IN_RHS || vehAnim == ANIM_STD_CAR_GET_IN_LO_RHS || vehAnim == ANIM_STD_CAR_GET_IN_LHS || vehAnim == ANIM_STD_CAR_GET_IN_LO_LHS
	       || vehAnim == ANIM_STD_QUICKJACK || vehAnim == ANIM_STD_VAN_GET_IN_REAR_LHS || vehAnim == ANIM_STD_VAN_GET_IN_REAR_RHS);
}

static void
TakeShorterTurn(CPed *ped, float &limitedDest)
{
	if (PI + ped->m_fRotationCur < limitedDest) {
		limitedDest -= 2 * PI;
	} else if (ped->m_fRotationCur - PI > limitedDest) {
		limitedDest += 2 * PI;
	}
}

static void
StopSeeking(CPed *ped)
{
	ped->m_vecOffsetSeek.x = 0.0f;
	ped->m_vecOffsetSeek.y = 0.0f;
}

static void
TurnGraduallyToDest(CPed *ped, CVector &neededPos)
{
	float limitedDest = CGeneral::LimitRadianAngle(ped->m_fRotationDest);
	float timeUntilStateChange = (ped->m_nPedStateTimer - CTimer::GetTimeInMilliseconds())/600.0f;

	if (timeUntilStateChange <= 0.0f) {
		StopSeeking(ped);
	}
	ped->m_vecOffsetSeek.z = 0.0f;

	neededPos -= timeUntilStateChange * ped->m_vecOffsetSeek;

	TakeShorterTurn(ped, limitedDest);
	ped->m_fRotationCur -= (ped->m_fRotationCur - limitedDest) * (1.0f - timeUntilStateChange);
}

static void
KeepFalling(CPed *ped, CVector &neededPos, float nextZSpeed)
{
	ped->m_vecMoveSpeed.z = nextZSpeed;
	ped->ApplyMoveSpeed();
	// Removing below line breaks the animation
	neededPos.z = ped->GetPosition().z;
}

static void
StopMoving(CPed *ped)
{
	ped->m_vecMoveSpeed = CVector(0.0f, 0.0f, 0.0f);
}

static void
FallTowardsGround(CPed *ped, CVector &neededPos, CVector &autoZPos)
{
	float nextZSpeed = ped->m_vecMoveSpeed.z - GRAVITY * CTimer::GetTimeStep();

	// If we're not in ground at next step, apply animation
	if (neededPos.z + nextZSpeed >= autoZPos.z) {
		KeepFalling(ped, neededPos, nextZSpeed);
	} else {
		neededPos.z = autoZPos.z;
		StopMoving(ped);
	}
}

static bool
IsCapsized(CVehicle *veh)
{
	return veh->m_vehType == VEHICLE_TYPE_BOAT && veh->IsUpsideDown();
}

static void
RiseAboveCapsizedBoat(CVehicle *veh, CVector &autoZPos)
{
	if (IsCapsized(veh))
		autoZPos.z += 1.0f;
}

static void
FindGroundOrWaterZ(CVehicle *veh, CVector &autoZPos)
{
	if (veh->bIsInWater) {
		RiseAboveCapsizedBoat(veh, autoZPos);
	} else {
		CPedPlacement::FindZCoorForPed(&autoZPos);
	}
}

static bool
ShouldSinkSmoothly(CPed *ped, CVector &neededPos, float currentZ, const int &vehAnim)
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
TurnLikeCar(CPed *ped, CVehicle *veh, bool vehIsUpsideDown, float turnInBus)
{
	if (vehIsUpsideDown) {
		ped->m_fRotationDest = veh->GetForward().Heading();
	} else if (veh->bIsBus) {
		ped->m_fRotationDest = turnInBus + veh->GetForward().Heading();
	} else {
		ped->m_fRotationDest = veh->GetForward().Heading();
	}
}

static void
SetRotationAtLeftDoor(CPed *ped, CVehicle *veh, bool vehIsUpsideDown)
{
	TurnLikeCar(ped, veh, vehIsUpsideDown, -0.5f * PI);
}

static bool
IsAtRightDoor(CPed *ped)
{
	return ped->m_vehDoor == CAR_DOOR_RF || ped->m_vehDoor == CAR_DOOR_RR;
}

static void
SetRotationWithoutDoor(CPed *ped, CVehicle *veh, bool vehIsUpsideDown)
{
	TurnLikeCar(ped, veh, vehIsUpsideDown, 0.5f * PI);
}

static bool
IsAtLeftDoor(CPed *ped)
{
	return ped->m_vehDoor == CAR_DOOR_LF || ped->m_vehDoor == CAR_DOOR_LR;
}

static bool
LiesOnRoof(CVehicle *veh)
{
	return veh->GetUp().z <= -0.8f;
}

static void
SetRotationAtDoor(CPed *ped, bool &vehIsUpsideDown, CVehicle *veh)
{
	if (LiesOnRoof(veh))
		vehIsUpsideDown = true;

	if (IsAtRightDoor(ped)) {
		SetRotationAtRightDoor(ped, veh, vehIsUpsideDown);
	} else if (IsAtLeftDoor(ped)) {
		SetRotationAtLeftDoor(ped, veh, vehIsUpsideDown);
	} else {
		// I don't know will this part ever run(maybe boats?), but the game also handles that. I don't know is it intentional.

		SetRotationWithoutDoor(ped, veh, vehIsUpsideDown);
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

static bool
IsGettingOut(PedLineUpPhase phase)
{
	return phase == LINE_UP_TO_CAR_END || phase == LINE_UP_TO_CAR_2;
}

static bool
MaySitAlready(CPed *ped, PedLineUpPhase phase)
{
	return !ped->bChangedSeat && phase != LINE_UP_TO_CAR_2;
}

static void
PlaceAtDoor(CPed *ped, CVehicle *veh)
{
	CMatrix vehDoorMat(veh->GetMatrix());
	vehDoorMat.GetPosition() += Multiply3x3(vehDoorMat, ped->GetLocalPositionToOpenCarDoor(veh, ped->m_vehDoor, 0.0f));
	// VC couch anims are inverted, so they're fixing it here.
	ped->GetMatrix() = vehDoorMat;
}

static void
SinkSmoothly(CPed *ped, CVector &neededPos, float currentZ)
{
	float adjustedTimeStep;

	adjustedTimeStep = Max(ped->m_pVehicleAnim->timeStep, 0.1f);

	// Smoothly change ped position
	neededPos.z = currentZ - (currentZ - neededPos.z) / (ped->m_pVehicleAnim->GetTimeLeft() / adjustedTimeStep);
}

static void
SnapToGround(CPed *ped, CVector &neededPos, const CVector &autoZPos)
{
	neededPos.z = autoZPos.z;
	StopMoving(ped);
}

static void
RiseSmoothly(CPed *ped, CVector &neededPos, float currentZ)
{
	float adjustedTimeStep;

	adjustedTimeStep = Max(ped->m_pVehicleAnim->timeStep, 0.1f);

	// Smoothly change ped position
	neededPos.z = (neededPos.z - currentZ) / (ped->m_pVehicleAnim->GetTimeLeft() / adjustedTimeStep) + currentZ;
}

static void
PlaceAtSeat(CPed *ped, const CVector &neededPos)
{
	ped->SetPosition(neededPos);
	ped->SetHeading(ped->m_fRotationCur);
}

static CVector
FindLineUpPos(CPed *ped, CVehicle *veh, PedLineUpPhase phase, float seatPosMult)
{
	CVector neededPos;

	if (phase == LINE_UP_TO_CAR_2) {
		neededPos = ped->GetPosition();
	} else {
		neededPos = ped->GetPositionToOpenCarDoor(veh, ped->m_vehDoor, seatPosMult);
	}
	return neededPos;
}

static float
GetPlayedShare(CAnimBlendAssociation *anim)
{
	return anim->currentTime / anim->hierarchy->totalLength;
}

static float
GetRemainingShare(CAnimBlendAssociation *anim)
{
	return anim->GetTimeLeft() / anim->hierarchy->totalLength;
}

static void
LowerToGround(CPed *ped, CVector &neededPos, CVector &autoZPos, const int &vehAnim)
{
	float currentZ = ped->GetPosition().z;
	if (ShouldSnapToGround(ped, vehAnim)) {
		SnapToGround(ped, neededPos, autoZPos);
	} else if (ShouldSinkSmoothly(ped, neededPos, currentZ, vehAnim)) {
		SinkSmoothly(ped, neededPos, currentZ);
	}
}

static void
RaiseToSeat(CPed *ped, CVector &neededPos, CVector &autoZPos, const int &vehAnim)
{
	float currentZ = ped->GetPosition().z;
	if (IsPlayingGetInAnim(ped, vehAnim)) {
		RiseSmoothly(ped, neededPos, currentZ);
	} else if (ped->EnteringCar()) {
		neededPos.z = Max(currentZ, autoZPos.z);
	}
}

static bool
StaysSeated(CPed *ped, PedLineUpPhase phase)
{
	if (MaySitAlready(ped, phase)) {
		if (IsPlayingSitAnim(ped)) {
			ped->SetPedPositionInCar();
			return true;
		}
		ped->bChangedSeat = true;
	}
	return false;
}

static bool
KeepsItsPlace(CPed *ped, PedLineUpPhase phase)
{
	if (CReplay::IsPlayingBack())
		return true;

	if (StaysSeated(ped, phase))
		return true;
	return false;
}

static void
StopMovingAtStart(CPed *ped, PedLineUpPhase phase)
{
	if (phase == LINE_UP_TO_CAR_START) {
		StopMoving(ped);
	}
}

static void
PlaceInOrAtCar(CPed *ped, CVehicle *veh, const CVector &neededPos, bool isInCar)
{
	if (isInCar) {
		PlaceAtSeat(ped, neededPos);
	} else {
		PlaceAtDoor(ped, veh);
	}
}

#ifdef VC_PED_PORTS
static void
BlendInBus(CPed *ped, CVehicle *veh, bool &multExtractedFromAnimBus, float &zBlend)
{
	if (IsBus(veh)) {
		multExtractedFromAnimBus = true;
		zBlend = Min(ped->m_pVehicleAnim->currentTime / ped->m_pVehicleAnim->hierarchy->totalLength, 0.5f) / 0.5f;
	}
}
#endif

// How far a ped is from the seat while an animation of entering or leaving a car plays
enum eSeatDistance
{
	SEAT_PLAYED_SHARE,
	SEAT_REMAINING_SHARE,
	SEAT_REACHED,
	SEAT_LEFT,
};

struct tSeatAnim
{
	int anim;
	eSeatDistance distance;
	float blendStart;	// share of the animation after which the height is blended in, 0: not at all
};

static const tSeatAnim aSeatAnims[] = {
	{ ANIM_STD_JACKEDCAR_RHS, SEAT_PLAYED_SHARE, 0.3f },
	{ ANIM_STD_JACKEDCAR_LO_RHS, SEAT_PLAYED_SHARE, 0.3f },
	{ ANIM_STD_JACKEDCAR_LHS, SEAT_PLAYED_SHARE, 0.3f },
	{ ANIM_STD_JACKEDCAR_LO_LHS, SEAT_PLAYED_SHARE, 0.3f },
	{ ANIM_STD_VAN_GET_IN_REAR_LHS, SEAT_PLAYED_SHARE, 0.3f },
	{ ANIM_STD_VAN_GET_IN_REAR_RHS, SEAT_PLAYED_SHARE, 0.3f },
	{ ANIM_STD_QUICKJACKED, SEAT_PLAYED_SHARE, 0.5f },
	{ ANIM_STD_GETOUT_LHS, SEAT_PLAYED_SHARE, 0.5f },
	{ ANIM_STD_GETOUT_LO_LHS, SEAT_PLAYED_SHARE, 0.5f },
	{ ANIM_STD_GETOUT_RHS, SEAT_PLAYED_SHARE, 0.5f },
	{ ANIM_STD_GETOUT_LO_RHS, SEAT_PLAYED_SHARE, 0.5f },
	{ ANIM_STD_CRAWLOUT_LHS, SEAT_PLAYED_SHARE, 0.0f },
	{ ANIM_STD_CRAWLOUT_RHS, SEAT_PLAYED_SHARE, 0.0f },
	{ ANIM_STD_VAN_GET_OUT_REAR_LHS, SEAT_PLAYED_SHARE, 0.0f },
	{ ANIM_STD_VAN_GET_OUT_REAR_RHS, SEAT_PLAYED_SHARE, 0.0f },
	{ ANIM_STD_CAR_GET_IN_RHS, SEAT_REMAINING_SHARE, 0.0f },
	{ ANIM_STD_CAR_GET_IN_LHS, SEAT_REMAINING_SHARE, 0.0f },
	{ ANIM_STD_QUICKJACK, SEAT_REMAINING_SHARE, 0.0f },
	{ ANIM_STD_CAR_GET_IN_LO_LHS, SEAT_REMAINING_SHARE, 0.0f },
	{ ANIM_STD_CAR_GET_IN_LO_RHS, SEAT_REMAINING_SHARE, 0.0f },
	{ ANIM_STD_BOAT_DRIVE, SEAT_REMAINING_SHARE, 0.0f },
	{ ANIM_STD_CAR_CLOSE_DOOR_LHS, SEAT_REACHED, 0.0f },
	{ ANIM_STD_CAR_CLOSE_DOOR_LO_LHS, SEAT_REACHED, 0.0f },
	{ ANIM_STD_CAR_CLOSE_DOOR_RHS, SEAT_REACHED, 0.0f },
	{ ANIM_STD_CAR_CLOSE_DOOR_LO_RHS, SEAT_REACHED, 0.0f },
	{ ANIM_STD_CAR_SHUFFLE_RHS, SEAT_REACHED, 0.0f },
	{ ANIM_STD_CAR_SHUFFLE_LO_RHS, SEAT_REACHED, 0.0f },
	{ ANIM_STD_CAR_CLOSE_LHS, SEAT_LEFT, 0.0f },
	{ ANIM_STD_CAR_CLOSE_RHS, SEAT_LEFT, 0.0f },
	{ ANIM_STD_COACH_OPEN_LHS, SEAT_LEFT, 0.0f },
	{ ANIM_STD_COACH_OPEN_RHS, SEAT_LEFT, 0.0f },
	{ ANIM_STD_COACH_GET_IN_LHS, SEAT_LEFT, 0.0f },
	{ ANIM_STD_COACH_GET_IN_RHS, SEAT_LEFT, 0.0f },
	{ ANIM_STD_COACH_GET_OUT_LHS, SEAT_LEFT, 0.0f },
};

static const tSeatAnim*
FindSeatAnim(int anim)
{
	for (const tSeatAnim &row : aSeatAnims)
		if (row.anim == anim)
			return &row;
	return nil;
}

static float
FindSeatPosMult(eSeatDistance distance, CAnimBlendAssociation *anim)
{
	switch (distance) {
		case SEAT_PLAYED_SHARE: return GetPlayedShare(anim);
		case SEAT_REMAINING_SHARE: return GetRemainingShare(anim);
		case SEAT_REACHED: return 0.0f;
		default: return 1.0f;
	}
}

// What the animation of a ped says about its way to or from the seat
struct tSeatAnimation
{
	int vehAnim;	// set if there is an animation
	float seatPosMult;
#ifdef VC_PED_PORTS
	bool multExtractedFromAnim;
	bool multExtractedFromAnimBus;
	float zBlend;
#endif
};

#ifdef VC_PED_PORTS
static void
ReadHeightBlend(CPed *ped, CVehicle *veh, float blendStart, tSeatAnimation &seat)
{
	CAnimBlendAssociation *anim = ped->m_pVehicleAnim;
	if (blendStart > 0.0f) {
		seat.multExtractedFromAnim = true;
		seat.zBlend = Max(anim->currentTime / anim->hierarchy->totalLength - blendStart, 0.0f) / (1.0f - blendStart);
	}
	if (seat.vehAnim == ANIM_STD_CAR_GET_IN_RHS || seat.vehAnim == ANIM_STD_CAR_GET_IN_LHS)
		BlendInBus(ped, veh, seat.multExtractedFromAnimBus, seat.zBlend);
}
#endif

static void
ReadSeatAnimation(CPed *ped, CVehicle *veh, tSeatAnimation &seat)
{
	if (!ped->m_pVehicleAnim)
		return;

	seat.vehAnim = ped->m_pVehicleAnim->animId;

	const tSeatAnim *row = FindSeatAnim(seat.vehAnim);
	if (!row)
		return;

#ifdef VC_PED_PORTS
	ReadHeightBlend(ped, veh, row->blendStart, seat);
#endif
	seat.seatPosMult = FindSeatPosMult(row->distance, ped->m_pVehicleAnim);
}

static void
LowerPed(CPed *ped, CVector &neededPos, CVector &autoZPos, const tSeatAnimation &seat)
{
#ifdef VC_PED_PORTS
	if (seat.multExtractedFromAnim) {
		neededPos.z += (autoZPos.z - neededPos.z) * seat.zBlend;
		return;
	}
#endif
	LowerToGround(ped, neededPos, autoZPos, seat.vehAnim);
}

static void
RaisePed(CPed *ped, CVector &neededPos, CVector &autoZPos, const tSeatAnimation &seat)
{
#ifdef VC_PED_PORTS
	if (seat.multExtractedFromAnimBus) {
		float currentZ = ped->GetPosition().z;
		neededPos.z = (neededPos.z - currentZ) * seat.zBlend + currentZ;
		return;
	}
#endif
	RaiseToSeat(ped, neededPos, autoZPos, seat.vehAnim);
}

static void
StepOutOfCar(CPed *ped, bool vehIsUpsideDown, CVector &neededPos, CVector &autoZPos)
{
	neededPos.z = ped->GetPosition().z;

	if (ShouldFallToGround(ped->m_pMyVehicle, vehIsUpsideDown)) {
		FallTowardsGround(ped, neededPos, autoZPos);
	}
}

void
CPed::LineUpPedWithCar(PedLineUpPhase phase)
{
	bool vehIsUpsideDown = false;
	bool stillGettingInOut = false;
	tSeatAnimation seat = { };

	if (KeepsItsPlace(this, phase))
		return;
	StopMovingAtStart(this, phase);
	CVehicle *veh = m_pMyVehicle;

	// Not quite right, IsUpsideDown func. checks for <= -0.9f.
	SetRotationAtDoor(this, vehIsUpsideDown, veh);

	if (!bInVehicle)
		seat.seatPosMult = 1.0f;

	ReadSeatAnimation(this, veh, seat);

	CVector neededPos;

	neededPos = FindLineUpPos(this, veh, phase, seat.seatPosMult);

	CVector autoZPos = neededPos;

	FindGroundOrWaterZ(veh, autoZPos);

	if (IsGettingOut(phase))
		StepOutOfCar(this, vehIsUpsideDown, neededPos, autoZPos);

	if (autoZPos.z > neededPos.z) {
		LowerPed(this, neededPos, autoZPos, seat);
	} else if (phase == LINE_UP_TO_CAR_START && neededPos.z > GetPosition().z) {
		// We may need to raise up the ped
		RaisePed(this, neededPos, autoZPos, seat);
	}

	TurnTowardsCar(this, stillGettingInOut, veh, neededPos);

	PlaceInOrAtCar(this, veh, neededPos, seat.seatPosMult > 0.2f || vehIsUpsideDown);

}
