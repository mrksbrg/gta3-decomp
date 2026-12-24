#include "common.h"

#include "main.h"
#include "Draw.h"
#include "World.h"
#include "Vehicle.h"
#include "Automobile.h"
#include "Boat.h"
#include "Ped.h"
#include "PlayerPed.h"
#include "CopPed.h"
#include "RpAnimBlend.h"
#include "ControllerConfig.h"
#include "Pad.h"
#include "Frontend.h"
#include "General.h"
#include "Renderer.h"
#include "Shadows.h"
#include "Hud.h"
#include "ZoneCull.h"
#include "SurfaceTable.h"
#include "WaterLevel.h"
#include "MBlur.h"
#include "SceneEdit.h"
#include "Debug.h"
#include "Camera.h"
#include "DMAudio.h"

static void
FindAimTestPoint(CCam *cam, CVector &TestPoint)
{
	TestPoint.x = 3.0f * Cos(cam->Alpha - DEGTORAD(20.0f)) * Cos(cam->Beta + DEGTORAD(35.0f)) + cam->Source.x;
	TestPoint.y = 3.0f * Cos(cam->Alpha - DEGTORAD(20.0f)) * Sin(cam->Beta + DEGTORAD(35.0f)) + cam->Source.y;
	TestPoint.z = 3.0f * Sin(cam->Alpha - DEGTORAD(20.0f)) + cam->Source.z;
}

static void
TurnAimWithStick(CCam *cam, float LookLeftRight, float LookUpDown)
{
	float xdir = LookLeftRight < 0.0f ? -1.0f : 1.0f;
	float ydir = LookUpDown < 0.0f ? -1.0f : 1.0f;
	cam->Beta += SQR(LookLeftRight/100.0f)*xdir*0.8f/14.0f * cam->FOV/80.0f * CTimer::GetTimeStep();
	cam->Alpha += SQR(LookUpDown/150.0f)*ydir*1.0f/14.0f * cam->FOV/80.0f * CTimer::GetTimeStep();
}

static void
FindAimTarget(CCam *cam, CVector &TargetCoors)
{
	TargetCoors.x = 3.0f * Cos(cam->Alpha) * Cos(cam->Beta) + cam->Source.x;
	TargetCoors.y = 3.0f * Cos(cam->Alpha) * Sin(cam->Beta) + cam->Source.y;
	TargetCoors.z = 3.0f * Sin(cam->Alpha) + cam->Source.z;
}

static void
TurnPedWithAim(const CVector &Front)
{
	float Rotation = CGeneral::GetATanOfXY(Front.x, Front.y) - HALFPI;
	((CPed*)TheCamera.pTargetEntity)->m_fRotationCur = Rotation;
	((CPed*)TheCamera.pTargetEntity)->m_fRotationDest = Rotation;
}

static void
PlaceCamAtHead(CCam *cam)
{
	RwV3d HeadPos;
	((CPed*)cam->CamTargetEntity)->m_pedIK.GetComponentPosition(HeadPos, PED_HEAD);
	cam->Source = HeadPos;
	cam->Source.z += 0.1f;
	cam->Source.x -= 0.19f*Cos(cam->m_fInitialPlayerOrientation);
	cam->Source.y -= 0.19f*Sin(cam->m_fInitialPlayerOrientation);
}

static void
LimitRocketAim(CCam *cam)
{
	while(cam->Beta >= PI) cam->Beta -= 2*PI;
	while(cam->Beta < -PI) cam->Beta += 2*PI;
	if(cam->Alpha > DEGTORAD(60.0f)) cam->Alpha = DEGTORAD(60.0f);
	if(cam->Alpha < -DEGTORAD(89.5f)) cam->Alpha = -DEGTORAD(89.5f);
}

static void
StepBackFromAim(CCam *cam, bool FailedTestTwelveFramesAgo)
{
	if(FailedTestTwelveFramesAgo)
		RwCameraSetNearClipPlane(Scene.camera, 0.4f);
	cam->Source -= cam->Front*0.4f;

	cam->GetVectorsReadyForRW();
	TurnPedWithAim(cam->Front);
}

static void
ResetWeaponCam(CCam *cam, bool &FailedTestTwelveFramesAgo)
{
	if(cam->ResetStatics){
		cam->Beta = ((CPed*)cam->CamTargetEntity)->m_fRotationCur + HALFPI;
		cam->Alpha = 0.0f;
		cam->m_fInitialPlayerOrientation = ((CPed*)cam->CamTargetEntity)->m_fRotationCur + HALFPI;
		FailedTestTwelveFramesAgo = false;
		// static DPadVertical unused
		// static DPadHorizontal unused
		cam->m_bCollisionChecksOn = true;
		cam->ResetStatics = false;
	}
}

static void
TestBesideAim(CCam *cam, bool &FailedTestTwelveFramesAgo)
{
	CVector TestPoint;
	FindAimTestPoint(cam, TestPoint);
	if(!CWorld::GetIsLineOfSightClear(TestPoint, cam->Source, true, true, false, true, false, true, true)){
		RwCameraSetNearClipPlane(Scene.camera, 0.4f);
		FailedTestTwelveFramesAgo = true;
	}else{
		TestPoint.x = 3.0f * Cos(cam->Alpha - DEGTORAD(20.0f)) * Cos(cam->Beta - DEGTORAD(35.0f)) + cam->Source.x;
		TestPoint.y = 3.0f * Cos(cam->Alpha - DEGTORAD(20.0f)) * Sin(cam->Beta - DEGTORAD(35.0f)) + cam->Source.y;
		TestPoint.z = 3.0f * Sin(cam->Alpha - DEGTORAD(20.0f)) + cam->Source.z;
		if(!CWorld::GetIsLineOfSightClear(TestPoint, cam->Source, true, true, false, true, false, true, true)){
			RwCameraSetNearClipPlane(Scene.camera, 0.4f);
			FailedTestTwelveFramesAgo = true;
		}else
			FailedTestTwelveFramesAgo = false;
	}
}

static void
TestAimForWalls(CCam *cam, const CVector &TargetCoors, bool &FailedTestTwelveFramesAgo)
{
	if(cam->m_bCollisionChecksOn){
		if(!CWorld::GetIsLineOfSightClear(TargetCoors, cam->Source, true, true, false, true, false, true, true)){
			RwCameraSetNearClipPlane(Scene.camera, 0.4f);
			FailedTestTwelveFramesAgo = true;
		}else{
			CVector TestPoint;
			FindAimTestPoint(cam, TestPoint);
			if(!CWorld::GetIsLineOfSightClear(TestPoint, cam->Source, true, true, false, true, false, true, true)){
				RwCameraSetNearClipPlane(Scene.camera, 0.4f);
				FailedTestTwelveFramesAgo = true;
			}else{
				TestPoint.x = 3.0f * Cos(cam->Alpha - DEGTORAD(20.0f)) * Cos(cam->Beta - DEGTORAD(35.0f)) + cam->Source.x;
				TestPoint.y = 3.0f * Cos(cam->Alpha - DEGTORAD(20.0f)) * Sin(cam->Beta - DEGTORAD(35.0f)) + cam->Source.y;
				TestPoint.z = 3.0f * Sin(cam->Alpha - DEGTORAD(20.0f)) + cam->Source.z;
				if(!CWorld::GetIsLineOfSightClear(TestPoint, cam->Source, true, true, false, true, false, true, true)){
					RwCameraSetNearClipPlane(Scene.camera, 0.4f);
					FailedTestTwelveFramesAgo = true;
				}else
					FailedTestTwelveFramesAgo = false;
			}
		}
	}
}

// Identical to M16
void
CCam::Process_Rocket(const CVector &CameraTarget, float, float, float)
{
	if(!CamTargetEntity->IsPed())
		return;

	static bool FailedTestTwelveFramesAgo = false;
	CVector TargetCoors;

	FOV = DefaultFOV;
	TargetCoors = CameraTarget;

	ResetWeaponCam(this, FailedTestTwelveFramesAgo);

	PlaceCamAtHead(this);

	// Look around
	float LookLeftRight, LookUpDown;
#ifdef GTA_PC_CONTROLS
	bool UseMouse = false;
	float MouseX = CPad::GetPad(0)->GetMouseX();
	float MouseY = CPad::GetPad(0)->GetMouseY();
	if(MouseX != 0.0f || MouseY != 0.0f){
		UseMouse = true;
		LookLeftRight = -3.0f*MouseX;
		LookUpDown = 4.0f*MouseY;
	}else
#endif
	{
		LookLeftRight = -CPad::GetPad(0)->SniperModeLookLeftRight();
		LookUpDown = CPad::GetPad(0)->SniperModeLookUpDown();
	}
#ifdef GTA_PC_CONTROLS
	if(UseMouse){
		Beta += TheCamera.m_fMouseAccelHorzntl * LookLeftRight * FOV/80.0f;
		Alpha += TheCamera.m_fMouseAccelVertical * LookUpDown * FOV/80.0f;
	}else
#endif
	{
		TurnAimWithStick(this, LookLeftRight, LookUpDown);
	}
	LimitRocketAim(this);

	FindAimTarget(this, TargetCoors);
	Front = TargetCoors - Source;
	Front.Normalise();
	Source += Front*0.4f;

	if(m_bCollisionChecksOn){
		if(!CWorld::GetIsLineOfSightClear(TargetCoors, Source, true, true, false, true, false, true, true)){
			RwCameraSetNearClipPlane(Scene.camera, 0.4f);
			FailedTestTwelveFramesAgo = true;
		}else{
			TestBesideAim(this, FailedTestTwelveFramesAgo);
		}
	}

	StepBackFromAim(this, FailedTestTwelveFramesAgo);
}

static void
LimitAim(CCam *cam)
{
	while(cam->Beta >= PI) cam->Beta -= 2*PI;
	while(cam->Beta < -PI) cam->Beta += 2*PI;
	if(cam->Alpha > DEGTORAD(60.0f)) cam->Alpha = DEGTORAD(60.0f);
	else if(cam->Alpha < -DEGTORAD(89.5f)) cam->Alpha = -DEGTORAD(89.5f);
}

// Identical to Rocket
void
CCam::Process_M16_1stPerson(const CVector &CameraTarget, float, float, float)
{
	if(!CamTargetEntity->IsPed())
		return;

	static bool FailedTestTwelveFramesAgo = false;
	RwV3d HeadPos;
	CVector TargetCoors;

	FOV = DefaultFOV;
	TargetCoors = CameraTarget;

	if(ResetStatics){
		Beta = ((CPed*)CamTargetEntity)->m_fRotationCur + HALFPI;
		Alpha = 0.0f;
		m_fInitialPlayerOrientation = ((CPed*)CamTargetEntity)->m_fRotationCur + HALFPI;
		FailedTestTwelveFramesAgo = false;
		// static DPadVertical unused
		// static DPadHorizontal unused
		m_bCollisionChecksOn = true;
		ResetStatics = false;
	}

#if GTA_VERSION < GTA3_PC_11
	((CPed*)CamTargetEntity)->m_pedIK.GetComponentPosition(HeadPos, PED_HEAD);
	Source = HeadPos;
	Source.z += 0.1f;
	Source.x -= 0.19f*Cos(m_fInitialPlayerOrientation);
	Source.y -= 0.19f*Sin(m_fInitialPlayerOrientation);
#endif

	// Look around
	float LookLeftRight, LookUpDown;
#ifdef GTA_PC_CONTROLS
	bool UseMouse = false;
	float MouseX = CPad::GetPad(0)->GetMouseX();
	float MouseY = CPad::GetPad(0)->GetMouseY();
	if(MouseX != 0.0f || MouseY != 0.0f){
		UseMouse = true;
		LookLeftRight = -3.0f*MouseX;
		LookUpDown = 4.0f*MouseY;
	}else
#endif
	{
		LookLeftRight = -CPad::GetPad(0)->SniperModeLookLeftRight();
		LookUpDown = CPad::GetPad(0)->SniperModeLookUpDown();
	}
#ifdef GTA_PC_CONTROLS
	if(UseMouse){
		Beta += TheCamera.m_fMouseAccelHorzntl * LookLeftRight * FOV/80.0f;
		Alpha += TheCamera.m_fMouseAccelVertical * LookUpDown * FOV/80.0f;
	}else
#endif
	{
		float xdir = LookLeftRight < 0.0f ? -1.0f : 1.0f;
		float ydir = LookUpDown < 0.0f ? -1.0f : 1.0f;
		Beta += SQR(LookLeftRight/100.0f)*xdir*0.8f/14.0f * FOV/80.0f * CTimer::GetTimeStep();
		Alpha += SQR(LookUpDown/150.0f)*ydir*1.0f/14.0f * FOV/80.0f * CTimer::GetTimeStep();
	}
	LimitAim(this);

#if GTA_VERSION >= GTA3_PC_11
	HeadPos.x = 0.0f;
	HeadPos.y = 0.0f;
	HeadPos.z = 0.0f;
	((CPed*)CamTargetEntity)->m_pedIK.GetComponentPosition(HeadPos, PED_HEAD);
	Source = HeadPos;
	Source.z += 0.1f;
	Source.x -= 0.19f * Cos(m_fInitialPlayerOrientation);
	Source.y -= 0.19f * Sin(m_fInitialPlayerOrientation);
#endif

	FindAimTarget(this, TargetCoors);
	Front = TargetCoors - Source;
	Front.Normalise();
	Source += Front*0.4f;

	TestAimForWalls(this, TargetCoors, FailedTestTwelveFramesAgo);

	StepBackFromAim(this, FailedTestTwelveFramesAgo);
}

static void
LookAroundFirstPerson(CCam *cam)
{
	float LookLeftRight, LookUpDown;
	LookLeftRight = -CPad::GetPad(0)->LookAroundLeftRight();
	LookUpDown = CPad::GetPad(0)->LookAroundUpDown();
	float xdir = LookLeftRight < 0.0f ? -1.0f : 1.0f;
	float ydir = LookUpDown < 0.0f ? -1.0f : 1.0f;
	cam->Beta += SQR(LookLeftRight/100.0f)*xdir*0.8f/14.0f * cam->FOV/80.0f * CTimer::GetTimeStep();
	cam->Alpha += SQR(LookUpDown/150.0f)*ydir*1.0f/14.0f * cam->FOV/80.0f * CTimer::GetTimeStep();
	while(cam->Beta >= PI) cam->Beta -= 2*PI;
	while(cam->Beta < -PI) cam->Beta += 2*PI;
	if(cam->Alpha > DEGTORAD(60.0f)) cam->Alpha = DEGTORAD(60.0f);
	else if(cam->Alpha < -DEGTORAD(89.5f)) cam->Alpha = -DEGTORAD(89.5f);
}

static void
PlaceCamAtDriver(CCam *cam)
{
	assert(cam->CamTargetEntity->IsVehicle());
	CVehicleModelInfo *mi = (CVehicleModelInfo*)CModelInfo::GetModelInfo(cam->CamTargetEntity->GetModelIndex());
	CVector CamPos = mi->GetFrontSeatPosn();
	CamPos.x = 0.0f;
	CamPos.y += 0.08f;
	CamPos.z += 0.62f;
	cam->FOV = 60.0f;
	cam->Source = Multiply3x3(cam->CamTargetEntity->GetMatrix(), CamPos);
	cam->Source += cam->CamTargetEntity->GetPosition();
	if(((CVehicle*)cam->CamTargetEntity)->IsBoat())
		cam->Source.z += 0.5f;
}

static void
LookAheadFromDriver(CCam *cam)
{
	cam->Front = cam->CamTargetEntity->GetForward();
	cam->Front.Normalise();
	cam->Up = cam->CamTargetEntity->GetUp();
	cam->Up.Normalise();
	CVector Right = CrossProduct(cam->Front, cam->Up);
	Right.Normalise();
	cam->Up = CrossProduct(Right, cam->Front);
	cam->Up.Normalise();
}

static void
LookAlongAngles(CCam *cam, CVector &TargetCoors)
{
	TargetCoors.x = 3.0f * Cos(cam->Alpha) * Cos(cam->Beta) + cam->Source.x;
	TargetCoors.y = 3.0f * Cos(cam->Alpha) * Sin(cam->Beta) + cam->Source.y;
	TargetCoors.z = 3.0f * Sin(cam->Alpha) + cam->Source.z;
	cam->Front = TargetCoors - cam->Source;
	cam->Front.Normalise();
	cam->Source += cam->Front*0.4f;
}

static void
LookFromPedHead(CCam *cam, const CVector &CameraTarget, CVector &TargetCoors)
{
	static bool FailedTestTwelveFramesAgo = false;
	RwV3d HeadPos;

	TargetCoors = CameraTarget;

	if(cam->ResetStatics){
		cam->Beta = ((CPed*)cam->CamTargetEntity)->m_fRotationCur + HALFPI;
		cam->Alpha = 0.0f;
		cam->m_fInitialPlayerOrientation = ((CPed*)cam->CamTargetEntity)->m_fRotationCur + HALFPI;
		FailedTestTwelveFramesAgo = false;
		// static DPadVertical unused
		// static DPadHorizontal unused
		cam->m_bCollisionChecksOn = true;
		cam->ResetStatics = false;
	}

	((CPed*)cam->CamTargetEntity)->m_pedIK.GetComponentPosition(HeadPos, PED_HEAD);
	cam->Source = HeadPos;
	cam->Source.z += 0.1f;
	cam->Source.x -= 0.19f*Cos(cam->m_fInitialPlayerOrientation);
	cam->Source.y -= 0.19f*Sin(cam->m_fInitialPlayerOrientation);

	LookAroundFirstPerson(cam);

	LookAlongAngles(cam, TargetCoors);

	if(cam->m_bCollisionChecksOn){
		if(!CWorld::GetIsLineOfSightClear(TargetCoors, cam->Source, true, true, false, true, false, true, true)){
			RwCameraSetNearClipPlane(Scene.camera, 0.4f);
			FailedTestTwelveFramesAgo = true;
		}else{
			CVector TestPoint;
			TestPoint.x = 3.0f * Cos(cam->Alpha - DEGTORAD(20.0f)) * Cos(cam->Beta + DEGTORAD(35.0f)) + cam->Source.x;
			TestPoint.y = 3.0f * Cos(cam->Alpha - DEGTORAD(20.0f)) * Sin(cam->Beta + DEGTORAD(35.0f)) + cam->Source.y;
			TestPoint.z = 3.0f * Sin(cam->Alpha - DEGTORAD(20.0f)) + cam->Source.z;
			if(!CWorld::GetIsLineOfSightClear(TestPoint, cam->Source, true, true, false, true, false, true, true)){
				RwCameraSetNearClipPlane(Scene.camera, 0.4f);
				FailedTestTwelveFramesAgo = true;
			}else{
				TestPoint.x = 3.0f * Cos(cam->Alpha - DEGTORAD(20.0f)) * Cos(cam->Beta - DEGTORAD(35.0f)) + cam->Source.x;
				TestPoint.y = 3.0f * Cos(cam->Alpha - DEGTORAD(20.0f)) * Sin(cam->Beta - DEGTORAD(35.0f)) + cam->Source.y;
				TestPoint.z = 3.0f * Sin(cam->Alpha - DEGTORAD(20.0f)) + cam->Source.z;
				if(!CWorld::GetIsLineOfSightClear(TestPoint, cam->Source, true, true, false, true, false, true, true)){
					RwCameraSetNearClipPlane(Scene.camera, 0.4f);
					FailedTestTwelveFramesAgo = true;
				}else
					FailedTestTwelveFramesAgo = false;
			}
		}
	}

	if(FailedTestTwelveFramesAgo)
		RwCameraSetNearClipPlane(Scene.camera, 0.4f);
}

void
CCam::Process_1stPerson(const CVector &CameraTarget, float TargetOrientation, float, float)
{
	static float DontLookThroughWorldFixer = 0.0f;
	CVector TargetCoors;

	FOV = DefaultFOV;
	TargetCoors = CameraTarget;
	if(CamTargetEntity->m_rwObject == nil)
		return;

	if(ResetStatics){
		Beta = TargetOrientation;
		Alpha = 0.0f;
		m_fInitialPlayerOrientation = TargetOrientation;
		if(CamTargetEntity->IsPed()){
			Beta = ((CPed*)CamTargetEntity)->m_fRotationCur + HALFPI;
			Alpha = 0.0f;
			m_fInitialPlayerOrientation = ((CPed*)CamTargetEntity)->m_fRotationCur + HALFPI;
		}
		DontLookThroughWorldFixer = 0.0f;
	}

	if(CamTargetEntity->IsPed()){
		LookFromPedHead(this, CameraTarget, TargetCoors);
		Source -= Front*0.4f;

		GetVectorsReadyForRW();
		float Rotation = CGeneral::GetATanOfXY(Front.x, Front.y) - HALFPI;
		((CPed*)TheCamera.pTargetEntity)->m_fRotationCur = Rotation;
		((CPed*)TheCamera.pTargetEntity)->m_fRotationDest = Rotation;
	}else{
		PlaceCamAtDriver(this);

		if(((CVehicle*)CamTargetEntity)->IsUpsideDown()){
			if(DontLookThroughWorldFixer < 0.5f)
				DontLookThroughWorldFixer += 0.03f;
			else
				DontLookThroughWorldFixer = 0.5f;
		}else{
			if(DontLookThroughWorldFixer < 0.0f)
#ifdef FIX_BUGS
				DontLookThroughWorldFixer += 0.03f;
#else
				DontLookThroughWorldFixer -= 0.03f;
#endif
			else
				DontLookThroughWorldFixer = 0.0f;
		}
		Source.z += DontLookThroughWorldFixer;
		LookAheadFromDriver(this);
	}

	ResetStatics = false;
}

static CVector vecHeadCamOffset(0.06f, 0.05f, 0.0f);

static void
ZoomSniperRunabout(float &FOV)
{
	// no mouse wheel FOV buffering here like in normal sniper mode
	if(CPad::GetPad(0)->SniperZoomIn() || CPad::GetPad(0)->SniperZoomOut()){
		if(CPad::GetPad(0)->SniperZoomOut())
			FOV *= (255.0f*CTimer::GetTimeStep() + 10000.0f) / 10000.0f;
		else
			FOV /= (255.0f*CTimer::GetTimeStep() + 10000.0f) / 10000.0f;
	}

	TheCamera.SetMotionBlur(180, 255, 180, 120, MOTION_BLUR_SNIPER);

	if(FOV > DefaultFOV)
		FOV = DefaultFOV;
	if(FOV < 15.0f)
		FOV = 15.0f;
}

static void
LookWithFirstPersonPed(CCam *cam)
{
	CVector TargetCoors;
	if(cam->Alpha > DEGTORAD(60.0f)) cam->Alpha = DEGTORAD(60.0f);
	else if(cam->Alpha < -DEGTORAD(89.5f)) cam->Alpha = -DEGTORAD(89.5f);

	FindAimTarget(cam, TargetCoors);
	cam->Front = TargetCoors - cam->Source;
	cam->Front.Normalise();
	cam->Source += cam->Front*0.4f;

	TheCamera.m_AlphaForPlayerAnim1rstPerson = cam->Alpha;

	cam->GetVectorsReadyForRW();

	float Heading = cam->Front.Heading();
	((CPed*)TheCamera.pTargetEntity)->m_fRotationCur = Heading;
	((CPed*)TheCamera.pTargetEntity)->m_fRotationDest = Heading;
	TheCamera.pTargetEntity->SetHeading(Heading);
	TheCamera.pTargetEntity->GetMatrix().UpdateRW();
}

static void
ResetFirstPersonView(CCam *cam, const CVector &HeadPos, float TargetOrientation)
{
	cam->Beta = TargetOrientation;
	cam->Alpha = 0.0f;
	cam->m_fInitialPlayerOrientation = TargetOrientation;
	if(cam->CamTargetEntity->IsPed()){	// useless check
		cam->Beta = ((CPed*)cam->CamTargetEntity)->m_fRotationCur + HALFPI;
		cam->Alpha = 0.0f;
		cam->m_fInitialPlayerOrientation = ((CPed*)cam->CamTargetEntity)->m_fRotationCur + HALFPI;
		// FailedTestTwelveFramesAgo = false;
		cam->m_bCollisionChecksOn = true;
	}
	// DontLookThroughWorldFixer = false;
	cam->m_vecBufferedPlayerBodyOffset = HeadPos;
}

static void
TurnFirstPersonView(CCam *cam, float LookLeftRight, float LookUpDown)
{
	float xdir = LookLeftRight < 0.0f ? -1.0f : 1.0f;
	float ydir = LookUpDown < 0.0f ? -1.0f : 1.0f;
	cam->Beta += SQR(LookLeftRight/100.0f)*xdir*0.8f/14.0f * cam->FOV/80.0f * CTimer::GetTimeStep();
	cam->Alpha += SQR(LookUpDown/150.0f)*ydir*1.0f/14.0f * cam->FOV/80.0f * CTimer::GetTimeStep();
}

static void
WrapBeta(CCam *cam)
{
	while(cam->Beta >= PI) cam->Beta -= 2*PI;
	while(cam->Beta < -PI) cam->Beta += 2*PI;
}

static void
SwayHead(CCam *cam, CVector &HeadPos, const CVector &InitialHeadPos)
{
	cam->m_vecBufferedPlayerBodyOffset.y = HeadPos.y;

	if(TheCamera.m_bHeadBob){
		cam->m_vecBufferedPlayerBodyOffset.x =
			TheCamera.m_fGaitSwayBuffer * cam->m_vecBufferedPlayerBodyOffset.x +
			(1.0f-TheCamera.m_fGaitSwayBuffer) * HeadPos.x;
		cam->m_vecBufferedPlayerBodyOffset.z =
			TheCamera.m_fGaitSwayBuffer * cam->m_vecBufferedPlayerBodyOffset.z +
			(1.0f-TheCamera.m_fGaitSwayBuffer) * HeadPos.z;
		HeadPos = (cam->CamTargetEntity->GetMatrix() * cam->m_vecBufferedPlayerBodyOffset);
	}else{
		float HeadDelta = (HeadPos - InitialHeadPos).Magnitude2D();
		CVector Fwd = cam->CamTargetEntity->GetForward();
		Fwd.z = 0.0f;
		Fwd.Normalise();
		HeadPos = HeadDelta*1.23f*Fwd + cam->CamTargetEntity->GetPosition();
		HeadPos.z += 0.59f;
	}
}

static void
ResetViewIfRequested(CCam *cam, const CVector &HeadPos, CVector &InitialHeadPos, float TargetOrientation)
{
	if(cam->ResetStatics){
		ResetFirstPersonView(cam, HeadPos, TargetOrientation);
		InitialHeadPos = HeadPos;
	}
}

void
CCam::Process_1rstPersonPedOnPC(const CVector&, float TargetOrientation, float, float)
{
	// static int DontLookThroughWorldFixer = 0;	// unused
	static CVector InitialHeadPos;

	if(Mode != MODE_SNIPER_RUNABOUT)
		FOV = DefaultFOV;
	TheCamera.m_1rstPersonRunCloseToAWall = false;
	if(CamTargetEntity->m_rwObject == nil)
		return;

	if(CamTargetEntity->IsPed()){
		// static bool FailedTestTwelveFramesAgo = false;	// unused
		CVector HeadPos = vecHeadCamOffset;

		((CPed*)CamTargetEntity)->TransformToNode(HeadPos, PED_HEAD);
		// This is done on PC, but checking for the clump frame is not necessary apparently
/*
		RwFrame *frm = ((CPed*)CamTargetEntity)->m_pFrames[PED_HEAD]->frame;
		while(frm){
			RwV3dTransformPoints(&HeadPos, &HeadPos, 1, RwFrameGetMatrix(frm));
			frm = RwFrameGetParent(frm);
			if(frm == RpClumpGetFrame(CamTargetEntity->GetClump()))
				frm = nil;
		}
*/

		ResetViewIfRequested(this, HeadPos, InitialHeadPos, TargetOrientation);

		SwayHead(this, HeadPos, InitialHeadPos);
		Source = HeadPos;

		// unused:
		// ((CPed*)CamTargetEntity)->m_pedIK.GetComponentPosition(MidPos, PED_MID);
		// Source - MidPos;

		// Look around
		float LookLeftRight, LookUpDown;
#ifdef GTA_PC_CONTROLS
		bool UseMouse = false;
		float MouseX = CPad::GetPad(0)->GetMouseX();
		float MouseY = CPad::GetPad(0)->GetMouseY();
		if(MouseX != 0.0f || MouseY != 0.0f){
			UseMouse = true;
			LookLeftRight = -3.0f*MouseX;
			LookUpDown = 4.0f*MouseY;
		}else
#endif
		{
			LookLeftRight = -CPad::GetPad(0)->LookAroundLeftRight();
			LookUpDown = CPad::GetPad(0)->LookAroundUpDown();
		}
#ifdef GTA_PC_CONTROLS
		if(UseMouse){
			Beta += TheCamera.m_fMouseAccelHorzntl * LookLeftRight * FOV/80.0f;
			Alpha += TheCamera.m_fMouseAccelVertical * LookUpDown * FOV/80.0f;
		}else
#endif
		TurnFirstPersonView(this, LookLeftRight, LookUpDown);
		WrapBeta(this);
	LookWithFirstPersonPed(this);

		if(Mode == MODE_SNIPER_RUNABOUT){
			ZoomSniperRunabout(FOV);
		}
	}

	ResetStatics = false;
	RwCameraSetNearClipPlane(Scene.camera, 0.05f);
}

static void
LimitSniperZoom(float &FOV)
{
	if(FOV > DefaultFOV)
		FOV = DefaultFOV;
	if(FOV < 15.0f)
		FOV = 15.0f;
}

static bool
IsWheelButton(int ZoomInButton, int ZoomOutButton)
{
	return ZoomInButton == rsMOUSEWHEELUPBUTTON || ZoomInButton == rsMOUSEWHEELDOWNBUTTON || ZoomOutButton == rsMOUSEWHEELUPBUTTON || ZoomOutButton == rsMOUSEWHEELDOWNBUTTON;
}

static void
TurnSniperView(CCam *cam, float LookLeftRight, float LookUpDown)
{
	float xdir = LookLeftRight < 0.0f ? -1.0f : 1.0f;
	float ydir = LookUpDown < 0.0f ? -1.0f : 1.0f;
	cam->Beta += SQR(LookLeftRight/100.0f)*xdir*0.8f/14.0f * cam->FOV/80.0f * CTimer::GetTimeStep();
	cam->Alpha += SQR(LookUpDown/150.0f)*ydir*1.0f/14.0f * cam->FOV/80.0f * CTimer::GetTimeStep();
}

static void
LimitSniperAngles(CCam *cam)
{
	while(cam->Beta >= PI) cam->Beta -= 2*PI;
	while(cam->Beta < -PI) cam->Beta += 2*PI;
	if(cam->Alpha > DEGTORAD(60.0f)) cam->Alpha = DEGTORAD(60.0f);
	else if(cam->Alpha < -DEGTORAD(89.5f)) cam->Alpha = -DEGTORAD(89.5f);
}

static void
MoveToTargetZoom(CCam *cam, float TargetFOV)
{
	if(Abs(TargetFOV - cam->FOV) > 0.5f)
		WellBufferMe(TargetFOV, &cam->FOV, &cam->FOVSpeed, 0.5f, 0.25f, false);
	else
		cam->FOVSpeed = 0.0f;
}

void
CCam::Process_Sniper(const CVector &CameraTarget, float TargetOrientation, float, float)
{
	if(!CamTargetEntity->IsPed())
		return;

	static bool FailedTestTwelveFramesAgo = false;
	RwV3d HeadPos;
	CVector TargetCoors;
	TargetCoors = CameraTarget;

	static float TargetFOV = 0.0f;

	if(ResetStatics){
		Beta = ((CPed*)CamTargetEntity)->m_fRotationCur + HALFPI;
		Alpha = 0.0f;
		m_fInitialPlayerOrientation = ((CPed*)CamTargetEntity)->m_fRotationCur + HALFPI;
		FailedTestTwelveFramesAgo = false;
		// static DPadVertical unused
		// static DPadHorizontal unused
		m_bCollisionChecksOn = true;
		FOVSpeed = 0.0f;
		TargetFOV = FOV;
		ResetStatics = false;
	}

	((CPed*)CamTargetEntity)->m_pedIK.GetComponentPosition(HeadPos, PED_HEAD);
	Source = HeadPos;
	Source.z += 0.1f;
	Source.x -= 0.19f*Cos(m_fInitialPlayerOrientation);
	Source.y -= 0.19f*Sin(m_fInitialPlayerOrientation);

	// Look around
	float LookLeftRight, LookUpDown;
#ifdef GTA_PC_CONTROLS
	bool UseMouse = false;
	float MouseX = CPad::GetPad(0)->GetMouseX();
	float MouseY = CPad::GetPad(0)->GetMouseY();
	if(MouseX != 0.0f || MouseY != 0.0f){
		UseMouse = true;
		LookLeftRight = -3.0f*MouseX;
		LookUpDown = 4.0f*MouseY;
	}else
#endif
	{
		LookLeftRight = -CPad::GetPad(0)->SniperModeLookLeftRight();
		LookUpDown = CPad::GetPad(0)->SniperModeLookUpDown();
	}
#ifdef GTA_PC_CONTROLS
	if(UseMouse){
		Beta += TheCamera.m_fMouseAccelHorzntl * LookLeftRight * FOV/80.0f;
		Alpha += TheCamera.m_fMouseAccelVertical * LookUpDown * FOV/80.0f;
	}else
#endif
	{
		TurnSniperView(this, LookLeftRight, LookUpDown);
	}
	LimitSniperAngles(this);

	FindAimTarget(this, TargetCoors);

#ifdef GTA_PC_CONTROLS
	UseMouse = false;
	int ZoomInButton = ControlsManager.GetMouseButtonAssociatedWithAction(PED_SNIPER_ZOOM_IN);
	int ZoomOutButton = ControlsManager.GetMouseButtonAssociatedWithAction(PED_SNIPER_ZOOM_OUT);
	if(IsWheelButton(ZoomInButton, ZoomOutButton)){
		if(CPad::GetPad(0)->GetMouseWheelUp() || CPad::GetPad(0)->GetMouseWheelDown()){
			if(CPad::GetPad(0)->SniperZoomIn()){
				TargetFOV = FOV - 10.0f;
				UseMouse = true;
			}
			if(CPad::GetPad(0)->SniperZoomOut()){
				TargetFOV = FOV + 10.0f;
				UseMouse = true;
			}
		}
	}
	if((CPad::GetPad(0)->SniperZoomIn() || CPad::GetPad(0)->SniperZoomOut()) && !UseMouse){
#else
	if((CPad::GetPad(0)->SniperZoomIn() || CPad::GetPad(0)->SniperZoomOut())){
#endif
		if(CPad::GetPad(0)->SniperZoomOut()){
			FOV *= (255.0f*CTimer::GetTimeStep() + 10000.0f) / 10000.0f;
			TargetFOV = FOV;
			FOVSpeed = 0.0f;
		}else{
			FOV /= (255.0f*CTimer::GetTimeStep() + 10000.0f) / 10000.0f;
			TargetFOV = FOV;
			FOVSpeed = 0.0f;
		}
	}else{
		MoveToTargetZoom(this, TargetFOV);
	}

	TheCamera.SetMotionBlur(180, 255, 180, 120, MOTION_BLUR_SNIPER);

	LimitSniperZoom(FOV);

	Front = TargetCoors - Source;
	Front.Normalise();
	Source += Front*0.4f;

	if(m_bCollisionChecksOn){
		if(!CWorld::GetIsLineOfSightClear(TargetCoors, Source, true, true, false, true, false, true, true)){
			RwCameraSetNearClipPlane(Scene.camera, 0.4f);
			FailedTestTwelveFramesAgo = true;
		}else{
			CVector TestPoint;
			TestPoint.x = 3.0f * Cos(Alpha - DEGTORAD(20.0f)) * Cos(Beta + DEGTORAD(35.0f)) + Source.x;
			TestPoint.y = 3.0f * Cos(Alpha - DEGTORAD(20.0f)) * Sin(Beta + DEGTORAD(35.0f)) + Source.y;
			TestPoint.z = 3.0f * Sin(Alpha - DEGTORAD(20.0f)) + Source.z;
			if(!CWorld::GetIsLineOfSightClear(TestPoint, Source, true, true, false, true, false, true, true)){
				RwCameraSetNearClipPlane(Scene.camera, 0.4f);
				FailedTestTwelveFramesAgo = true;
			}else{
				TestPoint.x = 3.0f * Cos(Alpha - DEGTORAD(20.0f)) * Cos(Beta - DEGTORAD(35.0f)) + Source.x;
				TestPoint.y = 3.0f * Cos(Alpha - DEGTORAD(20.0f)) * Sin(Beta - DEGTORAD(35.0f)) + Source.y;
				TestPoint.z = 3.0f * Sin(Alpha - DEGTORAD(20.0f)) + Source.z;
				if(!CWorld::GetIsLineOfSightClear(TestPoint, Source, true, true, false, true, false, true, true)){
					RwCameraSetNearClipPlane(Scene.camera, 0.4f);
					FailedTestTwelveFramesAgo = true;
				}else
					FailedTestTwelveFramesAgo = false;
			}
		}
	}

	if(FailedTestTwelveFramesAgo)
		RwCameraSetNearClipPlane(Scene.camera, 0.4f);
	Source -= Front*0.4f;

	GetVectorsReadyForRW();
	float Rotation = CGeneral::GetATanOfXY(Front.x, Front.y) - HALFPI;
	((CPed*)TheCamera.pTargetEntity)->m_fRotationCur = Rotation;
	((CPed*)TheCamera.pTargetEntity)->m_fRotationDest = Rotation;
}

static float
KeepSyphonDistance(CCam *cam, const CVector &TargetCoors)
{
	CVector2D vDist;
	float fDist;
	vDist = cam->Source - TargetCoors;
	fDist = vDist.Magnitude();
	if(fDist == 0.0f)
		cam->Source = TargetCoors + CVector(1.0f, 1.0f, 0.0f);
	else
		cam->Source = TargetCoors + CVector(vDist.x/fDist * 1.7f, vDist.y/fDist * 1.7f, 0.0f);
	if(fDist > 1.7f)
		fDist = 1.7f;

	cam->Beta = CGeneral::GetATanOfXY(cam->Source.x - TargetCoors.x, cam->Source.y - TargetCoors.y);
	while(cam->Beta >= PI) cam->Beta -= 2*PI;
	while(cam->Beta < -PI) cam->Beta += 2*PI;
	return fDist;
}

static void
AimSyphonCam(CCam *cam, const CVector &TargetCoors)
{
	float TargetAlpha;
	float fAimingDist;
	fAimingDist = (TheCamera.m_cvecAimingTargetCoors - TargetCoors).Magnitude2D();
	if(fAimingDist < 6.5f)
		fAimingDist = 6.5f;
	TargetAlpha = CGeneral::GetATanOfXY(fAimingDist, TheCamera.m_cvecAimingTargetCoors.z - TargetCoors.z);
	while(TargetAlpha >= PI) TargetAlpha -= 2*PI;
	while(TargetAlpha < -PI) TargetAlpha += 2*PI;

	// inlined
	WellBufferMe(-TargetAlpha, &cam->Alpha, &cam->AlphaSpeed, 0.07f, 0.015f, true);
}

void
CCam::Process_Syphon(const CVector &CameraTarget, float, float, float)
{
	FOV = DefaultFOV;

	if(!CamTargetEntity->IsPed())
		return;

	static bool CameraObscured = false;
	// unused FailedClippingTestPrevously
	static float BetaOffset = DEGTORAD(18.0f);
	// unused AngleToGoTo
	// unused AngleToGoToSpeed
	// unused DistBetweenPedAndPlayerPreviouslyOn
	static float HeightDown = -0.5f;
	static float PreviousDistForInter;
	CVector TargetCoors;
	float fDist;
	CColPoint colPoint;
	CEntity *entity;

	TargetCoors = CameraTarget;

	if(TheCamera.Cams[TheCamera.ActiveCam].Mode != MODE_SYPHON)
		return;

	fDist = KeepSyphonDistance(this, TargetCoors);

	float NewBeta = CGeneral::GetATanOfXY(TheCamera.m_cvecAimingTargetCoors.x - TargetCoors.x, TheCamera.m_cvecAimingTargetCoors.y - TargetCoors.y) + PI;
	if(ResetStatics){
		CameraObscured = false;
		float TestBeta1 = NewBeta - BetaOffset - Beta;
		float TestBeta2 = NewBeta + BetaOffset - Beta;
		MakeAngleLessThan180(TestBeta1);
		MakeAngleLessThan180(TestBeta2);
		if(Abs(TestBeta1) < Abs(TestBeta2))
			BetaOffset = -BetaOffset;
		// some unuseds
		ResetStatics = false;
	}
	Beta = NewBeta + BetaOffset;
	Source = TargetCoors;
	Source.x += 1.7f*Cos(Beta);
	Source.y += 1.7f*Sin(Beta);
	TargetCoors.z += m_fSyphonModeTargetZOffSet;
	AimSyphonCam(this, TargetCoors);

	Source.z += fDist*Sin(Alpha) + fDist*0.2f;
	if(Source.z < TargetCoors.z + HeightDown)
		Source.z = TargetCoors.z + HeightDown;

	CameraObscured = CWorld::ProcessLineOfSight(TargetCoors, Source, colPoint, entity, true, false, false, true, false, true, true);
	// PreviousDistForInter unused
	if(CameraObscured){
		PreviousDistForInter = (TargetCoors - colPoint.point).Magnitude2D();
		Source = colPoint.point;
	}else
		PreviousDistForInter = 1.7f;

	m_cvecTargetCoorsForFudgeInter = TargetCoors;
	Front = TargetCoors - Source;
	m_fMinDistAwayFromCamWhenInterPolating = Front.Magnitude2D();
	if(m_fMinDistAwayFromCamWhenInterPolating < 1.1f)
		RwCameraSetNearClipPlane(Scene.camera, Max(m_fMinDistAwayFromCamWhenInterPolating - 0.35f, 0.05f));
	Front.Normalise();
	GetVectorsReadyForRW();
}

static void
ChooseSyphonSide(CCam *cam, float AimingAngle)
{
	if(cam->ResetStatics){
		if(AimingAngle > 0.0f)
			cam->m_fPlayerInFrontSyphonAngleOffSet = -cam->m_fPlayerInFrontSyphonAngleOffSet;
		cam->ResetStatics = false;
	}
}

void
CCam::Process_Syphon_Crim_In_Front(const CVector &CameraTarget, float, float, float)
{
	FOV = DefaultFOV;

	if(!CamTargetEntity->IsPed())
		return;

	CVector TargetCoors = CameraTarget;
	CVector vDist;
	float fDist, TargetDist;
	float zOffset;
	float AimingAngle;
	CColPoint colPoint;
	CEntity *entity;

	TargetDist = TheCamera.m_fPedZoomValueSmooth * 0.5f + 4.0f;
	vDist = Source - TargetCoors;
	fDist = vDist.Magnitude2D();
	zOffset = TargetDist - 2.65f;
	if(zOffset < 0.0f)
		zOffset = 0.0f;
	if(zOffset == 0.0f)
		Source = TargetCoors + CVector(1.0f, 1.0f, zOffset);
	else
		Source = TargetCoors + CVector(vDist.x/fDist*TargetDist, vDist.y/fDist*TargetDist, zOffset);

	AimingAngle = CGeneral::GetATanOfXY(TheCamera.m_cvecAimingTargetCoors.x - TargetCoors.x, TheCamera.m_cvecAimingTargetCoors.y - TargetCoors.y);
	while(AimingAngle >= PI) AimingAngle -= 2*PI;
	while(AimingAngle < -PI) AimingAngle += 2*PI;

	ChooseSyphonSide(this, AimingAngle);

	if(TheCamera.PlayerWeaponMode.Mode == MODE_SYPHON)
		Beta = AimingAngle + m_fPlayerInFrontSyphonAngleOffSet;

	Source.x = TargetCoors.x;
	Source.y = TargetCoors.y;
	Source.x += Cos(Beta) * TargetDist;
	Source.y += Sin(Beta) * TargetDist;

	if(CWorld::ProcessLineOfSight(TargetCoors, Source, colPoint, entity, true, false, false, true, false, true, true)){
		Beta = CGeneral::GetATanOfXY(Source.x - TargetCoors.x, Source.y - TargetCoors.y);
		fDist = (TargetCoors - colPoint.point).Magnitude2D();
		Source.x = TargetCoors.x;
		Source.y = TargetCoors.y;
		Source.x += Cos(Beta) * fDist;
		Source.y += Sin(Beta) * fDist;
	}

	TargetCoors = CameraTarget;
	TargetCoors.z += m_fSyphonModeTargetZOffSet;
	m_cvecTargetCoorsForFudgeInter = TargetCoors;
	Front = TargetCoors - Source;
	GetVectorsReadyForRW();
}
