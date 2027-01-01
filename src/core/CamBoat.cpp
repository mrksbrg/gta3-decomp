#include "common.h"
#include "main.h"
#include "World.h"
#include "CopPed.h"
#include "Pad.h"
#include "General.h"
#include "ZoneCull.h"
#include "WaterLevel.h"
#include "Camera.h"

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

struct tBoatView
{
	float c;
	float s;
	float WaterLevel;
};

static bool
IsBoatViewClear(const CVector &TargetCoors, const tBoatView &view)
{
	CVector TestPoint = TheCamera.CarZoomValueSmooth * CVector(-view.c, -view.s, 0.0f) +
		(TheCamera.CarZoomValueSmooth+7.0f) * CVector(-view.c, -view.s, 0.0f) +
		TargetCoors;
	TestPoint.z = view.WaterLevel + TheCamera.CarZoomValueSmooth;
	return CWorld::GetIsLineOfSightClear(TestPoint, TargetCoors, { true, false, false, true, false, true, true });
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
	return CWorld::ProcessLineOfSight(TestPoint, TargetCoors, { &colPoint, &entity, true, false, false, true, false, true }, true);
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
	float Test1 = IsBoatViewClear(TargetCoors, { c, s, WaterLevel });

	c = Cos(TargetOrientation + 0.8f);
	s = Sin(TargetOrientation + DEGTORAD(40.0f));
	float Test2 = IsBoatViewClear(TargetCoors, { c, s, WaterLevel });

	c = Cos(TargetOrientation - 0.8);
	s = Sin(TargetOrientation - DEGTORAD(40.0f));
	float Test3 = IsBoatViewClear(TargetCoors, { c, s, WaterLevel });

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
		CWorld::ProcessLineOfSight(Source, TargetCoors, { &colPoint, &entity, true, false, false, true, false, true }, true);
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
