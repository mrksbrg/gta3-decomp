// The old and the new ways of a ped around an object side by side: every state of the four corners, with the doors and the angles at the edges
// drawn: src/peds/PedWayAround.cpp a8da82ee6 af4f3ed61
#include <cstdio>
#include <cstdint>
#include <cstring>
#include <cmath>
#include <vector>
typedef uint8_t uint8; typedef uint32_t uint32; typedef int32_t int32; typedef int8_t int8; typedef uint16_t uint16; typedef int16_t int16; typedef uint16_t wchar; typedef uint8 bool8;
#define nil nullptr
#define ARRAY_SIZE(a) (sizeof(a)/sizeof(*(a)))
#define Min(a,b) ((a) < (b) ? (a) : (b))
#define Max(a,b) ((a) > (b) ? (a) : (b))
std::vector<uint32>*lg; void L(uint32 v){lg->push_back(v);} void F(float f){uint32 u;memcpy(&u,&f,4);L(u);} void S(const char*s){uint32 h=5;for(;*s;s++)h=h*33+*s;L(h);}
uint32 sd=1; uint32 R(uint32 n){sd^=sd<<13;sd^=sd>>17;sd^=sd<<5;return (sd*2654435769u>>7)%n;}
#include <initializer_list>
const float PI=3.14159265f;const float HALFPI=PI/2;
#define Abs(a) ((a) < 0 ? -(a) : (a))
enum{CAR_DOOR_RF=15,CAR_DOOR_RR,CAR_DOOR_LF,CAR_DOOR_LR};struct CPed{int m_walkAroundType;float m_fRotationDest;uint32 m_vehDoor;};struct CVector{float x,y,z;};struct CVector2D{float x,y;};
struct CGeneral{static float LimitRadianAngle(float a){while(a>=PI)a-=2*PI;while(a<-PI)a+=2*PI;return a;}};
namespace Old {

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

void ChooseWayAround(CPed *ped, const PedAtObject &side);
void HeadPastFront(CPed *ped, const FrontOfObject &front, CVector &localPosToHead);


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
}
namespace New {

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

void ChooseWayAround(CPed *ped, const PedAtObject &side);
void HeadPastFront(CPed *ped, const FrontOfObject &front, CVector &localPosToHead);

// NEW CODE: above stand the stand-ins, below the words of the draft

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
}
// END OF NEW
int main(){int n=0;float an[]={-3,-2,-1.5f,-.5f,0,.5f,1.5f,2,3};
for(int e=0;e<81;e++)for(float h:{.5f,1.f})for(int di=0;di<11;di++)for(float r:an)for(float c:{0.f,.5f,-2.f})for(int door=14;door<20;door++)for(int k=0;k<4;k++)for(int w=0;w<5;w++){
 float d=di<9?an[di]:di==9?PI-h:-(PI-h);
 Old::PedAtObject s={c,d,h,(k&1)!=0,(k>>1)!=0,e%3,e/9%3,e/3%3,e/27};New::PedAtObject t={c,d,h,(k&1)!=0,(k>>1)!=0,e%3,e/9%3,e/3%3,e/27};
 CPed p={w,r,(uint32)door},q=p;Old::ChooseWayAround(&p,s);New::ChooseWayAround(&q,t);if(memcmp(&p,&q,sizeof p)){printf("differs at ped %d: %d, %d\n",n,p.m_walkAroundType,q.m_walkAroundType);return 1;}n++;}
printf("same: %d peds\n",n);}
