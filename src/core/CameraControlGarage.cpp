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

static void
FindCenterOfGarage(CCamera *cam, bool stairs, CVector &garageDoorPos1, CVector &garageCenter)
{
	if(cam->pToGarageWeAreIn){
		garageCenter.x = (cam->pToGarageWeAreIn->m_fX1 + cam->pToGarageWeAreIn->m_fX2)/2.0f;
		garageCenter.y = (cam->pToGarageWeAreIn->m_fY1 + cam->pToGarageWeAreIn->m_fY2)/2.0f;
		garageCenter.z = 0.0f;
	}else{
		garageDoorPos1.z = 0.0f;
		if(stairs){
			CAttributeZone *az = CCullZones::FindZoneWithStairsAttributeForPlayer();
			garageCenter.x = (az->minx + az->maxx)/2.0f;
			garageCenter.y = (az->miny + az->maxy)/2.0f;
			garageCenter.z = 0.0f;
		}else
			garageCenter = CVector(cam->pTargetEntity->GetPosition().x, cam->pTargetEntity->GetPosition().y, 0.0f);
	}
}

static void
FindDoorOfGarage(CCamera *cam, int &whichDoor, CVector &garageDoorPos1, CVector &garageDoorPos2)
{
	if(cam->pToGarageWeAreIn->m_pDoor1){
		whichDoor = 1;
		garageDoorPos1.x = cam->pToGarageWeAreIn->m_fDoor1X;
		garageDoorPos1.y = cam->pToGarageWeAreIn->m_fDoor1Y;
		garageDoorPos1.z = 0.0f;
		// targetPos.z = 0.0f;	// unused
		// (targetPos - doorPos1).Magnitude();	// unused
	}else if(cam->pToGarageWeAreIn->m_pDoor2){
		whichDoor = 2;
#ifdef FIX_BUGS
		garageDoorPos2.x = cam->pToGarageWeAreIn->m_fDoor2X;
		garageDoorPos2.y = cam->pToGarageWeAreIn->m_fDoor2Y;
		garageDoorPos2.z = 0.0f;
#endif
	}else{
		whichDoor = 1;
		garageDoorPos1.x = cam->pTargetEntity->GetPosition().x;
		garageDoorPos1.y = cam->pTargetEntity->GetPosition().y;
#ifdef FIX_BUGS
		garageDoorPos1.z = 0.0f;
#else
		garageDoorPos2.z = 0.0f;
#endif
	}
}

static void
LimitHeightInGarage(CCamera *cam, CVector &garageCamPos)
{
	if(cam->pToGarageWeAreIn && garageCamPos.z > cam->pToGarageWeAreIn->m_fX2)	// What?
		garageCamPos.z = cam->pToGarageWeAreIn->m_fX2;
}

static float
FindGroundInGarage(const CVector &targetPos)
{
	float ground;
	bool foundGround;

	ground = CWorld::FindGroundZFor3DCoord(targetPos.x, targetPos.y, targetPos.z, &foundGround);
	if(!foundGround)
		ground = targetPos.z - 0.2f;
	return ground;
}

void
FixCameraInGarageOnFoot(CCamera *cam, bool stairs)
{
	CVector targetPos;
	CVector garageCenter, garageDoorPos1, garageDoorPos2;
	CVector garageCenterToDoor, garageCamPos;
	int whichDoor;
	float ground;

	if(cam->pToGarageWeAreIn){
		// targetPos = cam->pTargetEntity->GetPosition();	// unused
		FindDoorOfGarage(cam, whichDoor, garageDoorPos1, garageDoorPos2);
	}else{
		whichDoor = 1;
		garageDoorPos1 = cam->Cams[cam->ActiveCam].Source;
	}

	FindCenterOfGarage(cam, stairs, garageDoorPos1, garageCenter);
	if(whichDoor == 1)
		garageCenterToDoor = garageDoorPos1 - garageCenter;
	else
		garageCenterToDoor = garageDoorPos2 - garageCenter;
	targetPos = cam->pTargetEntity->GetPosition();
	ground = FindGroundInGarage(targetPos);
	garageCenterToDoor.z = 0.0f;
	garageCenterToDoor.Normalise();
	if(whichDoor == 1){
		if(cam->pToGarageWeAreIn == nil && stairs)
			garageCamPos = garageDoorPos1 + 3.75f*garageCenterToDoor;
		else
			garageCamPos = garageDoorPos1 + 13.0f*garageCenterToDoor;
	}else{
		garageCamPos = garageDoorPos2 + 13.0f*garageCenterToDoor;
	}
	if(cam->PedZoomIndicator == CAM_ZOOM_TOPDOWN && !stairs){
		garageCamPos = garageCenter;
		garageCamPos.z += FindPlayerPed()->GetPosition().z + 2.1f;
		LimitHeightInGarage(cam, garageCamPos);
	}else
		garageCamPos.z = ground + 3.1f;
	cam->SetCamPositionForFixedMode(garageCamPos, CVector(0.0f, 0.0f, 0.0f));
	cam->m_bGarageFixedCamPositionSet = true;
}

void
FixCameraInGarageInCar(CCamera *cam)
{
	CVector targetPos;
	CVector garageCenter, garageDoorPos1, garageDoorPos2;
	CVector garageCenterToDoor, garageCamPos;
	int whichDoor;
	float ground;
	bool foundGround;

	// This is all very strange....
	// targetPos = cam->pTargetEntity->GetPosition();	// unused
	if(cam->pToGarageWeAreIn->m_pDoor1){
		whichDoor = 1;
		garageDoorPos1.x = cam->pToGarageWeAreIn->m_fDoor1X;
		garageDoorPos1.y = cam->pToGarageWeAreIn->m_fDoor1Y;
		garageDoorPos1.z = 0.0f;
		// targetPos.z = 0.0f;	// unused
		// (targetPos - doorPos1).Magnitude();	// unused
	}else if(cam->pToGarageWeAreIn->m_pDoor2){
		whichDoor = 2;
#ifdef FIX_BUGS
		garageDoorPos2.x = cam->pToGarageWeAreIn->m_fDoor2X;
		garageDoorPos2.y = cam->pToGarageWeAreIn->m_fDoor2Y;
		garageDoorPos2.z = 0.0f;
#endif
	}else{
		whichDoor = 1;
		garageDoorPos1.x = cam->pTargetEntity->GetPosition().x;
		garageDoorPos1.y = cam->pTargetEntity->GetPosition().y;
#ifdef FIX_BUGS
		garageDoorPos1.z = 0.0f;
#else
		garageDoorPos2.z = 0.0f;
#endif
	}
	garageCenter.x = (cam->pToGarageWeAreIn->m_fX1 + cam->pToGarageWeAreIn->m_fX2)/2.0f;
	garageCenter.y = (cam->pToGarageWeAreIn->m_fY1 + cam->pToGarageWeAreIn->m_fY2)/2.0f;
	garageCenter.z = 0.0f;
	if(whichDoor == 1)
		garageCenterToDoor = garageDoorPos1 - garageCenter;
	else
		garageCenterToDoor = garageDoorPos2 - garageCenter;
	targetPos = cam->pTargetEntity->GetPosition();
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
	cam->SetCamPositionForFixedMode(garageCamPos, CVector(0.0f, 0.0f, 0.0f));
	cam->m_bGarageFixedCamPositionSet = true;
}
