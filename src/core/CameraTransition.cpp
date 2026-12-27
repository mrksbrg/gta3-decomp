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

static bool
IsWeaponCamActive(CCamera *camera)
{
	return camera->Cams[camera->ActiveCam].Mode == CCam::MODE_SNIPER ||
		camera->Cams[camera->ActiveCam].Mode == CCam::MODE_ROCKETLAUNCHER ||
		camera->Cams[camera->ActiveCam].Mode == CCam::MODE_M16_1STPERSON;
}

static bool
IsRunaboutOrHelicannonCamActive(CCamera *camera)
{
	return camera->Cams[camera->ActiveCam].Mode == CCam::MODE_SNIPER_RUNABOUT ||
		camera->Cams[camera->ActiveCam].Mode == CCam::MODE_ROCKETLAUNCHER_RUNABOUT ||
		camera->Cams[camera->ActiveCam].Mode == CCam::MODE_M16_1STPERSON_RUNABOUT ||
		camera->Cams[camera->ActiveCam].Mode == CCam::MODE_FIGHT_CAM_RUNABOUT ||
		camera->Cams[camera->ActiveCam].Mode == CCam::MODE_HELICANNON_1STPERSON ||
		camera->Cams[camera->ActiveCam].Mode == CCam::MODE_1STPERSON_RUNABOUT;
}

static bool
IsFirstPersonCamActive(CCamera *camera)
{
	return IsWeaponCamActive(camera) || IsRunaboutOrHelicannonCamActive(camera);
}

static void
TurnPedWithCamera(CCamera *camera)
{
	camera->m_bUseTransitionBeta = false;

	if(IsFirstPersonCamActive(camera) &&
	   camera->pTargetEntity->IsPed()){
		float angle = CGeneral::GetATanOfXY(camera->Cams[camera->ActiveCam].Front.x, camera->Cams[camera->ActiveCam].Front.y) - HALFPI;
		((CPed*)camera->pTargetEntity)->m_fRotationCur = angle;
		((CPed*)camera->pTargetEntity)->m_fRotationDest = angle;
	}
}

static bool
IsRunaboutMode(int16 newMode)
{
	return newMode == CCam::MODE_SNIPER_RUNABOUT ||
		newMode == CCam::MODE_ROCKETLAUNCHER_RUNABOUT ||
		newMode == CCam::MODE_1STPERSON_RUNABOUT ||
		newMode == CCam::MODE_M16_1STPERSON_RUNABOUT ||
		newMode == CCam::MODE_FIGHT_CAM_RUNABOUT;
}

static bool
IsFirstPersonMode(int16 newMode)
{
	return newMode == CCam::MODE_SNIPER ||
		newMode == CCam::MODE_ROCKETLAUNCHER ||
		newMode == CCam::MODE_M16_1STPERSON ||
		IsRunaboutMode(newMode) ||
		newMode == CCam::MODE_HELICANNON_1STPERSON;
}

static void
SetFixedModeOfCam(CCamera *camera, int16 newMode)
{
	camera->Cams[camera->ActiveCam].m_cvecCamFixedModeVector = camera->m_vecFixedModeVector;
	camera->Cams[camera->ActiveCam].CamTargetEntity = camera->pTargetEntity;
	camera->Cams[camera->ActiveCam].m_cvecCamFixedModeSource = camera->m_vecFixedModeSource;
	camera->Cams[camera->ActiveCam].m_cvecCamFixedModeUpOffSet = camera->m_vecFixedModeUpOffSet;
	camera->Cams[camera->ActiveCam].m_bCamLookingAtVector = camera->m_bLookingAtVector;

	if(IsFirstPersonMode(newMode))
		camera->Cams[camera->ActiveCam].Alpha = 0.0f;
}

static bool
IsFollowPedMode(int16 newMode)
{
	return newMode == CCam::MODE_SYPHON_CRIM_IN_FRONT ||
		newMode == CCam::MODE_FOLLOWPED ||
		newMode == CCam::MODE_SYPHON ||
		newMode == CCam::MODE_SPECIAL_FIXED_FOR_SYPHON;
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

static bool
IsFollowOrSyphonCamActive(CCamera *camera)
{
	return camera->Cams[camera->ActiveCam].Mode == CCam::MODE_SYPHON_CRIM_IN_FRONT ||
		camera->Cams[camera->ActiveCam].Mode == CCam::MODE_FOLLOWPED ||
		camera->Cams[camera->ActiveCam].Mode == CCam::MODE_SYPHON ||
		camera->Cams[camera->ActiveCam].Mode == CCam::MODE_SPECIAL_FIXED_FOR_SYPHON;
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

static void
FaceSameWayAsPlayer(CCamera *camera)
{
	if(FindPlayerVehicle())
		camera->Cams[camera->ActiveCam].Beta = Atan2(FindPlayerVehicle()->GetForward().x, FindPlayerVehicle()->GetForward().y);
	else
		camera->Cams[camera->ActiveCam].Beta = Atan2(PLAYER->GetForward().x, PLAYER->GetForward().y);
}

#ifndef PS2_CAM_TRANSITION
static void
SetStartOfInterpolation(CCamera *camera)
{
	if(camera->m_vecDoingSpecialInterPolation){
		camera->m_cvecStartingSourceForInterPol = camera->SourceDuringInter;
		camera->m_cvecStartingTargetForInterPol = camera->TargetDuringInter;
		camera->m_cvecStartingUpForInterPol = camera->UpDuringInter;
		camera->m_fStartingAlphaForInterPol = camera->m_fAlphaDuringInterPol;
		camera->m_fStartingBetaForInterPol = camera->m_fBetaDuringInterPol;
	}else{
		camera->m_cvecStartingSourceForInterPol = camera->Cams[camera->ActiveCam].Source;
		camera->m_cvecStartingTargetForInterPol = camera->Cams[camera->ActiveCam].m_cvecTargetCoorsForFudgeInter;
		camera->m_cvecStartingUpForInterPol = camera->Cams[camera->ActiveCam].Up;
		camera->m_fStartingAlphaForInterPol = camera->Cams[camera->ActiveCam].m_fTrueAlpha;
		camera->m_fStartingBetaForInterPol = camera->Cams[camera->ActiveCam].m_fTrueBeta;
	}
}

static void
UseScriptInterpolation(CCamera *camera)
{
	if(!camera->m_bLookingAtPlayer && camera->m_bScriptParametersSetForInterPol){
		camera->m_fFractionInterToStopMoving = camera->m_fScriptPercentageInterToStopMoving;
		camera->m_fFractionInterToStopCatchUp = camera->m_fScriptPercentageInterToCatchUp;
		camera->m_uiTransitionDuration = camera->m_fScriptTimeForInterPolation;
	}
}
#endif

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
FindBetaOffsetFromBehind(CCamera *camera, int door, float &betaOffset)
{
	if(((CPed*)camera->pTargetEntity)->m_carInObjective){
		if(((CPed*)camera->pTargetEntity)->m_carInObjective->IsUpsideDown()){
			if(door == CAR_DOOR_LF || door == CAR_DOOR_LR)
				betaOffset = -DEGTORAD(95.0f);
		}else{
			if(door == CAR_DOOR_RF || door == CAR_DOOR_RR)
				betaOffset = -DEGTORAD(95.0f);
		}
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

static void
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
	if(((CVehicle*)camera->pTargetEntity)->IsUpsideDown()){
		if(door == CAR_DOOR_LF || door == CAR_DOOR_LR)	// BUG: game checks LF twice
			betaOffset = -DEGTORAD(57.0f);
	}else{
		if(door == CAR_DOOR_RF || door == CAR_DOOR_RR)
			betaOffset = -DEGTORAD(57.0f);
	}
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

static void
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

static bool
IsVehicleMode(int16 newMode)
{
	return newMode == CCam::MODE_CAM_ON_A_STRING || newMode == CCam::MODE_BEHINDBOAT;
}

static void
NoteSwitchFrom1stPerson(CCamera *camera, int16 newMode, bool &switch1stPersonToVehicle)
{
	switch(camera->Cams[camera->ActiveCam].Mode)
	case CCam::MODE_SNIPER_RUNABOUT:
	case CCam::MODE_ROCKETLAUNCHER_RUNABOUT:
	case CCam::MODE_1STPERSON_RUNABOUT:
	case CCam::MODE_M16_1STPERSON_RUNABOUT:
	case CCam::MODE_FIGHT_CAM_RUNABOUT:
		if(IsVehicleMode(newMode))
			switch1stPersonToVehicle = true;
}

#ifndef PS2_CAM_TRANSITION
static void
NoteSwitchFromFollowCam(CCamera *camera, int16 newMode, bool &switchPedToCar)
{
	camera->m_bItsOkToLookJustAtThePlayer = false;
	camera->m_fFractionInterToStopMoving = 0.25f;
	camera->m_fFractionInterToStopCatchUp = 0.75f;

	if(IsFollowOrSyphonCamActive(camera)){
		if(IsFollowPedMode(newMode))
			camera->m_bItsOkToLookJustAtThePlayer = true;
		if(newMode == CCam::MODE_CAM_ON_A_STRING)
			switchPedToCar = true;
	}
}
#endif

static bool
IsSyphonTurningAround(CCamera *camera, int16 newMode)
{
	return camera->Cams[camera->ActiveCam].Mode == CCam::MODE_SYPHON_CRIM_IN_FRONT && newMode == CCam::MODE_SYPHON;
}

static bool
IsFightOver(CCamera *camera, int16 newMode)
{
	return camera->Cams[camera->ActiveCam].Mode == CCam::MODE_FIGHT_CAM && newMode == CCam::MODE_FOLLOWPED;
}

static void
PrepareCamForMode(CCamera *camera, int16 newMode, bool &switchFromFixed)
{
	switch(newMode){
	case CCam::MODE_BEHINDCAR:
#ifdef PS2_CAM_TRANSITION
		camera->Cams[camera->ActiveCam].Source = camera->Cams[(camera->ActiveCam+1)%2].Source;
		camera->Cams[camera->ActiveCam].Beta = camera->Cams[(camera->ActiveCam+1)%2].Beta;
#endif
		camera->Cams[camera->ActiveCam].BetaSpeed = 0.0f;
		break;

	case CCam::MODE_BEHINDBOAT:
#ifdef PS2_CAM_TRANSITION
		camera->Cams[camera->ActiveCam].Source = camera->Cams[(camera->ActiveCam+1)%2].Source;
		camera->Cams[camera->ActiveCam].Beta = camera->Cams[(camera->ActiveCam+1)%2].Beta;
#endif
		camera->Cams[camera->ActiveCam].BetaSpeed = 0.0f;
		break;

	case CCam::MODE_FOLLOWPED:
		FollowPed(camera);
		break;

	case CCam::MODE_SNIPER:
	case CCam::MODE_ROCKETLAUNCHER:
	case CCam::MODE_M16_1STPERSON:
	case CCam::MODE_SNIPER_RUNABOUT:
	case CCam::MODE_ROCKETLAUNCHER_RUNABOUT:
	case CCam::MODE_1STPERSON_RUNABOUT:
	case CCam::MODE_M16_1STPERSON_RUNABOUT:
	case CCam::MODE_FIGHT_CAM_RUNABOUT:
	case CCam::MODE_HELICANNON_1STPERSON:
		FaceSameWayAsPlayer(camera);
		break;

	case CCam::MODE_SYPHON:
#ifdef PS2_CAM_TRANSITION
		camera->Cams[camera->ActiveCam].Beta = camera->Cams[(camera->ActiveCam+1)%2].Beta;
		camera->Cams[camera->ActiveCam].Source = camera->Cams[(camera->ActiveCam+1)%2].Source;
#endif
		camera->Cams[camera->ActiveCam].Alpha = 0.0f;
		camera->Cams[camera->ActiveCam].AlphaSpeed = 0.0f;
		break;

	case CCam::MODE_CAM_ON_A_STRING:
		FollowVehicle(camera, switchFromFixed);
		break;

	case CCam::MODE_PED_DEAD_BABY:
#ifdef PS2_CAM_TRANSITION
		camera->Cams[camera->ActiveCam].Source = camera->Cams[(camera->ActiveCam+1)%2].Source;
#endif
		camera->Cams[camera->ActiveCam].Alpha = DEGTORAD(15.0f);
		break;

#ifdef PS2_CAM_TRANSITION
	case CCam::MODE_PLAYER_FALLEN_WATER:
		camera->Cams[camera->ActiveCam].m_vecLastAboveWaterCamPosition = camera->Cams[(camera->ActiveCam+1)%2].m_vecLastAboveWaterCamPosition;
		break;
#endif

	case CCam::MODE_FIGHT_CAM:
#ifdef PS2_CAM_TRANSITION
		camera->Cams[camera->ActiveCam].Source = camera->Cams[(camera->ActiveCam+1)%2].Source;
#endif
		camera->Cams[camera->ActiveCam].Beta = 0.0f;
		camera->Cams[camera->ActiveCam].BetaSpeed = 0.0f;
		camera->Cams[camera->ActiveCam].Alpha = 0.0f;
		camera->Cams[camera->ActiveCam].AlphaSpeed = 0.0f;
		break;
	}
}

#ifndef PS2_CAM_TRANSITION
static void
PassTransitionToCam(CCamera *camera, int16 newMode)
{
	camera->Cams[camera->ActiveCam].m_bCamLookingAtVector = camera->m_bLookingAtVector;
	camera->Cams[camera->ActiveCam].m_cvecCamFixedModeVector = camera->m_vecFixedModeVector;
	camera->Cams[camera->ActiveCam].m_cvecCamFixedModeSource = camera->m_vecFixedModeSource;
	camera->Cams[camera->ActiveCam].m_cvecCamFixedModeUpOffSet = camera->m_vecFixedModeUpOffSet;
	camera->Cams[camera->ActiveCam].Mode = newMode;	// already done above
	camera->Cams[camera->ActiveCam].CamTargetEntity = camera->pTargetEntity;
	camera->m_uiTransitionState = 1;	// these three already done above
	camera->m_uiTimeTransitionStart = CTimer::GetTimeInMilliseconds();
	camera->m_uiTransitionJUSTStarted = 1;
	camera->m_fStartingFOVForInterPol = camera->Cams[camera->ActiveCam].FOV;
	camera->m_cvecSourceSpeedAtStartInter = camera->Cams[camera->ActiveCam].m_cvecSourceSpeedOverOneFrame;
	camera->m_cvecTargetSpeedAtStartInter = camera->Cams[camera->ActiveCam].m_cvecTargetSpeedOverOneFrame;
	camera->m_cvecUpSpeedAtStartInter = camera->Cams[camera->ActiveCam].m_cvecUpOverOneFrame;
	camera->m_fAlphaSpeedAtStartInter = camera->Cams[camera->ActiveCam].m_fAlphaSpeedOverOneFrame;
	camera->m_fBetaSpeedAtStartInter = camera->Cams[camera->ActiveCam].m_fBetaSpeedOverOneFrame;
	camera->m_fFOVSpeedAtStartInter = camera->Cams[camera->ActiveCam].m_fFovSpeedOverOneFrame;
}
#endif

void
CCamera::StartTransition(int16 newMode)
{
	bool switchSyphonMode = false;
	bool switchPedToCar = false;
	bool switchFromFight = false;
	bool switchFromFixed = false;
	bool switch1stPersonToVehicle = false;

#ifndef PS2_CAM_TRANSITION
	NoteSwitchFromFollowCam(this, newMode, switchPedToCar);
#endif

	if(IsSyphonTurningAround(this, newMode))
		switchSyphonMode = true;
	if(IsFightOver(this, newMode))
		switchFromFight = true;
#ifndef PS2_CAM_TRANSITION
	if(Cams[ActiveCam].Mode == CCam::MODE_FIXED)
		switchFromFixed = true;
#endif

	TurnPedWithCamera(this);

#ifdef PS2_CAM_TRANSITION
	ActiveCam = (ActiveCam+1)%2;
	Cams[ActiveCam].Init();
	Cams[ActiveCam].Mode = newMode;
#endif

	SetFixedModeOfCam(this, newMode);

	// PS2 also copies values to ActiveCam here
	NoteSwitchFrom1stPerson(this, newMode, switch1stPersonToVehicle);

	PrepareCamForMode(this, newMode, switchFromFixed);

#ifndef PS2_CAM_TRANSITION
	Cams[ActiveCam].Init();
	Cams[ActiveCam].Mode = newMode;

	m_uiTransitionDuration = 1350;
	if(switchSyphonMode)
		m_uiTransitionDuration = 1800;
	else if(switchFromFight)
		m_uiTransitionDuration = 750;
	else if(switchPedToCar){
		m_fFractionInterToStopMoving = 0.2f;
		m_fFractionInterToStopCatchUp = 0.8f;
		m_uiTransitionDuration = 950;
	}else if(switchFromFixed){
		m_fFractionInterToStopMoving = 0.05f;
		m_fFractionInterToStopCatchUp = 0.95f;
	}else if(switch1stPersonToVehicle){
		m_fFractionInterToStopMoving = 0.0f;
		m_fFractionInterToStopCatchUp = 1.0f;
		m_uiTransitionDuration = 1;
	}else
		m_uiTransitionDuration = 1350;	// already set above
#else
	if(switchSyphonMode)
		m_uiTransitionDuration = 1800;
	else if(switchFromFight)
		m_uiTransitionDuration = 750;
	else
		m_uiTransitionDuration = 1350;
#endif
	m_uiTransitionState = 1;
	m_uiTimeTransitionStart = CTimer::GetTimeInMilliseconds();
	m_uiTransitionJUSTStarted = 1;
#ifndef PS2_CAM_TRANSITION
	SetStartOfInterpolation(this);
	PassTransitionToCam(this, newMode);
	Cams[ActiveCam].ResetStatics = true;
	UseScriptInterpolation(this);
#endif
}

void
CCamera::StartTransitionWhenNotFinishedInter(int16 mode)
{
#ifdef PS2_CAM_TRANSITION
	m_vecOldSourceForInter = GetPosition();
	m_vecOldFrontForInter = GetForward();
	m_vecOldUpForInter = GetUp();
	m_vecOldFOVForInter = CDraw::GetFOV();
#endif
	m_vecDoingSpecialInterPolation = true;
	StartTransition(mode);
}

#ifndef PS2_CAM_TRANSITION
void
CCamera::StoreValuesDuringInterPol(CVector &source, CVector &target, CVector &up, float &FOV)
{
	SourceDuringInter = source;
	TargetDuringInter = target;
	UpDuringInter = up;
	FOVDuringInter = FOV;
	CVector Dist = source - TargetDuringInter;
	float DistOnGround = Dist.Magnitude2D();
	m_fBetaDuringInterPol = CGeneral::GetATanOfXY(Dist.x, Dist.y);
	m_fAlphaDuringInterPol = CGeneral::GetATanOfXY(DistOnGround, Dist.z);
}

#endif
