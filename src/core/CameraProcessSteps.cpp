#include "common.h"

#include "main.h"
#include "Pad.h"
#include "ControllerConfig.h"
#include "General.h"
#include "ZoneCull.h"
#include "WaterLevel.h"
#include "Replay.h"
#include "CutsceneMgr.h"
#include "Renderer.h"
#include "Camera.h"
#include "CameraProcessSteps.h"

#ifdef IMPROVED_CAMERA
#define KEYJUSTDOWN(k) ControlsManager.GetIsKeyboardKeyJustDown((RsKeyCodes)k)
#define KEYDOWN(k) ControlsManager.GetIsKeyboardKeyDown((RsKeyCodes)k)
#define CTRLJUSTDOWN(key) \
	       ((KEYDOWN(rsLCTRL) || KEYDOWN(rsRCTRL)) && KEYJUSTDOWN((RsKeyCodes)key) || \
	        (KEYJUSTDOWN(rsLCTRL) || KEYJUSTDOWN(rsRCTRL)) && KEYDOWN((RsKeyCodes)key))
#define CTRLDOWN(key) ((KEYDOWN(rsLCTRL) || KEYDOWN(rsRCTRL)) && KEYDOWN((RsKeyCodes)key))
#endif

static bool
IsFreeToLookAtPlayer(CCamera *camera)
{
	return !camera->m_bLookingAtVector && camera->m_bLookingAtPlayer && !CCullZones::CamStairsForPlayer() && !camera->m_bPlayerIsInGarage;
}

static bool
HasPedLookedAround(CCamera *camera, int OtherCam)
{
	return camera->Cams[OtherCam].CamTargetEntity &&
	       camera->pTargetEntity && camera->pTargetEntity->IsPed() &&
	       !camera->Cams[OtherCam].CamTargetEntity->IsVehicle() &&
	       camera->Cams[camera->ActiveCam].Mode != CCam::MODE_TOP_DOWN_PED && camera->Cams[camera->ActiveCam].DirectionWasLooking != LOOKING_FORWARD;
}

void
TurnOtherCamBack(CCamera *camera)
{
	if(camera->m_uiTransitionState != 0){
		int OtherCam = (camera->ActiveCam+1)%2;
		if(HasPedLookedAround(camera, OtherCam)){
			camera->Cams[OtherCam].Source = camera->Cams[camera->ActiveCam%2].SourceBeforeLookBehind;
			camera->Orientation += PI;
		}
	}
}

static bool
MustUpdateTarget(CCamera *camera)
{
	return camera->m_bLookingAtPlayer || camera->m_bTargetJustBeenOnTrain || camera->WhoIsInControlOfTheCamera == CAMCONTROL_OBBE;
}

bool
IsInTippedCar(int mode)
{
	return mode == CCam::MODE_1STPERSON && FindPlayerVehicle() && FindPlayerVehicle()->GetUp().z < 0.2f;
}

void
UpdateTargets(CCamera *camera)
{
	// Update target entity
	if(MustUpdateTarget(camera))
		camera->UpdateTargetEntity();
	if(camera->pTargetEntity == nil)
		camera->pTargetEntity = FindPlayerPed();
	if(camera->Cams[camera->ActiveCam].CamTargetEntity == nil)
		camera->Cams[camera->ActiveCam].CamTargetEntity = camera->pTargetEntity;
	if(camera->Cams[(camera->ActiveCam+1)%2].CamTargetEntity == nil)
		camera->Cams[(camera->ActiveCam+1)%2].CamTargetEntity = camera->pTargetEntity;
}

float
FindBetaOfDirection(const CVector &dir)
{
	if(dir.x == 0.0f && dir.y == 0.0f)
		return 0.0f;
	else
		return CGeneral::GetATanOfXY(dir.x, dir.y);
}

void
StopFinishedTransition(CCamera *camera)
{
	if(camera->m_uiTransitionState != 0){
#ifdef PS2_CAM_TRANSITION
		if(!camera->m_bWaitForInterpolToFinish){
			camera->Cams[(camera->ActiveCam+1)%2].Process();
			camera->Cams[(camera->ActiveCam+1)%2].ProcessSpecialHeightRoutines();
		}
#else
		// done in CamControl on PS2 it seems
		if(CTimer::GetTimeInMilliseconds() > camera->m_uiTransitionDuration+camera->m_uiTimeTransitionStart){
			camera->m_uiTransitionState = 0;
			camera->m_vecDoingSpecialInterPolation = false;
			camera->m_bWaitForInterpolToFinish = false;
		}
#endif
	}
}

void
MakeAxesUpright(CCamera *camera, CVector &CamFront, CVector &CamUp)
{
	CVector CamRight;

	if(camera->Cams[camera->ActiveCam].Mode == CCam::MODE_TOPDOWN || camera->Cams[camera->ActiveCam].Mode == CCam::MODE_TOP_DOWN_PED){
		CamFront.Normalise();
		CamRight = CVector(-1.0f, 0.0f, 0.0f);
		CamUp = CrossProduct(CamFront, CamRight);
		CamUp.Normalise();
	}else{
		CamFront.Normalise();
		CamUp.Normalise();
		CamRight = CrossProduct(CamFront, CamUp);
		CamRight.Normalise();
		CamUp = CrossProduct(CamRight, CamFront);
		CamUp.Normalise();
	}
}

void
MoveInFrontOfWall(CCamera *camera, CVector &CamSource)
{
	if(camera->m_uiTransitionState != 0)
		if(IsFreeToLookAtPlayer(camera)){
			CEntity *entity = nil;
			CColPoint colPoint;
			if(CWorld::ProcessLineOfSight(camera->pTargetEntity->GetPosition(), CamSource, { &colPoint, &entity, true, false, false, true, false, true }, true)){
				CamSource = colPoint.point;
				RwCameraSetNearClipPlane(Scene.camera, 0.05f);
			}
		}
}

void
ProcessShake(CCamera *camera)
{
	// Process Shake
	float shakeStrength = camera->m_fCamShakeForce - 0.28f*(CTimer::GetTimeInMilliseconds()-camera->m_uiCamShakeStart)/1000.0f;
	shakeStrength = Clamp(shakeStrength, 0.0f, 2.0f);
	int shakeRand = CGeneral::GetRandomNumber();
	float shakeOffset = shakeStrength*0.1f;
	camera->GetMatrix().GetPosition().x += shakeOffset * ((shakeRand & 0xF) - 7);
	camera->GetMatrix().GetPosition().y += shakeOffset * (((shakeRand & 0xF0) >> 4) - 7);
	camera->GetMatrix().GetPosition().z += shakeOffset * (((shakeRand & 0xF00) >> 8) - 7);

	if(shakeOffset > 0.0f && camera->m_BlurType != MOTION_BLUR_SNIPER)
		camera->SetMotionBlurAlpha(Min((int)(shakeStrength*255.0f) + 25, 150));
}

void
MoveRwCamera(CCamera *camera)
{
	if(camera->WorldViewerBeingUsed){
		RwFrame *frame = RwCameraGetFrame(camera->m_pRwCamera);
		CVector Source = camera->Cams[2].Source;
		CVector Front = camera->Cams[2].Front;
		CVector Up = camera->Cams[2].Up;

		camera->GetMatrix().GetRight() = CrossProduct(Up, Front);
		camera->GetMatrix().GetForward() = Front;
		camera->GetMatrix().GetUp() = Up;
		camera->GetMatrix().GetPosition() = Source;

		CDraw::SetFOV(camera->Cams[2].FOV);
		camera->m_vecGameCamPos = camera->Cams[camera->ActiveCam].Source;

		*RwMatrixGetPos(RwFrameGetMatrix(frame)) = camera->GetPosition();
		*RwMatrixGetAt(RwFrameGetMatrix(frame)) = camera->GetForward();
		*RwMatrixGetUp(RwFrameGetMatrix(frame)) = camera->GetUp();
		*RwMatrixGetRight(RwFrameGetMatrix(frame)) = camera->GetRight();
		RwMatrixUpdate(RwFrameGetMatrix(frame));
		RwFrameUpdateObjects(frame);
	}else{
		RwFrame *frame = RwCameraGetFrame(camera->m_pRwCamera);
		camera->m_vecGameCamPos = camera->GetPosition();
		*RwMatrixGetPos(RwFrameGetMatrix(frame)) = camera->GetPosition();
		*RwMatrixGetAt(RwFrameGetMatrix(frame)) = camera->GetForward();
		*RwMatrixGetUp(RwFrameGetMatrix(frame)) = camera->GetUp();
		*RwMatrixGetRight(RwFrameGetMatrix(frame)) = camera->GetRight();
		RwMatrixUpdate(RwFrameGetMatrix(frame));
		RwFrameUpdateObjects(frame);
	}
}

void
SetLodDistance(CCamera *camera)
{
	if(!CCutsceneMgr::IsRunning() || CCutsceneMgr::UseLodMultiplier()){
		camera->LODDistMultiplier = 70.0f/CDraw::GetFOV();
#ifndef FIX_BUGS
		// makes no sense and gone in VC
		camera->LODDistMultiplier *= CDraw::GetAspectRatio()/(4.0f/3.0f);
#endif
	}else
		camera->LODDistMultiplier = 1.0f;
#if GTA_VERSION > GTA3_PS2_160
	camera->GenerationDistMultiplier = camera->LODDistMultiplier;
	camera->LODDistMultiplier *= CRenderer::ms_lodDistScale;
#else
	camera->GenerationDistMultiplier = 1.0f;	// temporary
#endif
}

void
KeepTrackOfSpeed(CCamera *camera)
{
	if(camera->m_bJustInitalised || camera->m_bJust_Switched){
		camera->m_PreviousCameraPosition = camera->GetPosition();
		camera->m_bJustInitalised = false;
	}
	camera->m_CameraSpeedSoFar += (camera->GetPosition() - camera->m_PreviousCameraPosition).Magnitude();
	camera->m_iNumFramesSoFar++;
	if(camera->m_iNumFramesSoFar == camera->m_iWorkOutSpeedThisNumFrames){
		camera->m_CameraAverageSpeed = camera->m_CameraSpeedSoFar / camera->m_iWorkOutSpeedThisNumFrames;
		camera->m_CameraSpeedSoFar = 0.0f;
		camera->m_iNumFramesSoFar = 0;
	}
	camera->m_PreviousCameraPosition = camera->GetPosition();
}

void
ProcessFades(CCamera *camera)
{
	if(camera->m_bFading)
		camera->ProcessFade();
	if(camera->m_bMusicFading)
		camera->ProcessMusicFade();
	if(camera->m_WideScreenOn)
		camera->ProcessWideScreenOn();
}

void
SwitchWorldViewer(CCamera *camera)
{
#ifdef IMPROVED_CAMERA
	if(CPad::GetPad(1)->GetCircleJustDown() || CTRLJUSTDOWN('B')){
#else
	if(CPad::GetPad(1)->GetCircleJustDown()){
#endif
		camera->WorldViewerBeingUsed = !camera->WorldViewerBeingUsed;
		if(camera->WorldViewerBeingUsed)
			camera->InitialiseCameraForDebugMode();
		else
			CPad::m_bMapPadOneToPadTwo = false;
	}
}

void
ProcessDebugCamera(CCamera *camera)
{
	if(!gbModelViewer)
		camera->Cams[camera->ActiveCam].PrintMode();
	if(camera->WorldViewerBeingUsed)
		camera->Cams[2].Process();
}

void
UpdateDistanceToWater(CCamera *camera)
{
	if((CTimer::GetFrameCounter()&0xF) == 3)
		camera->DistanceToWater = CWaterLevel::CalcDistanceToWater(camera->GetPosition().x, camera->GetPosition().y);
}

void
TurnCamBack(CCamera *camera)
{
	if(camera->Cams[camera->ActiveCam].DirectionWasLooking != LOOKING_FORWARD && camera->Cams[camera->ActiveCam].Mode != CCam::MODE_TOP_DOWN_PED){
		camera->Cams[camera->ActiveCam].Source = camera->Cams[camera->ActiveCam].SourceBeforeLookBehind;
		camera->Orientation += PI;
	}
}

#ifndef PS2_CAM_TRANSITION
void
LookJustAtPlayer(CCamera *camera, CVector &CamSource, float inter, float PlayerMinDist)
{
	if(camera->m_bItsOkToLookJustAtThePlayer){
		camera->m_vecTargetWhenInterPol.x = FindPlayerPed()->GetPosition().x;
		camera->m_vecTargetWhenInterPol.y = FindPlayerPed()->GetPosition().y;
		camera->m_fBetaWhenInterPol = camera->m_fStartingBetaForInterPol + inter*camera->m_fBetaSpeedAtStartInter;

		float dist = (CamSource - camera->m_vecTargetWhenInterPol).Magnitude2D();
		if(dist < PlayerMinDist){
			if(dist > 0.0f){
				CamSource.x = camera->m_vecTargetWhenInterPol.x + PlayerMinDist*Cos(camera->m_fBetaWhenInterPol);
				CamSource.y = camera->m_vecTargetWhenInterPol.y + PlayerMinDist*Sin(camera->m_fBetaWhenInterPol);
			}else{
				// can only be 0.0 now...
				float beta = CGeneral::GetATanOfXY(camera->Cams[camera->ActiveCam].Front.x, camera->Cams[camera->ActiveCam].Front.y);
				CamSource.x = camera->m_vecTargetWhenInterPol.x + PlayerMinDist*Cos(beta);
				CamSource.y = camera->m_vecTargetWhenInterPol.y + PlayerMinDist*Sin(beta);
			}
		}else{
			CamSource.x = camera->m_vecTargetWhenInterPol.x + dist*Cos(camera->m_fBetaWhenInterPol);
			CamSource.y = camera->m_vecTargetWhenInterPol.y + dist*Sin(camera->m_fBetaWhenInterPol);
		}
	}
}
#endif

#ifndef PS2_CAM_TRANSITION
float
FindFractionOfTransition(CCamera *camera)
{
	uint32 currentTime = CTimer::GetTimeInMilliseconds() - camera->m_uiTimeTransitionStart;
	if(currentTime >= camera->m_uiTransitionDuration)
		currentTime = camera->m_uiTransitionDuration;
	return (float) currentTime / camera->m_uiTransitionDuration;
}
#endif

#ifndef PS2_CAM_TRANSITION
float
FindStopMovingInter(CCamera *camera, float fractionInter)
{
	float inter;
	if(camera->m_fFractionInterToStopMoving == 0.0f)
		inter = 0.0f;
	else
		inter = (camera->m_fFractionInterToStopMoving - fractionInter)/camera->m_fFractionInterToStopMoving;
	inter = 0.5f - 0.5*Cos(inter*PI);	// smooth it
	return inter;
}
#endif

#ifndef PS2_CAM_TRANSITION
float
FindCatchUpInter(CCamera *camera, float fractionInter)
{
	float inter;
	if(camera->m_fFractionInterToStopCatchUp == 0.0f)
		inter = 0.0f;
	else
		inter = (fractionInter - camera->m_fFractionInterToStopMoving)/camera->m_fFractionInterToStopCatchUp;
	inter = 0.5f - 0.5*Cos(inter*PI);	// smooth it
	return inter;
}
#endif

bool
IsLookingAroundInVehicle(CCamera *camera)
{
	return camera->Cams[camera->ActiveCam].DirectionWasLooking != LOOKING_FORWARD && camera->pTargetEntity->IsVehicle();
}

#ifdef PS2_CAM_TRANSITION
void
TakeOldCameraValues(CCamera *camera, bool WasPreviouslyInterSyhonFollowPed, const CVector &PreviousFudgedTargetCoors)
{
	if(camera->m_vecDoingSpecialInterPolation){
		camera->Cams[(camera->ActiveCam+1)%2].Source = camera->m_vecOldSourceForInter;
		camera->Cams[(camera->ActiveCam+1)%2].Front = camera->m_vecOldFrontForInter;
		camera->Cams[(camera->ActiveCam+1)%2].Up = camera->m_vecOldUpForInter;
		camera->Cams[(camera->ActiveCam+1)%2].FOV = camera->m_vecOldFOVForInter;
		if(WasPreviouslyInterSyhonFollowPed)
			camera->Cams[(camera->ActiveCam+1)%2].m_cvecTargetCoorsForFudgeInter.z = PreviousFudgedTargetCoors.z;
	}
}
#endif
