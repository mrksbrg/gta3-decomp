#include "common.h"

#include "main.h"
#include "World.h"
#include "Boat.h"
#include "PlayerPed.h"
#include "RpAnimBlend.h"
#include "Pad.h"
#include "General.h"
#include "Camera.h"

// defined in Cam.cpp
extern float fStickSens;
extern float fTweakFOV;

// Rotate Beta in direction opposite of BetaOffset in 5 deg. steps.
// Return the first angle for which Beta + BetaOffset + Angle has a clear view.
// i.e. BetaOffset is a safe zone so that Beta + Angle is really clear.
// If BetaOffset == 0, try both directions.
float
CCam::GetPedBetaAngleForClearView(const CVector &Target, float Dist, float BetaOffset, const CClearViewChecks &checks)
{
	CColPoint point;
	CEntity *ent = nil;
	CVector ToSource;
	float a;

	// This would be so much nicer if we just got the step variable before the loop...R*

	for(a = 0.0f; a <= PI; a += DEGTORAD(5.0f)){
		if(BetaOffset <= 0.0f){
			ToSource = CVector(Cos(Beta + BetaOffset + a), Sin(Beta + BetaOffset + a), 0.0f)*Dist;
			if(!CWorld::ProcessLineOfSight(Target, Target + ToSource,
						point, ent, checks.buildings, checks.vehicles, checks.peds,
						checks.objects, checks.dummies, true, true))
				return a;
		}
		if(!(BetaOffset >= 0.0f))
			continue;
		ToSource = CVector(Cos(Beta + BetaOffset - a), Sin(Beta + BetaOffset - a), 0.0f)*Dist;
		if(!CWorld::ProcessLineOfSight(Target, Target + ToSource,
					point, ent, checks.buildings, checks.vehicles, checks.peds,
					checks.objects, checks.dummies, true, true))
			return -a;
	}
	return 0.0f;
}

float fBaseDist = 1.7f;
float fAngleDist = 2.0f;
float fFalloff = 3.0f;
float fTranslateCamUp = 0.8f;
int16 nFadeControlThreshhold = 45;
float fDefaultAlphaOrient = -0.22f;

#ifdef GTA_PC_CONTROLS
static bool
IsPlayingPumpOrThrowAnim(CEntity *entity)
{
	return RpAnimBlendClumpGetAssociation(entity->GetClump(), ANIM_STD_WEAPON_PUMP) ||
	   RpAnimBlendClumpGetAssociation(entity->GetClump(), ANIM_STD_WEAPON_THROW) ||
	   RpAnimBlendClumpGetAssociation(entity->GetClump(), ANIM_STD_THROW_UNDER) ||
	   RpAnimBlendClumpGetAssociation(entity->GetClump(), ANIM_STD_START_THROW);
}

static bool
IsScreenFadedForAlphaReset(void)
{
	return TheCamera.GetFading() && TheCamera.GetFadingDirection() == FADE_IN && nFadeControlThreshhold < CDraw::FadeValue ||
	   CDraw::FadeValue > 200;
}

static bool
CanCamTurnPed(CPed *ped)
{
	return ped->CanStrafeOrMouseControl() && CDraw::FadeValue < 250 &&
	   (TheCamera.GetFadingDirection() != FADE_OUT || CDraw::FadeValue <= 100);
}

static bool
IsPlayerMovingMouse(float MouseX, float MouseY)
{
	return (MouseX != 0.0f || MouseY != 0.0f) && !CPad::GetPad(0)->ArePlayerControlsDisabled();
}

#ifdef FREE_CAM
static bool
IsCamAngleBeyondLimit(float Alpha, float fBaseDist)
{
	return (CCamera::bFreeCam && Alpha > 0.0f) || (!CCamera::bFreeCam && Alpha > fBaseDist);
}
#endif

static float
FindAlphaStepToDefault(float Alpha)
{
	float AlphaOffset;
	if(Alpha < fDefaultAlphaOrient-0.05f)
		AlphaOffset = 0.05f;
	else if(Alpha < fDefaultAlphaOrient)
		AlphaOffset = fDefaultAlphaOrient - Alpha;
	else if(Alpha > fDefaultAlphaOrient+0.05f)
		AlphaOffset = -0.05f;
	else if(Alpha > fDefaultAlphaOrient)
		AlphaOffset = fDefaultAlphaOrient - Alpha;
	else
		AlphaOffset = 0.0f;
	return AlphaOffset;
}

static void
SetNearClipForWeaponAnim(CCam *cam, float Near)
{
	if(cam->CamTargetEntity->m_rwObject){
		// what's going on here?
		if(IsPlayingPumpOrThrowAnim(cam->CamTargetEntity)){
			CPed *player = FindPlayerPed();
			float PlayerDist = (cam->Source - player->GetPosition()).Magnitude();
			if(PlayerDist < 2.75f)
				Near = PlayerDist/2.75f * DEFAULT_NEAR - 0.3f;
			RwCameraSetNearClipPlane(Scene.camera, Max(Near, 0.1f));
		}
	}
}

static void
MoveCamToColPoint(CCam *cam, const CColPoint &colPoint, float PedColDist)
{
	cam->Source = colPoint.point;
	if(PedColDist < DEFAULT_NEAR + 0.3f)
		RwCameraSetNearClipPlane(Scene.camera, Max(PedColDist-0.3f, 0.05f));
}

static void
ClipCamBehindPed(CCam *cam, const CVector &TargetCoors, float CamDist)
{
	CColPoint colPoint;
	CEntity *entity;

	// Clip Source and fix near clip
	CWorld::pIgnoreEntity = cam->CamTargetEntity;
	entity = nil;
	if(CWorld::ProcessLineOfSight(TargetCoors, cam->Source, colPoint, entity, true, true, true, true, false, false, true)){
		float PedColDist = (TargetCoors - colPoint.point).Magnitude();
		float ColCamDist = CamDist - PedColDist;
		if(entity->IsPed() && ColCamDist > DEFAULT_NEAR + 0.1f){
			// Ped in the way but not clipping through
			if(CWorld::ProcessLineOfSight(colPoint.point, cam->Source, colPoint, entity, true, true, true, true, false, false, true)){
				PedColDist = (TargetCoors - colPoint.point).Magnitude();
				MoveCamToColPoint(cam, colPoint, PedColDist);
			}else{
				RwCameraSetNearClipPlane(Scene.camera, Min(ColCamDist-0.35f, DEFAULT_NEAR));
			}
		}else{
			MoveCamToColPoint(cam, colPoint, PedColDist);
		}
	}
	CWorld::pIgnoreEntity = nil;
}

static float
MoveCamOffWalls(CCam *cam, const CVector &TargetCoors)
{
	float ViewPlaneHeight = Tan(DEGTORAD(cam->FOV) / 2.0f);
	float ViewPlaneWidth = ViewPlaneHeight * CDraw::FindAspectRatio() * fTweakFOV;
	float Near = RwCameraGetNearClipPlane(Scene.camera);
	float radius = ViewPlaneWidth*Near;
	CEntity *entity = CWorld::TestSphereAgainstWorld(cam->Source + cam->Front*Near, radius, nil, true, true, false, true, false, false);
	int i = 0;
	while(entity){
		CVector CamToCol = gaTempSphereColPoints[0].point - cam->Source;
		float frontDist = DotProduct(CamToCol, cam->Front);
		float dist = (CamToCol - cam->Front*frontDist).Magnitude() / ViewPlaneWidth;

		// Try to decrease near clip
		dist = Max(Min(Near, dist), 0.1f);
		if(dist < Near)
			RwCameraSetNearClipPlane(Scene.camera, dist);

		// Move forward a bit
		if(dist == 0.1f)
			cam->Source += (TargetCoors - cam->Source)*0.3f;

		Near = RwCameraGetNearClipPlane(Scene.camera);
#ifndef FIX_BUGS
		// this is totally wrong...
		radius = Tan(cam->FOV / 2.0f) * Near;
#else
		radius = ViewPlaneWidth*Near;
#endif
		// Keep testing
		entity = CWorld::TestSphereAgainstWorld(cam->Source + cam->Front*Near, radius, nil, true, true, false, true, false, false);

		i++;
		if(i > 5)
			entity = nil;
	}
	return Near;
}

static float
FindCamDistForAlpha(float Alpha)
{
	float CamDist;
#ifdef FREE_CAM
	if(IsCamAngleBeyondLimit(Alpha, fBaseDist))
#else
	if(Alpha > fBaseDist)	// comparing an angle against a distance?
#endif
		CamDist = fBaseDist + Cos(Min(Alpha*fFalloff, HALFPI))*fAngleDist;
	else
		CamDist = fBaseDist + Cos(Alpha)*fAngleDist;
	return CamDist;
}

static void
TurnToRequestedBeta(CCam *cam, float TargetOrientation, bool OnTrain)
{
	if(TheCamera.m_bUseTransitionBeta)
		cam->Beta = CGeneral::GetATanOfXY(-Cos(cam->m_fTransitionBeta), -Sin(cam->m_fTransitionBeta));

	if(TheCamera.m_bCamDirectlyBehind)
		cam->Beta = TheCamera.m_PedOrientForBehindOrInFront;
	if(TheCamera.m_bCamDirectlyInFront)
		cam->Beta = TheCamera.m_PedOrientForBehindOrInFront + PI;
	if(OnTrain)
		cam->Beta = TargetOrientation;
}

static void
TurnPedWithCam(CCam *cam)
{
	if(CanCamTurnPed((CPed*)cam->CamTargetEntity)){
		float Heading = cam->Front.Heading();
		((CPed*)TheCamera.pTargetEntity)->m_fRotationCur = Heading;
		((CPed*)TheCamera.pTargetEntity)->m_fRotationDest = Heading;
		TheCamera.pTargetEntity->SetHeading(Heading);
		TheCamera.pTargetEntity->GetMatrix().UpdateRW();
	}
}

static void
FindLookOffsets(float FOV, float &AlphaOffset, float &BetaOffset)
{
	bool UseMouse = false;
	float MouseX = CPad::GetPad(0)->GetMouseX();
	float MouseY = CPad::GetPad(0)->GetMouseY();
	float LookLeftRight, LookUpDown;
	if(IsPlayerMovingMouse(MouseX, MouseY)){
		UseMouse = true;
		LookLeftRight = -2.5f*MouseX;
		LookUpDown = 4.0f*MouseY;
	}else{
		LookLeftRight = -CPad::GetPad(0)->LookAroundLeftRight();
		LookUpDown = CPad::GetPad(0)->LookAroundUpDown();
	}
	if(UseMouse){
		BetaOffset = LookLeftRight * TheCamera.m_fMouseAccelHorzntl * FOV/80.0f;
		AlphaOffset = LookUpDown * TheCamera.m_fMouseAccelVertical * FOV/80.0f;
	}else{
		BetaOffset = LookLeftRight * fStickSens * (1.0f/14.0f) * FOV/80.0f * CTimer::GetTimeStep();
		AlphaOffset = LookUpDown * fStickSens * (0.6f/14.0f) * FOV/80.0f * CTimer::GetTimeStep();
	}
}

static void
StartFollowingWithMouse(CCam *cam)
{
	if(cam->ResetStatics){
		cam->Rotating = false;
		cam->m_bCollisionChecksOn = true;
		CPad::GetPad(0)->ClearMouseHistory();
		cam->ResetStatics = false;
	}
}

void
CCam::Process_FollowPedWithMouse(const CVector &CameraTarget, float TargetOrientation, float, float)
{
	FOV = DefaultFOV;

	if(!CamTargetEntity->IsPed())
		return;

	CVector TargetCoors;
	float CamDist;

	StartFollowingWithMouse(this);

	bool OnTrain = FindPlayerVehicle() && FindPlayerVehicle()->IsTrain();

	// Look around
	float AlphaOffset, BetaOffset;
	FindLookOffsets(FOV, AlphaOffset, BetaOffset);

	if(IsScreenFadedForAlphaReset()){
		AlphaOffset = FindAlphaStepToDefault(Alpha);
	}

	Alpha += AlphaOffset;
	Beta += BetaOffset;
	while(Beta >= PI) Beta -= 2*PI;
	while(Beta < -PI) Beta += 2*PI;
	if(Alpha > DEGTORAD(45.0f)) Alpha = DEGTORAD(45.0f);
	else if(Alpha < -DEGTORAD(89.5f)) Alpha = -DEGTORAD(89.5f);

	TargetCoors = CameraTarget;
	TargetCoors.z += fTranslateCamUp;
	TargetCoors = DoAverageOnVector(TargetCoors);

	// SA code
	CamDist = FindCamDistForAlpha(Alpha);

	TurnToRequestedBeta(this, TargetOrientation, OnTrain);

	Front.x = Cos(Alpha) * Cos(Beta);
	Front.y = Cos(Alpha) * Sin(Beta);
	Front.z = Sin(Alpha);
	Source = TargetCoors - Front*CamDist;
	m_cvecTargetCoorsForFudgeInter = TargetCoors;

	ClipCamBehindPed(this, TargetCoors, CamDist);

	float Near = MoveCamOffWalls(this, TargetCoors);

	SetNearClipForWeaponAnim(this, Near);

	TheCamera.m_bCamDirectlyInFront = false;
	TheCamera.m_bCamDirectlyBehind = false;

	GetVectorsReadyForRW();

	TurnPedWithCam(this);
}
#endif
