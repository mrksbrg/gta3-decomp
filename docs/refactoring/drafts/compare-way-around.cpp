// The old and the new ChooseWayAround side by side: every state of the four corners, with the doors and the angles at the edges
#include <stdio.h>
#include <initializer_list>
#include <math.h>
typedef unsigned uint32; typedef int int32;
#define PI 3.1415927f
#define Abs(a) ((a)<0?-(a):(a))
enum{CAR_DOOR_RF=15,CAR_DOOR_RR,CAR_DOOR_LF,CAR_DOOR_LR};
struct CPed{int m_walkAroundType; float m_fRotationDest; uint32 m_vehDoor;};
struct CGeneral{static float LimitRadianAngle(float a){while(a>=PI)a-=2*PI;while(a<-PI)a+=2*PI;return a;}};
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
};;
namespace A{static bool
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
	} else if (CGeneral::LimitRadianAngle(ped->m_fRotationDest - side.angleToFaceObjCenter) >= 0.0f) {
		if (IsBlockedAt(side.entityOnBottomRightOfObj, side.entityOnTopLeftOfObj, side.entityOnTopRightOfObj)) {
			ped->m_walkAroundType = 1;
		} else if (IsBlockedAt(side.entityOnBottomLeftOfObj, side.entityOnTopLeftOfObj, side.entityOnTopRightOfObj)) {
			ped->m_walkAroundType = 1;
		}
	} else if (IsBlockedAt(side.entityOnTopRightOfObj, side.entityOnBottomRightOfObj, side.entityOnBottomLeftOfObj)) {
		ped->m_walkAroundType = 4;
	} else if (IsBlockedAt(side.entityOnTopLeftOfObj, side.entityOnBottomRightOfObj, side.entityOnBottomLeftOfObj)) {
		ped->m_walkAroundType = 4;
	}
}

static bool
IsGoingToLeftDoor(CPed *ped, const PedAtObject &side)
{
	return side.goingToEnterCar && IsLeftDoor(ped->m_vehDoor);
}

static void
ChooseWayFromLeft(CPed *ped, const PedAtObject &side)
{
	if (IsGoingToLeftDoor(ped, side)) {
		ped->m_walkAroundType = 0;
	} else if (CGeneral::LimitRadianAngle(ped->m_fRotationDest - side.angleToFaceObjCenter) <= 0.0f) {
		if (IsBlockedAt(side.entityOnBottomLeftOfObj, side.entityOnTopLeftOfObj, side.entityOnTopRightOfObj)) {
			ped->m_walkAroundType = 2;
		} else if (IsBlockedAt(side.entityOnBottomRightOfObj, side.entityOnTopLeftOfObj, side.entityOnTopRightOfObj)) {
			ped->m_walkAroundType = 2;
		}
	} else if (IsBlockedAt(side.entityOnTopLeftOfObj, side.entityOnBottomRightOfObj, side.entityOnBottomLeftOfObj)) {
		ped->m_walkAroundType = 3;
	} else if (IsBlockedAt(side.entityOnTopRightOfObj, side.entityOnBottomRightOfObj, side.entityOnBottomLeftOfObj)) {
		ped->m_walkAroundType = 3;
	}
}

static void
ChooseWayFromFront(CPed *ped, const PedAtObject &side)
{
	if (IsGoingToLeftDoor(ped, side)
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
	if (IsGoingToLeftDoor(ped, side)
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

}
namespace B{static bool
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

}
int main(){long n=0;float an[]={-3,-2,-1.5f,-.5f,0,.5f,1.5f,2,3};
for(int e=0;e<81;e++)for(float h:{.5f,1.f})for(float d:an)for(float r:an)for(float c:{0.f,.5f,-2.f})for(int door=14;door<19;door++)for(int k=0;k<4;k++)for(int w=0;w<5;w++){
 PedAtObject s={}; s.entityOnTopLeftOfObj=e%3;s.entityOnTopRightOfObj=e/3%3;s.entityOnBottomLeftOfObj=e/9%3;s.entityOnBottomRightOfObj=e/27;s.goingToEnterCar=k&1;s.objUpsideDown=k>>1;s.angleToFaceObjCenter=c;s.angleDiffBtwObjCenterAndForward=d;s.objTopRightHeading=h;
 CPed p={w,r,(uint32)door},q=p;A::ChooseWayAround(&p,s);B::ChooseWayAround(&q,s);if(p.m_walkAroundType!=q.m_walkAroundType){printf("DIFF %d %d\n",p.m_walkAroundType,q.m_walkAroundType);return 1;}n++;}
printf("PedWayAround %ld same\n",n);}