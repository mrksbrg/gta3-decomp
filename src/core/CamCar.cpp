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
extern float fBillsBetaOffset;

void
CCam::Process_BehindCar(const CVector &CameraTarget, float TargetOrientation, float, float)
{
	FOV = DefaultFOV;

	if(!CamTargetEntity->IsVehicle())
		return;

	CVector TargetCoors = CameraTarget;
	TargetCoors.z -= 0.2f;
	CA_MAX_DISTANCE = 9.95f;
	CA_MIN_DISTANCE = 8.5f;

	CVector Dist = Source - TargetCoors;
	float Length = Dist.Magnitude2D();
	m_fDistanceBeforeChanges = Length;
	if(Length < 0.002f)
		Length = 0.002f;
	Beta = CGeneral::GetATanOfXY(TargetCoors.x - Source.x, TargetCoors.y - Source.y);
#if 1
	// This is completely made up but Bill's cam manipulates an angle before calling this
	// and otherwise calculating Beta doesn't make much sense.
	Beta += fBillsBetaOffset;
	fBillsBetaOffset = 0.0f;
	Dist.x = -Length*Cos(Beta);
	Dist.y = -Length*Sin(Beta);
	Source = TargetCoors + Dist;
#endif
	if(Length > CA_MAX_DISTANCE){
		Source.x = TargetCoors.x + Dist.x/Length * CA_MAX_DISTANCE;
		Source.y = TargetCoors.y + Dist.y/Length * CA_MAX_DISTANCE;
	}else if(Length < CA_MIN_DISTANCE){
		Source.x = TargetCoors.x + Dist.x/Length * CA_MIN_DISTANCE;
		Source.y = TargetCoors.y + Dist.y/Length * CA_MIN_DISTANCE;
	}
	TargetCoors.z += 0.8f;

	WorkOutCamHeightWeeCar(TargetCoors, TargetOrientation);
	RotCamIfInFrontCar(TargetCoors, TargetOrientation);
	FixCamIfObscured(TargetCoors, 1.2f, TargetOrientation);

	Front = TargetCoors - Source;
	m_cvecTargetCoorsForFudgeInter = TargetCoors;
	ResetStatics = false;
	GetVectorsReadyForRW();
}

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
		WellBufferMe(TargetZOffSet, &RoadHeightFix, &RoadHeightFixSpeed, 0.27f, 0.1f, false);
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

static void
KeepAboveRoad(CCam *cam, float RoadZ, float &TargetZOffSet, bool &PreviouslyFailedRoadHeightCheck)
{
	if(cam->Source.z - RoadZ < 0.9f){
		PreviouslyFailedRoadHeightCheck = true;
		TargetZOffSet = RoadZ + 0.9f - cam->Source.z;
	}else{
		if(cam->m_bCollisionChecksOn)
			PreviouslyFailedRoadHeightCheck = false;
		else
			TargetZOffSet = 0.0f;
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
	WellBufferMe(AlphaTarget, &Alpha, &AlphaSpeed, 0.1f, 0.05f, true);
	Source.z = TargetCoors.z + CA_MAX_DISTANCE*Sin(Alpha);

	if(FindPlayerVehicle()){
		m_fRoadOffSet = 0.0f;
		bool FoundRoad = false;
		bool FoundRoof = false;
		float RoadZ = 0.0f;
		float RoofZ = 0.0f;

		if(CWorld::ProcessVerticalLine(Source, -1000.0f, colpoint, ent, true, false, false, false, false, false, nil) &&
		   ent->IsBuilding()){
			FoundRoad = true;
			RoadZ = colpoint.point.z;
		}

		if(FoundRoad){
			KeepAboveRoad(this, RoadZ, TargetZOffSet, PreviouslyFailedRoadHeightCheck);
		}else{
			if(CWorld::ProcessVerticalLine(Source, 1000.0f, colpoint, ent, true, false, false, false, false, false, nil) &&
			   ent->IsBuilding()){
				FoundRoof = true;
				RoofZ = colpoint.point.z;
			}
			if(FoundRoof){
				KeepAboveRoad(this, RoofZ, TargetZOffSet, PreviouslyFailedRoadHeightCheck);
			}
		}
	}

	UpdateRoadHeightFix(TargetZOffSet, RoadHeightFix, RoadHeightFixSpeed);

	LimitRoadHeightFix(colpoint, RoadHeightFix);

	Source.z += RoadHeightFix;
}

void
CCam::Process_Cam_On_A_String(const CVector &CameraTarget, float TargetOrientation, float, float)
{
	if(!CamTargetEntity->IsVehicle())
		return;

	FOV = DefaultFOV;

	if(ResetStatics){
		AlphaSpeed = 0.0f;
		if(TheCamera.m_bIdleOn)
			TheCamera.m_uiTimeWeEnteredIdle = CTimer::GetTimeInMilliseconds();
	}

	CBaseModelInfo *mi = CModelInfo::GetModelInfo(CamTargetEntity->GetModelIndex());
	CVector Dimensions = mi->GetColModel()->boundingBox.max - mi->GetColModel()->boundingBox.min;
	CVector TargetCoors = CameraTarget;
	float BaseDist = Dimensions.Magnitude2D();

	TargetCoors.z += Dimensions.z - 0.1f;	// final
	Beta = CGeneral::GetATanOfXY(TargetCoors.x - Source.x, TargetCoors.y - Source.y);
	while(Alpha >= PI) Alpha -= 2*PI;
	while(Alpha < -PI) Alpha += 2*PI;
	while(Beta >= PI) Beta -= 2*PI;
	while(Beta < -PI) Beta += 2*PI;

	m_fDistanceBeforeChanges = (Source - TargetCoors).Magnitude2D();

	Cam_On_A_String_Unobscured(TargetCoors, BaseDist);
	WorkOutCamHeight(TargetCoors, TargetOrientation, Dimensions.z);
	RotCamIfInFrontCar(TargetCoors, TargetOrientation);
	FixCamIfObscured(TargetCoors, Dimensions.z, TargetOrientation);
	FixCamWhenObscuredByVehicle(TargetCoors);

	m_cvecTargetCoorsForFudgeInter = TargetCoors;
	Front = TargetCoors - Source;
	Front.Normalise();
	GetVectorsReadyForRW();
	ResetStatics = false;
}

// Basic Cam on a string algorithm
void
CCam::Cam_On_A_String_Unobscured(const CVector &TargetCoors, float BaseDist)
{
	CA_MAX_DISTANCE = BaseDist + 0.1f + TheCamera.CarZoomValueSmooth;
	CA_MIN_DISTANCE = Min(BaseDist*0.6f, 3.5f);

	CVector Dist = Source - TargetCoors;

	if(ResetStatics)
		Source = TargetCoors + Dist*(CA_MAX_DISTANCE + 1.0f);

	Dist = Source - TargetCoors;

	float Length = Dist.Magnitude2D();
	if(Length < 0.001f){
		// This probably shouldn't happen. reset view
		CVector Forward = CamTargetEntity->GetForward();
		Forward.z = 0.0f;
		Forward.Normalise();
		Source = TargetCoors - Forward*CA_MAX_DISTANCE;
		Dist = Source - TargetCoors;
		Length = Dist.Magnitude2D();
	}

	if(Length > CA_MAX_DISTANCE){
		Source.x = TargetCoors.x + Dist.x/Length * CA_MAX_DISTANCE;
		Source.y = TargetCoors.y + Dist.y/Length * CA_MAX_DISTANCE;
	}else if(Length < CA_MIN_DISTANCE){
		Source.x = TargetCoors.x + Dist.x/Length * CA_MIN_DISTANCE;
		Source.y = TargetCoors.y + Dist.y/Length * CA_MIN_DISTANCE;
	}
}

void
CCam::FixCamWhenObscuredByVehicle(const CVector &TargetCoors)
{
	// BUG? is this never reset
	static float HeightFixerCarsObscuring = 0.0f;
	static float HeightFixerCarsObscuringSpeed = 0.0f;
	CColPoint colPoint;
	CEntity *entity = nil;

	float HeightTarget = 0.0f;
	if(CWorld::ProcessLineOfSight(TargetCoors, Source, colPoint, entity, false, true, false, false, false, false, false)){
		CBaseModelInfo *mi = CModelInfo::GetModelInfo(entity->GetModelIndex());
		HeightTarget = mi->GetColModel()->boundingBox.max.z + 1.0f + TargetCoors.z - Source.z;
		if(HeightTarget < 0.0f)
			HeightTarget = 0.0f;
	}
	WellBufferMe(HeightTarget, &HeightFixerCarsObscuring, &HeightFixerCarsObscuringSpeed, 0.2f, 0.025f, false);
	Source.z += HeightFixerCarsObscuring;
}

static bool
AreAllBoatViewsClear(float Test1, float Test2, float Test3)
{
	return Test2 != 0.0f && Test3 != 0.0f && Test1 != 0.0f;
}

static void
PlaceCamBehindBoat(CCam *cam, const CVector &TargetCoors, float WaterLevel)
{
	float s = Sin(cam->Beta);
	float c = Cos(cam->Beta);
	cam->Source = TheCamera.CarZoomValueSmooth * CVector(-c, -s, 0.0f) +
		(TheCamera.CarZoomValueSmooth+7.0f) * CVector(-c, -s, 0.0f) +
		TargetCoors;
	cam->Source.z = WaterLevel + TheCamera.CarZoomValueSmooth;
}

static bool
IsBoatViewClear(const CVector &TargetCoors, float c, float s, float WaterLevel)
{
	CVector TestPoint = TheCamera.CarZoomValueSmooth * CVector(-c, -s, 0.0f) +
		(TheCamera.CarZoomValueSmooth+7.0f) * CVector(-c, -s, 0.0f) +
		TargetCoors;
	TestPoint.z = WaterLevel + TheCamera.CarZoomValueSmooth;
	return CWorld::GetIsLineOfSightClear(TestPoint, TargetCoors, true, false, false, true, false, true, true);
}

static float
FindWaterLevelForBoat(const CVector &TargetCoors)
{
	static float WaterZAddition = 2.75f;
	float WaterLevel = 0.0f;
	CWaterLevel::GetWaterLevelNoWaves(TargetCoors.x, TargetCoors.y, TargetCoors.z, &WaterLevel);
	WaterLevel += WaterZAddition;
	static float FixerForGoingBelowGround = 0.4f;
	if(-FixerForGoingBelowGround < TargetCoors.z-WaterLevel)
		WaterLevel += TargetCoors.z-WaterLevel - FixerForGoingBelowGround;
	return WaterLevel;
}

static bool
IsBoatObscured(CCam *cam, const CVector &TargetCoors, float WaterLevel, CColPoint &colPoint)
{
	CEntity *entity;
	CVector TestPoint;
	float c = Cos(cam->Beta);
	float s = Sin(cam->Beta);
	TestPoint.x = TheCamera.CarZoomValueSmooth * -c +
		(TheCamera.CarZoomValueSmooth + 7.0f) * -c +
		TargetCoors.x;
	TestPoint.y = TheCamera.CarZoomValueSmooth * -s +
		(TheCamera.CarZoomValueSmooth + 7.0f) * -s +
		TargetCoors.y;
	TestPoint.z = WaterLevel + TheCamera.CarZoomValueSmooth;
	return CWorld::ProcessLineOfSight(TestPoint, TargetCoors, colPoint, entity, true, false, false, true, false, true, true);
}

static void
SetBetaOnReset(CCam *cam, float Beta)
{
	if(cam->ResetStatics)
		cam->Beta = Beta;
}

static float
FindDeltaBetaBehindBoat(CCam *cam, const CVector &TargetCoors, float TargetOrientation, float WaterLevel)
{
	float DeltaBeta = 0.0f;
	float s, c;

	// Weird calculations here, also casting bool to float...
	c = Cos(TargetOrientation);
	s = Sin(TargetOrientation);
	float Test1 = IsBoatViewClear(TargetCoors, c, s, WaterLevel);

	c = Cos(TargetOrientation + 0.8f);
	s = Sin(TargetOrientation + DEGTORAD(40.0f));
	float Test2 = IsBoatViewClear(TargetCoors, c, s, WaterLevel);

	c = Cos(TargetOrientation - 0.8);
	s = Sin(TargetOrientation - DEGTORAD(40.0f));
	float Test3 = IsBoatViewClear(TargetCoors, c, s, WaterLevel);

	if(Test2 == 0.0f){
		DeltaBeta = TargetOrientation - cam->Beta - DEGTORAD(40.0f);
		SetBetaOnReset(cam, TargetOrientation - DEGTORAD(40.0f));
	}else if(Test3 == 0.0f){
		DeltaBeta = TargetOrientation - cam->Beta + DEGTORAD(40.0f);
		if(cam->ResetStatics)
			cam->Beta = TargetOrientation + DEGTORAD(40.0f);
	}else if(Test1 == 0.0f){
		DeltaBeta = 0.0f;
	}else if(AreAllBoatViewsClear(Test1, Test2, Test3)){
		SetBetaOnReset(cam, TargetOrientation);
		DeltaBeta = TargetOrientation - cam->Beta;
	}
	return DeltaBeta;
}

void
CCam::Process_BehindBoat(const CVector &CameraTarget, float TargetOrientation, float, float)
{
	if(!CamTargetEntity->IsVehicle()){
		ResetStatics = false;
		return;
	}

	CVector TargetCoors = CameraTarget;
	float DeltaBeta = 0.0f;
	static CColPoint colPoint;
	CEntity *entity;
	static float TargetWhenChecksWereOn = 0.0f;
	static float CenterObscuredWhenChecksWereOn = 0.0f;

	Beta = CGeneral::GetATanOfXY(TargetCoors.x - Source.x, TargetCoors.y - Source.y);
	FOV = DefaultFOV;

	if(ResetStatics){
		CenterObscuredWhenChecksWereOn = 0.0f;
		TargetWhenChecksWereOn = 0.0f;
		Beta = TargetOrientation + PI;
	}

	float WaterLevel = FindWaterLevelForBoat(TargetCoors);

	bool Obscured;
	if(m_bCollisionChecksOn || ResetStatics){
		DeltaBeta = FindDeltaBetaBehindBoat(this, TargetCoors, TargetOrientation, WaterLevel);

		Obscured = IsBoatObscured(this, TargetCoors, WaterLevel, colPoint);
		CenterObscuredWhenChecksWereOn = Obscured;

		// now DeltaBeta == TargetWhenChecksWereOn - Beta, which we need for WellBufferMe below
		TargetWhenChecksWereOn = DeltaBeta + Beta;
	}else{
		// DeltaBeta = TargetWhenChecksWereOn - Beta;	// unneeded since we don't inline WellBufferMe
		Obscured = CenterObscuredWhenChecksWereOn != 0.0f;
	}

	if(Obscured){
		CWorld::ProcessLineOfSight(Source, TargetCoors, colPoint, entity, true, false, false, true, false, true, true);
		Source = colPoint.point;
	}else{
		// inlined
		WellBufferMe(TargetWhenChecksWereOn, &Beta, &BetaSpeed, 0.07f, 0.015f, true);

		PlaceCamBehindBoat(this, TargetCoors, WaterLevel);
	}

	if(TheCamera.CarZoomValueSmooth < 0.05f){
		static float AmountUp = 2.2f;
		TargetCoors.z += AmountUp * (0.0f - TheCamera.CarZoomValueSmooth);
	}
	TargetCoors.z += TheCamera.CarZoomValueSmooth + 0.5f;
	m_cvecTargetCoorsForFudgeInter = TargetCoors;
	Front = TargetCoors - Source;
	GetVectorsReadyForRW();
	ResetStatics = false;
}
