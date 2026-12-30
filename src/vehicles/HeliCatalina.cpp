#include "common.h"

#include "Heli.h"
#include "HeliCatalina.h"

static float CatalinaTargetX[7] = { -478.0, -677.0, -907.0, -1095.0, -1152.0, -1161.0, -1161.0 };
static float CatalinaTargetY[7] = { 227.0, 206.0, 210.0, 242.0, 278.0, 341.0, 341.0 };
static float CatalinaTargetZ[7] = { 77.0, 66.0, 60.0, 53.0, 51.0, 46.0, 30.0 };
static float DamPathX[6] = { -1191.0, -1176.0, -1128.0, -1072.0, -1007.0, -971.0 };
static float DamPathY[6] = { 350.0, 388.0, 429.0, 447.0, 449.0, 416.0 };
static float DamPathZ[6] = { 42.0, 37.0, 28.0, 28.0, 31.0, 33.0 };
static float ShortPathX[4] = { -974.0, -1036.0, -1112.0, -1173.0 };
static float ShortPathY[4] = { 340.0, 312.0, 317.0, 294.0 };
static float ShortPathZ[4] = { 41.0, 38.0, 32.0, 39.0 };
static float LongPathX[7] = { -934.0, -905.0, -906.0, -1063.0, -1204.0, -1233.0, -1207.0 };
static float LongPathY[7] = { 371.0, 362.0, 488.0, 548.0, 451.0, 346.0, 308.0 };
static float LongPathZ[7] = { 57.0, 90.0, 105.0, 100.0, 81.0, 79.0, 70.0 };

static int PathPoint;

static void
TargetPathNode(CHeli *heli, CVector &target)
{
	target.x = CatalinaTargetX[heli->m_pathState];
	target.y = CatalinaTargetY[heli->m_pathState];
	target.z = CatalinaTargetZ[heli->m_pathState];
	if((target - heli->GetPosition()).Magnitude() < 9.0f)
		heli->m_pathState++;
}

static void
FlyToNextDamPoint(CHeli *heli, const CVector &target)
{
	if((target - heli->GetPosition()).Magnitude() < 9.0f){
		PathPoint++;
		if(PathPoint >= 6){
			heli->m_pathState = 10;
			PathPoint = 0;
		}
	}
}

static void
FlyToNextPathPoint(CHeli *heli, const CVector &target, int numPoints, int firstDamPoint)
{
	if((target - heli->GetPosition()).Magnitude() < 9.0f){
		PathPoint++;
		if(PathPoint >= numPoints){
			heli->m_pathState = 9;
			PathPoint = firstDamPoint;
		}
	}
}

static void
LandNearMansion(CHeli *heli, CVector &target)
{
	target.x = CatalinaTargetX[heli->m_pathState];
	target.y = CatalinaTargetY[heli->m_pathState];
	target.z = CatalinaTargetZ[heli->m_pathState];
	if(heli->GetPosition().z > 31.55f)
		return;
	heli->m_pathState = 7;
	heli->GetMatrix().GetPosition().z = 31.55f;
	heli->m_vecMoveSpeed = CVector(0.0f, 0.0f, 0.0f);
}

static void
TakeOff(CHeli *heli, CVector &target)
{
	target.x = heli->GetPosition().x;
	target.y = heli->GetPosition().y;
	target.z = 74.0f;
	if(heli->GetPosition().z < 40.0f)
		return;
	PathPoint = 2;
	heli->m_pathState = 9;
}

static void
FindTargetOnFlightAway(CHeli *heli, CVector &target)
{
	switch (heli->m_pathState) {
	case 9:
		target.x = DamPathX[PathPoint];
		target.y = DamPathY[PathPoint];
		target.z = DamPathZ[PathPoint];
		FlyToNextDamPoint(heli, target);
		break;
	case 10:
		target.x = ShortPathX[PathPoint];
		target.y = ShortPathY[PathPoint];
		target.z = ShortPathZ[PathPoint];
		FlyToNextPathPoint(heli, target, 3, 1);
		break;
	// how do we get here?
	case 11:
		target.x = LongPathX[PathPoint];
		target.y = LongPathY[PathPoint];
		target.z = LongPathZ[PathPoint];
		FlyToNextPathPoint(heli, target, 7, 0);
		break;


	// Fly away
	case 12:
		target.x = heli->GetPosition().x;
		target.y = heli->GetPosition().y;
		target.z = 200.0f;
		break;
	}
}

static void
LandOrTakeOff(CHeli *heli, CVector &target)
{
	switch (heli->m_pathState) {
	case 6:
		LandNearMansion(heli, target);
		break;
	case 7:
		heli->GetMatrix().GetPosition().z = 31.55f;
		target = heli->GetPosition();
		break;


	// Take off
	case 8:
		TakeOff(heli, target);
		break;
	// Circle around dam
	default:
		FindTargetOnFlightAway(heli, target);
		break;
	}
}

void
FindTargetOfCatalina(CHeli *heli, CVector &target)
{
	switch(heli->m_pathState){
	case 0:
	case 1:
	case 2:
	case 3:
	case 4:
	case 5:
		TargetPathNode(heli, target);
		break;
	default:
		LandOrTakeOff(heli, target);
		break;
	}
}
