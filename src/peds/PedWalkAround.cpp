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
CVector
LocalPosForWalkAround(CVector2D colMin, CVector2D colMax, int walkAround, uint32 enterDoorNode, bool itsVan) {
	switch (walkAround) {
		case 0:
			if (enterDoorNode == CAR_DOOR_LF) 
				return CVector(colMin.x, colMax.y - 1.0f, 0.0f);
		case 1:
			return CVector(colMin.x, colMax.y, 0.0f);
		case 2:
		case 3:
			if (walkAround == 3 && enterDoorNode == CAR_DOOR_RF)
				return CVector(colMax.x, colMax.y - 1.0f, 0.0f);

			return CVector(colMax.x, colMax.y, 0.0f);
		case 4:
			if (enterDoorNode == CAR_DOOR_RR && !itsVan)
				return CVector(colMax.x, colMin.y + 1.0f, 0.0f);
		case 5:
			return CVector(colMax.x, colMin.y, 0.0f);
		case 6:
		case 7:
			if (walkAround == 7 && enterDoorNode == CAR_DOOR_LR && !itsVan)
				return CVector(colMin.x, colMin.y + 1.0f, 0.0f);

			return CVector(colMin.x, colMin.y, 0.0f);
		default:
			return CVector(0.0f, 0.0f, 0.0f);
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

static bool
IsBlockedAt(int entityOnCorner, int entityOnOther1, int entityOnOther2)
{
	return entityOnCorner == 1 || entityOnCorner && !entityOnOther1 && !entityOnOther2;
}

static CEntity *
FindObstacleAtCorner(const CMatrix &objMat, CVector &posToCheck, float checkIntervalInDist, CEntity *obj)
{
	posToCheck.z = 0.0f;
	posToCheck = objMat * posToCheck;
	posToCheck.z += 0.6f;
	return CWorld::TestSphereAgainstWorld(posToCheck, checkIntervalInDist, obj,
		true, true, false, true, false, false);
}

static void
SetIntervalOfChecks(CPed *ped, float &checkIntervalInTime)
{
	if (ped->IsPlayer()) {
		if (FindPlayerPed()->m_fMoveSpeed <= 0.0f)
			checkIntervalInTime = 0.0f;
		else
			checkIntervalInTime = 2.0f / FindPlayerPed()->m_fMoveSpeed;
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

// Where a ped stands at an object, and what stands at the corners of the object
struct PedAtObject
{
	float angleToFaceObjCenter;
	float angleDiffBtwObjCenterAndForward;
	float objTopRightHeading;
	bool goingToEnterCar;
	bool objUpsideDown;
	int entityOnTopLeftOfObj;
	int entityOnBottomLeftOfObj;
	int entityOnTopRightOfObj;
	int entityOnBottomRightOfObj;
};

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

static void
ChooseWayAround(CPed *ped, const PedAtObject &side)
{
	if (Abs(side.angleDiffBtwObjCenterAndForward) >= side.objTopRightHeading) {
		if (PI - side.objTopRightHeading >= Abs(side.angleDiffBtwObjCenterAndForward)) {
			if ((side.angleDiffBtwObjCenterAndForward <= 0.0f || side.objUpsideDown) && (side.angleDiffBtwObjCenterAndForward < 0.0f || !side.objUpsideDown)) {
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
// The front of an object that a ped has to pass
struct FrontOfObject
{
	CVector2D adjustedColMin;
	CVector2D adjustedColMax;
	float dirToSet;
	float angleToFaceObjCenter;
	bool goingToEnterCar;
	bool goingToEnterCarAndItsVan;
	int entityOnTopLeftOfObj;
	int entityOnTopRightOfObj;
};

static void
HeadPastFront(CPed *ped, const FrontOfObject &front, CVector &localPosToHead)
{
	if (front.goingToEnterCar && (!front.goingToEnterCarAndItsVan || !IsBackDoor(ped->m_vehDoor))) {
		if (!IsLeftDoor(ped->m_vehDoor) && (!front.entityOnTopRightOfObj || front.entityOnTopLeftOfObj)) {

			ped->m_fRotationDest = CGeneral::LimitRadianAngle(front.dirToSet - HALFPI);
			localPosToHead.x = front.adjustedColMax.x;
			localPosToHead.z = 0.0f;
			localPosToHead.y = front.adjustedColMax.y;
		} else {
			ped->m_fRotationDest = CGeneral::LimitRadianAngle(HALFPI + front.dirToSet);
			localPosToHead.x = front.adjustedColMin.x;
			localPosToHead.z = 0.0f;
			localPosToHead.y = front.adjustedColMax.y;
		}
	} else {
		if (IsWayAround(ped, front.angleToFaceObjCenter, 2, 3)) {
			ped->m_fRotationDest = CGeneral::LimitRadianAngle(front.dirToSet - HALFPI);
			localPosToHead.x = front.adjustedColMax.x;
			localPosToHead.z = 0.0f;
			localPosToHead.y = front.adjustedColMax.y;
		} else {
			ped->m_fRotationDest = CGeneral::LimitRadianAngle(HALFPI + front.dirToSet);
			localPosToHead.x = front.adjustedColMin.x;
			localPosToHead.z = 0.0f;
			localPosToHead.y = front.adjustedColMax.y;
		}
	}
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

	if (m_nMoveState == PEDMOVE_NONE || m_nMoveState == PEDMOVE_STILL)
		return;

#ifndef PEDS_REPORT_CRIMES_ON_PHONE
	if (CharCreatedBy != MISSION_CHAR && obj->GetModelIndex() == MI_PHONEBOOTH1) {
		bool isRunning = m_nMoveState == PEDMOVE_RUN || m_nMoveState == PEDMOVE_SPRINT;
		SetFindPathAndFlee(obj, 5000, !isRunning);
		return;
	}
#endif

	CVector2D adjustedColMin(objColMin.x - 0.35f, objColMin.y - 0.35f);
	CVector2D adjustedColMax(objColMax.x + 0.35f, objColMax.y + 0.35f);

	checkIntervalInDist = Max(checkIntervalInDist, 0.5f);
	checkIntervalInDist = Min(checkIntervalInDist, (objColMax.z - objColMin.z) / 2.0f);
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
			dirToSet = objMat.GetUp().Heading();
			objMat.SetUnity();
			objMat.RotateZ(dirToSet);
			objMat.GetPosition() += obj->GetPosition();
			objColCenter = obj->GetPosition();
		} else {
			objColCenter.x = adjustedColMax.x - 0.25f;
			objColCenter = obj->GetMatrix() * objColCenter;
			distLimitForTimer = 0.75f;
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
	if (m_pSeekTarget == obj && obj->IsVehicle()) {
		if (IsHeadingForCar(this)) {
			goingToEnterCar = true;
			if (IsPlayer())
				checkIntervalInTime = 0.0f;

			if (((CVehicle*)obj)->bIsVan)
				goingToEnterCarAndItsVan = true;
		}
	}

	int entityOnTopLeftOfObj = 0;
	int entityOnBottomLeftOfObj = 0;
	int entityOnTopRightOfObj = 0;
	int entityOnBottomRightOfObj = 0;

	if (CTimer::GetTimeInMilliseconds() > m_collidingThingTimer || m_collidingEntityWhileFleeing != obj) {
		bool collidingThingChanged = true;
		CEntity *obstacle;

#ifndef NEW_WALK_AROUND_ALGORITHM
		if (!obj->IsVehicle() || objUpsideDown) {
			collidingThingChanged = false;
		} else {		
#else
			CVector cornerToGo = CVector(10.0f, 10.0f, 10.0f);
			int dirToGo;
			m_walkAroundType = 0;
			int iWouldPreferGoingBack = 0; // 1:left 2:right
#endif
			float adjustedCheckInterval = 0.7f * checkIntervalInDist;
			CVector posToCheck;

			// Top left of obj
			posToCheck.x = adjustedColMin.x + adjustedCheckInterval;
			posToCheck.y = adjustedColMax.y - adjustedCheckInterval;
			obstacle = FindObstacleAtCorner(objMat, posToCheck, checkIntervalInDist, obj);
			if (obstacle) {
				entityOnTopLeftOfObj = GetObstacleKind(obstacle);
			}
#ifdef NEW_WALK_AROUND_ALGORITHM
			else {
				CVector tl = obj->GetMatrix() * CVector(adjustedColMin.x, adjustedColMax.y, 0.0f) - GetPosition();
				if (goingToEnterCar && IsLeftDoor(m_vehDoor)) {
					cornerToGo = tl;
					m_walkAroundType = 1;

					if (m_vehDoor == CAR_DOOR_LR)
						iWouldPreferGoingBack = 1;
				} else if(CanWeSeeTheCorner(tl, GetForward())){
					cornerToGo = tl;
					dirToGo = GetLocalDirection(tl);
					if (dirToGo == 1)
						m_walkAroundType = 0; // ALL of the next turns will be right turn
					else if (dirToGo == 3)
						m_walkAroundType = 1; // ALL of the next turns will be left turn
				}
			}
#endif

			// Top right of obj
			posToCheck.x = adjustedColMax.x - adjustedCheckInterval;
			posToCheck.y = adjustedColMax.y - adjustedCheckInterval;
			obstacle = FindObstacleAtCorner(objMat, posToCheck, checkIntervalInDist, obj);
			if (obstacle) {
				entityOnTopRightOfObj = GetObstacleKind(obstacle);
			}
#ifdef NEW_WALK_AROUND_ALGORITHM
			else {
				CVector tr = obj->GetMatrix() * CVector(adjustedColMax.x, adjustedColMax.y, 0.0f) - GetPosition();
				if (tr.Magnitude2D() < cornerToGo.Magnitude2D()) {
					if (goingToEnterCar && IsRightDoor(m_vehDoor)) {
						cornerToGo = tr;
						m_walkAroundType = 2;

						if (m_vehDoor == CAR_DOOR_RR)
							iWouldPreferGoingBack = 2;
					} else if (CanWeSeeTheCorner(tr, GetForward())) {
						cornerToGo = tr;
						dirToGo = GetLocalDirection(tr);
						if (dirToGo == 1)
							m_walkAroundType = 2; // ALL of the next turns will be right turn
						else if (dirToGo == 3)
							m_walkAroundType = 3; // ALL of the next turns will be left turn
					}
				}
			}
#endif

			// Bottom right of obj
			posToCheck.x = adjustedColMax.x - adjustedCheckInterval;
			posToCheck.y = adjustedColMin.y + adjustedCheckInterval;
			obstacle = FindObstacleAtCorner(objMat, posToCheck, checkIntervalInDist, obj);
			if (obstacle) {
				entityOnBottomRightOfObj = GetObstacleKind(obstacle);
			}
#ifdef NEW_WALK_AROUND_ALGORITHM
			else {
				CVector br = obj->GetMatrix() * CVector(adjustedColMax.x, adjustedColMin.y, 0.0f) - GetPosition();
				if (iWouldPreferGoingBack == 2)
					m_walkAroundType = 4;
				else if (br.Magnitude2D() < cornerToGo.Magnitude2D()) {
					if (goingToEnterCar && IsRightDoor(m_vehDoor)) {
						cornerToGo = br;
						m_walkAroundType = 5;
					} else if (CanWeSeeTheCorner(br, GetForward())) {
						cornerToGo = br;
						dirToGo = GetLocalDirection(br);
						if (dirToGo == 1)
							m_walkAroundType = 4; // ALL of the next turns will be right turn
						else if (dirToGo == 3)
							m_walkAroundType = 5; // ALL of the next turns will be left turn
					}
				}
			}
#endif

			// Bottom left of obj
			posToCheck.x = adjustedColMin.x + adjustedCheckInterval;
			posToCheck.y = adjustedColMin.y + adjustedCheckInterval;
			obstacle = FindObstacleAtCorner(objMat, posToCheck, checkIntervalInDist, obj);
			if (obstacle) {
				entityOnBottomLeftOfObj = GetObstacleKind(obstacle);
			}
#ifdef NEW_WALK_AROUND_ALGORITHM
			else {
				CVector bl = obj->GetMatrix() * CVector(adjustedColMin.x, adjustedColMin.y, 0.0f) - GetPosition();
				if (iWouldPreferGoingBack == 1)
					m_walkAroundType = 7;
				else if (bl.Magnitude2D() < cornerToGo.Magnitude2D()) {
					if (goingToEnterCar && IsLeftDoor(m_vehDoor)) {
						cornerToGo = bl;
						m_walkAroundType = 6;
					} else if (CanWeSeeTheCorner(bl, GetForward())) {
						cornerToGo = bl;
						dirToGo = GetLocalDirection(bl);
						if (dirToGo == 1)
							m_walkAroundType = 6; // ALL of the next turns will be right turn
						else if (dirToGo == 3)
							m_walkAroundType = 7; // ALL of the next turns will be left turn
					}
				}
			}
#else
		}

		if (entityOnTopLeftOfObj && entityOnTopRightOfObj && entityOnBottomRightOfObj && entityOnBottomLeftOfObj) {
			collidingThingChanged = false;
			entityOnTopLeftOfObj = 0;
			entityOnBottomLeftOfObj = 0;
			entityOnTopRightOfObj = 0;
			entityOnBottomRightOfObj = 0;
		}

		if (!collidingThingChanged) {
			m_walkAroundType = 0;
		} else {
			ChooseWayAround(this, { angleToFaceObjCenter, angleDiffBtwObjCenterAndForward, objTopRightHeading, goingToEnterCar,
				objUpsideDown, entityOnTopLeftOfObj, entityOnBottomLeftOfObj,
				entityOnTopRightOfObj, entityOnBottomRightOfObj });
		}
#endif
	}
	m_collidingEntityWhileFleeing = obj;
	m_collidingEntityWhileFleeing->RegisterReference((CEntity**) &m_collidingEntityWhileFleeing);

	// TODO: This random may need to be changed.
	m_collidingThingTimer = CTimer::GetTimeInMilliseconds() + 512 + CGeneral::GetRandomNumber();

	CVector localPosToHead;

#ifdef NEW_WALK_AROUND_ALGORITHM
	int nextWalkAround = m_walkAroundType;
	if (m_walkAroundType % 2 == 0) {
		nextWalkAround += 2;
		if (nextWalkAround > 6)
			nextWalkAround = 0;
	} else {
		nextWalkAround -= 2;
		if (nextWalkAround < 0)
			nextWalkAround = 7;
	}

	CVector nextPosToHead = objMat * LocalPosForWalkAround(adjustedColMin, adjustedColMax, nextWalkAround, goingToEnterCar ? m_vehDoor : 0, goingToEnterCarAndItsVan);
	bool nextRouteIsClear = CWorld::GetIsLineOfSightClear(GetPosition(), nextPosToHead, true, true, true, true, true, true, false);

	if(nextRouteIsClear)
		m_walkAroundType = nextWalkAround;
	else {
		CVector posToHead = objMat * LocalPosForWalkAround(adjustedColMin, adjustedColMax, m_walkAroundType, goingToEnterCar ? m_vehDoor : 0, goingToEnterCarAndItsVan);
		bool currentRouteIsClear = CWorld::GetIsLineOfSightClear(GetPosition(), posToHead,
			true, true, true, true, true, true, false);

		/* Either;
		 *	- Some obstacle came in and it's impossible to reach current destination
		 *	- We reached to the destination, but since next route is not clear, we're turning around us
		 */
		if (!currentRouteIsClear ||
			((posToHead - GetPosition()).Magnitude2D() < 0.8f &&
				!CWorld::GetIsLineOfSightClear(GetPosition() + GetForward(), nextPosToHead,
				true, true, true, true, true, true, false))) {

			// Change both target and direction (involves changing even/oddness)
			if (m_walkAroundType % 2 == 0) {
				m_walkAroundType -= 2;
				if (m_walkAroundType < 0)
					m_walkAroundType = 7;
				else
					m_walkAroundType += 1;
			} else {
				m_walkAroundType += 2;
				if (m_walkAroundType > 7)
					m_walkAroundType = 0;
				else
					m_walkAroundType -= 1;
			}
		}
	}

	localPosToHead = LocalPosForWalkAround(adjustedColMin, adjustedColMax, m_walkAroundType, goingToEnterCar ? m_vehDoor : 0, goingToEnterCarAndItsVan);
#else
	if (Abs(angleDiffBtwObjCenterAndForward) < objTopRightHeading) {
		if (goingToEnterCar) {
			if (goingToEnterCarAndItsVan) {
				if (IsBackDoor(m_vehDoor))
					return;
			}
			if (!IsLeftDoor(m_vehDoor) && (!entityOnBottomRightOfObj || entityOnBottomLeftOfObj)) {
				m_fRotationDest = CGeneral::LimitRadianAngle(dirToSet - HALFPI);
				localPosToHead.x = adjustedColMax.x;
				localPosToHead.z = 0.0f;
				localPosToHead.y = adjustedColMin.y;
			} else {
				m_fRotationDest = CGeneral::LimitRadianAngle(HALFPI + dirToSet);
				localPosToHead.x = adjustedColMin.x;
				localPosToHead.z = 0.0f;
				localPosToHead.y = adjustedColMin.y;
			}
		} else {
			if (m_walkAroundType != 1 && m_walkAroundType != 4
				&& (m_walkAroundType || CGeneral::LimitRadianAngle(m_fRotationDest - angleToFaceObjCenter) <= 0.0f)) {

				m_fRotationDest = CGeneral::LimitRadianAngle(dirToSet - HALFPI);
				localPosToHead.x = adjustedColMax.x;
				localPosToHead.z = 0.0f;
				localPosToHead.y = adjustedColMin.y;
			} else {
				m_fRotationDest = CGeneral::LimitRadianAngle(HALFPI + dirToSet);
				localPosToHead.x = adjustedColMin.x;
				localPosToHead.z = 0.0f;
				localPosToHead.y = adjustedColMin.y;
			}
		}
	} else {
		if (PI - objTopRightHeading >= Abs(angleDiffBtwObjCenterAndForward)) {
			if (angleDiffBtwObjCenterAndForward <= 0.0f) {
				if (!goingToEnterCar || !goingToEnterCarAndItsVan || !IsBackDoor(m_vehDoor)) {
					if (goingToEnterCar) {
						if (m_vehDoor == CAR_DOOR_RF || (m_vehDoor == CAR_DOOR_RR && !goingToEnterCarAndItsVan))
							return;
					}
					if (IsWayAround(this, angleToFaceObjCenter, 4, 3)) {
						m_fRotationDest = CGeneral::LimitRadianAngle(PI + dirToSet);
						localPosToHead.x = adjustedColMax.x;
						localPosToHead.z = 0.0f;
						localPosToHead.y = adjustedColMin.y;
					} else {
						m_fRotationDest = dirToSet;
						localPosToHead.x = adjustedColMax.x;
						localPosToHead.z = 0.0f;
						localPosToHead.y = adjustedColMax.y;
					}
				} else {
					m_fRotationDest = CGeneral::LimitRadianAngle(PI + dirToSet);
					localPosToHead.x = adjustedColMax.x;
					localPosToHead.z = 0.0f;
					localPosToHead.y = adjustedColMin.y;
				}
			} else if (goingToEnterCar && goingToEnterCarAndItsVan && IsBackDoor(m_vehDoor)) {
				m_fRotationDest = CGeneral::LimitRadianAngle(PI + dirToSet);
				localPosToHead.x = adjustedColMin.x;
				localPosToHead.z = 0.0f;
				localPosToHead.y = adjustedColMin.y;
			} else {
				if (goingToEnterCar) {
					if (m_vehDoor == CAR_DOOR_LF || m_vehDoor == CAR_DOOR_LR && !goingToEnterCarAndItsVan)
						return;
				}
				if (IsWayAround(this, angleToFaceObjCenter, 1, 2)) {
					m_fRotationDest = dirToSet;
					localPosToHead.x = adjustedColMin.x;
					localPosToHead.z = 0.0f;
					localPosToHead.y = adjustedColMax.y;
				} else {
					m_fRotationDest = CGeneral::LimitRadianAngle(PI + dirToSet);
					localPosToHead.x = adjustedColMin.x;
					localPosToHead.z = 0.0f;
					localPosToHead.y = adjustedColMin.y;
				}
			}
		} else {
			HeadPastFront(this, { adjustedColMin, adjustedColMax, dirToSet, angleToFaceObjCenter, goingToEnterCar, goingToEnterCarAndItsVan,
				entityOnTopLeftOfObj, entityOnTopRightOfObj }, localPosToHead);
		}
	}
#endif
	if (objUpsideDown)
		localPosToHead.x = localPosToHead.x * -1.0f;

	localPosToHead = objMat * localPosToHead;
	m_actionX = localPosToHead.x;
	m_actionY = localPosToHead.y;
	localPosToHead -= GetPosition();
	m_fRotationDest = CGeneral::LimitRadianAngle(localPosToHead.Heading());

	TurnAfterHit(this, oldRotDest, dirToSet);

	float dist = localPosToHead.Magnitude2D();
	LimitDistance(dist, distLimitForTimer);
	m_nPedStateTimer = CTimer::GetTimeInMilliseconds() + 280.0f * dist * checkIntervalInTime;
}
