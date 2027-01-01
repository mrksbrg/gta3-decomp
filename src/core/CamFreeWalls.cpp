#include "common.h"

#include "main.h"
#include "World.h"
#include "Automobile.h"
#include "CopPed.h"
#include "Pad.h"
#include "General.h"
#include "WaterLevel.h"
#include "Camera.h"
#include "DMAudio.h"
#include "CamFreeHelpers.h"

#include "CamFreeWalls.h"


#ifdef FREE_CAM
// Our addition
#define IS_TRAFFIC_LIGHT(ent) (ent->IsObject() && (IsStreetLight(ent->GetModelIndex())))
static void
PlaceCamAtWall(CCam *cam, const CColPoint &colPoint, float PedColDist)
{
	cam->Source = colPoint.point;
	if(PedColDist < DEFAULT_NEAR + 0.3f)
		RwCameraSetNearClipPlane(Scene.camera, Max(PedColDist-0.3f, 0.05f));
}

// CCam::FixSourceAboveWaterLevel
// LCS cam hehe
void
KeepCarCamInFrontOfWalls(CCam *cam, const CVector &TargetCoors, float newDistance, float dontCollideWithCars)
{
	// Clip Source and fix near clip
	CColPoint colPoint;
	CEntity* entity;
	CWorld::pIgnoreEntity = cam->CamTargetEntity;
	if(CWorld::ProcessLineOfSight(TargetCoors, cam->Source, { &colPoint, &entity, true, dontCollideWithCars < 0.1f, false, true, false, true }, true) && !IS_TRAFFIC_LIGHT(entity)){
		float PedColDist = (TargetCoors - colPoint.point).Magnitude();
		float ColCamDist = newDistance - PedColDist;
		if(entity->IsPed() && ColCamDist > DEFAULT_NEAR + 0.1f){
			// Ped in the way but not clipping through
			if(CWorld::ProcessLineOfSight(colPoint.point, cam->Source, { &colPoint, &entity, true, dontCollideWithCars < 0.1f, false, true, false, true }, true) || IS_TRAFFIC_LIGHT(entity)){
				PedColDist = (TargetCoors - colPoint.point).Magnitude();
				PlaceCamAtWall(cam, colPoint, PedColDist);
			}else{
				RwCameraSetNearClipPlane(Scene.camera, Min(ColCamDist-0.35f, DEFAULT_NEAR));
			}
		}else{
			PlaceCamAtWall(cam, colPoint, PedColDist);
		}
	}

	CWorld::pIgnoreEntity = nil;
}

#endif
