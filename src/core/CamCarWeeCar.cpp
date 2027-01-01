#include "common.h"

#include "main.h"
#include "World.h"
#include "CopPed.h"
#include "Pad.h"
#include "General.h"
#include "ZoneCull.h"
#include "WaterLevel.h"
#include "Camera.h"

// defined in Cam.cpp

static bool
IsOffRoadSurface(const CColPoint &colpoint)
{
	return colpoint.surfaceB != SURFACE_TARMAC &&
	   colpoint.surfaceB != SURFACE_GRASS &&
	   colpoint.surfaceB != SURFACE_GRAVEL &&
	   colpoint.surfaceB != SURFACE_MUD_DRY &&
	   colpoint.surfaceB != SURFACE_PAVEMENT &&
	   colpoint.surfaceB != SURFACE_THICK_METAL_PLATE &&
	   colpoint.surfaceB != SURFACE_STEEP_CLIFF;
}

static float
FindWeeCarAlphaTarget(void)
{
	float AlphaTarget = DEGTORAD(25.0f);
	if(CCullZones::CamNoRain() || CCullZones::PlayerNoRain())
		AlphaTarget = DEGTORAD(14.0f);
	return AlphaTarget;
}

static void
UpdateRoadHeightFix(float TargetZOffSet, float &RoadHeightFix, float &RoadHeightFixSpeed)
{
	if(TargetZOffSet > RoadHeightFix)
		RoadHeightFix = TargetZOffSet;
	else
		WellBufferMe(TargetZOffSet, { &RoadHeightFix, &RoadHeightFixSpeed }, { 0.27f, 0.1f }, false);
}

static void
LimitRoadHeightFix(const CColPoint &colpoint, float &RoadHeightFix)
{
	if(IsOffRoadSurface(colpoint) &&
	   RoadHeightFix > 1.4f)
		RoadHeightFix = 1.4f;
}

static void
ResetWeeCarCam(CCam *cam, float &RoadHeightFix, float &RoadHeightFixSpeed)
{
	if(cam->ResetStatics){
		RoadHeightFix = 0.0f;
		RoadHeightFixSpeed = 0.0f;
		cam->Alpha = DEGTORAD(25.0f);
		cam->AlphaSpeed = 0.0f;
	}
}

struct tRoadHeightCheck
{
	float *TargetZOffSet;
	bool *PreviouslyFailed;
};

static void
KeepAboveRoad(CCam *cam, float RoadZ, const tRoadHeightCheck &check)
{
	if(cam->Source.z - RoadZ < 0.9f){
		*check.PreviouslyFailed = true;
		*check.TargetZOffSet = RoadZ + 0.9f - cam->Source.z;
	}else{
		if(cam->m_bCollisionChecksOn)
			*check.PreviouslyFailed = false;
		else
			*check.TargetZOffSet = 0.0f;
	}
}

static void
KeepUnderRoof(CCam *cam, CColPoint &colpoint, float &TargetZOffSet, bool &PreviouslyFailedRoadHeightCheck)
{
	CEntity *ent;
	bool FoundRoof = false;
	float RoofZ = 0.0f;

	if(CWorld::ProcessVerticalLine(cam->Source, 1000.0f, colpoint, ent, true, false, false, false, false, false, nil) &&
	   ent->IsBuilding()){
		FoundRoof = true;
		RoofZ = colpoint.point.z;
	}
	if(FoundRoof){
		KeepAboveRoad(cam, RoofZ, { &TargetZOffSet, &PreviouslyFailedRoadHeightCheck });
	}
}

void
CCam::WorkOutCamHeightWeeCar(CVector &TargetCoors, float TargetOrientation)
{
	CColPoint colpoint;
	CEntity *ent;
	float TargetZOffSet = 0.0f;
	static bool PreviouslyFailedRoadHeightCheck = false;
	static float RoadHeightFix = 0.0f;
	static float RoadHeightFixSpeed = 0.0f;

	ResetWeeCarCam(this, RoadHeightFix, RoadHeightFixSpeed);
	float AlphaTarget = FindWeeCarAlphaTarget();
	WellBufferMe(AlphaTarget, { &Alpha, &AlphaSpeed }, { 0.1f, 0.05f }, true);
	Source.z = TargetCoors.z + CA_MAX_DISTANCE*Sin(Alpha);

	if(FindPlayerVehicle()){
		m_fRoadOffSet = 0.0f;
		bool FoundRoad = false;
		float RoadZ = 0.0f;

		if(CWorld::ProcessVerticalLine(Source, -1000.0f, colpoint, ent, true, false, false, false, false, false, nil) &&
		   ent->IsBuilding()){
			FoundRoad = true;
			RoadZ = colpoint.point.z;
		}

		if(FoundRoad){
			KeepAboveRoad(this, RoadZ, { &TargetZOffSet, &PreviouslyFailedRoadHeightCheck });
		}else{
			KeepUnderRoof(this, colpoint, TargetZOffSet, PreviouslyFailedRoadHeightCheck);
		}
	}

	UpdateRoadHeightFix(TargetZOffSet, RoadHeightFix, RoadHeightFixSpeed);

	LimitRoadHeightFix(colpoint, RoadHeightFix);

	Source.z += RoadHeightFix;
}
