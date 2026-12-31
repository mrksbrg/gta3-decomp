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
#include "CameraShared.h"

// abbreviate a few things
#define PLAYER (CWorld::Players[CWorld::PlayerInFocus].m_pPed)
// NB: removed explicit TheCamera from all functions

CCamera TheCamera;
#ifdef PC_PLAYER_CONTROLS
bool CCamera::m_bUseMouse3rdPerson = true;
#else
bool CCamera::m_bUseMouse3rdPerson = false;
#endif

CCamera::CCamera(void)
{
#if GTA_VERSION >= GTA3_PC_11 || defined(FIX_BUGS)
	m_fMouseAccelHorzntl = 0.0025f;
	m_fMouseAccelVertical = 0.003f;
#endif
	Init();
}

CCamera::CCamera(float)
{
}

static void
InitCams(CCamera *camera)
{
	camera->m_1rstPersonRunCloseToAWall = false;
	camera->m_fPositionAlongSpline = 0.0f;
	camera->m_bCameraJustRestored = false;
	camera->Cams[0].Init();
	camera->Cams[1].Init();
	camera->Cams[2].Init();
	camera->Cams[0].Mode = CCam::MODE_FOLLOWPED;
	camera->Cams[1].Mode = CCam::MODE_FOLLOWPED;
	camera->unknown = 0;
	camera->m_bUnknown = false;
	camera->ClearPlayerWeaponMode();
	camera->m_bInATunnelAndABigVehicle = false;
	camera->m_iModeObbeCamIsInForCar = OBBE_INVALID;
	camera->Cams[0].CamTargetEntity = nil;
	camera->Cams[1].CamTargetEntity = nil;
	camera->Cams[2].CamTargetEntity = nil;
	camera->Cams[0].m_fCamBufferedHeight = 0.0f;
	camera->Cams[0].m_fCamBufferedHeightSpeed = 0.0f;
	camera->Cams[1].m_fCamBufferedHeight = 0.0f;
	camera->Cams[1].m_fCamBufferedHeightSpeed = 0.0f;
	camera->Cams[0].m_bCamLookingAtVector = false;
	camera->Cams[1].m_bCamLookingAtVector = false;
	camera->Cams[2].m_bCamLookingAtVector = false;
	camera->Cams[0].m_fPlayerVelocity = 0.0f;
	camera->Cams[1].m_fPlayerVelocity = 0.0f;
	camera->Cams[2].m_fPlayerVelocity = 0.0f;
	camera->m_bHeadBob = false;
	camera->m_fFractionInterToStopMoving = 0.25f;
	camera->m_fFractionInterToStopCatchUp = 0.75f;
	camera->m_fGaitSwayBuffer = 0.85f;
	camera->m_bScriptParametersSetForInterPol = false;
	camera->m_uiCamShakeStart = 0;
	camera->m_fCamShakeForce = 0.0f;
	camera->m_iModeObbeCamIsInForCar = OBBE_INVALID;
	camera->m_bIgnoreFadingStuffForMusic = false;
	camera->m_bWaitForInterpolToFinish = false;
	camera->pToGarageWeAreIn = nil;
	camera->pToGarageWeAreInForHackAvoidFirstPerson = nil;
	camera->m_bPlayerIsInGarage = false;
	camera->m_bJustCameOutOfGarage = false;
	camera->m_fNearClipScript = DEFAULT_NEAR;
	camera->m_bUseNearClipScript = false;
	camera->m_vecDoingSpecialInterPolation = false;
	camera->m_bAboveGroundTrainNodesLoaded = false;
	camera->m_bBelowGroundTrainNodesLoaded = false;
	camera->m_WideScreenOn = false;
	camera->m_fFOV_Wide_Screen = 0.0f;
	camera->m_bRestoreByJumpCut = false;
	camera->CarZoomIndicator = CAM_ZOOM_2;
	camera->PedZoomIndicator = CAM_ZOOM_2;
	camera->CarZoomValueSmooth = 0.0f;
	camera->m_fPedZoomValueSmooth = 0.0f;
	camera->pTargetEntity = nil;
	if(FindPlayerVehicle())
		camera->pTargetEntity = FindPlayerVehicle();
	else
		camera->pTargetEntity = CWorld::Players[CWorld::PlayerInFocus].m_pPed;
}

static void
InitChecksAndSpeed(CCamera *camera)
{
	camera->m_bCullZoneChecksOn = false;
	camera->m_bFailedCullZoneTestPreviously = false;
	camera->m_iCheckCullZoneThisNumFrames = 6;
	camera->m_iZoneCullFrameNumWereAt = 0;
	camera->m_CameraAverageSpeed = 0.0f;
	camera->m_CameraSpeedSoFar = 0.0f;
	camera->m_PreviousCameraPosition = CVector(0.0f, 0.0f, 0.0f);
	camera->m_iWorkOutSpeedThisNumFrames = 4;
	camera->m_iNumFramesSoFar = 0;
	camera->m_bJustInitalised = true;
	camera->m_uiTransitionState = 0;
	camera->m_uiTimeTransitionStart = 0;
	camera->m_bLookingAtPlayer = true;
}

static void
ResetFade(CCamera *camera)
{
	camera->m_bFading = false;
	CDraw::FadeValue = 0;
	camera->m_fFLOATingFade = 0.0f;
	camera->m_bMusicFading = false;
	camera->m_fTimeToFadeMusic = 0.0f;
	camera->m_fFLOATingFadeMusic = 0.0f;
}

static void
ResetIdleAndTarget(CCamera *camera)
{
	camera->m_bTargetJustBeenOnTrain = false;
	camera->m_bInitialNoNodeStaticsSet = false;
	camera->m_uiLongestTimeInMill = 5000;
	camera->m_uiTimeLastChange = 0;
	camera->m_uiTimeWeEnteredIdle = 0;
	camera->m_bIdleOn = false;
	camera->LODDistMultiplier = 1.0f;
	camera->m_bCamDirectlyBehind = false;
	camera->m_bCamDirectlyInFront = false;
	camera->m_motionBlur = 0;
	camera->m_bGarageFixedCamPositionSet = false;
}

static void
InitFadeForRestart(CCamera *camera)
{
#ifdef PS2_MENU
	if ( !TheMemoryCard.m_bWantToLoad && !FrontEndMenuManager.m_bWantToRestart )
#else
	if(!FrontEndMenuManager.m_bWantToRestart)
#endif
		ResetFade(camera);
	camera->m_bMoveCamToAvoidGeom = false;
#ifdef PS2_MENU
	if ( TheMemoryCard.m_bWantToLoad || FrontEndMenuManager.m_bWantToRestart )
#else
	if(FrontEndMenuManager.m_bWantToRestart)
#endif
		camera->m_bMoveCamToAvoidGeom = true;
}

void
CCamera::Init(void)
{
#if GTA_VERSION >= GTA3_PC_11 || defined(FIX_BUGS)
	float fMouseAccelHorzntl = m_fMouseAccelHorzntl;
	float fMouseAccelVertical = m_fMouseAccelVertical;
#endif

#ifdef PS2_MENU
	if ( !TheMemoryCard.m_bWantToLoad && !FrontEndMenuManager.m_bWantToRestart )
#endif
	{
	#ifdef FIX_BUGS
		static const CCamera DummyCamera = CCamera(0.f);
		*this = DummyCamera;
	#else
		memset(this, 0, sizeof(CCamera));	// getting rid of vtable, eh?
	#endif
	
	#if GTA_VERSION >= GTA3_PC_11 || defined(FIX_BUGS)
		m_fMouseAccelHorzntl = fMouseAccelHorzntl;
		m_fMouseAccelVertical = fMouseAccelVertical;
	#endif
		m_pRwCamera = nil;
	
	}
	
	InitCams(this);
	m_bInitialNodeFound = false;
	m_ScreenReductionPercentage = 0.0f;
	m_ScreenReductionSpeed = 0.0f;
	m_WideScreenOn = false;
	m_bWantsToSwitchWidescreenOff = false;
	WorldViewerBeingUsed = false;
	PlayerExhaustion = 1.0f;
	DebugCamMode = CCam::MODE_NONE;
	m_PedOrientForBehindOrInFront = 0.0f;
	InitFadeForRestart(this);
	m_bStartingSpline = false;
	m_iTypeOfSwitch = INTERPOLATION;
	m_bUseScriptZoomValuePed = false;
	m_bUseScriptZoomValueCar = false;
	m_fPedZoomValueScript = 0.0f;
	m_fCarZoomValueScript = 0.0f;
	m_bUseSpecialFovTrain = false;
	m_fFovForTrain = 70.0f;	// or DefaultFOV from Cam.cpp
	m_iModeToGoTo = CCam::MODE_FOLLOWPED;
	m_bJust_Switched = false;
	m_bUseTransitionBeta = false;
	GetMatrix().SetScale(1.0f);
	ResetIdleAndTarget(this);
	SetMotionBlur(CMotionBlurColour(255, 255, 255, 0), 0);
	InitChecksAndSpeed(this);
#if GTA_VERSION < GTA3_PC_11 && !defined(FIX_BUGS)
	m_fMouseAccelHorzntl = 0.0025f;
	m_fMouseAccelVertical = 0.003f;
#endif
	m_f3rdPersonCHairMultX = 0.53f;
	m_f3rdPersonCHairMultY = 0.4f;
}

// What a mess!
static bool
ShouldFindTarget(CCamera *camera, bool obbeCam)
{
	return (camera->m_bLookingAtPlayer || obbeCam) && camera->m_uiTransitionState == 0 ||
		camera->pTargetEntity == nil ||
		camera->m_bTargetJustBeenOnTrain;
}

static bool
IsArrestedInFirstPerson(CCamera *camera)
{
	return camera->pTargetEntity->IsVehicle() && camera->CarZoomIndicator == CAM_ZOOM_1STPRS && FindPlayerPed()->GetPedState() == PED_ARRESTED;
}

static bool
CanPlayerOpenCar(void)
{
	return PLAYER->m_pMyVehicle &&
		PLAYER->m_pMyVehicle->CanPedOpenLocks(PLAYER);
}

static bool
IsPlayerAtCarDoor(void)
{
	return PLAYER->GetPedState() == PED_CARJACK || PLAYER->GetPedState() == PED_OPEN_DOOR;
}

static bool
FollowTargetOfObbeCam(CCamera *camera)
{
	bool obbeCam = false;

	if(camera->WhoIsInControlOfTheCamera == CAMCONTROL_OBBE){
		obbeCam = true;
		if(camera->m_iModeObbeCamIsInForCar == OBBE_COPCAR_WHEEL || camera->m_iModeObbeCamIsInForCar == OBBE_COPCAR){
			if(FindPlayerPed()->GetPedState() != PED_ARRESTED)
				obbeCam = false;
			if(FindPlayerVehicle() == nil)
				camera->pTargetEntity = FindPlayerPed();
		}
	}
	return obbeCam;
}

static void
FollowPlayerOutOfCar(CCamera *camera)
{
	if(PLAYER->GetPedState() == PED_EXIT_CAR)
		camera->pTargetEntity = FindPlayerPed();
	if(PLAYER->GetPedState() == PED_DRAG_FROM_CAR)
		camera->pTargetEntity = FindPlayerPed();
	if(IsArrestedInFirstPerson(camera))
		camera->pTargetEntity = FindPlayerPed();
}

static bool
IsCarClosedToPlayer(void)
{
	bool cantOpen = true;
	if(PLAYER &&
	   CanPlayerOpenCar())
		cantOpen = false;
	return cantOpen;
}

static void
FollowCarBeingEntered(CCamera *camera, bool cantOpen, bool enteringCar)
{
	if(PLAYER->GetPedState() == PED_ENTER_CAR && !cantOpen){
		if(!enteringCar && camera->CarZoomIndicator != CAM_ZOOM_1STPRS){
			camera->pTargetEntity = PLAYER->m_pMyVehicle;
			if(PLAYER->m_pMyVehicle == nil)
				camera->pTargetEntity = PLAYER;
		}
	}
}

#ifndef GTA_PS2_STUFF
static void
KeepTargetOfActiveCam(CCamera *camera)
{
	if(camera->Cams[camera->ActiveCam].CamTargetEntity != camera->pTargetEntity)
		camera->Cams[camera->ActiveCam].CamTargetEntity = camera->pTargetEntity;
}

static bool
IsPlayerEnteringCar(void)
{
	return PLAYER->GetPedState() == PED_ENTER_CAR ||
		PLAYER->GetPedState() == PED_CARJACK ||
		PLAYER->GetPedState() == PED_OPEN_DOOR;
}
#endif

static void
FollowCarAtDoor(CCamera *camera, bool enteringCar, bool cantOpen)
{
	if((IsPlayerAtCarDoor()) && !cantOpen){
		if(!enteringCar && camera->CarZoomIndicator != CAM_ZOOM_1STPRS)
#ifdef GTA_PS2_STUFF
// dunno if this has any amazing effects
		{
#endif
			camera->pTargetEntity = PLAYER->m_pMyVehicle;
		if(PLAYER->m_pMyVehicle == nil)
			camera->pTargetEntity = PLAYER;
#ifdef GTA_PS2_STUFF
		}
#endif
	}
}

void
CCamera::UpdateTargetEntity(void)
{
	bool enteringCar = false;	// not on PS2 but only used as && !enteringCar so we can keep it
	bool obbeCam = FollowTargetOfObbeCam(this);

	if(!ShouldFindTarget(this, obbeCam))
		return;
	if(FindPlayerVehicle())
		pTargetEntity = FindPlayerVehicle();
	else{
		pTargetEntity = FindPlayerPed();
#ifndef GTA_PS2_STUFF
		// this keeps the camera on the player while entering cars
		if(IsPlayerEnteringCar())
			enteringCar = true;

		if(!enteringCar)
			KeepTargetOfActiveCam(this);
#endif
	}

	bool cantOpen = IsCarClosedToPlayer();

	FollowCarBeingEntered(this, cantOpen, enteringCar);

	FollowCarAtDoor(this, enteringCar, cantOpen);

	FollowPlayerOutOfCar(this);
}

static bool
IsScriptInControl(CCamera *camera, int32 controller)
{
	return controller == CAMCONTROL_OBBE && camera->WhoIsInControlOfTheCamera == CAMCONTROL_SCRIPT;
}

static void
FollowTarget(CCamera *camera, int16 mode, CEntity *target)
{
	if(target){
		if(mode == CCam::MODE_NONE){
			// Why are we checking the old entity?
			if(camera->pTargetEntity->IsPed())
				mode = CCam::MODE_FOLLOWPED;
			else if(camera->pTargetEntity->IsVehicle())
				mode = CCam::MODE_CAM_ON_A_STRING;
		}
	}else if(FindPlayerVehicle())
		target = FindPlayerVehicle();
	else
		target = PLAYER;

	camera->m_bLookingAtVector = false;
	camera->pTargetEntity = target;
	camera->m_iModeToGoTo = mode;
}

void
CCamera::TakeControl(CEntity *target, int16 mode, int16 typeOfSwitch, int32 controller)
{
	bool doSwitch = true;
	if(IsScriptInControl(this, controller))
		doSwitch = false;
	if(doSwitch){
		WhoIsInControlOfTheCamera = controller;
		FollowTarget(this, mode, target);
		m_iTypeOfSwitch = typeOfSwitch;
		m_bLookingAtPlayer = false;
		m_bStartInterScript = true;
		// FindPlayerPed();	// unused
	}
}

void
CCamera::TakeControlNoEntity(const CVector &position, int16 typeOfSwitch, int32 controller)
{
	bool doSwitch = true;
	if(controller == CAMCONTROL_OBBE && WhoIsInControlOfTheCamera == CAMCONTROL_SCRIPT)
		doSwitch = false;
	if(doSwitch){
		WhoIsInControlOfTheCamera = controller;
		m_bLookingAtVector = true;
		m_bLookingAtPlayer = false;
		m_iModeToGoTo = CCam::MODE_FIXED;
		m_vecFixedModeVector = position;
		m_iTypeOfSwitch = typeOfSwitch;
		m_bStartInterScript = true;
	}
}

void
CCamera::TakeControlWithSpline(int16 typeOfSwitch)
{
	m_iModeToGoTo = CCam::MODE_FLYBY;
	m_bLookingAtPlayer = false;
	m_bLookingAtVector = false;
	m_bcutsceneFinished = false;
	m_iTypeOfSwitch = typeOfSwitch;
	m_bStartInterScript = true;

	//FindPlayerPed(); // unused
};

static bool
IsPlayerTakingCar(void)
{
	return PLAYER->GetPedState() == PED_ENTER_CAR ||
		PLAYER->GetPedState() == PED_CARJACK;
}

void
CCamera::Restore(void)
{
	m_bLookingAtPlayer = true;
	m_bLookingAtVector = false;
	m_iTypeOfSwitch = INTERPOLATION;
	m_bUseNearClipScript = false;
	m_iModeObbeCamIsInForCar = OBBE_INVALID;
	m_fPositionAlongSpline = 0.0;
	m_bStartingSpline = false;
	m_bScriptParametersSetForInterPol = false;
	WhoIsInControlOfTheCamera = CAMCONTROL_GAME;

	if(FindPlayerVehicle()){
		m_iModeToGoTo = CCam::MODE_CAM_ON_A_STRING;
		pTargetEntity = FindPlayerVehicle();
	}else{
		m_iModeToGoTo = CCam::MODE_FOLLOWPED;
		pTargetEntity = PLAYER;
	}

	if(IsPlayerTakingCar() ||
	   PLAYER->GetPedState() == PED_OPEN_DOOR){
		m_iModeToGoTo = CCam::MODE_CAM_ON_A_STRING;
		pTargetEntity = PLAYER->m_pSeekTarget;
	}
	if(PLAYER->GetPedState() == PED_EXIT_CAR){
		m_iModeToGoTo = CCam::MODE_FOLLOWPED;
		pTargetEntity = PLAYER;
	}

	m_bUseScriptZoomValuePed = false;
	m_bUseScriptZoomValueCar = false;
	m_bStartInterScript = true;
	m_bCameraJustRestored = true;
}

void
CCamera::RestoreWithJumpCut(void)
{
	m_bRestoreByJumpCut = true;
	m_bLookingAtPlayer = true;
	m_bLookingAtVector = false;
	m_iTypeOfSwitch = JUMP_CUT;
	m_bUseNearClipScript = false;
	m_iModeObbeCamIsInForCar = OBBE_INVALID;
	m_fPositionAlongSpline = 0.0;
	m_bStartingSpline = false;
	m_bScriptParametersSetForInterPol = false;
	WhoIsInControlOfTheCamera = CAMCONTROL_GAME;
	m_bCameraJustRestored = true;

	if(FindPlayerVehicle()){
		m_iModeToGoTo = CCam::MODE_CAM_ON_A_STRING;
		pTargetEntity = FindPlayerVehicle();
	}else{
		m_iModeToGoTo = CCam::MODE_FOLLOWPED;
		pTargetEntity = PLAYER;
	}

	if(IsPlayerTakingCar() ||
	   PLAYER->GetPedState() == PED_OPEN_DOOR){
		m_iModeToGoTo = CCam::MODE_CAM_ON_A_STRING;
		pTargetEntity = PLAYER->m_pSeekTarget;
	}
	if(PLAYER->GetPedState() == PED_EXIT_CAR){
		m_iModeToGoTo = CCam::MODE_FOLLOWPED;
		pTargetEntity = PLAYER;
	}

	m_bUseScriptZoomValuePed = false;
	m_bUseScriptZoomValueCar = false;
}

void
CCamera::SetParametersForScriptInterpolation(float stopMoving, float catchUp, int32 time)
{
	m_fScriptPercentageInterToStopMoving = stopMoving * 0.01f;
	m_fScriptPercentageInterToCatchUp = catchUp * 0.01f;
	m_fScriptTimeForInterPolation = time;
	m_bScriptParametersSetForInterPol = true;
}

void
CCamera::SetZoomValueFollowPedScript(int16 dist)
{
	switch (dist) {
	case 0: m_fPedZoomValueScript = 0.25f; break;
	case 1: m_fPedZoomValueScript = 1.5f; break;
	case 2: m_fPedZoomValueScript = 2.9f; break;
	default: break;
	}

	m_bUseScriptZoomValuePed = true;
}

static void
SetCarZoomOfScript(CCamera *camera, int16 dist)
{
	{
		switch (dist) {
		case 0: camera->m_fCarZoomValueScript = DEFAULT_CAR_ZOOM_VALUE_1; break;
		case 1: camera->m_fCarZoomValueScript = DEFAULT_CAR_ZOOM_VALUE_2; break;
		case 2: camera->m_fCarZoomValueScript = DEFAULT_CAR_ZOOM_VALUE_3; break;
		default: break;
		}
	}
}

#ifdef FREE_CAM
static void
SetCarZoomOfFreeCam(CCamera *camera, int16 dist)
{
	switch (dist) {
	case 0: camera->m_fCarZoomValueScript = ((CVehicle*)camera->Cams[camera->ActiveCam].CamTargetEntity)->IsBoat() ? FREE_BOAT_ZOOM_VALUE_1 : FREE_CAR_ZOOM_VALUE_1; break;
	case 1: camera->m_fCarZoomValueScript = ((CVehicle*)camera->Cams[camera->ActiveCam].CamTargetEntity)->IsBoat() ? FREE_BOAT_ZOOM_VALUE_2 : FREE_CAR_ZOOM_VALUE_2; break;
	case 2: camera->m_fCarZoomValueScript = ((CVehicle*)camera->Cams[camera->ActiveCam].CamTargetEntity)->IsBoat() ? FREE_BOAT_ZOOM_VALUE_3 : FREE_CAR_ZOOM_VALUE_3; break;
	default: break;
	}
}
#endif

void
CCamera::SetZoomValueCamStringScript(int16 dist)
{
#ifdef FREE_CAM
	if (bFreeCam) {
		SetCarZoomOfFreeCam(this, dist);
	} else
#endif
	SetCarZoomOfScript(this, dist);

	m_bUseScriptZoomValueCar = true;
}

void
CCamera::SetNearClipScript(float clip)
{
	m_fNearClipScript = clip;
	m_bUseNearClipScript = true;
}

static bool
CanLookAround(CCamera *camera)
{
	return camera->Cams[camera->ActiveCam].Mode == CCam::MODE_CAM_ON_A_STRING ||
		camera->Cams[camera->ActiveCam].Mode == CCam::MODE_1STPERSON ||
		camera->Cams[camera->ActiveCam].Mode == CCam::MODE_BEHINDBOAT ||
		camera->Cams[camera->ActiveCam].Mode == CCam::MODE_FOLLOWPED;
}

int
CCamera::GetLookDirection(void)
{
	if(CanLookAround(this))
		return Cams[ActiveCam].DirectionWasLooking;
	return LOOKING_FORWARD;
}

bool
CCamera::GetLookingForwardFirstPerson(void)
{
	return Cams[ActiveCam].Mode == CCam::MODE_1STPERSON &&
		Cams[ActiveCam].DirectionWasLooking == LOOKING_FORWARD;
}

bool
CCamera::GetLookingLRBFirstPerson(void)
{
	return Cams[ActiveCam].Mode == CCam::MODE_1STPERSON && Cams[ActiveCam].DirectionWasLooking != LOOKING_FORWARD;
}

void
CCamera::SetCameraDirectlyBehindForFollowPed_CamOnAString(void)
{
	m_bCamDirectlyBehind = true;
	CPlayerPed *player = FindPlayerPed();
	if (player)
		m_PedOrientForBehindOrInFront = CGeneral::GetATanOfXY(player->GetForward().x, player->GetForward().y);
}

void
CCamera::SetCameraDirectlyInFrontForFollowPed_CamOnAString(void)
{
	m_bCamDirectlyInFront = true;
	CPlayerPed *player = FindPlayerPed();
	if (player)
		m_PedOrientForBehindOrInFront = CGeneral::GetATanOfXY(player->GetForward().x, player->GetForward().y);
}

void
CCamera::SetNewPlayerWeaponMode(int16 mode, int16 minZoom, int16 maxZoom)
{
	PlayerWeaponMode.Mode = mode;
	PlayerWeaponMode.MaxZoom = maxZoom;
	PlayerWeaponMode.MinZoom = minZoom;
	PlayerWeaponMode.Duration = 0.0f;
}

void
CCamera::ClearPlayerWeaponMode(void)
{
	PlayerWeaponMode.Mode = 0;
	PlayerWeaponMode.MaxZoom = 1;
	PlayerWeaponMode.MinZoom = -1;
	PlayerWeaponMode.Duration = 0.0f;
}
