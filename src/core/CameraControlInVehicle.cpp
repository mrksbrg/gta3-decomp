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

static void
ControlGarageCamInCar(CCamera *cam, int16 &ReqMode)
{
	if(IsGarageCamPositionNeeded(cam)){
		if(cam->pToGarageWeAreIn){
			FixCameraInGarageInCar(cam);
		}
	}

	ChooseModeInVehicleInGarage(cam, ReqMode);
}

static void
ChooseModeByVehicleType(CCamera *cam, int16 &ReqMode)
{
	switch(((CVehicle*)cam->pTargetEntity)->m_vehType){
	case VEHICLE_TYPE_CAR:
	case VEHICLE_TYPE_BIKE:
		if(CGarages::IsPointInAGarageCameraZone(cam->pTargetEntity->GetPosition())){
			ControlGarageCamInCar(cam, ReqMode);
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

void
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

	WellBufferMe(CloseInCarHeightTarget, { &cam->Cams[cam->ActiveCam].m_fCloseInCarHeightOffset, &cam->Cams[cam->ActiveCam].m_fCloseInCarHeightOffsetSpeed }, { 0.1f, 0.25f }, false);

	// Fallen into water
	if(HasVehicleFallenIntoWater(cam, boatTarget))
		ReqMode = CCam::MODE_PLAYER_FALLEN_WATER;
}
