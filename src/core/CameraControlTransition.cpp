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

void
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

void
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
