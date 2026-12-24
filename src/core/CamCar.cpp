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
				if(Source.z - RoofZ < 0.9f){
					PreviouslyFailedRoadHeightCheck = true;
					TargetZOffSet = RoofZ + 0.9f - Source.z;
				}else{
					if(m_bCollisionChecksOn)
						PreviouslyFailedRoadHeightCheck = false;
					else
						TargetZOffSet = 0.0f;
				}
			}
		}
	}

	UpdateRoadHeightFix(TargetZOffSet, RoadHeightFix, RoadHeightFixSpeed);

	LimitRoadHeightFix(colpoint, RoadHeightFix);

	Source.z += RoadHeightFix;
}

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
		bool FoundGround, FoundRoof;
		float CamGround2 = CWorld::FindGroundZFor3DCoord(Source.x, Source.y, CamZ, &FoundGround);
		if(IsClearAboveGround(FoundGround, CamClear)){
			if(CamZ - CamGround2 < 1.5f){
				PreviousNearCheckNearClipSmall = true;
				RwCameraSetNearClipPlane(Scene.camera, DEFAULT_NEAR);

				DeltaAlpha = FindDeltaAlphaToClear(this, CamGround2, TargetCoors, Length);
			}
		}else if(CamClear){
			float CamRoof2 = CWorld::FindRoofZFor3DCoord(Source.x, Source.y, CamZ, &FoundRoof);
			if(IsRoofTooLow(FoundRoof, CamZ, CamRoof2)){
				PreviousNearCheckNearClipSmall = true;
				RwCameraSetNearClipPlane(Scene.camera, DEFAULT_NEAR);

				DeltaAlpha = FindDeltaAlphaUnderRoof(this, CamRoof2, TargetCoors, Length);
			}
		}

		LastTargetAlphaWithCollisionOn = DeltaAlpha + Alpha;
		LastTopAlphaSpeed = TopAlphaSpeed;
		LastAlphaSpeedStep = AlphaSpeedStep;
	}else{
		KeepNearClipSmall(PreviousNearCheckNearClipSmall);
	}

	WellBufferMe(LastTargetAlphaWithCollisionOn, &Alpha, &AlphaSpeed, LastTopAlphaSpeed, LastAlphaSpeedStep, true);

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
	WellBufferMe(TargetOrientation, &cam->Beta, &cam->BetaSpeed, 0.15f, 0.007f, true);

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

static bool
IsEntityObscured(bool UseEntityPos, const CVector &EntityPos, const CVector &TempSource, CColPoint &colPoint)
{
	CEntity *ent;
	bool Obscured = true;
	if(UseEntityPos)
		Obscured = CWorld::ProcessLineOfSight(EntityPos, TempSource, colPoint, ent, true, false, false, true, false, true, true);
	return Obscured;
}

static void
MoveCamToObstacle(CCam *cam, const CVector &Target, const CColPoint &colPoint, float Dist)
{
	cam->Source.x = Target.x - Cos(cam->Beta)*Dist;
	cam->Source.y = Target.y - Sin(cam->Beta)*Dist;
	if(cam->Mode == CCam::MODE_BEHINDCAR)
		cam->Source = colPoint.point;
}

static void
ResetObscuredCam(CCam *cam, const CVector &Target, const CColPoint &colPoint)
{
	if(cam->ResetStatics){
		cam->m_fDistanceBeforeChanges = (cam->Source - Target).Magnitude2D();
		cam->DistanceSpeed = 0.0f;
		cam->Source.x = colPoint.point.x;
		cam->Source.y = colPoint.point.y;
	}
}

static void
RaiseTargetBehindCar(CCam *cam, CVector &Target, float TargetHeight)
{
	if(cam->Mode == CCam::MODE_BEHINDCAR)
		Target.z += TargetHeight/2.0f;
}

static bool
MustLookForObstacles(CCam *cam, bool LastObscured)
{
	return cam->m_bCollisionChecksOn || LastObscured;
}

static bool
RaiseTargetOfCamOnString(CCam *cam, CVector &Target, float TargetHeight, CVector &EntityPos)
{
	bool UseEntityPos = false;
	if(cam->Mode == CCam::MODE_CAM_ON_A_STRING){
		UseEntityPos = true;
		Target.z += TargetHeight/2.0f;
		EntityPos = cam->CamTargetEntity->GetPosition();
	}
	return UseEntityPos;
}

// Move the cam to avoid clipping through buildings
bool
CCam::FixCamIfObscured(CVector &TargetCoors, float TargetHeight, float TargetOrientation)
{
	CVector Target = TargetCoors;
	CVector EntityPos;
	static CColPoint colPoint;
	static bool LastObscured = false;

	RaiseTargetBehindCar(this, Target, TargetHeight);
	bool UseEntityPos = RaiseTargetOfCamOnString(this, Target, TargetHeight, EntityPos);

	CVector TempSource = Source;

	bool Obscured1 = false;
	bool Obscured2 = false;
	bool Fix1 = false;
	float Dist1 = 0.0f;
	float Dist2 = 0.0f;
	CEntity *ent;
	if(MustLookForObstacles(this, LastObscured)){
		Obscured1 = CWorld::ProcessLineOfSight(Target, TempSource, colPoint, ent, true, false, false, true, false, true, true);
		if(Obscured1){
			Dist1 = (Target - colPoint.point).Magnitude2D();
			Fix1 = true;
			Obscured1 = IsEntityObscured(UseEntityPos, EntityPos, TempSource, colPoint);
		}else if(m_bFixingBeta){
			float d = (TempSource - Target).Magnitude();
			TempSource.x = Target.x - d*Cos(TargetOrientation);
			TempSource.y = Target.y - d*Sin(TargetOrientation);

			// same check again
			Obscured2 = CWorld::ProcessLineOfSight(Target, TempSource, colPoint, ent, true, false, false, true, false, true, true);
			if(Obscured2){
				Dist2 = (Target - colPoint.point).Magnitude2D();
				Obscured2 = IsEntityObscured(UseEntityPos, EntityPos, TempSource, colPoint);
			}
		}
		LastObscured = Obscured1 || Obscured2;
	}

	// nothing to do
	if(!LastObscured)
		return false;

	if(Fix1){
		MoveCamToObstacle(this, Target, colPoint, Dist1);
	}else{
		WellBufferMe(Dist2, &m_fDistanceBeforeChanges, &DistanceSpeed, 0.2f, 0.025f, false);
		Source.x = Target.x - Cos(Beta)*m_fDistanceBeforeChanges;
		Source.y = Target.y - Sin(Beta)*m_fDistanceBeforeChanges;
	}

	ResetObscuredCam(this, Target, colPoint);
	return true;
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
