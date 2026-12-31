#pragma once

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
