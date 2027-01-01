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

static float
FindSmallerAngle(float DeltaBetaLeft, float DeltaBetaRight)
{
	if(Abs(DeltaBetaLeft) < Abs(DeltaBetaRight))
		return DeltaBetaLeft;
	return DeltaBetaRight;
}

static float
FindFightCamBetaFix(CCam *cam, const CVector &CameraTarget, float Dist)
{
	float BetaFix = cam->GetPedBetaAngleForClearView(CameraTarget, Dist+0.25f, 0.0f, { true, false, false, true, false });
	if(BetaFix == 0.0f){
		BetaFix = cam->GetPedBetaAngleForClearView(CameraTarget, Dist+0.5f, DEGTORAD(24.0f), { true, false, false, true, false });
		if(BetaFix == 0.0f)
			BetaFix = cam->GetPedBetaAngleForClearView(CameraTarget, Dist+0.5f, -DEGTORAD(24.0f), { true, false, false, true, false });
	}
	return BetaFix;
}

static void
BufferFightCamHeight(CCam *cam, const CVector &CameraTarget)
{
	float TargetCamHeight = CameraTarget.z - cam->Source.z + Max(cam->m_fPedBetweenCameraHeightOffset, cam->m_fRoadOffSet + cam->m_fDimensionOfHighestNearCar) - 0.5f;
	if(TargetCamHeight > cam->m_fCamBufferedHeight)
		WellBufferMe(TargetCamHeight, { &cam->m_fCamBufferedHeight, &cam->m_fCamBufferedHeightSpeed }, { 0.15f, 0.04f }, false);
	else
		WellBufferMe(0.0f, { &cam->m_fCamBufferedHeight, &cam->m_fCamBufferedHeightSpeed }, { 0.08f, 0.0175f }, false);
}

static void
SetTargetBetaForFight(CCam *cam, float TargetOrientation)
{
	float BetaLeft;
	float BetaRight;
	float DeltaBetaLeft;
	float DeltaBetaRight;

	BetaLeft = TargetOrientation - HALFPI;
	BetaRight = TargetOrientation + HALFPI;
	DeltaBetaLeft = cam->Beta - BetaLeft;
	DeltaBetaRight = cam->Beta - BetaRight;
	while(DeltaBetaLeft >= PI) DeltaBetaLeft -= 2*PI;
	while(DeltaBetaLeft < -PI) DeltaBetaLeft += 2*PI;
	while(DeltaBetaRight >= PI) DeltaBetaRight -= 2*PI;
	while(DeltaBetaRight < -PI) DeltaBetaRight += 2*PI;

	if(cam->ResetStatics){
		cam->m_fTargetBeta = FindSmallerAngle(DeltaBetaLeft, DeltaBetaRight);
		cam->m_fBufferedTargetOrientation = TargetOrientation;
		cam->m_fBufferedTargetOrientationSpeed = 0.0f;
		cam->m_bCollisionChecksOn = true;
		cam->BetaSpeed = 0.0f;
	}else if(CPad::GetPad(0)->WeaponJustDown()){
		cam->m_fTargetBeta = FindSmallerAngle(DeltaBetaLeft, DeltaBetaRight);
	}
}

static void
UpdateTargetBetaForFight(CCam *cam, float TargetOrientation)
{
	while(cam->Beta >= PI) cam->Beta -= 2*PI;
	while(cam->Beta < -PI) cam->Beta += 2*PI;

	// Figure out Beta
	SetTargetBetaForFight(cam, TargetOrientation);
}

void
CCam::Process_Fight_Cam(const CVector &CameraTarget, float TargetOrientation, float, float)
{
	if(!CamTargetEntity->IsPed())
		return;

	FOV = DefaultFOV;
	float BetaFix;
	float Dist;
	float BetaMaxSpeed = 0.015f;
	float BetaAcceleration = 0.007f;
	static bool PreviouslyFailedBuildingChecks = false;
	CVector TargetCoors;

	m_fMinDistAwayFromCamWhenInterPolating = 4.0f;
	Front = Source - CameraTarget;
	Beta = CGeneral::GetATanOfXY(Front.x, Front.y);
	while(TargetOrientation >= PI) TargetOrientation -= 2*PI;
	while(TargetOrientation < -PI) TargetOrientation += 2*PI;
	UpdateTargetBetaForFight(this, TargetOrientation);

	// Check collisions
	BetaFix = 0.0f;
	Dist = Front.Magnitude2D();
	if(m_bCollisionChecksOn || PreviouslyFailedBuildingChecks){
		BetaFix = FindFightCamBetaFix(this, CameraTarget, Dist);
	}
	if(BetaFix != 0.0f){
		BetaMaxSpeed = 0.1f;
		PreviouslyFailedBuildingChecks = true;
		BetaAcceleration = 0.025f;
		m_fTargetBeta = Beta + BetaFix;
	}
	WellBufferMe(m_fTargetBeta, { &Beta, &BetaSpeed }, { BetaMaxSpeed, BetaAcceleration }, true);

	Source = CameraTarget + 4.0f*CVector(Cos(Beta), Sin(Beta), 0.0f);
	Source.z -= 0.5f;

	WellBufferMe(TargetOrientation, { &m_fBufferedTargetOrientation, &m_fBufferedTargetOrientationSpeed }, { 0.07f, 0.004f }, true);
	TargetCoors = CameraTarget + 0.5f*CVector(Cos(m_fBufferedTargetOrientation), Sin(m_fBufferedTargetOrientation), 0.0f);

	BufferFightCamHeight(this, CameraTarget);
	Source.z += m_fCamBufferedHeight;

	m_cvecTargetCoorsForFudgeInter = TargetCoors;
	Front = TargetCoors - Source;
	Front.Normalise();
	GetVectorsReadyForRW();

	ResetStatics = false;
}
