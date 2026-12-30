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

static void
CheckTrainCamNode(CCamera *camera, CTrain *target, bool &found, uint32 &node)
{
	if(target->IsWithinArea({ camera->m_arrTrainCamNode[node].m_cvecMinPointInRange.x,
	                        camera->m_arrTrainCamNode[node].m_cvecMinPointInRange.y,
	                        camera->m_arrTrainCamNode[node].m_cvecMinPointInRange.z,
	                        camera->m_arrTrainCamNode[node].m_cvecMaxPointInRange.x,
	                        camera->m_arrTrainCamNode[node].m_cvecMaxPointInRange.y,
	                        camera->m_arrTrainCamNode[node].m_cvecMaxPointInRange.z })){
		camera->m_iCurrentTrainCamNode = node;
		found = true;
	}
	node++;
	if(node >= camera->m_uiNumberOfTrainCamNodes)
		node = 0;
}

static void
LoadNodesOfTrainLine(CCamera *camera, CTrain *target, bool &OKtoGoBackToNodeCam)
{
	if(target->m_nTrackId == TRACK_ELTRAIN && !camera->m_bAboveGroundTrainNodesLoaded){
		camera->m_bAboveGroundTrainNodesLoaded = true;
		camera->m_bBelowGroundTrainNodesLoaded = false;
		camera->LoadTrainCamNodes("Train");
		camera->m_uiTimeLastChange = CTimer::GetTimeInMilliseconds();
		OKtoGoBackToNodeCam = true;
		camera->m_iCurrentTrainCamNode = 0;
	}
	if(target->m_nTrackId == TRACK_SUBWAY && !camera->m_bBelowGroundTrainNodesLoaded){
		camera->m_bBelowGroundTrainNodesLoaded = true;
		camera->m_bAboveGroundTrainNodesLoaded = false;
		camera->LoadTrainCamNodes("Train2");
		camera->m_uiTimeLastChange = CTimer::GetTimeInMilliseconds();
		OKtoGoBackToNodeCam = true;
		camera->m_iCurrentTrainCamNode = 0;
	}
}

static void
ReturnCamToPlayer(CCamera *camera, CTrain *target)
{
	camera->TakeControl(FindPlayerPed(), CCam::MODE_FOLLOWPED, JUMP_CUT, CAMCONTROL_SCRIPT);
	if(target->Doors[0].IsFullyOpen())
		camera->SetWideScreenOff();
}

static bool
LooksAtTrain(CCamera *camera)
{
	return camera->m_arrTrainCamNode[camera->m_iCurrentTrainCamNode].m_cvecPointToLookAt.x == 999.0f &&
		camera->m_arrTrainCamNode[camera->m_iCurrentTrainCamNode].m_cvecPointToLookAt.y == 999.0f &&
		camera->m_arrTrainCamNode[camera->m_iCurrentTrainCamNode].m_cvecPointToLookAt.z == 999.0f;
}

static void
ShowTrainFromNode(CCamera *camera, CTrain *target)
{
	camera->SetCamPositionForFixedMode(camera->m_arrTrainCamNode[camera->m_iCurrentTrainCamNode].m_cvecCamPosition, CVector(0.0f, 0.0f, 0.0f));
	if(LooksAtTrain(camera))
		camera->TakeControl(target, CCam::MODE_FIXED, JUMP_CUT, CAMCONTROL_SCRIPT);
	else
		camera->TakeControlNoEntity(camera->m_arrTrainCamNode[camera->m_iCurrentTrainCamNode].m_cvecPointToLookAt, JUMP_CUT, CAMCONTROL_SCRIPT);
	RwCameraSetNearClipPlane(Scene.camera, camera->m_arrTrainCamNode[camera->m_iCurrentTrainCamNode].m_fNearClip);
}

static void
ShowTrainUntilItStops(CCamera *camera, CTrain *target)
{
	if(DotProduct(((CTrain*)camera->pTargetEntity)->GetMoveSpeed(), camera->pTargetEntity->GetForward()) < 0.001f){
		ReturnCamToPlayer(camera, target);
	}else{
		ShowTrainFromNode(camera, target);
	}
}

void
CCamera::Process_Train_Camera_Control(void)
{
	bool found = false;
	CTrain *target = (CTrain*)pTargetEntity;
	m_bUseSpecialFovTrain = true;
	static bool OKtoGoBackToNodeCam = true;	// only ever set to true
	uint32 i;

	LoadNodesOfTrainLine(this, target, OKtoGoBackToNodeCam);

	m_bTargetJustBeenOnTrain = true;
	uint32 node = m_iCurrentTrainCamNode;
	for(i = 0; i < m_uiNumberOfTrainCamNodes && !found; i++){
		CheckTrainCamNode(this, target, found, node);
	}
#ifdef FIX_BUGS
	// Not really a bug but be nice and respect the debug mode
	if(DebugCamMode){
		TakeControl(target, DebugCamMode, JUMP_CUT, CAMCONTROL_SCRIPT);
		return;
	}
#endif

	if(found){
		SetWideScreenOn();
		ShowTrainUntilItStops(this, target);
	}else{
		if(DotProduct(((CTrain*)pTargetEntity)->GetMoveSpeed(), pTargetEntity->GetForward()) < 0.001f){
			ReturnCamToPlayer(this, target);
		}
	}
}
