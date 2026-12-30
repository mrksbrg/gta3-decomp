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

static void
ChooseWayFromRight(CPed *ped, const PedAtObject &side)
{
	if (side.goingToEnterCar && IsRightDoor(ped->m_vehDoor)) {
		ped->m_walkAroundType = 0;
	} else {
		if (CGeneral::LimitRadianAngle(ped->m_fRotationDest - side.angleToFaceObjCenter) >= 0.0f) {
			if (IsBlockedAt(side.entityOnBottomRightOfObj, side.entityOnTopLeftOfObj, side.entityOnTopRightOfObj)) {
				ped->m_walkAroundType = 1;
			} else if (IsBlockedAt(side.entityOnBottomLeftOfObj, side.entityOnTopLeftOfObj, side.entityOnTopRightOfObj)) {
				ped->m_walkAroundType = 1;
			}
		} else {
			if (IsBlockedAt(side.entityOnTopRightOfObj, side.entityOnBottomRightOfObj, side.entityOnBottomLeftOfObj)) {
				ped->m_walkAroundType = 4;
			} else if (IsBlockedAt(side.entityOnTopLeftOfObj, side.entityOnBottomRightOfObj, side.entityOnBottomLeftOfObj)) {
				ped->m_walkAroundType = 4;
			}
		}
	}
}

static void
ChooseWayFromLeft(CPed *ped, const PedAtObject &side)
{
	if (side.goingToEnterCar && IsLeftDoor(ped->m_vehDoor)) {
		ped->m_walkAroundType = 0;
	} else {
		if (CGeneral::LimitRadianAngle(ped->m_fRotationDest - side.angleToFaceObjCenter) <= 0.0f) {
			if (IsBlockedAt(side.entityOnBottomLeftOfObj, side.entityOnTopLeftOfObj, side.entityOnTopRightOfObj)) {
				ped->m_walkAroundType = 2;
			} else if (IsBlockedAt(side.entityOnBottomRightOfObj, side.entityOnTopLeftOfObj, side.entityOnTopRightOfObj)) {
				ped->m_walkAroundType = 2;
			}
		} else {
			if (IsBlockedAt(side.entityOnTopLeftOfObj, side.entityOnBottomRightOfObj, side.entityOnBottomLeftOfObj)) {
				ped->m_walkAroundType = 3;
			} else if (IsBlockedAt(side.entityOnTopRightOfObj, side.entityOnBottomRightOfObj, side.entityOnBottomLeftOfObj)) {
				ped->m_walkAroundType = 3;
			}
		}
	}
}

static void
ChooseWayFromFront(CPed *ped, const PedAtObject &side)
{
	if (side.goingToEnterCar && IsLeftDoor(ped->m_vehDoor)
		|| CGeneral::LimitRadianAngle(ped->m_fRotationDest - side.angleToFaceObjCenter) < 0.0f) {
		if (IsBlockedAt(side.entityOnTopLeftOfObj, side.entityOnTopRightOfObj, side.entityOnBottomRightOfObj)) {
			ped->m_walkAroundType = 3;
		}
	} else if (IsBlockedAt(side.entityOnTopRightOfObj, side.entityOnTopLeftOfObj, side.entityOnBottomLeftOfObj)) {
		ped->m_walkAroundType = 4;
	}
}

static void
ChooseWayFromBack(CPed *ped, const PedAtObject &side)
{
	if (side.goingToEnterCar && IsLeftDoor(ped->m_vehDoor)
		|| CGeneral::LimitRadianAngle(ped->m_fRotationDest - side.angleToFaceObjCenter) > 0.0f) {
		if (IsBlockedAt(side.entityOnBottomLeftOfObj, side.entityOnTopRightOfObj, side.entityOnBottomRightOfObj)) {
			ped->m_walkAroundType = 2;
		}
	} else if (IsBlockedAt(side.entityOnBottomRightOfObj, side.entityOnTopLeftOfObj, side.entityOnBottomLeftOfObj)) {
		ped->m_walkAroundType = 1;
	} else {
		ped->m_walkAroundType = 0;
	}
}

static bool
IsAtRightSide(const PedAtObject &side)
{
	return (side.angleDiffBtwObjCenterAndForward <= 0.0f || side.objUpsideDown) && (side.angleDiffBtwObjCenterAndForward < 0.0f || !side.objUpsideDown);
}

void
ChooseWayAround(CPed *ped, const PedAtObject &side)
{
	if (Abs(side.angleDiffBtwObjCenterAndForward) >= side.objTopRightHeading) {
		if (PI - side.objTopRightHeading >= Abs(side.angleDiffBtwObjCenterAndForward)) {
			if (IsAtRightSide(side)) {
				ChooseWayFromRight(ped, side);
			} else {
				ChooseWayFromLeft(ped, side);
			}
		} else {
			ChooseWayFromFront(ped, side);
		}
	} else {
		ChooseWayFromBack(ped, side);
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
	} else {
		if (IsWayAround(ped, front.angleToFaceObjCenter, 2, 3)) {
			HeadPastRightCorner(ped, front, localPosToHead);
		} else {
			HeadPastLeftCorner(ped, front, localPosToHead);
		}
	}
}
