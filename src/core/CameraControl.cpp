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
#include "CameraControlGarage.h"
#include "CameraControlOnFoot.h"

#define PLAYER (CWorld::Players[CWorld::PlayerInFocus].m_pPed)

static bool
IsAimingInFirstPerson(CCamera *camera)
{
	return camera->PlayerWeaponMode.Mode == CCam::MODE_SNIPER ||
	       camera->PlayerWeaponMode.Mode == CCam::MODE_ROCKETLAUNCHER ||
	       camera->PlayerWeaponMode.Mode == CCam::MODE_M16_1STPERSON ||
	       camera->PlayerWeaponMode.Mode == CCam::MODE_HELICANNON_1STPERSON ||
	       camera->Cams[camera->ActiveCam].GetWeaponFirstPersonOn();
}

static void
ControlGarageCamOnFoot(CCamera *cam, int16 &ReqMode, bool stairs, bool &disableGarageCam)
{
	CheckDisabledGarageCam(cam, disableGarageCam);
	if(IsInGarageCamZone(cam, disableGarageCam, stairs)){
		if(!cam->m_bGarageFixedCamPositionSet && cam->m_bLookingAtPlayer){
			if(cam->pToGarageWeAreIn || stairs){
				FixCameraInGarageOnFoot(cam, stairs);
			}
		}

		ChooseModeOnFootInGarage(cam, ReqMode, stairs);
	}else{
		LeaveGarage(cam);
		cam->m_bGarageFixedCamPositionSet = false;
	}
}

static void
CheckJumpCuts(CCamera *cam, int16 ReqMode, bool stairs, bool &switchByJumpCut)
{
	// Going into top down modes normally needs a jump cut (but see below)
	CheckJumpCutToMode(cam, ReqMode, switchByJumpCut);

	// Top down modes can interpolate between each other
	InterpolateBetweenTopDownModes(cam, ReqMode, switchByJumpCut);

	CheckJumpCutToTarget(cam, ReqMode, stairs, switchByJumpCut);

	if(ReqMode != cam->Cams[cam->ActiveCam].Mode && cam->Cams[cam->ActiveCam].CamTargetEntity == nil)
		switchByJumpCut = true;
	CheckJumpCutInBombShop(cam, ReqMode, switchByJumpCut);
}

static void
StartTransitionToNewTarget(CCamera *cam, int16 ReqMode)
{
#ifdef PS2_CAM_TRANSITION
	cam->StartTransitionWhenNotFinishedInter(ReqMode);
#else
	if(cam->m_uiTransitionState != 0)
		cam->StartTransitionWhenNotFinishedInter(ReqMode);
	else
		cam->StartTransition(ReqMode);
#endif
	cam->pTargetEntity->RegisterReference(&cam->pTargetEntity);
	cam->Cams[cam->ActiveCam].CamTargetEntity->RegisterReference(&cam->Cams[cam->ActiveCam].CamTargetEntity);
}

#ifdef PS2_CAM_TRANSITION
static void
StopFinishedTransition(CCamera *cam)
{
	if(cam->m_uiTransitionState != 0)
		if(CTimer::GetTimeInMilliseconds() > cam->m_uiTransitionDuration+cam->m_uiTimeTransitionStart){
			cam->m_uiTransitionState = 0;
			cam->m_vecDoingSpecialInterPolation = false;
			cam->m_bWaitForInterpolToFinish = false;
		}
}
#endif

static void
ChooseModeByVehicleType(CCamera *cam, int16 &ReqMode)
{
	switch(((CVehicle*)cam->pTargetEntity)->m_vehType){
	case VEHICLE_TYPE_CAR:
	case VEHICLE_TYPE_BIKE:
		if(CGarages::IsPointInAGarageCameraZone(cam->pTargetEntity->GetPosition())){
			if(IsGarageCamPositionNeeded(cam)){
				if(cam->pToGarageWeAreIn){
					FixCameraInGarageInCar(cam);
				}
			}

			ChooseModeInVehicleInGarage(cam, ReqMode);
		}else{
			LeaveGarage(cam);
			cam->m_bGarageFixedCamPositionSet = false;
			ReqMode = CCam::MODE_CAM_ON_A_STRING;
		}
		break;
	case VEHICLE_TYPE_BOAT:
		ReqMode = CCam::MODE_BEHINDBOAT;
		break;
	default: break;
	}
}

static void
ChooseModeForWeapon(CCamera *cam, int16 &ReqMode, bool stairs, bool &PlaceForFixedWhenSniperFound)
{
	if(cam->PlayerWeaponMode.Mode != CCam::MODE_NONE && !stairs){
		if(IsAimingInFirstPerson(cam)){
			// First person weapon mode
			ChooseFirstPersonWeaponMode(cam, ReqMode);
		}else if(ReqMode != CCam::MODE_TOP_DOWN_PED){
			ChooseModeWhenAimingAtTarget(cam, ReqMode, PlaceForFixedWhenSniperFound);
		}
	}
}

static void
StartTransitionOrJumpCut(CCamera *cam, int16 ReqMode, bool switchByJumpCut)
{
	if(MaySwitchModeAtOnce(cam, ReqMode, switchByJumpCut)){
		SwitchToMode(cam, ReqMode, switchByJumpCut);
	}else if(cam->m_uiTransitionState != 0 && ReqMode != cam->Cams[cam->ActiveCam].Mode){
		StartTransitionIfAllowed(cam, ReqMode);
	}else if(HasFixedCameraNewTarget(cam, ReqMode)){
		StartTransitionToNewTarget(cam, ReqMode);
	}
}

static void
ControlOnRoadOrWater(CCamera *cam, int16 &ReqMode)
{
	float CloseInCarHeightTarget = 0.0f;
	bool boatTarget = false;

	if(((CVehicle*)cam->pTargetEntity)->IsBoat())
		boatTarget = true;

	// Change user selected mode
	ChangeCarZoom(cam);

	KeepCarCamOnString(cam, ReqMode);

	ChooseModeByVehicleType(cam, ReqMode);

	// Car zoom value
	ChooseCarZoomValue(cam, ReqMode);

	ChooseModeByCarZoom(cam, ReqMode);

	// Smooth zoom value - ugly code
	SmoothZoomOfCar(cam, CloseInCarHeightTarget);

	WellBufferMe(CloseInCarHeightTarget, &cam->Cams[cam->ActiveCam].m_fCloseInCarHeightOffset, &cam->Cams[cam->ActiveCam].m_fCloseInCarHeightOffsetSpeed, 0.1f, 0.25f, false);

	// Fallen into water
	if(HasVehicleFallenIntoWater(cam, boatTarget))
		ReqMode = CCam::MODE_PLAYER_FALLEN_WATER;
}

static void
ControlOnFoot(CCamera *cam, int16 &ReqMode, bool &stairs, bool &PlaceForFixedWhenSniperFound)
{
	float CloseInPedHeightTarget = 0.0f;
	bool disableGarageCam = false;

	// Change user selected mode
	ChangePedZoom(cam);
	// disabled obbe's cam here
	KeepPedZoomInRange(cam);

	ReqMode = CCam::MODE_FOLLOWPED;

	UpdateFirstPersonMode(cam, ReqMode);

	UpdatePedZoom(cam, CloseInPedHeightTarget);

	// Check if entering fight cam
	CheckFightCam(cam, ReqMode);

	// Garage cam
	if(CCullZones::CamStairsForPlayer() && CCullZones::FindZoneWithStairsAttributeForPlayer())
		stairs = true;
	// Some hack for Mr Whoopee in a bomb shop
	ControlGarageCamOnFoot(cam, ReqMode, stairs, disableGarageCam);

	// Fallen into water
	ChooseModeOfPedByPlace(cam, ReqMode);

	// Weapon mode
	ChooseModeOfPlayer(cam, ReqMode);
	ChooseModeForWeapon(cam, ReqMode, stairs, PlaceForFixedWhenSniperFound);
}

void
CCamera::CamControl(void)
{
	static bool PlaceForFixedWhenSniperFound = false;
	static int16 ReqMode;
	bool switchByJumpCut = false;
	bool stairs = false;

	ResetFlagsOfFrame(this);

	if(Cams[ActiveCam].CamTargetEntity == nil && pTargetEntity == nil)
		pTargetEntity = PLAYER;

#ifdef PS2_CAM_TRANSITION
	// Stop transition when it's done
	StopFinishedTransition(this);
#endif

	UpdateCullZoneCheck(this);

	ShowPlayer(this);

	if(!CTimer::GetIsPaused()){
		RestoreAfterTrain(this);

		// Vehicle target
		if(pTargetEntity->IsVehicle()){
			if(((CVehicle*)pTargetEntity)->IsTrain()){
				ControlOnTrain(this);
			}else{
				ControlOnRoadOrWater(this, ReqMode);
			}
		}

		// Ped target
		else if(pTargetEntity->IsPed()){
			ControlOnFoot(this, ReqMode, stairs, PlaceForFixedWhenSniperFound);
		}
	}

	m_bIdleOn = false;

	if(DebugCamMode)
		ReqMode = DebugCamMode;


	ChooseModeOfArrestedPlayer(this, ReqMode);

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
	TurnOnObbeCam(this);
	if(IsObbeCamForbidden(this, ReqMode))
		canUseObbeCam = false;

	ProcessObbeCam(this, canUseObbeCam, switchByJumpCut);

	// Start the transition or do a jump cut
	if(m_bLookingAtPlayer){
		CheckJumpCuts(this, ReqMode, stairs, switchByJumpCut);
#ifdef GTA_SCENE_EDIT
		if(CSceneEdit::m_bEditOn)
			ReqMode = CCam::MODE_EDITOR;
#endif

		StartTransitionOrJumpCut(this, ReqMode, switchByJumpCut);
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
