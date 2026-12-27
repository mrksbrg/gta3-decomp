#include "common.h"

#include "main.h"
#include "Draw.h"
#include "World.h"
#include "Vehicle.h"
#include "Train.h"
#include "Automobile.h"
#include "Ped.h"
#include "PlayerPed.h"
#include "Wanted.h"
#include "Pad.h"
#include "ControllerConfig.h"
#include "General.h"
#include "ZoneCull.h"
#include "SurfaceTable.h"
#include "WaterLevel.h"
#include "World.h"
#include "Garages.h"
#include "Replay.h"
#include "CutsceneMgr.h"
#include "Renderer.h"
#include "MBlur.h"
#include "Text.h"
#include "Hud.h"
#include "DMAudio.h"
#include "FileMgr.h"
#include "Frontend.h"
#include "SceneEdit.h"
#include "Pools.h"
#include "Debug.h"
#include "GenericGameStorage.h"
#include "MemoryCard.h"
#include "Camera.h"

#define PLAYER (CWorld::Players[CWorld::PlayerInFocus].m_pPed)

static bool
IsRunaboutOrHelicannonMode(int16 mode)
{
	return mode == CCam::MODE_SNIPER_RUNABOUT ||
	       mode == CCam::MODE_ROCKETLAUNCHER_RUNABOUT ||
	       mode == CCam::MODE_1STPERSON_RUNABOUT ||
	       mode == CCam::MODE_M16_1STPERSON_RUNABOUT ||
	       mode == CCam::MODE_FIGHT_CAM_RUNABOUT ||
	       mode == CCam::MODE_HELICANNON_1STPERSON;
}

static bool
IsSpecialMomentMode(int16 ReqMode)
{
	return ReqMode == CCam::MODE_SYPHON || ReqMode == CCam::MODE_SYPHON_CRIM_IN_FRONT || ReqMode == CCam::MODE_SPECIAL_FIXED_FOR_SYPHON ||
	       ReqMode == CCam::MODE_PED_DEAD_BABY || ReqMode == CCam::MODE_ARRESTCAM_ONE || ReqMode == CCam::MODE_ARRESTCAM_TWO ||
	       ReqMode == CCam::MODE_FIGHT_CAM || ReqMode == CCam::MODE_PLAYER_FALLEN_WATER;
}

static bool
IsWeaponAimingMode(int16 ReqMode)
{
	return ReqMode == CCam::MODE_SNIPER || ReqMode == CCam::MODE_ROCKETLAUNCHER || ReqMode == CCam::MODE_M16_1STPERSON;
}

static bool
IsObbeCamForbidden(CCamera *cam, int16 ReqMode)
{
	return cam->m_bTargetJustBeenOnTrain ||
	       IsSpecialMomentMode(ReqMode) ||
	       IsWeaponAimingMode(ReqMode) ||
	       IsRunaboutOrHelicannonMode(ReqMode) ||
	       cam->WhoIsInControlOfTheCamera == CAMCONTROL_SCRIPT ||
	       cam->m_bJustCameOutOfGarage || cam->m_bPlayerIsInGarage;
}

static bool
IsModeOfPlayerOnFoot(int16 mode)
{
	return mode == CCam::MODE_1STPERSON ||
	       mode == CCam::MODE_SNIPER ||
	       mode == CCam::MODE_ROCKETLAUNCHER ||
	       mode == CCam::MODE_ARRESTCAM_ONE ||
	       mode == CCam::MODE_ARRESTCAM_TWO ||
	       mode == CCam::MODE_M16_1STPERSON ||
	       mode == CCam::MODE_PED_DEAD_BABY ||
	       mode == CCam::MODE_PILLOWS_PAPS;
}

static bool
NeedsJumpCutToFollowPed(int16 mode)
{
	return IsModeOfPlayerOnFoot(mode) ||
	       IsRunaboutOrHelicannonMode(mode) ||
	       mode == CCam::MODE_TOPDOWN ||
	       mode == CCam::MODE_TOP_DOWN_PED;
}

static bool
IsFirstPersonOrArrestMode(int16 ReqMode)
{
	return ReqMode == CCam::MODE_1STPERSON || ReqMode == CCam::MODE_M16_1STPERSON ||
	       ReqMode == CCam::MODE_SNIPER || ReqMode == CCam::MODE_ROCKETLAUNCHER ||
	       IsRunaboutOrHelicannonMode(ReqMode) ||
	       ReqMode == CCam::MODE_ARRESTCAM_ONE || ReqMode == CCam::MODE_ARRESTCAM_TWO;
}

static bool
IsAnyFirstPersonMode(int16 mode)
{
	return mode == CCam::MODE_1STPERSON ||
	       mode == CCam::MODE_SNIPER ||
	       mode == CCam::MODE_ROCKETLAUNCHER ||
	       mode == CCam::MODE_M16_1STPERSON ||
	       IsRunaboutOrHelicannonMode(mode);
}

static bool
WantsToLeaveFirstPerson(CCamera *cam)
{
	return CPad::GetPad(0)->GetPedWalkLeftRight() || CPad::GetPad(0)->GetPedWalkUpDown() ||
	       CPad::GetPad(0)->GetSquare() || CPad::GetPad(0)->GetTriangle() ||
	       CPad::GetPad(0)->GetCross() || CPad::GetPad(0)->GetCircle() ||
	       CTimer::GetTimeInMilliseconds() - cam->m_uiFirstPersonCamLastInputTime > 2850.0f;
}

static bool
IsTopDownPedModeWanted(CCamera *cam)
{
	return cam->PedZoomIndicator == CAM_ZOOM_TOPDOWN &&
	       !CCullZones::Cam1stPersonForPlayer() &&
	       !CCullZones::CamNoRain() &&
	       !CCullZones::PlayerNoRain() &&
	       !cam->m_bFirstPersonBeingUsed &&
	       !cam->m_bPlayerIsInGarage;
}

static bool
WantsNextPedZoom(CCamera *cam)
{
	return CPad::GetPad(0)->CycleCameraModeUpJustDown() && !CReplay::IsPlayingBack() &&
	       (cam->m_bLookingAtPlayer || cam->WhoIsInControlOfTheCamera == CAMCONTROL_OBBE) &&
	       !cam->m_WideScreenOn && !cam->m_bFailedCullZoneTestPreviously;
}

static bool
IsTopDownOrFirstPersonMode(int16 mode)
{
	return mode == CCam::MODE_TOPDOWN ||
	       mode == CCam::MODE_1STPERSON ||
	       mode == CCam::MODE_TOP_DOWN_PED;
}

static void
JumpCutToMode(CCamera *cam, int16 ReqMode)
{
	cam->Cams[cam->ActiveCam].Mode = ReqMode;
	cam->m_bJust_Switched = true;
	cam->Cams[cam->ActiveCam].m_cvecCamFixedModeVector = cam->m_vecFixedModeVector;
	cam->Cams[cam->ActiveCam].CamTargetEntity = cam->pTargetEntity;
	cam->Cams[cam->ActiveCam].m_cvecCamFixedModeSource = cam->m_vecFixedModeSource;
	cam->Cams[cam->ActiveCam].m_cvecCamFixedModeUpOffSet = cam->m_vecFixedModeUpOffSet;
	cam->Cams[cam->ActiveCam].m_bCamLookingAtVector = cam->m_bLookingAtVector;
	cam->Cams[cam->ActiveCam].m_vecLastAboveWaterCamPosition = cam->Cams[(cam->ActiveCam+1)%2].m_vecLastAboveWaterCamPosition;
	cam->CarZoomValueSmooth = cam->CarZoomValue;
	cam->m_fPedZoomValueSmooth = cam->m_fPedZoomValue;
	cam->m_uiTransitionState = 0;
	cam->m_vecDoingSpecialInterPolation = false;
	cam->m_bStartInterScript = false;
	cam->Cams[cam->ActiveCam].ResetStatics = true;

	cam->pTargetEntity->RegisterReference(&cam->pTargetEntity);
	cam->Cams[cam->ActiveCam].CamTargetEntity->RegisterReference(&cam->Cams[cam->ActiveCam].CamTargetEntity);
}

static void
JumpCutOfScript(CCamera *cam)
{
	cam->m_uiTransitionState = 0;
	cam->m_vecDoingSpecialInterPolation = false;
	cam->Cams[cam->ActiveCam].Mode = cam->m_iModeToGoTo;
	cam->m_bJust_Switched = true;
	cam->Cams[cam->ActiveCam].ResetStatics = true;
	cam->Cams[cam->ActiveCam].m_cvecCamFixedModeVector = cam->m_vecFixedModeVector;
	cam->Cams[cam->ActiveCam].CamTargetEntity = cam->pTargetEntity;
	cam->Cams[cam->ActiveCam].m_cvecCamFixedModeSource = cam->m_vecFixedModeSource;
	cam->Cams[cam->ActiveCam].m_cvecCamFixedModeUpOffSet = cam->m_vecFixedModeUpOffSet;
	cam->Cams[cam->ActiveCam].m_bCamLookingAtVector = cam->m_bLookingAtVector;
	cam->Cams[cam->ActiveCam].m_vecLastAboveWaterCamPosition = cam->Cams[(cam->ActiveCam+1)%2].m_vecLastAboveWaterCamPosition;
	cam->m_bJust_Switched = true;
	cam->pTargetEntity->RegisterReference(&cam->pTargetEntity);
	cam->Cams[cam->ActiveCam].CamTargetEntity->RegisterReference(&cam->Cams[cam->ActiveCam].CamTargetEntity);
	cam->CarZoomValueSmooth = cam->CarZoomValue;
	cam->m_fPedZoomValueSmooth = cam->m_fPedZoomValue;
}

static void
JumpCutBack(CCamera *cam, int16 ReqMode)
{
	cam->Cams[cam->ActiveCam].Mode = ReqMode;
	cam->m_bJust_Switched = true;
	cam->Cams[cam->ActiveCam].ResetStatics = true;
	cam->Cams[cam->ActiveCam].m_cvecCamFixedModeVector = cam->m_vecFixedModeVector;
	cam->Cams[cam->ActiveCam].CamTargetEntity = cam->pTargetEntity;
	cam->Cams[cam->ActiveCam].m_cvecCamFixedModeSource = cam->m_vecFixedModeSource;
	cam->Cams[cam->ActiveCam].m_cvecCamFixedModeUpOffSet = cam->m_vecFixedModeUpOffSet;
	// PS2 sets this to cam->m_bLookingAtVector
	cam->Cams[cam->ActiveCam].m_bCamLookingAtVector = false;
	cam->Cams[cam->ActiveCam].m_vecLastAboveWaterCamPosition = cam->Cams[(cam->ActiveCam+1)%2].m_vecLastAboveWaterCamPosition;
	cam->m_bRestoreByJumpCut = false;
	cam->Cams[cam->ActiveCam].ResetStatics = true;
	cam->pTargetEntity->RegisterReference(&cam->pTargetEntity);
	cam->Cams[cam->ActiveCam].CamTargetEntity->RegisterReference(&cam->Cams[cam->ActiveCam].CamTargetEntity);
	cam->CarZoomValueSmooth = cam->CarZoomValue;
	cam->m_fPedZoomValueSmooth = cam->m_fPedZoomValue;
	cam->m_uiTransitionState = 0;
	cam->m_vecDoingSpecialInterPolation = false;
}

static bool
IsSeenThroughPlayersEyes(CCamera *cam)
{
	return (cam->Cams[cam->ActiveCam].Mode == CCam::MODE_1STPERSON ||
	       cam->Cams[cam->ActiveCam].Mode == CCam::MODE_SNIPER ||
	       cam->Cams[cam->ActiveCam].Mode == CCam::MODE_M16_1STPERSON ||
	       cam->Cams[cam->ActiveCam].Mode == CCam::MODE_ROCKETLAUNCHER);
}

static bool
MustHidePlayer(CCamera *cam)
{
	return IsSeenThroughPlayersEyes(cam) && cam->pTargetEntity->IsPed() ||
	       cam->Cams[cam->ActiveCam].Mode == CCam::MODE_FLYBY;
}

static void
SetPlayerVisibility(CCamera *cam)
{
	if(MustHidePlayer(cam))
		FindPlayerPed()->bIsVisible = false;
	else
		FindPlayerPed()->bIsVisible = true;
}

static void
SmoothPedZoom(CCamera *cam)
{
	if(cam->m_fPedZoomValueSmooth < cam->m_fPedZoomValue){
		cam->m_fPedZoomValueSmooth += 0.12f * CTimer::GetTimeStep();
		cam->m_fPedZoomValueSmooth = Min(cam->m_fPedZoomValueSmooth, cam->m_fPedZoomValue);
	}else{
		cam->m_fPedZoomValueSmooth -= 0.12f * CTimer::GetTimeStep();
		cam->m_fPedZoomValueSmooth = Max(cam->m_fPedZoomValueSmooth, cam->m_fPedZoomValue);
	}
}

static bool
IsPlacedBehindPlayer(CCamera *cam, int16 ReqMode)
{
	return ReqMode != CCam::MODE_FOLLOWPED &&
			   ReqMode != CCam::MODE_M16_1STPERSON &&
			   ReqMode != CCam::MODE_SNIPER &&
			   ReqMode != CCam::MODE_ROCKETLAUNCHER ||
			   !cam->m_bUseMouse3rdPerson;
}

static void
SwitchToMode(CCamera *cam, int16 ReqMode, bool switchByJumpCut)
{
	if(switchByJumpCut){
		// PS2 just sets m_bCamDirectlyBehind here
		if(!cam->m_bPlayerIsInGarage || cam->m_bJustCameOutOfGarage){
			if(IsPlacedBehindPlayer(cam, ReqMode))
				cam->SetCameraDirectlyBehindForFollowPed_CamOnAString();
		}
		JumpCutToMode(cam, ReqMode);
	}else if(!cam->m_bWaitForInterpolToFinish){
		cam->StartTransition(ReqMode);
		cam->pTargetEntity->RegisterReference(&cam->pTargetEntity);
		cam->Cams[cam->ActiveCam].CamTargetEntity->RegisterReference(&cam->Cams[cam->ActiveCam].CamTargetEntity);
	}
}

static bool
IsFirstPersonOrRunaboutMode(int16 mode)
{
	return mode == CCam::MODE_1STPERSON ||
	       mode == CCam::MODE_SNIPER_RUNABOUT ||
	       mode == CCam::MODE_ROCKETLAUNCHER_RUNABOUT ||
	       mode == CCam::MODE_M16_1STPERSON_RUNABOUT ||
	       mode == CCam::MODE_FIGHT_CAM_RUNABOUT ||
	       mode == CCam::MODE_1STPERSON_RUNABOUT;
}

static bool
NeedsJumpCutToGarage(int16 mode, bool stairs)
{
	return mode == CCam::MODE_SNIPER ||
	       mode == CCam::MODE_HELICANNON_1STPERSON ||
	       mode == CCam::MODE_ROCKETLAUNCHER ||
	       mode == CCam::MODE_M16_1STPERSON ||
	       mode == CCam::MODE_TOP_DOWN_PED ||
	       stairs ||
	       IsFirstPersonOrRunaboutMode(mode);
}

static bool
IsBombShop(CGarage *garage)
{
	return garage->m_eGarageType == GARAGE_BOMBSHOP1 ||
	       garage->m_eGarageType == GARAGE_BOMBSHOP2 ||
	       garage->m_eGarageType == GARAGE_BOMBSHOP3;
}

static void
LeaveGarage(CCamera *cam)
{
	if(cam->m_bPlayerIsInGarage){
		cam->m_bJustCameOutOfGarage = true;
		cam->m_bPlayerIsInGarage = false;
	}
}

static bool
IsPlaceBehindPlayerNeeded(CCamera *cam, int16 ReqMode)
{
	return ReqMode != CCam::MODE_FOLLOWPED &&
	       ReqMode != CCam::MODE_M16_1STPERSON &&
	       ReqMode != CCam::MODE_SNIPER &&
	       ReqMode != CCam::MODE_ROCKETLAUNCHER ||
	       !cam->m_bUseMouse3rdPerson;
}

static void
RestoreByJumpCut(CCamera *cam, int16 &ReqMode)
{
	if(cam->m_bRestoreByJumpCut){
		// PS2 just sets cam->m_bCamDirectlyBehind here
		if(IsPlaceBehindPlayerNeeded(cam, ReqMode))
			cam->SetCameraDirectlyBehindForFollowPed_CamOnAString();

		ReqMode = cam->m_iModeToGoTo;
		JumpCutBack(cam, ReqMode);
	}
}

static void
ChooseModeInVehicleInGarage(CCamera *cam, int16 &ReqMode)
{
	if(CGarages::CameraShouldBeOutside() && cam->m_bGarageFixedCamPositionSet &&
	   (cam->m_bLookingAtPlayer || cam->WhoIsInControlOfTheCamera == CAMCONTROL_OBBE)){
		if(cam->pToGarageWeAreIn){
			ReqMode = CCam::MODE_FIXED;
			cam->m_bPlayerIsInGarage = true;
		}
	}else{
		LeaveGarage(cam);
		ReqMode = CCam::MODE_CAM_ON_A_STRING;
	}
}

static void
UpdateFirstPersonUse(CCamera *cam)
{
	if(CPad::GetPad(0)->LookAroundLeftRight() || CPad::GetPad(0)->LookAroundUpDown()){
		cam->m_uiFirstPersonCamLastInputTime = CTimer::GetTimeInMilliseconds();
		cam->m_bFirstPersonBeingUsed = true;
	}else if(cam->m_bFirstPersonBeingUsed){
		// Or if we want to go back to 3rd person
		if(WantsToLeaveFirstPerson(cam))
			cam->m_bFirstPersonBeingUsed = false;
	}
}

static bool
IsOutsideCamWantedOnFoot(CCamera *cam, bool stairs)
{
	return (CGarages::CameraShouldBeOutside() || stairs) && cam->m_bLookingAtPlayer && cam->m_bGarageFixedCamPositionSet;
}

static void
ChooseModeOnFootInGarage(CCamera *cam, int16 &ReqMode, bool stairs)
{
	if(IsOutsideCamWantedOnFoot(cam, stairs)){
		if(cam->pToGarageWeAreIn || stairs){
			ReqMode = CCam::MODE_FIXED;
			cam->m_bPlayerIsInGarage = true;
		}
	}else{
		LeaveGarage(cam);
		ReqMode = CCam::MODE_FOLLOWPED;
	}
}

static void
RestoreAfterTrain(CCamera *cam)
{
	if(cam->m_bTargetJustBeenOnTrain){
		// Getting off train
		if(!cam->pTargetEntity->IsVehicle() || !((CVehicle*)cam->pTargetEntity)->IsTrain()){
			cam->Restore();
			cam->m_bTargetJustCameOffTrain = true;
			cam->m_bTargetJustBeenOnTrain = false;
			cam->SetWideScreenOff();
		}
	}
}

static void
ControlOnTrain(CCamera *cam)
{
	if(!cam->m_bTargetJustBeenOnTrain){
		cam->m_bInitialNodeFound = false;
		cam->m_bInitialNoNodeStaticsSet = false;
	}
	cam->Process_Train_Camera_Control();
}

static bool
IsTopDownBlocked(int16 ReqMode)
{
	return ReqMode == CCam::MODE_TOPDOWN &&
	       (CCullZones::Cam1stPersonForPlayer() || CCullZones::CamNoRain() || CCullZones::PlayerNoRain());
}

static bool
IsGarageCamPositionNeeded(CCamera *cam)
{
	return !cam->m_bGarageFixedCamPositionSet && cam->m_bLookingAtPlayer ||
	       cam->WhoIsInControlOfTheCamera == CAMCONTROL_OBBE;
}

static bool
IsInterpolationOfScriptStarting(CCamera *cam)
{
	return cam->m_uiTransitionState == 0 && cam->m_bStartInterScript && cam->m_iTypeOfSwitch == INTERPOLATION;
}

static bool
IsInGarageCamZone(CCamera *cam, bool disableGarageCam, bool stairs)
{
	return !disableGarageCam && (CGarages::IsPointInAGarageCameraZone(cam->pTargetEntity->GetPosition()) || stairs);
}

static void
ApplyFirstPersonUse(CCamera *cam, int16 &ReqMode)
{
	if(!FindPlayerPed()->IsPedInControl() || FindPlayerPed()->m_fMoveSpeed > 0.0f)
		cam->m_bFirstPersonBeingUsed = false;
	if(cam->m_bFirstPersonBeingUsed){
		ReqMode = CCam::MODE_1STPERSON;
		CPad::GetPad(0)->SetDisablePlayerControls(PLAYERCONTROL_CAMERA);
	}
}

static void
UpdateCullZoneCheck(CCamera *camera)
{
	camera->m_iZoneCullFrameNumWereAt++;
	if(camera->m_iZoneCullFrameNumWereAt > camera->m_iCheckCullZoneThisNumFrames)
		camera->m_iZoneCullFrameNumWereAt = 1;
	camera->m_bCullZoneChecksOn = camera->m_iZoneCullFrameNumWereAt == camera->m_iCheckCullZoneThisNumFrames;
	if(camera->m_bCullZoneChecksOn)
		camera->m_bFailedCullZoneTestPreviously = CCullZones::CamCloseInForPlayer();
}

static void
SetPedZoom(CCamera *camera)
{
	if(camera->PedZoomIndicator == CAM_ZOOM_1)
		camera->m_fPedZoomValue = 0.25f;
	else if(camera->PedZoomIndicator == CAM_ZOOM_2)
		camera->m_fPedZoomValue = 1.5f;
	else if(camera->PedZoomIndicator == CAM_ZOOM_3)
		camera->m_fPedZoomValue = 2.9f;
}

static void
ShowPlayer(CCamera *camera)
{
	if(camera->m_bLookingAtPlayer){
		CPad::GetPad(0)->SetEnablePlayerControls(PLAYERCONTROL_CAMERA);
		FindPlayerPed()->bIsVisible = true;
	}
}

static bool
HasVehicleFallenIntoWater(CCamera *camera, bool boatTarget)
{
	return camera->Cams[camera->ActiveCam].IsTargetInWater(camera->Cams[camera->ActiveCam].Source) && !boatTarget &&
	       !camera->Cams[camera->ActiveCam].CamTargetEntity->IsPed();
}

static void
SmoothPedZoomTowards(CCamera *cam, float target)
{
	if(cam->m_fPedZoomValueSmooth < target){
		cam->m_fPedZoomValueSmooth += 0.12f * CTimer::GetTimeStep();
		cam->m_fPedZoomValueSmooth = Min(cam->m_fPedZoomValueSmooth, target);
	}else{
		cam->m_fPedZoomValueSmooth -= 0.12f * CTimer::GetTimeStep();
		cam->m_fPedZoomValueSmooth = Max(cam->m_fPedZoomValueSmooth, target);
	}
}

static bool
MayFixCameraForSyphon(CCamera *cam, int16 ReqMode)
{
	return (ReqMode == CCam::MODE_SYPHON_CRIM_IN_FRONT || ReqMode == CCam::MODE_SYPHON) &&
	       (cam->m_uiTransitionState == 0 || cam->Cams[cam->ActiveCam].Mode == CCam::MODE_SPECIAL_FIXED_FOR_SYPHON);
}

static bool
MaySwitchModeAtOnce(CCamera *cam, int16 ReqMode, bool switchByJumpCut)
{
	return (cam->m_uiTransitionState == 0 || switchByJumpCut) && ReqMode != cam->Cams[cam->ActiveCam].Mode;
}

#ifndef PS2_CAM_TRANSITION
static bool
IsMovingToPlayer(CCamera *cam)
{
	return !cam->m_bWaitForInterpolToFinish && cam->m_bLookingAtPlayer && cam->m_uiTransitionState != 0;
}
#endif

#ifndef PS2_CAM_TRANSITION
static bool
IsPlayerTooFarToSyphon(const CVector &playerDist, int16 ReqMode)
{
	return playerDist.Magnitude() > 17.5f &&
	       (ReqMode == CCam::MODE_SYPHON || ReqMode == CCam::MODE_SYPHON_CRIM_IN_FRONT);
}
#endif

static bool
HasFixedCameraNewTarget(CCamera *cam, int16 ReqMode)
{
	return ReqMode == CCam::MODE_FIXED && cam->pTargetEntity != cam->Cams[cam->ActiveCam].CamTargetEntity && cam->m_bPlayerIsInGarage;
}

static void
UpdatePedZoom(CCamera *cam, float CloseInPedHeightTarget)
{
	// Zoom value
	SetPedZoom(cam);

	// Smooth zoom value - ugly code
	if(cam->m_bUseScriptZoomValuePed){
		SmoothPedZoomTowards(cam, cam->m_fPedZoomValueScript);
	}else if(cam->m_bFailedCullZoneTestPreviously){
		static float PedZoomedInVal = 0.5f;
		CloseInPedHeightTarget = 0.7f;
		SmoothPedZoomTowards(cam, PedZoomedInVal);
	}else{
		SmoothPedZoom(cam);
	}

	WellBufferMe(CloseInPedHeightTarget, &cam->Cams[cam->ActiveCam].m_fCloseInPedHeightOffset, &cam->Cams[cam->ActiveCam].m_fCloseInPedHeightOffsetSpeed, 0.1f, 0.025f, false);
}

static bool
IsFirstPersonAllowed(CCamera *cam)
{
	return cam->m_bLookingAtPlayer && cam->pTargetEntity->IsPed() && !cam->m_WideScreenOn && !cam->Cams[0].Using3rdPersonMouseCam()
#ifdef FREE_CAM
	   && !CCamera::bFreeCam
#endif
	       ;
}

static void
UpdateFirstPersonMode(CCamera *cam, int16 &ReqMode)
{
	// Check 1st person mode
	if(IsFirstPersonAllowed(cam)){
		// See if we want to enter first person mode
		UpdateFirstPersonUse(cam);
	}else
		cam->m_bFirstPersonBeingUsed = false;

	ApplyFirstPersonUse(cam, ReqMode);
}

static void
PlaceFixedCamForSniper(CCamera *camera, float fixedModeDist, float camAngle)
{
	// Find position
	CEntity *entity;
	CColPoint colPoint;
	CVector fixedPos = camera->pTargetEntity->GetPosition();
	fixedPos.x += fixedModeDist*Cos(camAngle);
	fixedPos.y += fixedModeDist*Sin(camAngle);
	fixedPos.z += 1.15f;
	if(CWorld::ProcessLineOfSight(camera->pTargetEntity->GetPosition(), fixedPos, colPoint, entity, true, false, false, true, false, true, true))
		camera->SetCamPositionForFixedMode(colPoint.point, CVector(0.0f, 0.0f, 0.0f));
	else
		camera->SetCamPositionForFixedMode(fixedPos, CVector(0.0f, 0.0f, 0.0f));
}

static bool
WantsPreviousCarZoom(CCamera *camera)
{
	return CPad::GetPad(0)->CycleCameraModeUpJustDown() && !CReplay::IsPlayingBack() &&
	       (camera->m_bLookingAtPlayer || camera->WhoIsInControlOfTheCamera == CAMCONTROL_OBBE) &&
	       !camera->m_WideScreenOn;
}

static bool
IsPlayerHittingWithBat(CCamera *cam)
{
	return ((CPed*)cam->pTargetEntity)->GetWeapon()->m_eWeaponType == WEAPONTYPE_BASEBALLBAT &&
	       FindPlayerPed()->GetPedState() == PED_ATTACK && !cam->m_bUseMouse3rdPerson;
}

static bool
IsScriptInterruptingTransition(CCamera *cam)
{
	return cam->m_uiTransitionState != 0 && cam->m_bStartInterScript && cam->m_iTypeOfSwitch == INTERPOLATION;
}

static void
StartTransitionOfScript(CCamera *cam, int16 &ReqMode)
{
	if(IsInterpolationOfScriptStarting(cam)){
		ReqMode = cam->m_iModeToGoTo;
		cam->StartTransition(ReqMode);
		cam->pTargetEntity->RegisterReference(&cam->pTargetEntity);
		cam->Cams[cam->ActiveCam].CamTargetEntity->RegisterReference(&cam->Cams[cam->ActiveCam].CamTargetEntity);
	}else if(IsScriptInterruptingTransition(cam)){
		ReqMode = cam->m_iModeToGoTo;
		cam->StartTransitionWhenNotFinishedInter(ReqMode);
		cam->pTargetEntity->RegisterReference(&cam->pTargetEntity);
		cam->Cams[cam->ActiveCam].CamTargetEntity->RegisterReference(&cam->Cams[cam->ActiveCam].CamTargetEntity);
	}else if(cam->m_bStartInterScript && cam->m_iTypeOfSwitch == JUMP_CUT){
		JumpCutOfScript(cam);
	}
}

static void
StartArrestCam(CCamera *camera, int16 &ReqMode)
{
	if(camera->m_uiTransitionState)
		ReqMode = camera->Cams[camera->ActiveCam].Mode;
	else{
		bool valid;
		if(camera->pTargetEntity->IsPed()){
			// How can this happen if arrest cam is only done in cars?
			camera->Cams[(camera->ActiveCam+1)%2].ResetStatics = true;
			valid = camera->Cams[(camera->ActiveCam+1)%2].ProcessArrestCamOne();
			ReqMode = CCam::MODE_ARRESTCAM_ONE;
		}else{
			camera->Cams[(camera->ActiveCam+1)%2].ResetStatics = true;
			valid = camera->Cams[(camera->ActiveCam+1)%2].ProcessArrestCamTwo();
			ReqMode = CCam::MODE_ARRESTCAM_TWO;
		}
		if(!valid)
			ReqMode = camera->Cams[camera->ActiveCam].Mode;
	}
}

static bool
IsAimingInFirstPerson(CCamera *camera)
{
	return camera->PlayerWeaponMode.Mode == CCam::MODE_SNIPER ||
	       camera->PlayerWeaponMode.Mode == CCam::MODE_ROCKETLAUNCHER ||
	       camera->PlayerWeaponMode.Mode == CCam::MODE_M16_1STPERSON ||
	       camera->PlayerWeaponMode.Mode == CCam::MODE_HELICANNON_1STPERSON ||
	       camera->Cams[camera->ActiveCam].GetWeaponFirstPersonOn();
}

static bool
WantsNextCarZoom(CCamera *cam)
{
	return CPad::GetPad(0)->CycleCameraModeDownJustDown() && !CReplay::IsPlayingBack() &&
	       (cam->m_bLookingAtPlayer || cam->WhoIsInControlOfTheCamera == CAMCONTROL_OBBE) &&
	       !cam->m_WideScreenOn;
}

static bool
IsTargetNearBombShop(CCamera *cam)
{
	return cam->pTargetEntity->GetPosition().x < 83.0f && cam->pTargetEntity->GetPosition().x > 18.0f &&
	       cam->pTargetEntity->GetPosition().y < -305.0f && cam->pTargetEntity->GetPosition().y > -390.0f;
}

static bool
IsBigVehicleInTunnel(CCamera *cam)
{
	return CCullZones::Cam1stPersonForPlayer() &&
	       cam->pTargetEntity->GetColModel()->boundingBox.GetSize().z >= 3.026f &&
	       cam->pToGarageWeAreInForHackAvoidFirstPerson == nil;
}

static bool
IsTargetInFrontOfPlayer(float angleDiff, float playerTargetDist, const CVector &playerToTarget)
{
	return Abs(angleDiff) < HALFPI && playerTargetDist < 3.5f && playerToTarget.z > -1.0f;
}

static bool
NeedsJumpCutForIceCreamVan(CCamera *cam, int16 ReqMode)
{
	return cam->pTargetEntity->IsVehicle() && cam->pTargetEntity->GetModelIndex() == MI_MRWHOOP &&
	       ReqMode != cam->Cams[cam->ActiveCam].Mode;
}

static void
SetTransitionBetaToFollowPed(CCamera *camera)
{
	if(camera->Cams[camera->ActiveCam].Mode == CCam::MODE_TOP_DOWN_PED){
		CVector front = camera->Cams[camera->ActiveCam].Source - FindPlayerPed()->GetPosition();
		front.z = 0.0f;	// missing on PS2
		front.Normalise();
#ifdef FIX_BUGS
		// this is almost as bad as the bugged code
		if(front.x == 0.001f && front.y == 0.001f)
			front.y = 1.0f;
#else
		// someone used = instead of == in the above check by accident
		front.x = 0.001f;
		front.y = 1.0f;
#endif
		camera->Cams[camera->ActiveCam].m_fTransitionBeta = CGeneral::GetATanOfXY(front.x, front.y);
	}else
		camera->Cams[camera->ActiveCam].m_fTransitionBeta = CGeneral::GetATanOfXY(camera->Cams[camera->ActiveCam].Front.x, camera->Cams[camera->ActiveCam].Front.y) + PI;
}

#ifndef PS2_CAM_TRANSITION
static void
WaitIfPlayerIsTooFar(CCamera *camera, int16 ReqMode)
{
	if(IsMovingToPlayer(camera)){
		CVector playerDist;
		playerDist.x = FindPlayerPed()->GetPosition().x - camera->GetPosition().x;
		playerDist.y = FindPlayerPed()->GetPosition().y - camera->GetPosition().y;
		playerDist.z = FindPlayerPed()->GetPosition().z - camera->GetPosition().z;
		// if player is too far away, keep interpolating and don't transition
		if(camera->pTargetEntity && camera->pTargetEntity->IsPed()){
			if(IsPlayerTooFarToSyphon(playerDist, ReqMode))
				camera->m_bWaitForInterpolToFinish = true;
		}
	}
}
#endif

static void
KeepCarZoomInRange(CCamera *cam)
{
	if(!cam->m_bFailedCullZoneTestPreviously){
		if(cam->CarZoomIndicator < CAM_ZOOM_1STPRS) cam->CarZoomIndicator = CAM_ZOOM_CINEMATIC;
		else if(cam->CarZoomIndicator > CAM_ZOOM_CINEMATIC) cam->CarZoomIndicator = CAM_ZOOM_1STPRS;
	}
}

static void
KeepPedZoomInRange(CCamera *cam)
{
	if(cam->PedZoomIndicator < CAM_ZOOM_1) cam->PedZoomIndicator = CAM_ZOOM_TOPDOWN;
	else if(cam->PedZoomIndicator > CAM_ZOOM_TOPDOWN) cam->PedZoomIndicator = CAM_ZOOM_1;
}

static void
CheckFightCam(CCamera *cam, int16 &ReqMode)
{
	if(!cam->m_bFirstPersonBeingUsed){
		if(FindPlayerPed()->GetPedState() == PED_FIGHT && !cam->m_bUseMouse3rdPerson)
			ReqMode = CCam::MODE_FIGHT_CAM;
		if(IsPlayerHittingWithBat(cam))
			ReqMode = CCam::MODE_FIGHT_CAM;
	}
}

static float
FindAngleDiff(float camAngle, float targetAngle)
{
	float angleDiff = camAngle - targetAngle;
	while(angleDiff >= PI) angleDiff -= 2*PI;
	while(angleDiff < -PI) angleDiff += 2*PI;
	return angleDiff;
}

static void
ProcessObbeCam(CCamera *cam, bool &canUseObbeCam, bool &switchByJumpCut)
{
	if(cam->m_bObbeCinematicPedCamOn && canUseObbeCam)
		cam->ProcessObbeCinemaCameraPed();
	else if(cam->m_bObbeCinematicCarCamOn && canUseObbeCam)
		cam->ProcessObbeCinemaCameraCar();
	else{
		if(cam->m_bPlayerIsInGarage && cam->m_bObbeCinematicCarCamOn)
			switchByJumpCut = true;
		canUseObbeCam = false;
		cam->DontProcessObbeCinemaCamera();
	}
}

static void
CheckJumpCutInBombShop(CCamera *cam, int16 ReqMode, bool &switchByJumpCut)
{
	if(cam->m_bPlayerIsInGarage && cam->pToGarageWeAreIn){
		if(IsBombShop(cam->pToGarageWeAreIn)){
			if(NeedsJumpCutForIceCreamVan(cam, ReqMode))
				switchByJumpCut = true;
		}
	}
}

static void
CheckDisabledGarageCam(CCamera *cam, bool &disableGarageCam)
{
	if(cam->Cams[cam->ActiveCam].Using3rdPersonMouseCam() && CCollision::ms_collisionInMemory == LEVEL_COMMERCIAL){
		if(IsTargetNearBombShop(cam))
			disableGarageCam = true;
	}
}

static void
StartTransitionIfAllowed(CCamera *cam, int16 ReqMode)
{
	bool startTransition = true;

	if(ReqMode == CCam::MODE_FIGHT_CAM || cam->Cams[cam->ActiveCam].Mode == CCam::MODE_FIGHT_CAM)
		startTransition = false;
	if(ReqMode == CCam::MODE_FOLLOWPED && cam->Cams[cam->ActiveCam].Mode == CCam::MODE_FIGHT_CAM)
		startTransition = false;

#ifndef PS2_CAM_TRANSITION
	// done in Process on PS2
	WaitIfPlayerIsTooFar(cam, ReqMode);
#endif
	if(cam->m_bWaitForInterpolToFinish)
		startTransition = false;

	if(startTransition){
		cam->StartTransitionWhenNotFinishedInter(ReqMode);
		cam->pTargetEntity->RegisterReference(&cam->pTargetEntity);
		cam->Cams[cam->ActiveCam].CamTargetEntity->RegisterReference(&cam->Cams[cam->ActiveCam].CamTargetEntity);
	}
}

static void
CheckJumpCutToFollowPed(CCamera *cam, bool &switchByJumpCut)
{
	if(NeedsJumpCutToFollowPed(cam->Cams[cam->ActiveCam].Mode)){
		if(!cam->m_bJustCameOutOfGarage){
			if(IsAnyFirstPersonMode(cam->Cams[cam->ActiveCam].Mode)){
				float angle = CGeneral::GetATanOfXY(cam->Cams[cam->ActiveCam].Front.x, cam->Cams[cam->ActiveCam].Front.y) - HALFPI;
				((CPed*)cam->pTargetEntity)->m_fRotationCur = angle;
				((CPed*)cam->pTargetEntity)->m_fRotationDest = angle;
			}
			cam->m_bUseTransitionBeta = true;
			switchByJumpCut = true;
			SetTransitionBetaToFollowPed(cam);
		}
	}
}

static void
ChooseModeOfDeadPlayer(CCamera *cam, int16 &ReqMode)
{
	if(cam->Cams[cam->ActiveCam].Mode == CCam::MODE_PED_DEAD_BABY)
		ReqMode = CCam::MODE_PED_DEAD_BABY;
	else{
		bool foundRoof;
		CVector pos = FindPlayerPed()->GetPosition();
		CWorld::FindRoofZFor3DCoord(pos.x, pos.y, pos.z, &foundRoof);
		if(!foundRoof)
			ReqMode = CCam::MODE_PED_DEAD_BABY;
	}
}

static bool
MayFixCameraOnDeadTarget(CCamera *cam, int16 ReqMode, bool isNear, bool targetDead)
{
	return MayFixCameraForSyphon(cam, ReqMode) && isNear && targetDead;
}

void
CCamera::CamControl(void)
{
	static bool PlaceForFixedWhenSniperFound = false;
	static int16 ReqMode;
	bool disableGarageCam = false;
	bool switchByJumpCut = false;
	bool stairs = false;
	bool boatTarget = false;
	CVector targetPos;
	CVector garageCenter, garageDoorPos1, garageDoorPos2;
	CVector garageCenterToDoor, garageCamPos;
	int whichDoor;

	m_bObbeCinematicPedCamOn = false;
	m_bObbeCinematicCarCamOn = false;
	m_bUseTransitionBeta = false;
	m_bUseSpecialFovTrain = false;
	m_bJustCameOutOfGarage = false;
	m_bTargetJustCameOffTrain = false;
	m_bInATunnelAndABigVehicle = false;

	if(Cams[ActiveCam].CamTargetEntity == nil && pTargetEntity == nil)
		pTargetEntity = PLAYER;

#ifdef PS2_CAM_TRANSITION
	// Stop transition when it's done
	if(m_uiTransitionState != 0)
		if(CTimer::GetTimeInMilliseconds() > m_uiTransitionDuration+m_uiTimeTransitionStart){
			m_uiTransitionState = 0;
			m_vecDoingSpecialInterPolation = false;
			m_bWaitForInterpolToFinish = false;
		}
#endif

	UpdateCullZoneCheck(this);

	ShowPlayer(this);

	if(!CTimer::GetIsPaused()){
		float CloseInCarHeightTarget = 0.0f;
		float CloseInPedHeightTarget = 0.0f;

		RestoreAfterTrain(this);

		// Vehicle target
		if(pTargetEntity->IsVehicle()){
			if(((CVehicle*)pTargetEntity)->IsTrain()){
				ControlOnTrain(this);
			}else{
				if(((CVehicle*)pTargetEntity)->IsBoat())
					boatTarget = true;

				// Change user selected mode
				if(WantsPreviousCarZoom(this))
					CarZoomIndicator--;
				if(WantsNextCarZoom(this))
					CarZoomIndicator++;
				KeepCarZoomInRange(this);

				if(m_bFailedCullZoneTestPreviously)
					if(CarZoomIndicator != CAM_ZOOM_1STPRS && CarZoomIndicator != CAM_ZOOM_TOPDOWN)
						ReqMode = CCam::MODE_CAM_ON_A_STRING;

				switch(((CVehicle*)pTargetEntity)->m_vehType){
				case VEHICLE_TYPE_CAR:
				case VEHICLE_TYPE_BIKE:
					if(CGarages::IsPointInAGarageCameraZone(pTargetEntity->GetPosition())){
						if(IsGarageCamPositionNeeded(this)){
							if(pToGarageWeAreIn){
								float ground;
								bool foundGround;

								// This is all very strange....
								// targetPos = pTargetEntity->GetPosition();	// unused
								if(pToGarageWeAreIn->m_pDoor1){
									whichDoor = 1;
									garageDoorPos1.x = pToGarageWeAreIn->m_fDoor1X;
									garageDoorPos1.y = pToGarageWeAreIn->m_fDoor1Y;
									garageDoorPos1.z = 0.0f;
									// targetPos.z = 0.0f;	// unused
									// (targetPos - doorPos1).Magnitude();	// unused
								}else if(pToGarageWeAreIn->m_pDoor2){
									whichDoor = 2;
#ifdef FIX_BUGS
									garageDoorPos2.x = pToGarageWeAreIn->m_fDoor2X;
									garageDoorPos2.y = pToGarageWeAreIn->m_fDoor2Y;
									garageDoorPos2.z = 0.0f;
#endif
								}else{
									whichDoor = 1;
									garageDoorPos1.x = pTargetEntity->GetPosition().x;
									garageDoorPos1.y = pTargetEntity->GetPosition().y;
#ifdef FIX_BUGS
									garageDoorPos1.z = 0.0f;
#else
									garageDoorPos2.z = 0.0f;
#endif
								}
								garageCenter.x = (pToGarageWeAreIn->m_fX1 + pToGarageWeAreIn->m_fX2)/2.0f;
								garageCenter.y = (pToGarageWeAreIn->m_fY1 + pToGarageWeAreIn->m_fY2)/2.0f;
								garageCenter.z = 0.0f;
								if(whichDoor == 1)
									garageCenterToDoor = garageDoorPos1 - garageCenter;
								else
									garageCenterToDoor = garageDoorPos2 - garageCenter;
								targetPos = pTargetEntity->GetPosition();
								ground = CWorld::FindGroundZFor3DCoord(targetPos.x, targetPos.y, targetPos.z, &foundGround);
								if(!foundGround)
									ground = targetPos.z - 0.2f;
								garageCenterToDoor.z = 0.0f;
								garageCenterToDoor.Normalise();
								if(whichDoor == 1)
									garageCamPos = garageDoorPos1 + 13.0f*garageCenterToDoor;
								else
									garageCamPos = garageDoorPos2 + 13.0f*garageCenterToDoor;
								garageCamPos.z = ground + 3.1f;
								SetCamPositionForFixedMode(garageCamPos, CVector(0.0f, 0.0f, 0.0f));
								m_bGarageFixedCamPositionSet = true;
							}
						}

						ChooseModeInVehicleInGarage(this, ReqMode);
					}else{
						LeaveGarage(this);
						m_bGarageFixedCamPositionSet = false;
						ReqMode = CCam::MODE_CAM_ON_A_STRING;
					}
					break;
				case VEHICLE_TYPE_BOAT:
					ReqMode = CCam::MODE_BEHINDBOAT;
					break;
				default: break;
				}

				// Car zoom value
				if(CarZoomIndicator == CAM_ZOOM_1STPRS && !m_bPlayerIsInGarage){
					CarZoomValue = 0.0f;
					ReqMode = CCam::MODE_1STPERSON;
				}
#ifdef FREE_CAM
				else if (bFreeCam) {
					if (CarZoomIndicator == CAM_ZOOM_1)
						CarZoomValue = ((CVehicle*)pTargetEntity)->IsBoat() ? FREE_BOAT_ZOOM_VALUE_1 : FREE_CAR_ZOOM_VALUE_1;
					else if (CarZoomIndicator == CAM_ZOOM_2)
						CarZoomValue = ((CVehicle*)pTargetEntity)->IsBoat() ? FREE_BOAT_ZOOM_VALUE_2 : FREE_CAR_ZOOM_VALUE_2;
					else if (CarZoomIndicator == CAM_ZOOM_3)
						CarZoomValue = ((CVehicle*)pTargetEntity)->IsBoat() ? FREE_BOAT_ZOOM_VALUE_3 : FREE_CAR_ZOOM_VALUE_3;
				}
#endif
				else if(CarZoomIndicator == CAM_ZOOM_1)
					CarZoomValue = DEFAULT_CAR_ZOOM_VALUE_1;
				else if(CarZoomIndicator == CAM_ZOOM_2)
					CarZoomValue = DEFAULT_CAR_ZOOM_VALUE_2;
				else if(CarZoomIndicator == CAM_ZOOM_3)
					CarZoomValue = DEFAULT_CAR_ZOOM_VALUE_3;

				if(CarZoomIndicator == CAM_ZOOM_TOPDOWN && !m_bPlayerIsInGarage){
					CarZoomValue = 1.0f;
					ReqMode = CCam::MODE_TOPDOWN;
				}

				// Check if we have to go into first person
				if(((CVehicle*)pTargetEntity)->IsCar() && !m_bPlayerIsInGarage){
					if(IsBigVehicleInTunnel(this)){
						ReqMode = CCam::MODE_1STPERSON;
						m_bInATunnelAndABigVehicle = true;
					}
				}
				if(IsTopDownBlocked(ReqMode))
					ReqMode = CCam::MODE_1STPERSON;

				// Smooth zoom value - ugly code
				if(m_bUseScriptZoomValueCar){
					if(CarZoomValueSmooth < m_fCarZoomValueScript){
						CarZoomValueSmooth += 0.12f * CTimer::GetTimeStep();
						CarZoomValueSmooth = Min(CarZoomValueSmooth, m_fCarZoomValueScript);
					}else{
						CarZoomValueSmooth -= 0.12f * CTimer::GetTimeStep();
						CarZoomValueSmooth = Max(CarZoomValueSmooth, m_fCarZoomValueScript);
					}
				}else if(m_bFailedCullZoneTestPreviously){
					CloseInCarHeightTarget = 0.65f;
					if(CarZoomValueSmooth < -0.65f){
						CarZoomValueSmooth += 0.12f * CTimer::GetTimeStep();
						CarZoomValueSmooth = Min(CarZoomValueSmooth, -0.65f);
					}else{
						CarZoomValueSmooth -= 0.12f * CTimer::GetTimeStep();
						CarZoomValueSmooth = Max(CarZoomValueSmooth, -0.65f);
					}
				}else{
					if(CarZoomValueSmooth < CarZoomValue){
						CarZoomValueSmooth += 0.12f * CTimer::GetTimeStep();
						CarZoomValueSmooth = Min(CarZoomValueSmooth, CarZoomValue);
					}else{
						CarZoomValueSmooth -= 0.12f * CTimer::GetTimeStep();
						CarZoomValueSmooth = Max(CarZoomValueSmooth, CarZoomValue);
					}
				}

				WellBufferMe(CloseInCarHeightTarget, &Cams[ActiveCam].m_fCloseInCarHeightOffset, &Cams[ActiveCam].m_fCloseInCarHeightOffsetSpeed, 0.1f, 0.25f, false);

				// Fallen into water
				if(HasVehicleFallenIntoWater(this, boatTarget))
					ReqMode = CCam::MODE_PLAYER_FALLEN_WATER;
			}
		}

		// Ped target
		else if(pTargetEntity->IsPed()){
			// Change user selected mode
			if(WantsNextPedZoom(this)){
#ifdef GTA_PC_CONTROLS
				if(FrontEndMenuManager.m_ControlMethod == CONTROL_STANDARD){
					if(PedZoomIndicator == CAM_ZOOM_TOPDOWN)
						PedZoomIndicator = CAM_ZOOM_1;
					else
						PedZoomIndicator = CAM_ZOOM_TOPDOWN;
				}else
#endif
					PedZoomIndicator--;
			}
			if(WantsNextCarZoom(this) && !m_bFailedCullZoneTestPreviously){
#ifdef GTA_PC_CONTROLS
				if(FrontEndMenuManager.m_ControlMethod == CONTROL_STANDARD){
					if(PedZoomIndicator == CAM_ZOOM_TOPDOWN)
						PedZoomIndicator = CAM_ZOOM_1;
					else
						PedZoomIndicator = CAM_ZOOM_TOPDOWN;
				}else
#endif
					PedZoomIndicator++;
			}
			// disabled obbe's cam here
			KeepPedZoomInRange(this);

			ReqMode = CCam::MODE_FOLLOWPED;

			UpdateFirstPersonMode(this, ReqMode);

			UpdatePedZoom(this, CloseInPedHeightTarget);

			// Check if entering fight cam
			CheckFightCam(this, ReqMode);

			// Garage cam
			if(CCullZones::CamStairsForPlayer() && CCullZones::FindZoneWithStairsAttributeForPlayer())
				stairs = true;
			// Some hack for Mr Whoopee in a bomb shop
			CheckDisabledGarageCam(this, disableGarageCam);
			if(IsInGarageCamZone(this, disableGarageCam, stairs)){
				if(!m_bGarageFixedCamPositionSet && m_bLookingAtPlayer){
					if(pToGarageWeAreIn || stairs){
						float ground;
						bool foundGround;

						if(pToGarageWeAreIn){
							// targetPos = pTargetEntity->GetPosition();	// unused
							if(pToGarageWeAreIn->m_pDoor1){
								whichDoor = 1;
								garageDoorPos1.x = pToGarageWeAreIn->m_fDoor1X;
								garageDoorPos1.y = pToGarageWeAreIn->m_fDoor1Y;
								garageDoorPos1.z = 0.0f;
								// targetPos.z = 0.0f;	// unused
								// (targetPos - doorPos1).Magnitude();	// unused
							}else if(pToGarageWeAreIn->m_pDoor2){
								whichDoor = 2;
#ifdef FIX_BUGS
								garageDoorPos2.x = pToGarageWeAreIn->m_fDoor2X;
								garageDoorPos2.y = pToGarageWeAreIn->m_fDoor2Y;
								garageDoorPos2.z = 0.0f;
#endif
							}else{
								whichDoor = 1;
								garageDoorPos1.x = pTargetEntity->GetPosition().x;
								garageDoorPos1.y = pTargetEntity->GetPosition().y;
#ifdef FIX_BUGS
								garageDoorPos1.z = 0.0f;
#else
								garageDoorPos2.z = 0.0f;
#endif
							}
						}else{
							whichDoor = 1;
							garageDoorPos1 = Cams[ActiveCam].Source;
						}

						if(pToGarageWeAreIn){
							garageCenter.x = (pToGarageWeAreIn->m_fX1 + pToGarageWeAreIn->m_fX2)/2.0f;
							garageCenter.y = (pToGarageWeAreIn->m_fY1 + pToGarageWeAreIn->m_fY2)/2.0f;
							garageCenter.z = 0.0f;
						}else{
							garageDoorPos1.z = 0.0f;
							if(stairs){
								CAttributeZone *az = CCullZones::FindZoneWithStairsAttributeForPlayer();
								garageCenter.x = (az->minx + az->maxx)/2.0f;
								garageCenter.y = (az->miny + az->maxy)/2.0f;
								garageCenter.z = 0.0f;
							}else
								garageCenter = CVector(pTargetEntity->GetPosition().x, pTargetEntity->GetPosition().y, 0.0f);
						}
						if(whichDoor == 1)
							garageCenterToDoor = garageDoorPos1 - garageCenter;
						else
							garageCenterToDoor = garageDoorPos2 - garageCenter;
						targetPos = pTargetEntity->GetPosition();
						ground = CWorld::FindGroundZFor3DCoord(targetPos.x, targetPos.y, targetPos.z, &foundGround);
						if(!foundGround)
							ground = targetPos.z - 0.2f;
						garageCenterToDoor.z = 0.0f;
						garageCenterToDoor.Normalise();
						if(whichDoor == 1){
							if(pToGarageWeAreIn == nil && stairs)
								garageCamPos = garageDoorPos1 + 3.75f*garageCenterToDoor;
							else
								garageCamPos = garageDoorPos1 + 13.0f*garageCenterToDoor;
						}else{
							garageCamPos = garageDoorPos2 + 13.0f*garageCenterToDoor;
						}
						if(PedZoomIndicator == CAM_ZOOM_TOPDOWN && !stairs){
							garageCamPos = garageCenter;
							garageCamPos.z += FindPlayerPed()->GetPosition().z + 2.1f;
							if(pToGarageWeAreIn && garageCamPos.z > pToGarageWeAreIn->m_fX2)	// What?
								garageCamPos.z = pToGarageWeAreIn->m_fX2;
						}else
							garageCamPos.z = ground + 3.1f;
						SetCamPositionForFixedMode(garageCamPos, CVector(0.0f, 0.0f, 0.0f));
						m_bGarageFixedCamPositionSet = true;
					}
				}

				ChooseModeOnFootInGarage(this, ReqMode, stairs);
			}else{
				LeaveGarage(this);
				m_bGarageFixedCamPositionSet = false;
			}

			// Fallen into water
			if(Cams[ActiveCam].IsTargetInWater(Cams[ActiveCam].Source) &&
			   Cams[ActiveCam].CamTargetEntity->IsPed())
				ReqMode = CCam::MODE_PLAYER_FALLEN_WATER;

			// Set top down
			if(IsTopDownPedModeWanted(this))
				ReqMode = CCam::MODE_TOP_DOWN_PED;

			// Weapon mode
			if(!CPad::GetPad(0)->GetTarget() && PlayerWeaponMode.Mode != CCam::MODE_HELICANNON_1STPERSON)
				ClearPlayerWeaponMode();
			if(m_PlayerMode.Mode != CCam::MODE_NONE)
				ReqMode = m_PlayerMode.Mode;
			if(PlayerWeaponMode.Mode != CCam::MODE_NONE && !stairs){
				if(IsAimingInFirstPerson(this)){
					// First person weapon mode
					if(PLAYER->GetPedState() == PED_SEEK_CAR){
						if(ReqMode == CCam::MODE_TOP_DOWN_PED || Cams[ActiveCam].GetWeaponFirstPersonOn())
							ReqMode = PlayerWeaponMode.Mode;
						else
							ReqMode = CCam::MODE_FOLLOWPED;
					}else
						ReqMode = PlayerWeaponMode.Mode;
				}else if(ReqMode != CCam::MODE_TOP_DOWN_PED){
					// Syphon mode
					float playerTargetDist;
					float deadPedDist = 4.0f;
					static float alivePedDist = 2.0f;	// original name lost
					float pedDist;		// actually only used on dead target
					bool targetDead = false;
					float camAngle, targetAngle;
					CVector playerToTarget = m_cvecAimingTargetCoors - pTargetEntity->GetPosition();
					CVector playerToCam = Cams[ActiveCam].Source - pTargetEntity->GetPosition();

					if(PedZoomIndicator == CAM_ZOOM_1)
						deadPedDist = 2.25f;
					if(FindPlayerPed()->m_pPointGunAt){
						// BUG: this need not be a ped!
						if(((CPed*)FindPlayerPed()->m_pPointGunAt)->DyingOrDead()){
							targetDead = true;
							pedDist = deadPedDist;
						}else
							pedDist = alivePedDist;
						playerTargetDist = playerToTarget.Magnitude2D();
						camAngle = CGeneral::GetATanOfXY(playerToCam.x, playerToCam.y);
						targetAngle = CGeneral::GetATanOfXY(playerToTarget.x, playerToTarget.y);
						ReqMode = PlayerWeaponMode.Mode;

						// Check whether to start aiming in crim-in-front mode
						if(Cams[ActiveCam].Mode != CCam::MODE_SYPHON){
							float angleDiff = FindAngleDiff(camAngle, targetAngle);
							if(IsTargetInFrontOfPlayer(angleDiff, playerTargetDist, playerToTarget))
								ReqMode = CCam::MODE_SYPHON_CRIM_IN_FRONT;
						}

						// Check whether to go to special fixed mode
						float fixedModeDist = 0.0f;
						if(MayFixCameraOnDeadTarget(this, ReqMode, playerTargetDist < pedDist, targetDead)){
							if(ReqMode == CCam::MODE_SYPHON_CRIM_IN_FRONT)
								fixedModeDist = 5.0f;
							else
								fixedModeDist = 3.0f;
							ReqMode = CCam::MODE_SPECIAL_FIXED_FOR_SYPHON;
						}
						if(ReqMode == CCam::MODE_SPECIAL_FIXED_FOR_SYPHON){
							if(!PlaceForFixedWhenSniperFound){
								PlaceFixedCamForSniper(this, fixedModeDist, camAngle);
								PlaceForFixedWhenSniperFound = true;
							}
						}else
							PlaceForFixedWhenSniperFound = false;
					}
				}
			}
		}
	}

	m_bIdleOn = false;

	if(DebugCamMode)
		ReqMode = DebugCamMode;


	// Process arrested player
	static int ThePickedArrestMode;
	static int LastPedState;
	bool startArrestCam = false;

	if(LastPedState != PED_ARRESTED && PLAYER->GetPedState() == PED_ARRESTED){
		if(CarZoomIndicator != CAM_ZOOM_1STPRS && pTargetEntity->IsVehicle())
			startArrestCam = true;
	}else
		startArrestCam = false;
	LastPedState = PLAYER->GetPedState();
	if(startArrestCam){
		StartArrestCam(this, ReqMode);
	}
	ThePickedArrestMode = ReqMode;
	if(PLAYER->GetPedState() == PED_ARRESTED)
		ReqMode = ThePickedArrestMode;	// this is rather useless...

	// Process dead player
	if(PLAYER->GetPedState() == PED_DEAD){
		ChooseModeOfDeadPlayer(this, ReqMode);
	}

	// Restore with a jump cut
	RestoreByJumpCut(this, ReqMode);

	if(gbModelViewer)
		ReqMode = CCam::MODE_MODELVIEW;

	// Turn on Obbe's cam
	bool canUseObbeCam = true;
	if(pTargetEntity){
		if(pTargetEntity->IsVehicle()){
			if(CarZoomIndicator == CAM_ZOOM_CINEMATIC)
				m_bObbeCinematicCarCamOn = true;
		}else{
			if(PedZoomIndicator == CAM_ZOOM_CINEMATIC)
				m_bObbeCinematicPedCamOn = true;
		}
	}
	if(IsObbeCamForbidden(this, ReqMode))
		canUseObbeCam = false;

	ProcessObbeCam(this, canUseObbeCam, switchByJumpCut);

	// Start the transition or do a jump cut
	if(m_bLookingAtPlayer){
		// Going into top down modes normally needs a jump cut (but see below)
		if(IsTopDownOrFirstPersonMode(ReqMode)){
			switchByJumpCut = true;
		}
		// Going from top down to vehicle
		else if(ReqMode == CCam::MODE_CAM_ON_A_STRING || ReqMode == CCam::MODE_BEHINDBOAT){
			if(IsTopDownOrFirstPersonMode(Cams[ActiveCam].Mode))
				switchByJumpCut = true;
		}else if(ReqMode == CCam::MODE_FIXED){
			if(Cams[ActiveCam].Mode == CCam::MODE_TOPDOWN)
				switchByJumpCut = true;
		}

		// Top down modes can interpolate between each other
		if(ReqMode == CCam::MODE_TOPDOWN){
			if(Cams[ActiveCam].Mode == CCam::MODE_TOP_DOWN_PED || Cams[ActiveCam].Mode == CCam::MODE_PED_DEAD_BABY)
				switchByJumpCut = false;
		}else if(ReqMode == CCam::MODE_TOP_DOWN_PED){
			if(Cams[ActiveCam].Mode == CCam::MODE_TOPDOWN || Cams[ActiveCam].Mode == CCam::MODE_PED_DEAD_BABY)
				switchByJumpCut = false;
		}

		if(IsFirstPersonOrArrestMode(ReqMode)){
			// Going into any 1st person mode is a jump cut
			if(pTargetEntity->IsPed())
				switchByJumpCut = true;
		}else if(ReqMode == CCam::MODE_FIXED && m_bPlayerIsInGarage){
			// Going from 1st peron mode into garage
			if(NeedsJumpCutToGarage(Cams[ActiveCam].Mode, stairs)){
				if(pTargetEntity && pTargetEntity->IsVehicle())
					switchByJumpCut = true;
			}
		}else if(ReqMode == CCam::MODE_FOLLOWPED){
			CheckJumpCutToFollowPed(this, switchByJumpCut);
		}else if(ReqMode == CCam::MODE_FIGHT_CAM){
			if(Cams[ActiveCam].Mode == CCam::MODE_1STPERSON)
				switchByJumpCut = true;
		}

		if(ReqMode != Cams[ActiveCam].Mode && Cams[ActiveCam].CamTargetEntity == nil)
			switchByJumpCut = true;
		CheckJumpCutInBombShop(this, ReqMode, switchByJumpCut);
#ifdef GTA_SCENE_EDIT
		if(CSceneEdit::m_bEditOn)
			ReqMode = CCam::MODE_EDITOR;
#endif

		if(MaySwitchModeAtOnce(this, ReqMode, switchByJumpCut)){
			SwitchToMode(this, ReqMode, switchByJumpCut);
		}else if(m_uiTransitionState != 0 && ReqMode != Cams[ActiveCam].Mode){
			StartTransitionIfAllowed(this, ReqMode);
		}else if(HasFixedCameraNewTarget(this, ReqMode)){
#ifdef PS2_CAM_TRANSITION
			StartTransitionWhenNotFinishedInter(ReqMode);
#else
			if(m_uiTransitionState != 0)
				StartTransitionWhenNotFinishedInter(ReqMode);
			else
				StartTransition(ReqMode);
#endif
			pTargetEntity->RegisterReference(&pTargetEntity);
			Cams[ActiveCam].CamTargetEntity->RegisterReference(&Cams[ActiveCam].CamTargetEntity);
		}
	}else{
		// not following player
		StartTransitionOfScript(this, ReqMode);
	}

	m_bStartInterScript = false;

	if(Cams[ActiveCam].CamTargetEntity == nil)
		Cams[ActiveCam].CamTargetEntity = pTargetEntity;

	// Ped visibility
	SetPlayerVisibility(this);

	if(!canUseObbeCam && WhoIsInControlOfTheCamera == CAMCONTROL_OBBE)
		Restore();
}
