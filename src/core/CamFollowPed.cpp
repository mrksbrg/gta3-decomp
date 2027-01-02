#include "common.h"
#include "main.h"
#include "World.h"
#include "Boat.h"
#include "PlayerPed.h"
#include "Pad.h"
#include "General.h"
#include "Camera.h"

float DefaultAcceleration = 0.045f;
float DefaultMaxStep = 0.15f;

struct CPedCamTurn
{
	float AngleToGoTo;
	bool Shooting;
};

static bool
IsPedMovingFreely(int MoveState, bool Obscured, bool Shooting)
{
	return MoveState != PEDMOVE_NONE && MoveState != PEDMOVE_STILL &&
	   !CPad::GetPad(0)->ForceCameraBehindPlayer() && !Obscured && !Shooting;
}

static bool
IsBetaSetDirectly(bool StandingInTrain, bool Rotating)
{
	return TheCamera.m_bCamDirectlyBehind || TheCamera.m_bCamDirectlyInFront ||
	   StandingInTrain || Rotating;
}

static bool
MustCheckForBuildings(CCam *cam, bool PreviouslyObscured, float Center)
{
	return cam->m_bCollisionChecksOn || PreviouslyObscured || Center != 0.0f || cam->m_fCloseInPedHeightOffset > 0.00001f;
}

static bool
IsAnyDirectionBlocked(float LateralLeft, float LateralRight, float Center)
{
	return LateralLeft != 0.0f || LateralRight != 0.0f || Center != 0.0f;
}

static bool
ShouldClipSource(CCam *cam, bool GoingBehind, bool ClipSource)
{
	return GoingBehind || cam->ResetStatics || ClipSource;
}

static void
MeasureObscuredFraction(CCam *cam, const CVector &PlayerPos, const CVector &RotatedSource)
{
	CColPoint colpoint;
	CEntity *entity;
	if(CWorld::ProcessLineOfSight(PlayerPos, RotatedSource, colpoint, entity, true, false, false, true, false, false, false)){
		if((PlayerPos - RotatedSource).Magnitude() != 0.0f)
			cam->m_fAmountFractionObscured = (PlayerPos - colpoint.point).Magnitude() / (PlayerPos - RotatedSource).Magnitude();
		else
			cam->m_fAmountFractionObscured = 1.0f;
	}
}

static CVector
FindSourceAtGroundDist(CVector IdealSource, const CVector &TargetCoors, float GroundDist)
{
	CVector Dist;
	float Length = 0.0f;
	Dist.x = IdealSource.x - TargetCoors.x;
	Dist.y = IdealSource.y - TargetCoors.y;
	Length = Dist.Magnitude2D();

	// Cam on a string. With a fixed distance. Zoom in/out is done later.
	if(Length != 0.0f)
		IdealSource = TargetCoors + CVector(Dist.x, Dist.y, 0.0f)/Length * GroundDist;
	else
		IdealSource = TargetCoors + CVector(1.0f, 1.0f, 0.0f);
	return IdealSource;
}

static float
FindRealGroundDist(CCam *cam)
{
	float RealGroundDist;
	if(TheCamera.PedZoomIndicator == CAM_ZOOM_1) RealGroundDist = 2.090556f;
	if(TheCamera.PedZoomIndicator == CAM_ZOOM_2) RealGroundDist = 3.34973f;
	if(TheCamera.PedZoomIndicator == CAM_ZOOM_3) RealGroundDist = 4.704914f;
	if(TheCamera.PedZoomIndicator == CAM_ZOOM_TOPDOWN) RealGroundDist = 2.090556f;
	if(cam->m_fCloseInPedHeightOffset >  0.00001f)
		RealGroundDist = 1.7016f;
	return RealGroundDist;
}

static void
LowerPedCam(CCam *cam, float TargetHeight, bool &StartedCountingForGoDown, int &TimeIndicatedWantedToGoDown)
{
	if(StartedCountingForGoDown){
		if(CTimer::GetTimeInMilliseconds() != TimeIndicatedWantedToGoDown){
			if(TargetHeight > 0.0f)
				WellBufferMe(TargetHeight, &cam->m_fCamBufferedHeight, &cam->m_fCamBufferedHeightSpeed, 0.2f, 0.01f, false);
			else
				WellBufferMe(0.0f, &cam->m_fCamBufferedHeight, &cam->m_fCamBufferedHeightSpeed, 0.2f, 0.01f, false);
		}
	}else{
		StartedCountingForGoDown = true;
		TimeIndicatedWantedToGoDown = CTimer::GetTimeInMilliseconds();
	}
}

static float
WrapPedAngle(float Angle)
{
	while(Angle >= PI) Angle -= 2*PI;
	while(Angle < -PI) Angle += 2*PI;
	return Angle;
}

static bool
IsPlayerInTrain(void)
{
	bool StandingInTrain = false;
	if(FindPlayerVehicle())
		if(FindPlayerVehicle()->m_vehType == VEHICLE_TYPE_TRAIN)
			StandingInTrain = true;
	return StandingInTrain;
}

static void
KeepNearClipFromWall(CCam *cam)
{
	if(cam->m_fCloseInPedHeightOffset > 0.0f)
		RwCameraSetNearClipPlane(Scene.camera, 0.7f);
}

static float
TurnFromBuildingAtSide(CCam *cam, float AngleToGoTo, float LateralLeft, float LateralRight)
{
	if(LateralLeft == 0.0f && LateralRight != 0.0f){
		AngleToGoTo += LateralRight;
		KeepNearClipFromWall(cam);
	}else if(LateralLeft != 0.0f && LateralRight == 0.0f){
		AngleToGoTo += LateralLeft;
		if(cam->m_fCloseInPedHeightOffset > 0.0f)
			RwCameraSetNearClipPlane(Scene.camera, 0.7f);
	}
	return AngleToGoTo;
}

static void
StopRotationAtTarget(CCam *cam, float FixedTargetOrientation, bool &PickedASide)
{
	float DeltaBeta = FixedTargetOrientation - cam->Beta;
	DeltaBeta = WrapPedAngle(DeltaBeta);
	if(Abs(DeltaBeta) < DEGTORAD(1.0f) && !cam->bBehindPlayerDesired){
		// Stop rotation
		PickedASide = false;
		cam->Rotating = false;
		cam->BetaSpeed = 0.0f;
	}
}

static void
LimitRotationSpeed(float &Acceleration, float &MaxSpeed)
{
	static float AccelerationLimit = 0.3f;
	static float MaxSpeedLimit = 0.65f;
	if(Acceleration > AccelerationLimit) Acceleration = AccelerationLimit;
	if(MaxSpeed > MaxSpeedLimit) MaxSpeed = MaxSpeedLimit;
}

static void
LimitObscuredFraction(CCam *cam)
{
	if(cam->m_fAmountFractionObscured < 0.0f) cam->m_fAmountFractionObscured = 0.0f;
	if(cam->m_fAmountFractionObscured > 1.0f) cam->m_fAmountFractionObscured = 1.0f;
}

static void
FindPedBeta(CCam *cam, const CVector &TargetCoors, float GroundDist, CVector &IdealSource)
{
	if(TheCamera.m_bUseTransitionBeta && cam->ResetStatics){
		CVector VecDistance;
		IdealSource.x = TargetCoors.x + GroundDist*Cos(cam->m_fTransitionBeta);
		IdealSource.y = TargetCoors.y + GroundDist*Sin(cam->m_fTransitionBeta);
		cam->Beta = CGeneral::GetATanOfXY(IdealSource.x - TargetCoors.x, IdealSource.y - TargetCoors.y);
	}else
		cam->Beta = CGeneral::GetATanOfXY(cam->Source.x - TargetCoors.x, cam->Source.y - TargetCoors.y);
}

static bool
IsOnRoughSurface(CEntity *entity)
{
	bool foo = false;
	switch(((CPhysical*)entity)->m_nSurfaceTouched)
	case SURFACE_GRASS:
	case SURFACE_GRAVEL:
	case SURFACE_PAVEMENT:
	case SURFACE_THICK_METAL_PLATE:
	case SURFACE_RUBBER:
	case SURFACE_STEEP_CLIFF:
		foo = true;
	return foo;
}

static void
RaisePedCam(CCam *cam, float TargetHeight, float TargetZOffSet)
{
	if(TargetZOffSet == cam->m_fPedBetweenCameraHeightOffset && TargetZOffSet > cam->m_fCamBufferedHeight)
		WellBufferMe(TargetHeight, &cam->m_fCamBufferedHeight, &cam->m_fCamBufferedHeightSpeed, 0.2f, 0.04f, false);
	else if(TargetZOffSet == cam->m_fRoadOffSet && TargetZOffSet > cam->m_fCamBufferedHeight){
		// TODO: figure this out
		bool foo = IsOnRoughSurface(cam->CamTargetEntity);
		if(foo)
			WellBufferMe(TargetHeight, &cam->m_fCamBufferedHeight, &cam->m_fCamBufferedHeightSpeed, 0.4f, 0.05f, false);
		else
			WellBufferMe(TargetHeight, &cam->m_fCamBufferedHeight, &cam->m_fCamBufferedHeightSpeed, 0.2f, 0.025f, false);
	}else
		WellBufferMe(TargetHeight, &cam->m_fCamBufferedHeight, &cam->m_fCamBufferedHeightSpeed, 0.2f, 0.025f, false);
}

static void
FindRotationSpeed(CCam *cam, const CPedCamTurn &turn, float &Acceleration, float &MaxSpeed)
{
	static float AccelerationMult = 0.35f;
	static float MaxSpeedMult = 0.85f;
	static float AccelerationMultClose = 0.7f;
	static float MaxSpeedMultClose = 1.6f;
	float BaseAcceleration = 0.025f;
	float BaseMaxSpeed = 0.09f;
	if(cam->m_fCloseInPedHeightOffset > 0.00001f){
		if(turn.AngleToGoTo == 0.0f){
			BaseAcceleration = 0.022f;
			BaseMaxSpeed = 0.04f;
		}else{
			BaseAcceleration = DefaultAcceleration;
			BaseMaxSpeed = DefaultMaxStep;
		}
	}
	if(turn.AngleToGoTo == 0.0f){
		Acceleration = BaseAcceleration;
		MaxSpeed = BaseMaxSpeed;
	}else if(CPad::GetPad(0)->ForceCameraBehindPlayer() && !turn.Shooting){
		Acceleration = 0.051f;
		MaxSpeed = 0.18f;
	}else if(cam->m_fCloseInPedHeightOffset > 0.00001f){
		Acceleration = BaseAcceleration + AccelerationMultClose*sq(cam->m_fAmountFractionObscured - 1.05f);
		MaxSpeed = BaseMaxSpeed + MaxSpeedMultClose*sq(cam->m_fAmountFractionObscured - 1.05f);
	}else{
		Acceleration = DefaultAcceleration + AccelerationMult*sq(cam->m_fAmountFractionObscured - 1.05f);
		MaxSpeed = DefaultMaxStep + MaxSpeedMult*sq(cam->m_fAmountFractionObscured - 1.05f);
	}
	LimitRotationSpeed(Acceleration, MaxSpeed);
}

static bool
IsPedShooting(CPed *ped)
{
	bool Shooting = false;
	if(ped->GetWeapon()->m_eWeaponType != WEAPONTYPE_UNARMED)
		if(CPad::GetPad(0)->GetWeapon())
			Shooting = true;
	if(ped->GetWeapon()->m_eWeaponType == WEAPONTYPE_DETONATOR ||
	   ped->GetWeapon()->m_eWeaponType == WEAPONTYPE_BASEBALLBAT)
		Shooting = false;
	return Shooting;
}

static void
ResetRealGroundDist(CCam *cam)
{
	if(cam->ResetStatics){
		if(TheCamera.PedZoomIndicator == CAM_ZOOM_1) cam->m_fRealGroundDist = 2.090556f;
		if(TheCamera.PedZoomIndicator == CAM_ZOOM_2) cam->m_fRealGroundDist = 3.34973f;
		if(TheCamera.PedZoomIndicator == CAM_ZOOM_3) cam->m_fRealGroundDist = 4.704914f;
		if(TheCamera.PedZoomIndicator == CAM_ZOOM_TOPDOWN) cam->m_fRealGroundDist = 2.090556f;
	}
}

static void
PlaceCamInTrain(CCam *cam, const CVector &TargetCoors, float TargetOrientation, float RotDistance)
{
	cam->Beta = TargetOrientation + PI;
	cam->Source.x = TargetCoors.x + RotDistance * Cos(cam->Beta);
	cam->Source.y = TargetCoors.y + RotDistance * Sin(cam->Beta);
	cam->m_fDimensionOfHighestNearCar = 0.0f;
	cam->m_fCamBufferedHeight = 0.0f;
	cam->m_fCamBufferedHeightSpeed = 0.0f;
}

static void
ApplyPedZoom(CCam *cam, const CVector &TargetCoors)
{
	// Apply zoom now
	// m_fPedZoomValueSmooth makes the cam go down the further out it is
	//  0.25 ->  0.20 for nearest dist
	//  1.50 -> -0.05 for mid dist
	//  2.90 -> -0.33 for far dist
	cam->Source.z += (2.5f - TheCamera.m_fPedZoomValueSmooth)*0.2f - 0.25f;
	// Zoom out camera
	cam->Front = TargetCoors - cam->Source;
	cam->Front.Normalise();
	cam->Source -= cam->Front * TheCamera.m_fPedZoomValueSmooth;
	// and then we move up again
	//  -0.375
	//   0.25
	//   0.95
	cam->Source.z += (TheCamera.m_fPedZoomValueSmooth - 1.0f)*0.5f + cam->m_fCloseInPedHeightOffset;
}

static void
TurnFurther(float &AngleToGoTo, float AngleToGoToSpeed)
{
	if(AngleToGoTo < 0.0f)
		AngleToGoTo -= AngleToGoToSpeed;
	else
		AngleToGoTo += AngleToGoToSpeed;
}

static void
TurnToClearSide(float &AngleToGoTo, float LateralLeft, float LateralRight)
{
	if(LateralLeft == 0.0f && LateralRight != 0.0f)
		AngleToGoTo += LateralRight;
	else if(LateralLeft != 0.0f && LateralRight == 0.0f)
		AngleToGoTo += LateralLeft;
}

static void
FinishFollowPed(CCam *cam, bool GoingBehind, CVector &TargetCoors)
{
	cam->Source.z += cam->m_fCamBufferedHeight;


	// Clip Source if necessary

	bool ClipSource = cam->m_fCloseInPedHeightOffset > 0.00001f && cam->m_fCamBufferedHeight > 0.001f;
	if(ShouldClipSource(cam, GoingBehind, ClipSource)){
		CColPoint colpoint;
		CEntity *entity;
		if(CWorld::ProcessLineOfSight(TargetCoors, cam->Source, colpoint, entity, true, false, false, true, false, true, true)){
			cam->Source = colpoint.point;
			if((TargetCoors - cam->Source).Magnitude2D() < 1.0f)
				RwCameraSetNearClipPlane(Scene.camera, 0.05f);
		}
	}

	TargetCoors.z += Min(1.0f, cam->m_fCamBufferedHeight/2.0f);
	cam->m_cvecTargetCoorsForFudgeInter = TargetCoors;

	cam->Front = TargetCoors - cam->Source;
	cam->m_fRealGroundDist = cam->Front.Magnitude2D();
	cam->m_fMinDistAwayFromCamWhenInterPolating = cam->m_fRealGroundDist;	
	cam->Front.Normalise();
	cam->GetVectorsReadyForRW();
	TheCamera.m_bCamDirectlyBehind = false;
	TheCamera.m_bCamDirectlyInFront = false;
}

static bool
SetBetaForDirectView(CCam *cam, float TargetOrientation)
{
	bool StandingInTrain;
	if(TheCamera.m_bCamDirectlyBehind){
		 cam->m_bCollisionChecksOn = true;
		 cam->Beta = TargetOrientation + PI;
	}

	StandingInTrain = IsPlayerInTrain();

	if(TheCamera.m_bCamDirectlyInFront){
		 cam->m_bCollisionChecksOn = true;
		 cam->Beta = TargetOrientation;
	}

	cam->Beta = WrapPedAngle(cam->Beta);

	// BUG? is this ever used?
	// The values seem to be roughly m_fPedZoomValueSmooth + 1.85
	ResetRealGroundDist(cam);
	return StandingInTrain;
}

static void
SetSourceForDirectView(CCam *cam, float RotDistance, const CVector &TargetCoors, float TargetOrientation)
{
	if(TheCamera.m_bCamDirectlyBehind){
		cam->Beta = TargetOrientation + PI;
		cam->Source.x = TargetCoors.x + RotDistance * Cos(cam->Beta);
		cam->Source.y = TargetCoors.y + RotDistance * Sin(cam->Beta);
	}
	if(TheCamera.m_bCamDirectlyInFront){
		cam->Beta = TargetOrientation;
		cam->Source.x = TargetCoors.x + RotDistance * Cos(cam->Beta);
		cam->Source.y = TargetCoors.y + RotDistance * Sin(cam->Beta);
	}
}

static void
SetOffsetsInTheOpen(float &AngleToGoToSpeed, float &CenterDist, float &LateralDist)
{
	LateralDist = 0.8f;
	CenterDist = 1.35f;
	if(TheCamera.PedZoomIndicator == CAM_ZOOM_1 || TheCamera.PedZoomIndicator == CAM_ZOOM_TOPDOWN){
		LateralDist = 1.25f;
		CenterDist = 1.6f;
	}
	AngleToGoToSpeed = 0.43254671f;
}

static void
FindIdealSource(CCam *cam, const float GroundDist, CVector &IdealSource, CVector &TargetCoors)
{
	IdealSource = cam->Source;
	TargetCoors.z += cam->m_fSyphonModeTargetZOffSet;

	TargetCoors = cam->DoAverageOnVector(TargetCoors);
	TargetCoors.z += cam->m_fRoadOffSet;

	IdealSource = FindSourceAtGroundDist(IdealSource, TargetCoors, GroundDist);

	FindPedBeta(cam, TargetCoors, GroundDist, IdealSource);
}

static void
StopRotatingWhenMoving(CCam *cam, bool Obscured, bool Shooting)
{
	int MoveState = ((CPed*)cam->CamTargetEntity)->m_nMoveState;
	if(IsPedMovingFreely(MoveState, Obscured, Shooting)){
		cam->Rotating = false;
		cam->BetaSpeed = 0.0f;
	}
}

static void
SetOffsetsWithPedClose(float &BetaOffsetAvoidBuildings, float &BetaOffsetGoingBehind, float &CenterDist, float &LateralDist)
{
	LateralDist = 0.55f;
	CenterDist = 1.25f;
	BetaOffsetAvoidBuildings = 0.9f;	// ~50 deg
	BetaOffsetGoingBehind = 0.9f;
}

static void
ClearBetaFlags(CCam *cam)
{
	cam->m_bFixingBeta = false;
	cam->bBelowMinDist = false;
	cam->bBehindPlayerDesired = false;
}

static float
TurnBetaBehindPlayer(CCam *cam, CVector &TargetCoors, float TargetOrientation)
{
	cam->m_bCollisionChecksOn = true;
	float OriginalBeta = cam->Beta;
	// Set Beta behind player
	cam->Beta = TargetOrientation + PI;
	TargetCoors.z -= 0.1f;
	return OriginalBeta;
}

static void
MeasureObscuredFromAngle(CCam *cam, float AngleToGoTo, const CVector &PlayerPos, float RotationDist)
{
	CVector RotatedSource = PlayerPos + CVector(Cos(cam->Beta - AngleToGoTo), Sin(cam->Beta - AngleToGoTo), 0.0f) * RotationDist;

	MeasureObscuredFraction(cam, PlayerPos, RotatedSource);
}

static void
KeepPickedSide(CCam *cam, float AngleToGoTo, float &FixedTargetOrientation, float TargetOrientation)
{
	if(AngleToGoTo == 0.0f)
		FixedTargetOrientation = TargetOrientation + PI;
	cam->Rotating = true;
}

static void
ResetRotation(CCam *cam, float &FixedTargetOrientation, bool &PreviouslyObscured)
{
	cam->Rotating = false;
	cam->m_bCollisionChecksOn = true;
	FixedTargetOrientation = 0.0f;
	PreviouslyObscured = false;
}

static void
RotateToFixedTarget(CCam *cam, float &FixedTargetOrientation, float MaxSpeed, float Acceleration)
{
	cam->m_bFixingBeta = true;

	FixedTargetOrientation = WrapPedAngle(FixedTargetOrientation);

	cam->Beta = WrapPedAngle(cam->Beta);


/*
	// This is inlined WellBufferMe
	DeltaBeta = FixedTargetOrientation - cam->Beta;
	while(DeltaBeta >= PI) DeltaBeta -= 2*PI;
	while(DeltaBeta < -PI) DeltaBeta += 2*PI;

	float ReqSpeed = DeltaBeta * MaxSpeed;
	// Add or subtract absolute depending on sign, genius!
	if(ReqSpeed - cam->BetaSpeed > 0.0f)
		cam->BetaSpeed += SpeedStep * Abs(ReqSpeed - cam->BetaSpeed) * CTimer::GetTimeStep();
	else
		cam->BetaSpeed -= SpeedStep * Abs(ReqSpeed - cam->BetaSpeed) * CTimer::GetTimeStep();
	// this would be simpler:
	// cam->BetaSpeed += SpeedStep * (ReqSpeed - cam->BetaSpeed) * CTimer::ms_fTimeStep;

	if(ReqSpeed < 0.0f && cam->BetaSpeed < ReqSpeed)
		cam->BetaSpeed = ReqSpeed;
	else if(ReqSpeed > 0.0f && cam->BetaSpeed > ReqSpeed)
		cam->BetaSpeed = ReqSpeed;

	cam->Beta += cam->BetaSpeed * Min(10.0f, CTimer::GetTimeStep());
*/
	WellBufferMe(FixedTargetOrientation, &cam->Beta, &cam->BetaSpeed, MaxSpeed, Acceleration, true);

	if(cam->ResetStatics){
		cam->Beta = FixedTargetOrientation;
		cam->BetaSpeed = 0.0f;
	}
}

static void
UpdatePedCamHeight(CCam *cam, const CVector &CameraTarget, bool &StartedCountingForGoDown, int &TimeIndicatedWantedToGoDown)
{
	float TargetZOffSet = cam->m_fRoadOffSet + cam->m_fDimensionOfHighestNearCar;
	TargetZOffSet = Max(TargetZOffSet, cam->m_fPedBetweenCameraHeightOffset);
	float TargetHeight = CameraTarget.z + TargetZOffSet - cam->Source.z;

	if(TargetHeight > cam->m_fCamBufferedHeight){
		// Have to go up
		RaisePedCam(cam, TargetHeight, TargetZOffSet);
		StartedCountingForGoDown = false;
	}else{
		// Have to go down
		LowerPedCam(cam, TargetHeight, StartedCountingForGoDown, TimeIndicatedWantedToGoDown);
	}
}

// Where the camera turns to get out of a collision, and why
struct CPedCamAvoiding
{
	float AngleToGoTo;
	bool Shooting;
	bool PickedASide;
};

static void
SetFixedTarget(CCam *cam, const CPedCamAvoiding &avoiding, float &FixedTargetOrientation)
{
	if(CPad::GetPad(0)->ForceCameraBehindPlayer() || avoiding.Shooting){
		if(!avoiding.PickedASide)
			FixedTargetOrientation = cam->Beta + avoiding.AngleToGoTo;	// can this even happen?
	}else
		FixedTargetOrientation = cam->Beta + avoiding.AngleToGoTo;
}

// From where the player is seen if the camera does not rotate
struct CPedCamDirect
{
	float RotDistance;
	float TargetOrientation;
	bool StandingInTrain;
};

static void
PlaceCamDirectly(CCam *cam, const CVector &TargetCoors, const CPedCamDirect &direct)
{
	SetSourceForDirectView(cam, direct.RotDistance, TargetCoors, direct.TargetOrientation);
	if(direct.StandingInTrain){
		PlaceCamInTrain(cam, TargetCoors, direct.TargetOrientation, direct.RotDistance);
	}
}

// How far to look for a clear view behind the player
struct CPedCamBehind
{
	float CenterDist;
	float LateralDist;
	float RealGroundDist;
	float BetaOffset;
	float AngleToGoToSpeed;
};

static void
FindClearAngleBehind(CCam *cam, const CVector &TargetCoors, const CPedCamBehind &behind, float &AngleToGoTo)
{
	AngleToGoTo = cam->GetPedBetaAngleForClearView(TargetCoors, behind.CenterDist * behind.RealGroundDist, 0.0f, { true, false, false, true, false });
	if(AngleToGoTo != 0.0f){
		TurnFurther(AngleToGoTo, behind.AngleToGoToSpeed);
	}else{
		float LateralLeft = cam->GetPedBetaAngleForClearView(TargetCoors, behind.LateralDist * behind.RealGroundDist, behind.BetaOffset, { true, false, false, true, false });
		float LateralRight = cam->GetPedBetaAngleForClearView(TargetCoors, behind.LateralDist * behind.RealGroundDist, -behind.BetaOffset, { true, false, false, true, false });
		TurnToClearSide(AngleToGoTo, LateralLeft, LateralRight);
	}
}

// How far the camera looks for buildings, and what it finds
struct CPedCamClearing
{
	float CenterDist;
	float LateralDist;
	float RealGroundDist;
	float BetaOffset;
	bool PreviouslyObscured;
	float *Center;
	bool *BuildingCheckObscured;
};

static void
TurnFromBuildings(CCam *cam, const CVector &TargetCoors, const CPedCamClearing &clearing, float &AngleToGoTo)
{
	float LateralLeft = 0.0f;
	float LateralRight = 0.0f;

	*clearing.Center = cam->GetPedBetaAngleForClearView(TargetCoors, clearing.CenterDist * clearing.RealGroundDist, 0.0f, { true, false, false, true, false });
	if(MustCheckForBuildings(cam, clearing.PreviouslyObscured, *clearing.Center)){
		if(*clearing.Center != 0.0f){
			AngleToGoTo = *clearing.Center;
		}else{
			LateralLeft = cam->GetPedBetaAngleForClearView(TargetCoors, clearing.LateralDist * clearing.RealGroundDist, clearing.BetaOffset, { true, false, false, true, false });
			LateralRight = cam->GetPedBetaAngleForClearView(TargetCoors, clearing.LateralDist * clearing.RealGroundDist, -clearing.BetaOffset, { true, false, false, true, false });
			AngleToGoTo = TurnFromBuildingAtSide(cam, AngleToGoTo, LateralLeft, LateralRight);
		}
		if(IsAnyDirectionBlocked(LateralLeft, LateralRight, *clearing.Center))
			*clearing.BuildingCheckObscured = true;
	}
}

// Where the camera wants to turn because something is in its way
struct CPedCamObstacle
{
	float AngleToGoTo;
	bool Shooting;
	bool PickedASide;
	float Center;
	float CenterDist;
	float LateralDist;
	float RealGroundDist;
};

static void
TurnFromObstacle(CCam *cam, const CPedCamObstacle &obstacle, bool &Obscured, float &FixedTargetOrientation)
{
	if(obstacle.AngleToGoTo != 0.0f){
		Obscured = true;
		cam->Rotating = true;
		SetFixedTarget(cam, { obstacle.AngleToGoTo, obstacle.Shooting, obstacle.PickedASide }, FixedTargetOrientation);

		// This calculation is only really used to figure out how fast to rotate out of collision

		cam->m_fAmountFractionObscured = 1.0f;
		CVector PlayerPos = FindPlayerPed()->GetPosition();
		float RotationDist = (obstacle.AngleToGoTo == obstacle.Center ? obstacle.CenterDist : obstacle.LateralDist) * obstacle.RealGroundDist;
		// What's going on here? - AngleToGoTo?
		MeasureObscuredFromAngle(cam, obstacle.AngleToGoTo, PlayerPos, RotationDist);
	}
}

// How far the camera turns from the direction that the player looks in
struct CPedCamSide
{
	float AngleToGoTo;
	float TargetOrientation;
};

static void
KeepOrPickSide(CCam *cam, const CPedCamSide &side, float &FixedTargetOrientation, bool &PickedASide)
{
	if(PickedASide){
		KeepPickedSide(cam, side.AngleToGoTo, FixedTargetOrientation, side.TargetOrientation);
	}else{
		FixedTargetOrientation = side.TargetOrientation + PI + side.AngleToGoTo;
		cam->Rotating = true;
		PickedASide = true;
	}
}

// The circle around the ped and how fast the camera moves on it
struct CPedCamTurning
{
	float RotDistance;
	float MaxSpeed;
	float Acceleration;
	bool *PickedASide;
};

static void
TurnAroundPed(CCam *cam, const CVector &TargetCoors, const CPedCamTurning &turning, float &FixedTargetOrientation)
{
	if(cam->Rotating){
		RotateToFixedTarget(cam, FixedTargetOrientation, turning.MaxSpeed, turning.Acceleration);

		cam->Source.x = TargetCoors.x + turning.RotDistance * Cos(cam->Beta);
		cam->Source.y = TargetCoors.y + turning.RotDistance * Sin(cam->Beta);

		// Check if we can stop rotating
		StopRotationAtTarget(cam, FixedTargetOrientation, *turning.PickedASide);
	}
}

static void
PlacePedCam(CCam *cam, const CVector &TargetCoors, const CVector &IdealSource, const CPedCamDirect &direct)
{
	if(IsBetaSetDirectly(direct.StandingInTrain, cam->Rotating)){
		PlaceCamDirectly(cam, TargetCoors, { direct.RotDistance, direct.TargetOrientation, direct.StandingInTrain });
		// cam->Beta and cam->Source already set in the rotation code
	}else{
		cam->Source = IdealSource;
		cam->BetaSpeed = 0.0f;
	}
}

static void
LowerTargetWithPedClose(CCam *cam, CVector &TargetCoors)
{
	if(cam->m_fCloseInPedHeightOffset > 0.00001f)
		TargetCoors.z -= cam->m_fRoadOffSet;
}

static void
RaiseTargetWithPedClose(CCam *cam, CVector &TargetCoors)
{
	if(cam->m_fCloseInPedHeightOffset > 0.00001f)
		TargetCoors.z += cam->m_fRoadOffSet;
}

// Where the player looks and how far the camera looks for a free way there
struct CPedCamLookingBehind
{
	float TargetOrientation;
	float CenterDist;
	float LateralDist;
	float RealGroundDist;
	float BetaOffset;
	float AngleToGoToSpeed;
};

static void
FindAngleBehindPlayer(CCam *cam, CVector &TargetCoors, const CPedCamLookingBehind &looking, float &AngleToGoTo)
{
	float OriginalBeta = TurnBetaBehindPlayer(cam, TargetCoors, looking.TargetOrientation);

	FindClearAngleBehind(cam, TargetCoors, { looking.CenterDist, looking.LateralDist, looking.RealGroundDist, looking.BetaOffset, looking.AngleToGoToSpeed }, AngleToGoTo);

	TargetCoors.z += 0.1f;
	cam->Beta = OriginalBeta;
}

void
CCam::Process_FollowPed(const CVector &CameraTarget, float TargetOrientation, float, float)
{
	if(!CamTargetEntity->IsPed())
		return;

	const float GroundDist = 1.85f;

	CVector TargetCoors, IdealSource;
	float Center = 0.0f;
	static bool PreviouslyObscured;
	static bool PickedASide;
	static float FixedTargetOrientation = 0.0f;
	float AngleToGoTo = 0.0f;
	float BetaOffsetAvoidBuildings = 0.45f;		// ~25 deg
	float BetaOffsetGoingBehind = 0.45f;
	bool GoingBehind = false;
	bool Obscured = false;
	bool BuildingCheckObscured = false;
	bool StandingInTrain = false;
	static int TimeIndicatedWantedToGoDown = 0;
	static bool StartedCountingForGoDown = false;

	ClearBetaFlags(this);

	// CenterDist should be > LateralDist because we don't have an angle for safety in this case
	float CenterDist, LateralDist;
	float AngleToGoToSpeed;
	if(m_fCloseInPedHeightOffset > 0.00001f){
		SetOffsetsWithPedClose(BetaOffsetAvoidBuildings, BetaOffsetGoingBehind, CenterDist, LateralDist);
		AngleToGoToSpeed = 0.88254666f;
	}else{
		SetOffsetsInTheOpen(AngleToGoToSpeed, CenterDist, LateralDist);
	}

	FOV = DefaultFOV;

	if(ResetStatics){
		ResetRotation(this, FixedTargetOrientation, PreviouslyObscured);
		PickedASide = false;
		StartedCountingForGoDown = false;
		AngleToGoTo = 0.0f;
		// unused LastAngleWithNoPickedASide
	}


	TargetCoors = CameraTarget;
	FindIdealSource(this, GroundDist, IdealSource, TargetCoors);

	StandingInTrain = SetBetaForDirectView(this, TargetOrientation);
	// And what is this? It's only used for collision and rotation it seems
	float RealGroundDist = FindRealGroundDist(this);


	bool Shooting = IsPedShooting((CPed*)CamTargetEntity);


	LowerTargetWithPedClose(this, TargetCoors);

	// Figure out if and where we want to rotate

	if(CPad::GetPad(0)->ForceCameraBehindPlayer() || Shooting){

		// Center cam behind player

		GoingBehind = true;
		FindAngleBehindPlayer(this, TargetCoors, { TargetOrientation, CenterDist, LateralDist, RealGroundDist, BetaOffsetGoingBehind, AngleToGoToSpeed }, AngleToGoTo);

		KeepOrPickSide(this, { AngleToGoTo, TargetOrientation }, FixedTargetOrientation, PickedASide);
	}else{

		// Rotate cam to avoid clipping into buildings

		TargetCoors.z -= 0.1f;

		TurnFromBuildings(this, TargetCoors, { CenterDist, LateralDist, RealGroundDist, BetaOffsetAvoidBuildings, PreviouslyObscured, &Center, &BuildingCheckObscured }, AngleToGoTo);

		TargetCoors.z += 0.1f;
	}

	RaiseTargetWithPedClose(this, TargetCoors);


	// Have to fix to avoid collision

	TurnFromObstacle(this, { AngleToGoTo, Shooting, PickedASide, Center, CenterDist, LateralDist, RealGroundDist }, Obscured, FixedTargetOrientation);
	LimitObscuredFraction(this);



	// Figure out speed values for Beta rotation

	float Acceleration, MaxSpeed;
	FindRotationSpeed(this, { AngleToGoTo, Shooting }, Acceleration, MaxSpeed);


	StopRotatingWhenMoving(this, Obscured, Shooting);

	// Now do the Beta rotation

	float RotDistance = (IdealSource - TargetCoors).Magnitude2D();
	m_fDistanceBeforeChanges = RotDistance;

	TurnAroundPed(this, TargetCoors, { RotDistance, MaxSpeed, Acceleration, &PickedASide }, FixedTargetOrientation);


	PlacePedCam(this, TargetCoors, IdealSource, { RotDistance, TargetOrientation, StandingInTrain });

	// Subtract m_fRoadOffSet from both?
	TargetCoors.z -= m_fRoadOffSet;
	Source.z = IdealSource.z - m_fRoadOffSet;

	ApplyPedZoom(this, TargetCoors);


	// Process height offset to avoid peds and cars

	UpdatePedCamHeight(this, CameraTarget, StartedCountingForGoDown, TimeIndicatedWantedToGoDown);

	FinishFollowPed(this, GoingBehind, TargetCoors);
	PreviouslyObscured = BuildingCheckObscured;

	ResetStatics = false;
}
