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
IsOnlyCarUnderRoof(bool FoundRoofCenter, bool FoundCamRoof, bool FoundRoofSide1, bool FoundRoofSide2)
{
	return FoundRoofCenter && !FoundCamRoof && (FoundRoofSide1 || FoundRoofSide2);
}

static float
WrapAngle(float Angle)
{
	while(Angle >= PI) Angle -= 2*PI;
	while(Angle < -PI) Angle += 2*PI;
	return Angle;
}

static float
FindDeltaAlphaForCarSlope(CCam *cam, float TargetOrientation)
{
	float CarAlpha = CGeneral::GetATanOfXY(cam->CamTargetEntity->GetForward().Magnitude2D(), cam->CamTargetEntity->GetForward().z);
	// this shouldn't be necessary....
	CarAlpha = WrapAngle(CarAlpha);

	cam->Beta = WrapAngle(cam->Beta);

	float DeltaBeta = cam->Beta - TargetOrientation;
	DeltaBeta = WrapAngle(DeltaBeta);

	float BehindCarNess = Cos(DeltaBeta);	// 1 if behind car, 0 if side, -1 if in front
	CarAlpha = -CarAlpha * BehindCarNess;
	if(CarAlpha < -0.01f)
		CarAlpha = -0.01f;

	float DeltaAlpha = CarAlpha - cam->Alpha;
	DeltaAlpha = WrapAngle(DeltaAlpha);
	// What's this?? wouldn't it make more sense to clamp?
	float AngleLimit = DEGTORAD(1.8f);
	if(DeltaAlpha > AngleLimit)
		DeltaAlpha -= AngleLimit;
	else if(DeltaAlpha < -AngleLimit)
		DeltaAlpha += AngleLimit;
	else
		DeltaAlpha = 0.0f;
	return DeltaAlpha;
}

static float
FindDeltaAlphaToClear(CCam *cam, float z, const CVector &TargetCoors, float Length)
{
	float dz = z + 1.5f - TargetCoors.z;
	float a;
	if(Length == 0.0f || dz == 0.0f)
		a = cam->Alpha;
	else
		a = CGeneral::GetATanOfXY(Length, dz);
	while(a > PI) a -= 2*PI;
	while(a < -PI) a += 2*PI;
	return a - cam->Alpha;
}

static float
FindCarZoomAlphaOffset(void)
{
	float AlphaOffset = 0.0f;
	float zoomvalue = TheCamera.CarZoomValueSmooth;
	if(zoomvalue < 0.1f)
		zoomvalue = 0.1f;
	if(TheCamera.CarZoomIndicator == CAM_ZOOM_1)
		AlphaOffset = CGeneral::GetATanOfXY(23.0f, zoomvalue);	// near
	else if(TheCamera.CarZoomIndicator == CAM_ZOOM_2)
		AlphaOffset = CGeneral::GetATanOfXY(10.8f, zoomvalue);	// mid
	else if(TheCamera.CarZoomIndicator == CAM_ZOOM_3)
		AlphaOffset = CGeneral::GetATanOfXY(7.0f, zoomvalue);	// far
	return AlphaOffset;
}

static float
FindTargetAlphaUnderRoof(CCam *cam, const CVector &TargetCoors, float TargetHeight, bool &CamClear)
{
	float AlphaOffset = FindCarZoomAlphaOffset();
	float Length = (cam->Source - TargetCoors).Magnitude2D();
	float TargetAlpha = 0.0f;
	bool FoundRoofCenter = false;
	bool FoundRoofSide1 = false;
	bool FoundRoofSide2 = false;
	bool FoundCamRoof = false;
	bool FoundCamGround = false;
	float CamRoof = 0.0f;
	float CarBottom = TargetCoors.z - TargetHeight/2.0f;

	// Check car center
	float CarRoof = CWorld::FindRoofZFor3DCoord(TargetCoors.x, TargetCoors.y, CarBottom, &FoundRoofCenter);

	// Check sides of the car
	CVector Forward = cam->CamTargetEntity->GetForward();
	Forward.Normalise();	// shouldn't be necessary
	float CarSideAngle = CGeneral::GetATanOfXY(Forward.x, Forward.y) + PI/2.0f;
	float SideX = 2.5f * Cos(CarSideAngle);
	float SideY = 2.5f * Sin(CarSideAngle);
	CWorld::FindRoofZFor3DCoord(TargetCoors.x + SideX, TargetCoors.y + SideY, CarBottom, &FoundRoofSide1);
	CWorld::FindRoofZFor3DCoord(TargetCoors.x - SideX, TargetCoors.y - SideY, CarBottom, &FoundRoofSide2);

	// Now find out at what height we'd like to place the camera
	float CamGround = CWorld::FindGroundZFor3DCoord(cam->Source.x, cam->Source.y, TargetCoors.z + Length*Sin(cam->Alpha + AlphaOffset) + cam->m_fCloseInCarHeightOffset, &FoundCamGround);
	float CamTargetZ = 0.0f;
	if(FoundCamGround){
		// This is the normal case
		CamRoof = CWorld::FindRoofZFor3DCoord(cam->Source.x, cam->Source.y, CamGround + TargetHeight, &FoundCamRoof);
		CamTargetZ = CamGround + TargetHeight*1.5f + 0.1f;
	}else{
		FoundCamRoof = false;
		CamTargetZ = TargetCoors.z;
	}

	if(IsOnlyCarUnderRoof(FoundRoofCenter, FoundCamRoof, FoundRoofSide1, FoundRoofSide2)){
		// Car is under something but camera isn't
		// This seems weird...
		TargetAlpha = CGeneral::GetATanOfXY(cam->CA_MAX_DISTANCE, CarRoof - CamTargetZ - 1.5f);
		CamClear = false;
	}
	if(FoundCamRoof){
		// Camera is under something
		float roof = FoundRoofCenter ? Min(CamRoof, CarRoof) : CamRoof;
		// Same weirdness again?
		TargetAlpha = CGeneral::GetATanOfXY(cam->CA_MAX_DISTANCE, roof - CamTargetZ - 1.5f);
		CamClear = false;
	}
	TargetAlpha = WrapAngle(TargetAlpha);
	if(TargetAlpha < DEGTORAD(-7.0f))
		TargetAlpha = DEGTORAD(-7.0f);
	return TargetAlpha;
}

static float
FindDeltaAlphaUnderRoof(CCam *cam, float CamRoof2, const CVector &TargetCoors, float Length)
{
	if(CamRoof2 > TargetCoors.z + 3.5f)
		CamRoof2 = TargetCoors.z + 3.5f;

	float dz = CamRoof2 + 1.5f - TargetCoors.z;
	float a;
	if(Length == 0.0f || dz == 0.0f)
		a = cam->Alpha;
	else
		a = CGeneral::GetATanOfXY(Length, dz);
	while(a > PI) a -= 2*PI;
	while(a < -PI) a += 2*PI;
	return a - cam->Alpha;
}

static bool
IsRoofTooLow(bool FoundRoof, float CamZ, float CamRoof2)
{
	return FoundRoof && CamZ - CamRoof2 < 1.5f;
}

static bool
IsClearAboveGround(bool FoundGround, bool CamClear)
{
	return FoundGround && CamClear;
}

static void
KeepNearClipSmall(bool PreviousNearCheckNearClipSmall)
{
	if(PreviousNearCheckNearClipSmall)
		RwCameraSetNearClipPlane(Scene.camera, DEFAULT_NEAR);
}

struct RoomForCam
{
	float deltaAlpha;
	float length;
	float camZ;
	float height;
};

static float
StayAboveGround(CCam *cam, const CVector &TargetCoors, const RoomForCam &room, bool &nearClipSmall)
{
	if(room.camZ - room.height < 1.5f){
		nearClipSmall = true;
		RwCameraSetNearClipPlane(Scene.camera, DEFAULT_NEAR);

		return FindDeltaAlphaToClear(cam, room.height, TargetCoors, room.length);
	}
	return room.deltaAlpha;
}

struct CamUnderRoof
{
	float deltaAlpha;
	float length;
	float camZ;
};

static float
StayUnderRoof(CCam *cam, const CVector &TargetCoors, const CamUnderRoof &under, bool &nearClipSmall)
{
	bool FoundRoof;
	float CamRoof2 = CWorld::FindRoofZFor3DCoord(cam->Source.x, cam->Source.y, under.camZ, &FoundRoof);
	if(IsRoofTooLow(FoundRoof, under.camZ, CamRoof2)){
		nearClipSmall = true;
		RwCameraSetNearClipPlane(Scene.camera, DEFAULT_NEAR);

		return FindDeltaAlphaUnderRoof(cam, CamRoof2, TargetCoors, under.length);
	}
	return under.deltaAlpha;
}

void
CCam::WorkOutCamHeight(const CVector &TargetCoors, float TargetOrientation, float TargetHeight)
{
	bool CamClear = true;

	static float LastTargetAlphaWithCollisionOn = 0.0f;
	static float LastTopAlphaSpeed = 0.0f;
	static float LastAlphaSpeedStep = 0.0f;
	static bool PreviousNearCheckNearClipSmall = false;

	if(ResetStatics){
		LastTargetAlphaWithCollisionOn = 0.0f;
		LastTopAlphaSpeed = 0.0f;
		LastAlphaSpeedStep = 0.0f;
		PreviousNearCheckNearClipSmall = false;
	}

	float TopAlphaSpeed = 0.15f;
	float AlphaSpeedStep = 0.015f;

	float AlphaOffset = FindCarZoomAlphaOffset();


	float Length = (Source - TargetCoors).Magnitude2D();
	if(m_bCollisionChecksOn){	// there's another variable (on PC) but it's uninitialised
		float DeltaAlpha = FindDeltaAlphaForCarSlope(this, TargetOrientation);

		// Now the collision

		float TargetAlpha = FindTargetAlphaUnderRoof(this, TargetCoors, TargetHeight, CamClear);

		// huh?
		if(TargetAlpha > AlphaOffset)
			CamClear = true;
		// Camera is constrained by collision in some way
		PreviousNearCheckNearClipSmall = false;
		if(!CamClear){
			PreviousNearCheckNearClipSmall = true;
			RwCameraSetNearClipPlane(Scene.camera, DEFAULT_NEAR);

			DeltaAlpha = TargetAlpha - (Alpha + AlphaOffset);
			DeltaAlpha = WrapAngle(DeltaAlpha);

			TopAlphaSpeed = 0.3f;
			AlphaSpeedStep = 0.03f;
		}

		// Now do things if CamClear...but what is that anyway?
		float CamZ = TargetCoors.z + Length*Sin(Alpha + DeltaAlpha + AlphaOffset) + m_fCloseInCarHeightOffset;
		bool FoundGround;
		float CamGround2 = CWorld::FindGroundZFor3DCoord(Source.x, Source.y, CamZ, &FoundGround);
		if(IsClearAboveGround(FoundGround, CamClear)){
			DeltaAlpha = StayAboveGround(this, TargetCoors, { DeltaAlpha, Length, CamZ, CamGround2 }, PreviousNearCheckNearClipSmall);
		}else if(CamClear){
			DeltaAlpha = StayUnderRoof(this, TargetCoors, { DeltaAlpha, Length, CamZ }, PreviousNearCheckNearClipSmall);
		}

		LastTargetAlphaWithCollisionOn = DeltaAlpha + Alpha;
		LastTopAlphaSpeed = TopAlphaSpeed;
		LastAlphaSpeedStep = AlphaSpeedStep;
	}else{
		KeepNearClipSmall(PreviousNearCheckNearClipSmall);
	}

	WellBufferMe(LastTargetAlphaWithCollisionOn, { &Alpha, &AlphaSpeed }, { LastTopAlphaSpeed, LastAlphaSpeedStep }, true);

	Source.z = TargetCoors.z + Sin(Alpha + AlphaOffset)*Length + m_fCloseInCarHeightOffset;
}

static bool
IsCamDirectionRequested(void)
{
	return TheCamera.m_bCamDirectlyBehind || TheCamera.m_bCamDirectlyInFront || TheCamera.m_bUseTransitionBeta;
}

static bool
ShouldStartFixingBeta(float DeltaBeta, bool MovingForward)
{
	return Abs(DeltaBeta) > DEGTORAD(20.0f) && MovingForward && TheCamera.m_uiTransitionState == 0;
}

static bool
HasNoReasonToTurn(CCam *cam)
{
	return !cam->m_bFixingBeta && !TheCamera.m_bUseTransitionBeta && !TheCamera.m_bCamDirectlyBehind && !TheCamera.m_bCamDirectlyInFront;
}

static bool
IsPlayerLookingAround(CPad *pad)
{
	return pad->GetLookBehindForCar() || pad->GetLookBehindForPed() || pad->GetLookLeft() || pad->GetLookRight();
}

static bool
IsActiveCam(CCam *cam)
{
	return &TheCamera.Cams[TheCamera.ActiveCam] == cam;
}

static void
TurnToRequestedDirection(CCam *cam, float TargetOrientation)
{
	if(TheCamera.m_bCamDirectlyBehind && IsActiveCam(cam))
		cam->Beta = TargetOrientation;
	if(TheCamera.m_bCamDirectlyInFront && IsActiveCam(cam))
		cam->Beta = TargetOrientation + PI;
	if(TheCamera.m_bUseTransitionBeta && IsActiveCam(cam))
		cam->Beta = cam->m_fTransitionBeta;
}

static void
RequestViewFromBehind(CCam *cam)
{
	CPad *pad = CPad::GetPad(0);
	if(!IsPlayerLookingAround(pad))
		if(cam->DirectionWasLooking != LOOKING_FORWARD)
			TheCamera.m_bCamDirectlyBehind = true;
}

static bool
IsMovingForward(CEntity *entity)
{
	bool MovingForward = false;
	CPhysical *phys = (CPhysical*)entity;

	float ForwardSpeed = DotProduct(phys->GetForward(), phys->GetSpeed(CVector(0.0f, 0.0f, 0.0f)));
	if(ForwardSpeed > 0.02f)
		MovingForward = true;
	return MovingForward;
}

static void
TurnBehindCar(CCam *cam, const CVector &TargetCoors, float TargetOrientation, float Dist)
{
	WellBufferMe(TargetOrientation, { &cam->Beta, &cam->BetaSpeed }, { 0.15f, 0.007f }, true);

	TurnToRequestedDirection(cam, TargetOrientation);

	cam->Source.x = TargetCoors.x - Cos(cam->Beta)*Dist;
	cam->Source.y = TargetCoors.y - Sin(cam->Beta)*Dist;

	// Check if we're done
	float DeltaBeta = TargetOrientation - cam->Beta;
	DeltaBeta = WrapAngle(DeltaBeta);
	if(Abs(DeltaBeta) < DEGTORAD(2.0f))
		cam->m_bFixingBeta = false;
}

// Rotate cam behind the car when the car is moving forward
bool
CCam::RotCamIfInFrontCar(CVector &TargetCoors, float TargetOrientation)
{
	bool MovingForward = IsMovingForward(CamTargetEntity);

	float Dist = (Source - TargetCoors).Magnitude2D();

	float DeltaBeta = TargetOrientation - Beta;
	DeltaBeta = WrapAngle(DeltaBeta);

	if(ShouldStartFixingBeta(DeltaBeta, MovingForward))
		m_bFixingBeta = true;

	RequestViewFromBehind(this);

	if(HasNoReasonToTurn(this))
		return false;

	bool SetBeta = false;
	if(IsCamDirectionRequested())
		if(IsActiveCam(this))
			SetBeta = true;

	if(m_bFixingBeta || SetBeta){
		TurnBehindCar(this, TargetCoors, TargetOrientation, Dist);
	}
	TheCamera.m_bCamDirectlyBehind = false;
	TheCamera.m_bCamDirectlyInFront = false;
	return true;
}
