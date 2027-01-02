#include "common.h"
#include "main.h"
#include "Pools.h"
#include "Ped.h"
#include "General.h"
#include "PedWayAround.h"

static bool
IsLeftDoor(uint32 door)
{
	return door == CAR_DOOR_LF || door == CAR_DOOR_LR;
}

static bool
IsRightDoor(uint32 door)
{
	return door == CAR_DOOR_RF || door == CAR_DOOR_RR;
}

static bool
IsBackDoor(uint32 door)
{
	return door == CAR_DOOR_LR || door == CAR_DOOR_RR;
}

static bool
IsWayAround(CPed *ped, float angleToFaceObjCenter, int walkAroundType, int otherType)
{
	return ped->m_walkAroundType == walkAroundType || ped->m_walkAroundType == otherType
		|| !ped->m_walkAroundType && CGeneral::LimitRadianAngle(ped->m_fRotationDest - angleToFaceObjCenter) > 0.0f;
}

static bool
IsBlockedAt(int entityOnCorner, int entityOnOther1, int entityOnOther2)
{
	return entityOnCorner == 1 || entityOnCorner && !entityOnOther1 && !entityOnOther2;
}

static bool
IsGoingToLeftDoor(CPed *ped, const PedAtObject &side)
{
	return side.goingToEnterCar && IsLeftDoor(ped->m_vehDoor);
}

// What a ped at the left or right side of an object finds there
struct LongSideOfObject
{
	bool isDoorHere;
	float turn;	// above 0: the ped goes round the bottom
	int wayRoundBottom;
	int wayRoundTop;
};

static void
ChooseWayFromLongSide(CPed *ped, const PedAtObject &side, const LongSideOfObject &at)
{
	if (at.isDoorHere) {
		ped->m_walkAroundType = 0;
	} else if (at.turn >= 0.0f) {
		if (IsBlockedAt(side.entityOnBottomRightOfObj, side.entityOnTopLeftOfObj, side.entityOnTopRightOfObj)
			|| IsBlockedAt(side.entityOnBottomLeftOfObj, side.entityOnTopLeftOfObj, side.entityOnTopRightOfObj))
			ped->m_walkAroundType = at.wayRoundBottom;
	} else if (IsBlockedAt(side.entityOnTopRightOfObj, side.entityOnBottomRightOfObj, side.entityOnBottomLeftOfObj)
		|| IsBlockedAt(side.entityOnTopLeftOfObj, side.entityOnBottomRightOfObj, side.entityOnBottomLeftOfObj)) {
		ped->m_walkAroundType = at.wayRoundTop;
	}
}

// What a ped in front of or behind an object finds there
struct ShortSideOfObject
{
	bool isGoingLeft;
	int entityOnLeft;
	int wayRoundLeft;
	int entityOnRight;
	int wayRoundRight;
};

static bool
ChooseWayFromShortSide(CPed *ped, const PedAtObject &side, const ShortSideOfObject &at)
{
	if (at.isGoingLeft) {
		if (IsBlockedAt(at.entityOnLeft, side.entityOnTopRightOfObj, side.entityOnBottomRightOfObj))
			ped->m_walkAroundType = at.wayRoundLeft;
		return true;
	}
	if (IsBlockedAt(at.entityOnRight, side.entityOnTopLeftOfObj, side.entityOnBottomLeftOfObj)) {
		ped->m_walkAroundType = at.wayRoundRight;
		return true;
	}
	return false;
}

static bool
IsAtRightSide(const PedAtObject &side)
{
	return (side.angleDiffBtwObjCenterAndForward <= 0.0f || side.objUpsideDown) && (side.angleDiffBtwObjCenterAndForward < 0.0f || !side.objUpsideDown);
}

void
ChooseWayAround(CPed *ped, const PedAtObject &side)
{
	float turn = CGeneral::LimitRadianAngle(ped->m_fRotationDest - side.angleToFaceObjCenter);
	if (Abs(side.angleDiffBtwObjCenterAndForward) >= side.objTopRightHeading) {
		if (PI - side.objTopRightHeading >= Abs(side.angleDiffBtwObjCenterAndForward)) {
			if (IsAtRightSide(side)) {
				ChooseWayFromLongSide(ped, side, { side.goingToEnterCar && IsRightDoor(ped->m_vehDoor), turn, 1, 4 });
			} else {
				ChooseWayFromLongSide(ped, side, { IsGoingToLeftDoor(ped, side), -turn, 2, 3 });
			}
		} else {
			ChooseWayFromShortSide(ped, side, { IsGoingToLeftDoor(ped, side) || turn < 0.0f, side.entityOnTopLeftOfObj, 3, side.entityOnTopRightOfObj, 4 });
		}
	} else {
		if (!ChooseWayFromShortSide(ped, side, { IsGoingToLeftDoor(ped, side) || turn > 0.0f, side.entityOnBottomLeftOfObj, 2, side.entityOnBottomRightOfObj, 1 }))
			ped->m_walkAroundType = 0;
	}
}

static void
HeadPastRightCorner(CPed *ped, const FrontOfObject &front, CVector &localPosToHead)
{
	ped->m_fRotationDest = CGeneral::LimitRadianAngle(front.dirToSet - HALFPI);
	localPosToHead.x = front.adjustedColMax.x;
	localPosToHead.z = 0.0f;
	localPosToHead.y = front.adjustedColMax.y;
}

static void
HeadPastLeftCorner(CPed *ped, const FrontOfObject &front, CVector &localPosToHead)
{
	ped->m_fRotationDest = CGeneral::LimitRadianAngle(HALFPI + front.dirToSet);
	localPosToHead.x = front.adjustedColMin.x;
	localPosToHead.z = 0.0f;
	localPosToHead.y = front.adjustedColMax.y;
}

static bool
IsRightDoorReachable(CPed *ped, const FrontOfObject &front)
{
	return !IsLeftDoor(ped->m_vehDoor) && (!front.entityOnTopRightOfObj || front.entityOnTopLeftOfObj);
}

static bool
IsGoingToFrontOfCar(CPed *ped, const FrontOfObject &front)
{
	return front.goingToEnterCar && (!front.goingToEnterCarAndItsVan || !IsBackDoor(ped->m_vehDoor));
}

void
HeadPastFront(CPed *ped, const FrontOfObject &front, CVector &localPosToHead)
{
	if (IsGoingToFrontOfCar(ped, front)) {
		if (IsRightDoorReachable(ped, front)) {
			HeadPastRightCorner(ped, front, localPosToHead);
		} else {
			HeadPastLeftCorner(ped, front, localPosToHead);
		}
	} else if (IsWayAround(ped, front.angleToFaceObjCenter, 2, 3)) {
		HeadPastRightCorner(ped, front, localPosToHead);
	} else {
		HeadPastLeftCorner(ped, front, localPosToHead);
	}
}
