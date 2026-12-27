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
#include "CameraControlHelpers.h"
#include "CameraControlModes.h"

#define PLAYER (CWorld::Players[CWorld::PlayerInFocus].m_pPed)

static void
SmoothCarZoom(CCamera *cam, float zoomValue)
{
	if(cam->CarZoomValueSmooth < zoomValue){
		cam->CarZoomValueSmooth += 0.12f * CTimer::GetTimeStep();
		cam->CarZoomValueSmooth = Min(cam->CarZoomValueSmooth, zoomValue);
	}else{
		cam->CarZoomValueSmooth -= 0.12f * CTimer::GetTimeStep();
		cam->CarZoomValueSmooth = Max(cam->CarZoomValueSmooth, zoomValue);
	}
}

#ifdef FREE_CAM
static void
SetFreeCamZoomValue(CCamera *cam)
{
	if (cam->CarZoomIndicator == CAM_ZOOM_1)
		cam->CarZoomValue = ((CVehicle*)cam->pTargetEntity)->IsBoat() ? FREE_BOAT_ZOOM_VALUE_1 : FREE_CAR_ZOOM_VALUE_1;
	else if (cam->CarZoomIndicator == CAM_ZOOM_2)
		cam->CarZoomValue = ((CVehicle*)cam->pTargetEntity)->IsBoat() ? FREE_BOAT_ZOOM_VALUE_2 : FREE_CAR_ZOOM_VALUE_2;
	else if (cam->CarZoomIndicator == CAM_ZOOM_3)
		cam->CarZoomValue = ((CVehicle*)cam->pTargetEntity)->IsBoat() ? FREE_BOAT_ZOOM_VALUE_3 : FREE_CAR_ZOOM_VALUE_3;
}
#endif

static void
GoIntoFirstPersonInTunnel(CCamera *cam, int16 &ReqMode)
{
	if(IsBigVehicleInTunnel(cam)){
		ReqMode = CCam::MODE_1STPERSON;
		cam->m_bInATunnelAndABigVehicle = true;
	}
}

void
CheckJumpCutToMode(CCamera *cam, int16 ReqMode, bool &switchByJumpCut)
{
	if(IsTopDownOrFirstPersonMode(ReqMode)){
		switchByJumpCut = true;
	}
	// Going from top down to vehicle
	else if(ReqMode == CCam::MODE_CAM_ON_A_STRING || ReqMode == CCam::MODE_BEHINDBOAT){
		if(IsTopDownOrFirstPersonMode(cam->Cams[cam->ActiveCam].Mode))
			switchByJumpCut = true;
	}else if(ReqMode == CCam::MODE_FIXED){
		if(cam->Cams[cam->ActiveCam].Mode == CCam::MODE_TOPDOWN)
			switchByJumpCut = true;
	}
}

void
InterpolateBetweenTopDownModes(CCamera *cam, int16 ReqMode, bool &switchByJumpCut)
{
	if(ReqMode == CCam::MODE_TOPDOWN){
		if(cam->Cams[cam->ActiveCam].Mode == CCam::MODE_TOP_DOWN_PED || cam->Cams[cam->ActiveCam].Mode == CCam::MODE_PED_DEAD_BABY)
			switchByJumpCut = false;
	}else if(ReqMode == CCam::MODE_TOP_DOWN_PED){
		if(cam->Cams[cam->ActiveCam].Mode == CCam::MODE_TOPDOWN || cam->Cams[cam->ActiveCam].Mode == CCam::MODE_PED_DEAD_BABY)
			switchByJumpCut = false;
	}
}

void
CheckJumpCutToTarget(CCamera *cam, int16 ReqMode, bool stairs, bool &switchByJumpCut)
{
	if(IsFirstPersonOrArrestMode(ReqMode)){
		// Going into any 1st person mode is a jump cut
		if(cam->pTargetEntity->IsPed())
			switchByJumpCut = true;
	}else if(ReqMode == CCam::MODE_FIXED && cam->m_bPlayerIsInGarage){
		// Going from 1st peron mode into garage
		if(NeedsJumpCutToGarage(cam->Cams[cam->ActiveCam].Mode, stairs)){
			if(cam->pTargetEntity && cam->pTargetEntity->IsVehicle())
				switchByJumpCut = true;
		}
	}else if(ReqMode == CCam::MODE_FOLLOWPED){
		CheckJumpCutToFollowPed(cam, switchByJumpCut);
	}else if(ReqMode == CCam::MODE_FIGHT_CAM){
		if(cam->Cams[cam->ActiveCam].Mode == CCam::MODE_1STPERSON)
			switchByJumpCut = true;
	}
}

void
TurnOnObbeCam(CCamera *cam)
{
	if(cam->pTargetEntity){
		if(cam->pTargetEntity->IsVehicle()){
			if(cam->CarZoomIndicator == CAM_ZOOM_CINEMATIC)
				cam->m_bObbeCinematicCarCamOn = true;
		}else{
			if(cam->PedZoomIndicator == CAM_ZOOM_CINEMATIC)
				cam->m_bObbeCinematicPedCamOn = true;
		}
	}
}

void
ResetFlagsOfFrame(CCamera *cam)
{
	cam->m_bObbeCinematicPedCamOn = false;
	cam->m_bObbeCinematicCarCamOn = false;
	cam->m_bUseTransitionBeta = false;
	cam->m_bUseSpecialFovTrain = false;
	cam->m_bJustCameOutOfGarage = false;
	cam->m_bTargetJustCameOffTrain = false;
	cam->m_bInATunnelAndABigVehicle = false;
}

void
ChangeCarZoom(CCamera *cam)
{
	if(WantsPreviousCarZoom(cam))
		cam->CarZoomIndicator--;
	if(WantsNextCarZoom(cam))
		cam->CarZoomIndicator++;
	KeepCarZoomInRange(cam);
}

void
SmoothZoomOfCar(CCamera *cam, float &CloseInCarHeightTarget)
{
	if(cam->m_bUseScriptZoomValueCar){
		SmoothCarZoom(cam, cam->m_fCarZoomValueScript);
	}else if(cam->m_bFailedCullZoneTestPreviously){
		CloseInCarHeightTarget = 0.65f;
		SmoothCarZoom(cam, -0.65f);
	}else{
		SmoothCarZoom(cam, cam->CarZoomValue);
	}
}

void
ChooseModeByCarZoom(CCamera *cam, int16 &ReqMode)
{
	if(cam->CarZoomIndicator == CAM_ZOOM_TOPDOWN && !cam->m_bPlayerIsInGarage){
		cam->CarZoomValue = 1.0f;
		ReqMode = CCam::MODE_TOPDOWN;
	}

	// Check if we have to go into first person
	if(((CVehicle*)cam->pTargetEntity)->IsCar() && !cam->m_bPlayerIsInGarage){
		GoIntoFirstPersonInTunnel(cam, ReqMode);
	}
	if(IsTopDownBlocked(ReqMode))
		ReqMode = CCam::MODE_1STPERSON;
}

void
ChooseModeOfPedByPlace(CCamera *cam, int16 &ReqMode)
{
	if(cam->Cams[cam->ActiveCam].IsTargetInWater(cam->Cams[cam->ActiveCam].Source) &&
	   cam->Cams[cam->ActiveCam].CamTargetEntity->IsPed())
		ReqMode = CCam::MODE_PLAYER_FALLEN_WATER;

	// Set top down
	if(IsTopDownPedModeWanted(cam))
		ReqMode = CCam::MODE_TOP_DOWN_PED;
}

void
ChooseModeOfPlayer(CCamera *cam, int16 &ReqMode)
{
	if(!CPad::GetPad(0)->GetTarget() && cam->PlayerWeaponMode.Mode != CCam::MODE_HELICANNON_1STPERSON)
		cam->ClearPlayerWeaponMode();
	if(cam->m_PlayerMode.Mode != CCam::MODE_NONE)
		ReqMode = cam->m_PlayerMode.Mode;
}

void
FixCameraForSyphon(int16 &ReqMode, float &fixedModeDist)
{
	if(ReqMode == CCam::MODE_SYPHON_CRIM_IN_FRONT)
		fixedModeDist = 5.0f;
	else
		fixedModeDist = 3.0f;
	ReqMode = CCam::MODE_SPECIAL_FIXED_FOR_SYPHON;
}

void
PlaceFixedCamOnce(CCamera *cam, float fixedModeDist, float camAngle, bool &PlaceForFixedWhenSniperFound)
{
	if(!PlaceForFixedWhenSniperFound){
		PlaceFixedCamForSniper(cam, fixedModeDist, camAngle);
		PlaceForFixedWhenSniperFound = true;
	}
}

void
CheckArrestOfPlayer(CCamera *cam, int LastPedState, bool &startArrestCam)
{
	if(LastPedState != PED_ARRESTED && PLAYER->GetPedState() == PED_ARRESTED){
		if(cam->CarZoomIndicator != CAM_ZOOM_1STPRS && cam->pTargetEntity->IsVehicle())
			startArrestCam = true;
	}else
		startArrestCam = false;
}

void
KeepCarCamOnString(CCamera *cam, int16 &ReqMode)
{
	if(cam->m_bFailedCullZoneTestPreviously)
		if(cam->CarZoomIndicator != CAM_ZOOM_1STPRS && cam->CarZoomIndicator != CAM_ZOOM_TOPDOWN)
			ReqMode = CCam::MODE_CAM_ON_A_STRING;
}

void
ChooseCarZoomValue(CCamera *cam, int16 &ReqMode)
{
	if(cam->CarZoomIndicator == CAM_ZOOM_1STPRS && !cam->m_bPlayerIsInGarage){
		cam->CarZoomValue = 0.0f;
		ReqMode = CCam::MODE_1STPERSON;
	}
#ifdef FREE_CAM
	else if (cam->bFreeCam) {
		SetFreeCamZoomValue(cam);
	}
#endif
	else if(cam->CarZoomIndicator == CAM_ZOOM_1)
		cam->CarZoomValue = DEFAULT_CAR_ZOOM_VALUE_1;
	else if(cam->CarZoomIndicator == CAM_ZOOM_2)
		cam->CarZoomValue = DEFAULT_CAR_ZOOM_VALUE_2;
	else if(cam->CarZoomIndicator == CAM_ZOOM_3)
		cam->CarZoomValue = DEFAULT_CAR_ZOOM_VALUE_3;
}

#ifdef GTA_PC_CONTROLS
void
ToggleTopDownZoomOfPed(CCamera *cam)
{
	if(cam->PedZoomIndicator == CAM_ZOOM_TOPDOWN)
		cam->PedZoomIndicator = CAM_ZOOM_1;
	else
		cam->PedZoomIndicator = CAM_ZOOM_TOPDOWN;
}
#endif
