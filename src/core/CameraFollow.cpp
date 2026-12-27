#include "common.h"

#include "General.h"
#include "Replay.h"
#include "Camera.h"
#include "CameraFollow.h"

/*
 * On PS2 the transition happens between Cams[0] and Cams[1].
 * On PC the whole system has been changed.
 */
static float
FindBetaOffsetOfDoor(int door, float betaOffset)
{
	if(door == CAR_DOOR_LF || door == CAR_DOOR_LR)
		betaOffset = -DEGTORAD(55.0f);
	else if(door == CAR_DOOR_RF || door == CAR_DOOR_RR)
		betaOffset = DEGTORAD(95.0f);
	return betaOffset;
}

static float
FindBetaOffsetToEnterDoor(int door, float betaOffset)
{
	if(door == CAR_DOOR_LF || door == CAR_DOOR_LR)
		betaOffset = -DEGTORAD(57.0f);
	else if(door == CAR_DOOR_RF || door == CAR_DOOR_RR)
		betaOffset = DEGTORAD(57.0f);
	return betaOffset;
}

static float
FindBetaOfCarOfPed(CPed *ped, float camBeta)
{
	if(ped->m_carInObjective)
		return CGeneral::GetATanOfXY(ped->m_carInObjective->GetForward().x, ped->m_carInObjective->GetForward().y);
	else
		return camBeta;
}

static float
FindAngleBetween(float targetBeta, float camBeta)
{
	float deltaBeta = targetBeta - camBeta;
	while(deltaBeta >= PI) deltaBeta -= 2*PI;
	while(deltaBeta < -PI) deltaBeta += 2*PI;
	return Abs(deltaBeta);
}

static float
FindBetaOffsetToEnterDoorUpsideDown(int door, float betaOffset)
{
	if(door == CAR_DOOR_RF || door == CAR_DOOR_RR)
		betaOffset = -DEGTORAD(57.0f);
	else if(door == CAR_DOOR_LF || door == CAR_DOOR_LR)
		betaOffset = DEGTORAD(57.0f);
	return betaOffset;
}

static bool
IsCarInObjectiveUpright(CPed *ped)
{
	return ped->m_carInObjective &&
	       ped->m_carInObjective->GetForward().x == 0.0f &&
	       ped->m_carInObjective->GetForward().y == 0.0f;
}

static void
TurnWithCamOutOfGarage(CCamera *camera)
{
	if(camera->m_bJustCameOutOfGarage){
		camera->m_bUseTransitionBeta = true;
/*
		// weird logic...
		if(CMenuManager::m_ControlMethod == CONTROL_CLASSIC)
			camera->Cams[camera->ActiveCam].m_fTransitionBeta = CGeneral::GetATanOfXY(camera->Cams[camera->ActiveCam].Front.x, camera->Cams[camera->ActiveCam].Front.y) + PI;
		else if(camera->Cams[camera->ActiveCam].Front.x != 0.0f && camera->Cams[camera->ActiveCam].Front.y != 0.0f)	// && is wrong here
			camera->Cams[camera->ActiveCam].m_fTransitionBeta = CGeneral::GetATanOfXY(camera->Cams[camera->ActiveCam].Front.x, camera->Cams[camera->ActiveCam].Front.y) + PI;
		else
			camera->Cams[camera->ActiveCam].m_fTransitionBeta = 0.0f;
*/
		// this is better:
		if(camera->Cams[camera->ActiveCam].Front.x != 0.0f || camera->Cams[camera->ActiveCam].Front.y != 0.0f)
#ifdef PS2_CAM_TRANSITION
			camera->Cams[camera->ActiveCam].m_fTransitionBeta = CGeneral::GetATanOfXY(camera->Cams[(camera->ActiveCam+1)%2].Front.x, camera->Cams[(camera->ActiveCam+1)%2].Front.y) + PI;
#else
			camera->Cams[camera->ActiveCam].m_fTransitionBeta = CGeneral::GetATanOfXY(camera->Cams[camera->ActiveCam].Front.x, camera->Cams[camera->ActiveCam].Front.y) + PI;
#endif
		else
			camera->Cams[camera->ActiveCam].m_fTransitionBeta = 0.0f;
	}
}

static void
TurnIfDoorIsFar(CVehicle *vehicle, int door, float offset, float &betaOffset)
{
	if(vehicle->IsUpsideDown()){
		if(door == CAR_DOOR_LF || door == CAR_DOOR_LR)	// BUG: game checks LF twice
			betaOffset = offset;
	}else{
		if(door == CAR_DOOR_RF || door == CAR_DOOR_RR)
			betaOffset = offset;
	}
}

static void
FindBetaOffsetFromBehind(CCamera *camera, int door, float &betaOffset)
{
	if(((CPed*)camera->pTargetEntity)->m_carInObjective){
		TurnIfDoorIsFar(((CPed*)camera->pTargetEntity)->m_carInObjective, door, -DEGTORAD(95.0f), betaOffset);
	}
}

static void
FindBetaOffsetFromFront(CCamera *camera, int door, float &betaOffset)
{
	if(((CPed*)camera->pTargetEntity)->m_carInObjective){
		if(((CPed*)camera->pTargetEntity)->m_carInObjective->IsUpsideDown()){
			if(door == CAR_DOOR_RF || door == CAR_DOOR_RR)
				betaOffset = -DEGTORAD(55.0f);
			else if(door == CAR_DOOR_LF || door == CAR_DOOR_LR)
				betaOffset = DEGTORAD(95.0f);
		}else{
			betaOffset = FindBetaOffsetOfDoor(door, betaOffset);
		}
	}
}

void
FollowPed(CCamera *camera)
{
	float betaOffset, targetBeta, camBeta, deltaBeta;
	int door;
	bool vehicleVertical;

	// Getting out of vehicle normally
	betaOffset = DEGTORAD(55.0f);
#ifdef PS2_CAM_TRANSITION
	camera->Cams[camera->ActiveCam].Source = camera->Cams[(camera->ActiveCam+1)%2].Source;
#endif
	TurnWithCamOutOfGarage(camera);
	if(camera->m_bTargetJustCameOffTrain)
		camera->m_bCamDirectlyInFront = true;
#ifdef PS2_CAM_TRANSITION
	if(camera->Cams[(camera->ActiveCam+1)%2].Mode != CCam::MODE_CAM_ON_A_STRING)
#else
	if(camera->Cams[camera->ActiveCam].Mode != CCam::MODE_CAM_ON_A_STRING)
#endif
		return;
	camera->m_bUseTransitionBeta = true;
	vehicleVertical = false;
	if(IsCarInObjectiveUpright((CPed*)camera->pTargetEntity))
		vehicleVertical = true;
	if(vehicleVertical){
		camera->Cams[camera->ActiveCam].m_fTransitionBeta = 0.0f;
		return;
	}
#ifdef PS2_CAM_TRANSITION
	camBeta = CGeneral::GetATanOfXY(camera->Cams[(camera->ActiveCam+1)%2].Front.x, camera->Cams[(camera->ActiveCam+1)%2].Front.y);
#else
	camBeta = CGeneral::GetATanOfXY(camera->Cams[camera->ActiveCam].Front.x, camera->Cams[camera->ActiveCam].Front.y);
#endif
	targetBeta = FindBetaOfCarOfPed((CPed*)camera->pTargetEntity, camBeta);
	deltaBeta = FindAngleBetween(targetBeta, camBeta);

	door = FindPlayerPed()->m_vehDoor;
	if(deltaBeta > HALFPI){
		FindBetaOffsetFromBehind(camera, door, betaOffset);
		camera->Cams[camera->ActiveCam].m_fTransitionBeta = targetBeta + betaOffset;
	}else{
		FindBetaOffsetFromFront(camera, door, betaOffset);
		camera->Cams[camera->ActiveCam].m_fTransitionBeta = targetBeta + betaOffset + PI;
	}
}

static void
FindBetaOffsetToEnterFromFront(CCamera *camera, int door, float &betaOffset)
{
	TurnIfDoorIsFar((CVehicle*)camera->pTargetEntity, door, -DEGTORAD(57.0f), betaOffset);
}

static void
FindBetaOffsetToEnterFromBehind(CCamera *camera, int door, float &betaOffset)
{
	if(((CVehicle*)camera->pTargetEntity)->IsUpsideDown()){
		betaOffset = FindBetaOffsetToEnterDoorUpsideDown(door, betaOffset);
	}else{
		betaOffset = FindBetaOffsetToEnterDoor(door, betaOffset);
	}
}

void
FollowVehicle(CCamera *camera, bool &switchFromFixed)
{
	float betaOffset, targetBeta, camBeta, deltaBeta;
	int door;

	// Get into vehicle
	betaOffset = DEGTORAD(57.0f);
#ifdef PS2_CAM_TRANSITION
	camera->Cams[camera->ActiveCam].Source = camera->Cams[(camera->ActiveCam+1)%2].Source;
#endif
	if(!camera->m_bLookingAtPlayer || camera->m_bJustCameOutOfGarage)
		return;
	camera->m_bUseTransitionBeta = true;
	targetBeta = CGeneral::GetATanOfXY(camera->pTargetEntity->GetForward().x, camera->pTargetEntity->GetForward().y);
#ifdef PS2_CAM_TRANSITION
	camBeta = CGeneral::GetATanOfXY(camera->Cams[(camera->ActiveCam+1)%2].Front.x, camera->Cams[(camera->ActiveCam+1)%2].Front.y);
#else
	camBeta = CGeneral::GetATanOfXY(camera->Cams[camera->ActiveCam].Front.x, camera->Cams[camera->ActiveCam].Front.y);
#endif
	deltaBeta = FindAngleBetween(targetBeta, camBeta);
#ifndef PS2_CAM_TRANSITION
	switchFromFixed = camera->Cams[camera->ActiveCam].Mode == CCam::MODE_FIXED;
	if(switchFromFixed){
		camera->Cams[camera->ActiveCam].m_fTransitionBeta = CGeneral::GetATanOfXY(camera->Cams[camera->ActiveCam].Front.x, camera->Cams[camera->ActiveCam].Front.y);
		return;
	}
#endif

	door = FindPlayerPed()->m_vehDoor;
	if(deltaBeta > HALFPI){
		FindBetaOffsetToEnterFromFront(camera, door, betaOffset);
		camera->Cams[camera->ActiveCam].m_fTransitionBeta = targetBeta + betaOffset + PI;
	}else{
		FindBetaOffsetToEnterFromBehind(camera, door, betaOffset);
		camera->Cams[camera->ActiveCam].m_fTransitionBeta = targetBeta + betaOffset;
	}
}
