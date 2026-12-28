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

static void
CheckJumpCutToVehicle(CCamera *cam, bool &switchByJumpCut)
{
	if(IsTopDownOrFirstPersonMode(cam->Cams[cam->ActiveCam].Mode))
		switchByJumpCut = true;
}

void
CheckJumpCutToMode(CCamera *cam, int16 ReqMode, bool &switchByJumpCut)
{
	if(IsTopDownOrFirstPersonMode(ReqMode)){
		switchByJumpCut = true;
	}
	// Going from top down to vehicle
	else if(ReqMode == CCam::MODE_CAM_ON_A_STRING || ReqMode == CCam::MODE_BEHINDBOAT){
		CheckJumpCutToVehicle(cam, switchByJumpCut);
	}else if(ReqMode == CCam::MODE_FIXED){
		if(cam->Cams[cam->ActiveCam].Mode == CCam::MODE_TOPDOWN)
			switchByJumpCut = true;
	}
}

static void
CheckJumpCutToGarage(CCamera *cam, bool stairs, bool &switchByJumpCut)
{
	if(NeedsJumpCutToGarage(cam->Cams[cam->ActiveCam].Mode, stairs)){
		if(cam->pTargetEntity && cam->pTargetEntity->IsVehicle())
			switchByJumpCut = true;
	}
}

static void
CheckJumpCutToFirstPerson(CCamera *cam, bool &switchByJumpCut)
{
	// Going into any 1st person mode is a jump cut
	if(cam->pTargetEntity->IsPed())
		switchByJumpCut = true;
}

void
CheckJumpCutToTarget(CCamera *cam, int16 ReqMode, bool stairs, bool &switchByJumpCut)
{
	if(IsFirstPersonOrArrestMode(ReqMode)){
		CheckJumpCutToFirstPerson(cam, switchByJumpCut);
	}else if(ReqMode == CCam::MODE_FIXED && cam->m_bPlayerIsInGarage){
		// Going from 1st peron mode into garage
		CheckJumpCutToGarage(cam, stairs, switchByJumpCut);
	}else if(ReqMode == CCam::MODE_FOLLOWPED){
		CheckJumpCutToFollowPed(cam, switchByJumpCut);
	}else if(ReqMode == CCam::MODE_FIGHT_CAM){
		if(cam->Cams[cam->ActiveCam].Mode == CCam::MODE_1STPERSON)
			switchByJumpCut = true;
	}
}
