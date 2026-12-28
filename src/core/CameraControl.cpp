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
#include "CameraControlInVehicle.h"
#include "CameraControlTransition.h"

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

static void
ControlByTarget(CCamera *cam, int16 &ReqMode, bool &stairs, bool &PlaceForFixedWhenSniperFound)
{
	// Vehicle target
	if(cam->pTargetEntity->IsVehicle()){
		if(((CVehicle*)cam->pTargetEntity)->IsTrain()){
			ControlOnTrain(cam);
		}else{
			ControlOnRoadOrWater(cam, ReqMode);
		}
	}

	// Ped target
	else if(cam->pTargetEntity->IsPed()){
		ControlOnFoot(cam, ReqMode, stairs, PlaceForFixedWhenSniperFound);
	}
}

static void
TargetPlayerIfNoTarget(CCamera *cam)
{
	if(cam->Cams[cam->ActiveCam].CamTargetEntity == nil && cam->pTargetEntity == nil)
		cam->pTargetEntity = PLAYER;
}

static void
KeepTargetOfActiveCam(CCamera *cam)
{
	if(cam->Cams[cam->ActiveCam].CamTargetEntity == nil)
		cam->Cams[cam->ActiveCam].CamTargetEntity = cam->pTargetEntity;
}

static void
CheckDeadPlayer(CCamera *cam, int16 &ReqMode)
{
	if(PLAYER->GetPedState() == PED_DEAD){
		ChooseModeOfDeadPlayer(cam, ReqMode);
	}
}

static void
FollowPlayer(CCamera *cam, int16 &ReqMode, bool stairs, bool &switchByJumpCut)
{
	CheckJumpCuts(cam, ReqMode, stairs, switchByJumpCut);
#ifdef GTA_SCENE_EDIT
	if(CSceneEdit::m_bEditOn)
		ReqMode = CCam::MODE_EDITOR;
#endif

	StartTransitionOrJumpCut(cam, ReqMode, switchByJumpCut);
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

void
CCamera::CamControl(void)
{
	static bool PlaceForFixedWhenSniperFound = false;
	static int16 ReqMode;
	bool switchByJumpCut = false;
	bool stairs = false;

	ResetFlagsOfFrame(this);

	TargetPlayerIfNoTarget(this);

#ifdef PS2_CAM_TRANSITION
	// Stop transition when it's done
	StopFinishedTransition(this);
#endif

	UpdateCullZoneCheck(this);

	ShowPlayer(this);

	if(!CTimer::GetIsPaused()){
		RestoreAfterTrain(this);

		ControlByTarget(this, ReqMode, stairs, PlaceForFixedWhenSniperFound);
	}

	m_bIdleOn = false;

	if(DebugCamMode)
		ReqMode = DebugCamMode;


	ChooseModeOfArrestedPlayer(this, ReqMode);

	// Process dead player
	CheckDeadPlayer(this, ReqMode);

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
		FollowPlayer(this, ReqMode, stairs, switchByJumpCut);
	}else{
		// not following player
		StartTransitionOfScript(this, ReqMode);
	}

	m_bStartInterScript = false;

	KeepTargetOfActiveCam(this);

	// Ped visibility
	SetPlayerVisibility(this);

	if(!canUseObbeCam && WhoIsInControlOfTheCamera == CAMCONTROL_OBBE)
		Restore();
}
