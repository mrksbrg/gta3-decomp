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
#include "PedWayAround.h"

// Actually GetLocalDirectionTo(Turn/Look)
int
CPed::GetLocalDirection(const CVector2D &posOffset)
{
	int direction;
	float angle;

	for (angle = posOffset.Heading() - m_fRotationCur + DEGTORAD(45.0f); angle < 0.0f; angle += TWOPI);

	for (direction = RADTODEG(angle)/90.0f; direction > 3; direction -= 4);

	// 0-forward, 1-left, 2-backward, 3-right.
	return direction;
}

#ifdef NEW_WALK_AROUND_ALGORITHM
// The way around an object that a ped has chosen
struct WayAroundObject
{
	CVector2D colMin;
	CVector2D colMax;
	uint32 enterDoorNode;
	bool itsVan;
};

static bool
IsForRearDoor(const WayAroundObject &way, uint32 door)
{
	return way.enterDoorNode == door && !way.itsVan;
}

static CVector
LocalPosAtFrontRight(const WayAroundObject &way, int walkAround)
{
	if (walkAround == 3 && way.enterDoorNode == CAR_DOOR_RF)
		return CVector(way.colMax.x, way.colMax.y - 1.0f, 0.0f);

	return CVector(way.colMax.x, way.colMax.y, 0.0f);
}

static CVector
LocalPosAtOtherCorner(const WayAroundObject &way, int walkAround)
{
	switch (walkAround) {
		case 0:
			if (way.enterDoorNode == CAR_DOOR_LF) 
				return CVector(way.colMin.x, way.colMax.y - 1.0f, 0.0f);
		case 1:
			return CVector(way.colMin.x, way.colMax.y, 0.0f);
		case 4:
			if (IsForRearDoor(way, CAR_DOOR_RR))
				return CVector(way.colMax.x, way.colMin.y + 1.0f, 0.0f);
		case 5:
			return CVector(way.colMax.x, way.colMin.y, 0.0f);
		default:
			return CVector(0.0f, 0.0f, 0.0f);
	}
}

static CVector
LocalPosAtBackLeft(const WayAroundObject &way, int walkAround)
{
	if (walkAround == 7 && IsForRearDoor(way, CAR_DOOR_LR))
		return CVector(way.colMin.x, way.colMin.y + 1.0f, 0.0f);

	return CVector(way.colMin.x, way.colMin.y, 0.0f);
}

CVector
LocalPosForWalkAround(const WayAroundObject &way, int walkAround) {
	switch (walkAround) {
		case 2:
		case 3:
			return LocalPosAtFrontRight(way, walkAround);
		case 6:
		case 7:
			return LocalPosAtBackLeft(way, walkAround);
		default:
			return LocalPosAtOtherCorner(way, walkAround);
	}
}

bool
CanWeSeeTheCorner(CVector2D dist, CVector2D fwdOffset)
{
	// because fov isn't important if dist is more then 5 unit, we want shortest way
	if (dist.Magnitude() > 5.0f)
		return true;

	if (DotProduct2D(dist, fwdOffset) < 0.0f)
		return false;

	return true;
}
#endif
// This function looks completely same on VC.
static bool
IsNotStreetPole(CEntity *obj)
{
	return obj->GetModelIndex() != MI_TRAFFICLIGHTS && obj->GetModelIndex() != MI_SINGLESTREETLIGHTS1 && obj->GetModelIndex() != MI_SINGLESTREETLIGHTS2;
}

static bool
IsHeadingForCar(CPed *ped)
{
	return ped->m_objective == OBJECTIVE_ENTER_CAR_AS_DRIVER || ped->m_objective == OBJECTIVE_ENTER_CAR_AS_PASSENGER
			|| ped->m_objective == OBJECTIVE_SOLICIT_VEHICLE;
}

static int
GetObstacleKind(CEntity *obstacle)
{
	if (obstacle->IsBuilding())
		return 1;
	if (obstacle->IsVehicle())
		return 2;
	return 3;
}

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

static void
TurnAfterHit(CPed *ped, float oldRotDest, float dirToSet)
{
	if (ped->m_fRotationDest != ped->m_fRotationCur && ped->bHitSomethingLastFrame) {
		if (ped->m_fRotationDest == oldRotDest) {
			ped->m_fRotationDest = oldRotDest;
		} else {
			ped->m_fRotationDest = CGeneral::LimitRadianAngle(PI + dirToSet);
		}
	}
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

static CEntity *
FindObstacleAtCorner(const CMatrix &objMat, CVector &posToCheck, float checkIntervalInDist, CEntity *obj)
{
	posToCheck.z = 0.0f;
	posToCheck = objMat * posToCheck;
	posToCheck.z += 0.6f;
	return CWorld::TestSphereAgainstWorld(posToCheck, checkIntervalInDist, obj,
		{ true, true, false, true, false, false });
}

static void
SetIntervalOfPlayer(float &checkIntervalInTime)
{
	if (FindPlayerPed()->m_fMoveSpeed <= 0.0f)
		checkIntervalInTime = 0.0f;
	else
		checkIntervalInTime = 2.0f / FindPlayerPed()->m_fMoveSpeed;
}

static void
SetIntervalOfChecks(CPed *ped, float &checkIntervalInTime)
{
	if (ped->IsPlayer()) {
		SetIntervalOfPlayer(checkIntervalInTime);
	} else {
		switch (ped->m_nMoveState) {
			case PEDMOVE_WALK:
				checkIntervalInTime = 2.0f;
				break;
			case PEDMOVE_RUN:
				checkIntervalInTime = 0.5f;
				break;
			case PEDMOVE_SPRINT:
				checkIntervalInTime = 0.5f;
				break;
			default:
				checkIntervalInTime = 0.0f;
				break;
		}
	}
}

static void
FitBoxToFallenPole(const CVector &objColMin, const CVector &objColMax, CVector2D &adjustedColMin, CVector2D &adjustedColMax)
{
	adjustedColMin.x = 1.2f * (adjustedColMin.x < adjustedColMin.y ? adjustedColMin.x : adjustedColMin.y);
	adjustedColMax.x = 1.2f * (adjustedColMax.x > adjustedColMax.y ? adjustedColMax.x : adjustedColMax.y);
	adjustedColMin.y = 1.2f * objColMin.z;
	adjustedColMax.y = 1.2f * objColMax.z;
}

static void
LimitDistance(float &dist, float distLimitForTimer)
{
	if (dist < 0.5f)
		dist = 0.5f;

	if (dist > distLimitForTimer)
		dist = distLimitForTimer;
}

static bool
IsGoingToBackOfVan(CPed *ped, bool goingToEnterCar, bool itsVan)
{
	return goingToEnterCar && itsVan && IsBackDoor(ped->m_vehDoor);
}

static bool
IsAtItsRightDoor(CPed *ped, bool goingToEnterCar, bool itsVan)
{
	return goingToEnterCar && (ped->m_vehDoor == CAR_DOOR_RF || (ped->m_vehDoor == CAR_DOOR_RR && !itsVan));
}

static bool
IsAtItsLeftDoor(CPed *ped, bool goingToEnterCar, bool itsVan)
{
	return goingToEnterCar && (ped->m_vehDoor == CAR_DOOR_LF || (ped->m_vehDoor == CAR_DOOR_LR && !itsVan));
}

static bool
IsRightCornerFreeForDoor(CPed *ped, int entityOnBottomLeftOfObj, int entityOnBottomRightOfObj)
{
	return !IsLeftDoor(ped->m_vehDoor) && (!entityOnBottomRightOfObj || entityOnBottomLeftOfObj);
}

// The sides of an object that a ped has to pass
struct SidesOfObject
{
	CVector2D adjustedColMin;
	CVector2D adjustedColMax;
	float dirToSet;
	float angleToFaceObjCenter;
	int entityOnBottomLeftOfObj;
	int entityOnBottomRightOfObj;
};

static void
HeadPastBackToDoor(CPed *ped, const SidesOfObject &sides, CVector &localPosToHead)
{
	if (IsRightCornerFreeForDoor(ped, sides.entityOnBottomLeftOfObj, sides.entityOnBottomRightOfObj)) {
		ped->m_fRotationDest = CGeneral::LimitRadianAngle(sides.dirToSet - HALFPI);
		localPosToHead.x = sides.adjustedColMax.x;
		localPosToHead.z = 0.0f;
		localPosToHead.y = sides.adjustedColMin.y;
	} else {
		ped->m_fRotationDest = CGeneral::LimitRadianAngle(HALFPI + sides.dirToSet);
		localPosToHead.x = sides.adjustedColMin.x;
		localPosToHead.z = 0.0f;
		localPosToHead.y = sides.adjustedColMin.y;
	}
}

static bool
IsGoingToCar(CPed *ped, CEntity *obj)
{
	return ped->m_pSeekTarget == obj && obj->IsVehicle() && IsHeadingForCar(ped);
}

#ifndef NEW_WALK_AROUND_ALGORITHM
static bool
AreAllCornersBlocked(int entityOnTopLeftOfObj, int entityOnTopRightOfObj, int entityOnBottomRightOfObj, int entityOnBottomLeftOfObj)
{
	return entityOnTopLeftOfObj && entityOnTopRightOfObj && entityOnBottomRightOfObj && entityOnBottomLeftOfObj;
}

// The way around an object that a ped can take
struct WayAtObject
{
	CVector2D adjustedColMin;
	CVector2D adjustedColMax;
	float dirToSet;
	float angleToFaceObjCenter;
	bool goingToEnterCar;
	bool goingToEnterCarAndItsVan;
	int entityOnTopLeftOfObj;
	int entityOnTopRightOfObj;
	float angleDiffBtwObjCenterAndForward;
	float objTopRightHeading;
	int entityOnBottomLeftOfObj;
	int entityOnBottomRightOfObj;
};

static bool
IsPastRightOfBack(CPed *ped, float angleToFaceObjCenter)
{
	if (ped->m_walkAroundType == 1 || ped->m_walkAroundType == 4)
		return false;

	return ped->m_walkAroundType || CGeneral::LimitRadianAngle(ped->m_fRotationDest - angleToFaceObjCenter) <= 0.0f;
}

static bool
HeadPastBackSide(CPed *ped, const WayAtObject &way, CVector &localPosToHead)
{
	if (way.goingToEnterCar) {
		if (way.goingToEnterCarAndItsVan && IsBackDoor(ped->m_vehDoor))
			return true;
		HeadPastBackToDoor(ped, { way.adjustedColMin, way.adjustedColMax, way.dirToSet, way.angleToFaceObjCenter, way.entityOnBottomLeftOfObj, way.entityOnBottomRightOfObj }, localPosToHead);
	} else if (IsPastRightOfBack(ped, way.angleToFaceObjCenter)) {
		ped->m_fRotationDest = CGeneral::LimitRadianAngle(way.dirToSet - HALFPI);
		localPosToHead.x = way.adjustedColMax.x;
		localPosToHead.z = 0.0f;
		localPosToHead.y = way.adjustedColMin.y;
	} else {
		ped->m_fRotationDest = CGeneral::LimitRadianAngle(HALFPI + way.dirToSet);
		localPosToHead.x = way.adjustedColMin.x;
		localPosToHead.z = 0.0f;
		localPosToHead.y = way.adjustedColMin.y;
	}
	return false;
}

static bool
HeadPastRight(CPed *ped, const WayAtObject &way, CVector &localPosToHead)
{
	if (!IsGoingToBackOfVan(ped, way.goingToEnterCar, way.goingToEnterCarAndItsVan)) {
		if (IsAtItsRightDoor(ped, way.goingToEnterCar, way.goingToEnterCarAndItsVan))
			return true;
		if (IsWayAround(ped, way.angleToFaceObjCenter, 4, 3)) {
			ped->m_fRotationDest = CGeneral::LimitRadianAngle(PI + way.dirToSet);
			localPosToHead.x = way.adjustedColMax.x;
			localPosToHead.z = 0.0f;
			localPosToHead.y = way.adjustedColMin.y;
		} else {
			ped->m_fRotationDest = way.dirToSet;
			localPosToHead.x = way.adjustedColMax.x;
			localPosToHead.z = 0.0f;
			localPosToHead.y = way.adjustedColMax.y;
		}
	} else {
		ped->m_fRotationDest = CGeneral::LimitRadianAngle(PI + way.dirToSet);
		localPosToHead.x = way.adjustedColMax.x;
		localPosToHead.z = 0.0f;
		localPosToHead.y = way.adjustedColMin.y;
	}
	return false;
}

static bool
HeadPastLeft(CPed *ped, const WayAtObject &way, CVector &localPosToHead)
{
	if (IsGoingToBackOfVan(ped, way.goingToEnterCar, way.goingToEnterCarAndItsVan)) {
		ped->m_fRotationDest = CGeneral::LimitRadianAngle(PI + way.dirToSet);
		localPosToHead.x = way.adjustedColMin.x;
		localPosToHead.z = 0.0f;
		localPosToHead.y = way.adjustedColMin.y;
	} else {
		if (IsAtItsLeftDoor(ped, way.goingToEnterCar, way.goingToEnterCarAndItsVan))
			return true;
		if (IsWayAround(ped, way.angleToFaceObjCenter, 1, 2)) {
			ped->m_fRotationDest = way.dirToSet;
			localPosToHead.x = way.adjustedColMin.x;
			localPosToHead.z = 0.0f;
			localPosToHead.y = way.adjustedColMax.y;
		} else {
			ped->m_fRotationDest = CGeneral::LimitRadianAngle(PI + way.dirToSet);
			localPosToHead.x = way.adjustedColMin.x;
			localPosToHead.z = 0.0f;
			localPosToHead.y = way.adjustedColMin.y;
		}
	}
	return false;
}

static bool
HeadPastSide(CPed *ped, const WayAtObject &way, CVector &localPosToHead)
{
	if (way.angleDiffBtwObjCenterAndForward <= 0.0f) {
		if (HeadPastRight(ped, way, localPosToHead))
			return true;
	} else if (HeadPastLeft(ped, way, localPosToHead)) {
		return true;
	}
	return false;
}

static bool
HeadForWayAround(CPed *ped, const WayAtObject &way, CVector &localPosToHead)
{
	if (Abs(way.angleDiffBtwObjCenterAndForward) < way.objTopRightHeading) {
		return HeadPastBackSide(ped, way, localPosToHead);
	} else if (PI - way.objTopRightHeading >= Abs(way.angleDiffBtwObjCenterAndForward)) {
		return HeadPastSide(ped, way, localPosToHead);
	} else {
		HeadPastFront(ped, { way.adjustedColMin, way.adjustedColMax, way.dirToSet, way.angleToFaceObjCenter, way.goingToEnterCar, way.goingToEnterCarAndItsVan,
			way.entityOnTopLeftOfObj, way.entityOnTopRightOfObj }, localPosToHead);
	}
	return false;
}
#endif

#ifdef NEW_WALK_AROUND_ALGORITHM
static uint32
FindDoorToEnter(CPed *ped, bool goingToEnterCar)
{
	return goingToEnterCar ? ped->m_vehDoor : 0;
}

static void
ChooseTurnAtCorner(CPed *ped, const CVector &corner, int typeOfRightTurns, int typeOfLeftTurns)
{
	int dirToGo;
	dirToGo = ped->GetLocalDirection(corner);
	if (dirToGo == 1)
		ped->m_walkAroundType = typeOfRightTurns; // ALL of the next turns will be right turn
	else if (dirToGo == 3)
		ped->m_walkAroundType = typeOfLeftTurns; // ALL of the next turns will be left turn
}

static void
TurnToLeftWay(CPed *ped)
{
	ped->m_walkAroundType -= 2;
	if (ped->m_walkAroundType < 0)
		ped->m_walkAroundType = 7;
	else
		ped->m_walkAroundType += 1;
}

static void
TurnToRightWay(CPed *ped)
{
	ped->m_walkAroundType += 2;
	if (ped->m_walkAroundType > 7)
		ped->m_walkAroundType = 0;
	else
		ped->m_walkAroundType -= 1;
}

static void
TurnAroundAtObject(CPed *ped)
{
	if (ped->m_walkAroundType % 2 == 0) {
		TurnToLeftWay(ped);
	} else {
		TurnToRightWay(ped);
	}
}

static void
FindNextWayRight(int &nextWalkAround)
{
	nextWalkAround += 2;
	if (nextWalkAround > 6)
		nextWalkAround = 0;
}

static void
FindNextWayLeft(int &nextWalkAround)
{
	nextWalkAround -= 2;
	if (nextWalkAround < 0)
		nextWalkAround = 7;
}

static void
FindNextWayAround(CPed *ped, int &nextWalkAround)
{
	if (ped->m_walkAroundType % 2 == 0) {
		FindNextWayRight(nextWalkAround);
	} else {
		FindNextWayLeft(nextWalkAround);
	}
}

static void
GoToBottomRight(CPed *ped, const CVector &corner, bool goingToEnterCar, CVector &cornerToGo)
{
	if (goingToEnterCar && IsRightDoor(ped->m_vehDoor)) {
		cornerToGo = corner;
		ped->m_walkAroundType = 5;
	} else if (CanWeSeeTheCorner(corner, ped->GetForward())) {
		cornerToGo = corner;
		ChooseTurnAtCorner(ped, corner, 4, 5);
	}
}

static void
GoToBottomLeft(CPed *ped, const CVector &corner, bool goingToEnterCar, CVector &cornerToGo)
{
	if (goingToEnterCar && IsLeftDoor(ped->m_vehDoor)) {
		cornerToGo = corner;
		ped->m_walkAroundType = 6;
	} else if (CanWeSeeTheCorner(corner, ped->GetForward())) {
		cornerToGo = corner;
		ChooseTurnAtCorner(ped, corner, 6, 7);
	}
}

static bool
IsStuckAtCorner(CPed *ped, bool currentRouteIsClear, const CVector &posToHead, const CVector &nextPosToHead)
{
	return !currentRouteIsClear ||
		((posToHead - ped->GetPosition()).Magnitude2D() < 0.8f &&
			!CWorld::GetIsLineOfSightClear(ped->GetPosition() + ped->GetForward(), nextPosToHead,
			{ true, true, true, true, true, true, false }));
}

static void
HeadForNextCorner(CPed *ped, const CMatrix &objMat, const WayAroundObject &way, CVector &localPosToHead)
{
	int nextWalkAround = ped->m_walkAroundType;
	FindNextWayAround(ped, nextWalkAround);

	CVector nextPosToHead = objMat * LocalPosForWalkAround(way, nextWalkAround);
	bool nextRouteIsClear = CWorld::GetIsLineOfSightClear(ped->GetPosition(), nextPosToHead, { true, true, true, true, true, true, false });

	if(nextRouteIsClear)
		ped->m_walkAroundType = nextWalkAround;
	else {
		CVector posToHead = objMat * LocalPosForWalkAround(way, ped->m_walkAroundType);
		bool currentRouteIsClear = CWorld::GetIsLineOfSightClear(ped->GetPosition(), posToHead,
			{ true, true, true, true, true, true, false });

		/* Either;
		 *	- Some obstacle came in and it's impossible to reach current destination
		 *	- We reached to the destination, but since next route is not clear, we're turning around us
		 */
		if (IsStuckAtCorner(ped, currentRouteIsClear, posToHead, nextPosToHead)) {

			// Change both target and direction (involves changing even/oddness)
			TurnAroundAtObject(ped);

		}
	}

	localPosToHead = LocalPosForWalkAround(way, ped->m_walkAroundType);
}

// The corner of an object that a ped goes to, and from where it goes back
struct CornerOfWay
{
	CVector cornerToGo;
	int iWouldPreferGoingBack; // 1:left 2:right
	bool goingToEnterCar;
};

static void
TryBottomRight(CPed *ped, const CVector &corner, CornerOfWay &way)
{
	if (way.iWouldPreferGoingBack == 2)
		ped->m_walkAroundType = 4;
	else if (corner.Magnitude2D() < way.cornerToGo.Magnitude2D()) {
		GoToBottomRight(ped, corner, way.goingToEnterCar, way.cornerToGo);
	}
}

static void
TryBottomLeft(CPed *ped, const CVector &corner, CornerOfWay &way)
{
	if (way.iWouldPreferGoingBack == 1)
		ped->m_walkAroundType = 7;
	else if (corner.Magnitude2D() < way.cornerToGo.Magnitude2D()) {
		GoToBottomLeft(ped, corner, way.goingToEnterCar, way.cornerToGo);
	}
}

static void
GoToTopLeft(CPed *ped, const CVector &corner, CornerOfWay &way)
{
	if (way.goingToEnterCar && IsLeftDoor(ped->m_vehDoor)) {
		way.cornerToGo = corner;
		ped->m_walkAroundType = 1;

		if (ped->m_vehDoor == CAR_DOOR_LR)
			way.iWouldPreferGoingBack = 1;
	} else if(CanWeSeeTheCorner(corner, ped->GetForward())){
		way.cornerToGo = corner;
		ChooseTurnAtCorner(ped, corner, 0, 1);
	}
}

static void
GoToTopRight(CPed *ped, const CVector &corner, CornerOfWay &way)
{
	if (corner.Magnitude2D() < way.cornerToGo.Magnitude2D()) {
		if (way.goingToEnterCar && IsRightDoor(ped->m_vehDoor)) {
			way.cornerToGo = corner;
			ped->m_walkAroundType = 2;

			if (ped->m_vehDoor == CAR_DOOR_RR)
				way.iWouldPreferGoingBack = 2;
		} else if (CanWeSeeTheCorner(corner, ped->GetForward())) {
			way.cornerToGo = corner;
			ChooseTurnAtCorner(ped, corner, 2, 3);
		}
	}
}
#endif

static void
FitToFallenPole(CEntity *obj, CMatrix &objMat, float &dirToSet, CVector &objColCenter)
{
	dirToSet = objMat.GetUp().Heading();
	objMat.SetUnity();
	objMat.RotateZ(dirToSet);
	objMat.GetPosition() += obj->GetPosition();
	objColCenter = obj->GetPosition();
}

static void
PrepareToEnterCar(CPed *ped, CEntity *obj, float &checkIntervalInTime, bool &itsVan)
{
	if (ped->IsPlayer())
		checkIntervalInTime = 0.0f;

	if (((CVehicle*)obj)->bIsVan)
		itsVan = true;
}

static void
GoToSideOfObject(CPed *ped, const CMatrix &objMat, bool objUpsideDown, CVector &localPosToHead)
{
	if (objUpsideDown)
		localPosToHead.x = localPosToHead.x * -1.0f;

	localPosToHead = objMat * localPosToHead;
	ped->m_actionX = localPosToHead.x;
	ped->m_actionY = localPosToHead.y;
	localPosToHead -= ped->GetPosition();
	ped->m_fRotationDest = CGeneral::LimitRadianAngle(localPosToHead.Heading());
}

static bool
HasToLookAgain(CPed *ped, CEntity *obj)
{
	return CTimer::GetTimeInMilliseconds() > ped->m_collidingThingTimer || ped->m_collidingEntityWhileFleeing != obj;
}

static void
SetTimeToWalk(CPed *ped, const CVector &localPosToHead, float distLimitForTimer, float checkIntervalInTime)
{
	float dist = localPosToHead.Magnitude2D();
	LimitDistance(dist, distLimitForTimer);
	ped->m_nPedStateTimer = CTimer::GetTimeInMilliseconds() + 280.0f * dist * checkIntervalInTime;
}

static void
RememberObject(CPed *ped, CEntity *obj)
{
	ped->m_collidingEntityWhileFleeing = obj;
	ped->m_collidingEntityWhileFleeing->RegisterReference((CEntity**) &ped->m_collidingEntityWhileFleeing);

	// TODO: This random may need to be changed.
	ped->m_collidingThingTimer = CTimer::GetTimeInMilliseconds() + 512 + CGeneral::GetRandomNumber();
}

static void
FitToStandingPole(CEntity *obj, const CVector2D &adjustedColMax, CVector &objColCenter, float &distLimitForTimer)
{
	objColCenter.x = adjustedColMax.x - 0.25f;
	objColCenter = obj->GetMatrix() * objColCenter;
	distLimitForTimer = 0.75f;
}

static bool
IsStandingStill(CPed *ped)
{
	return ped->m_nMoveState == PEDMOVE_NONE || ped->m_nMoveState == PEDMOVE_STILL;
}

static void
LimitIntervalInDist(float &checkIntervalInDist, const CVector &objColMin, const CVector &objColMax)
{
	checkIntervalInDist = Max(checkIntervalInDist, 0.5f);
	checkIntervalInDist = Min(checkIntervalInDist, (objColMax.z - objColMin.z) / 2.0f);
}

#ifndef PEDS_REPORT_CRIMES_ON_PHONE
static bool
HasRunFromPhone(CPed *ped, CEntity *obj)
{
	if (ped->CharCreatedBy != MISSION_CHAR && obj->GetModelIndex() == MI_PHONEBOOTH1) {
		bool isRunning = ped->m_nMoveState == PEDMOVE_RUN || ped->m_nMoveState == PEDMOVE_SPRINT;
		ped->SetFindPathAndFlee(obj, 5000, !isRunning);
		return true;
	}
	return false;
}
#endif

// What stands at the corners of an object
struct KindsAtCorners
{
	int entityOnTopLeftOfObj;
	int entityOnBottomLeftOfObj;
	int entityOnTopRightOfObj;
	int entityOnBottomRightOfObj;
};

static void
ForgetCorners(KindsAtCorners &kinds)
{
	kinds.entityOnTopLeftOfObj = 0;
	kinds.entityOnBottomLeftOfObj = 0;
	kinds.entityOnTopRightOfObj = 0;
	kinds.entityOnBottomRightOfObj = 0;
}

// An object that a ped looks at to find a way around it
struct LookAtObject
{
	CPed *ped;
	CEntity *obj;
	CVector2D adjustedColMin;
	CVector2D adjustedColMax;
	float checkIntervalInDist;
	bool goingToEnterCar;
	bool objUpsideDown;
#ifndef NEW_WALK_AROUND_ALGORITHM
	float angleToFaceObjCenter;
	float angleDiffBtwObjCenterAndForward;
	float objTopRightHeading;
#endif
};

#ifndef NEW_WALK_AROUND_ALGORITHM
static void
DecideOnWay(const LookAtObject &look, KindsAtCorners &kinds, bool collidingThingChanged)
{
	if (AreAllCornersBlocked(kinds.entityOnTopLeftOfObj, kinds.entityOnTopRightOfObj, kinds.entityOnBottomRightOfObj, kinds.entityOnBottomLeftOfObj)) {
		collidingThingChanged = false;
		ForgetCorners(kinds);
	}

	if (!collidingThingChanged) {
		look.ped->m_walkAroundType = 0;
	} else {
		ChooseWayAround(look.ped, { look.angleToFaceObjCenter, look.angleDiffBtwObjCenterAndForward, look.objTopRightHeading, look.goingToEnterCar,
			look.objUpsideDown, kinds.entityOnTopLeftOfObj, kinds.entityOnBottomLeftOfObj,
			kinds.entityOnTopRightOfObj, kinds.entityOnBottomRightOfObj });
	}
}
#endif

static void
FindKindsAtCorners(const CMatrix &objMat, const LookAtObject &look, KindsAtCorners &kinds)
{
	CEntity *obstacle;
#ifdef NEW_WALK_AROUND_ALGORITHM
	CVector farAway = CVector(10.0f, 10.0f, 10.0f);
	look.ped->m_walkAroundType = 0;
	CornerOfWay way = { farAway, 0, look.goingToEnterCar };
#endif
	float adjustedCheckInterval = 0.7f * look.checkIntervalInDist;
	CVector posToCheck;

	// Top left of obj
	posToCheck.x = look.adjustedColMin.x + adjustedCheckInterval;
	posToCheck.y = look.adjustedColMax.y - adjustedCheckInterval;
	obstacle = FindObstacleAtCorner(objMat, posToCheck, look.checkIntervalInDist, look.obj);
	if (obstacle) {
		kinds.entityOnTopLeftOfObj = GetObstacleKind(obstacle);
	}
#ifdef NEW_WALK_AROUND_ALGORITHM
	else {
		CVector tl = look.obj->GetMatrix() * CVector(look.adjustedColMin.x, look.adjustedColMax.y, 0.0f) - look.ped->GetPosition();
		GoToTopLeft(look.ped, tl, way);
	}
#endif

	// Top right of obj
	posToCheck.x = look.adjustedColMax.x - adjustedCheckInterval;
	posToCheck.y = look.adjustedColMax.y - adjustedCheckInterval;
	obstacle = FindObstacleAtCorner(objMat, posToCheck, look.checkIntervalInDist, look.obj);
	if (obstacle) {
		kinds.entityOnTopRightOfObj = GetObstacleKind(obstacle);
	}
#ifdef NEW_WALK_AROUND_ALGORITHM
	else {
		CVector tr = look.obj->GetMatrix() * CVector(look.adjustedColMax.x, look.adjustedColMax.y, 0.0f) - look.ped->GetPosition();
		GoToTopRight(look.ped, tr, way);
	}
#endif

	// Bottom right of obj
	posToCheck.x = look.adjustedColMax.x - adjustedCheckInterval;
	posToCheck.y = look.adjustedColMin.y + adjustedCheckInterval;
	obstacle = FindObstacleAtCorner(objMat, posToCheck, look.checkIntervalInDist, look.obj);
	if (obstacle) {
		kinds.entityOnBottomRightOfObj = GetObstacleKind(obstacle);
	}
#ifdef NEW_WALK_AROUND_ALGORITHM
	else {
		CVector br = look.obj->GetMatrix() * CVector(look.adjustedColMax.x, look.adjustedColMin.y, 0.0f) - look.ped->GetPosition();
		TryBottomRight(look.ped, br, way);
	}
#endif

	// Bottom left of obj
	posToCheck.x = look.adjustedColMin.x + adjustedCheckInterval;
	posToCheck.y = look.adjustedColMin.y + adjustedCheckInterval;
	obstacle = FindObstacleAtCorner(objMat, posToCheck, look.checkIntervalInDist, look.obj);
	if (obstacle) {
		kinds.entityOnBottomLeftOfObj = GetObstacleKind(obstacle);
	}
#ifdef NEW_WALK_AROUND_ALGORITHM
	else {
		CVector bl = look.obj->GetMatrix() * CVector(look.adjustedColMin.x, look.adjustedColMin.y, 0.0f) - look.ped->GetPosition();
		TryBottomLeft(look.ped, bl, way);
	}
#endif
}

static void
FindWayAroundObject(const CMatrix &objMat, const LookAtObject &look, KindsAtCorners &kinds)
{
	if (!HasToLookAgain(look.ped, look.obj))
		return;

	bool collidingThingChanged = true;

#ifndef NEW_WALK_AROUND_ALGORITHM
	if (!look.obj->IsVehicle() || look.objUpsideDown) {
		collidingThingChanged = false;
	} else {		
#endif
		FindKindsAtCorners(objMat, look, kinds);
#ifndef NEW_WALK_AROUND_ALGORITHM
	}

	DecideOnWay(look, kinds, collidingThingChanged);
#endif
}

void
CPed::SetDirectionToWalkAroundObject(CEntity *obj)
{
	float distLimitForTimer = 8.0f;
	CColModel *objCol = CModelInfo::GetColModel(obj->GetModelIndex());
	CVector objColMin = objCol->boundingBox.min;
	CVector objColMax = objCol->boundingBox.max;
	CVector objColCenter = (objColMin + objColMax) / 2.0f;
	CMatrix objMat(obj->GetMatrix());
	float dirToSet = obj->GetForward().Heading();
	bool goingToEnterCarAndItsVan = false;
	bool goingToEnterCar = false;
	bool objUpsideDown = false;

	float checkIntervalInDist = (objColMax.y - objColMin.y) * 0.1f;
	float checkIntervalInTime;

	if (IsStandingStill(this))
		return;

#ifndef PEDS_REPORT_CRIMES_ON_PHONE
	if (HasRunFromPhone(this, obj))
		return;
#endif

	CVector2D adjustedColMin(objColMin.x - 0.35f, objColMin.y - 0.35f);
	CVector2D adjustedColMax(objColMax.x + 0.35f, objColMax.y + 0.35f);

	LimitIntervalInDist(checkIntervalInDist, objColMin, objColMax);
	checkIntervalInDist = Min(checkIntervalInDist, (adjustedColMax.x - adjustedColMin.x) / 2.0f);

	if (objMat.GetUp().z < 0.0f)
		objUpsideDown = true;

	if (IsNotStreetPole(obj)) {
		objColCenter = obj->GetMatrix() * objColCenter;
	} else {
		checkIntervalInDist = 0.4f;
		if (objMat.GetUp().z <= 0.57f) {

			// Specific calculations for traffic lights, didn't get a bit.
			FitBoxToFallenPole(objColMin, objColMax, adjustedColMin, adjustedColMax);
			FitToFallenPole(obj, objMat, dirToSet, objColCenter);
		} else {
			FitToStandingPole(obj, adjustedColMax, objColCenter, distLimitForTimer);
		}
		objUpsideDown = false;
	}
	float oldRotDest = m_fRotationDest;
#ifndef NEW_WALK_AROUND_ALGORITHM
	float angleToFaceObjCenter = (objColCenter - GetPosition()).Heading();
	float angleDiffBtwObjCenterAndForward = CGeneral::LimitRadianAngle(dirToSet - angleToFaceObjCenter);
	float objTopRightHeading = Atan2(adjustedColMax.x - adjustedColMin.x, adjustedColMax.y - adjustedColMin.y);
#endif

	SetIntervalOfChecks(this, checkIntervalInTime);
	if (IsGoingToCar(this, obj)) {
		goingToEnterCar = true;
		PrepareToEnterCar(this, obj, checkIntervalInTime, goingToEnterCarAndItsVan);
	}

	KindsAtCorners kinds = { 0, 0, 0, 0 };

	FindWayAroundObject(objMat, { this, obj, adjustedColMin, adjustedColMax, checkIntervalInDist, goingToEnterCar, objUpsideDown
#ifndef NEW_WALK_AROUND_ALGORITHM
		, angleToFaceObjCenter, angleDiffBtwObjCenterAndForward, objTopRightHeading
#endif
	}, kinds);

	RememberObject(this, obj);

	CVector localPosToHead;

#ifdef NEW_WALK_AROUND_ALGORITHM
	HeadForNextCorner(this, objMat, { adjustedColMin, adjustedColMax, FindDoorToEnter(this, goingToEnterCar), goingToEnterCarAndItsVan }, localPosToHead);
#else
	if (HeadForWayAround(this, { adjustedColMin, adjustedColMax, dirToSet, angleToFaceObjCenter, goingToEnterCar, goingToEnterCarAndItsVan,
			kinds.entityOnTopLeftOfObj, kinds.entityOnTopRightOfObj, angleDiffBtwObjCenterAndForward, objTopRightHeading, kinds.entityOnBottomLeftOfObj, kinds.entityOnBottomRightOfObj }, localPosToHead))
		return;
#endif
	GoToSideOfObject(this, objMat, objUpsideDown, localPosToHead);

	TurnAfterHit(this, oldRotDest, dirToSet);

	SetTimeToWalk(this, localPosToHead, distLimitForTimer, checkIntervalInTime);
}
