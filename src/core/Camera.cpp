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

enum
{
	// car
	OBBE_WHEEL,
	OBBE_1,
	OBBE_2,
	OBBE_3,
	OBBE_1STPERSON,	// unused
	OBBE_5,
	OBBE_ONSTRING,
	OBBE_COPCAR,
	OBBE_COPCAR_WHEEL,
	// ped
	OBBE_9,
	OBBE_10,
	OBBE_11,
	OBBE_12,
	OBBE_13,

	OBBE_INVALID
};

// abbreviate a few things
#define PLAYER (CWorld::Players[CWorld::PlayerInFocus].m_pPed)
// NB: removed explicit TheCamera from all functions

CCamera TheCamera;
#ifdef PC_PLAYER_CONTROLS
bool CCamera::m_bUseMouse3rdPerson = true;
#else
bool CCamera::m_bUseMouse3rdPerson = false;
#endif
bool bDidWeProcessAnyCinemaCam;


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
#ifdef PS2_MENU
	if ( !TheMemoryCard.m_bWantToLoad && !FrontEndMenuManager.m_bWantToRestart )
#else
	if(!FrontEndMenuManager.m_bWantToRestart)
#endif
		ResetFade(this);
	m_bMoveCamToAvoidGeom = false;
#ifdef PS2_MENU
	if ( TheMemoryCard.m_bWantToLoad || FrontEndMenuManager.m_bWantToRestart )
#else
	if(FrontEndMenuManager.m_bWantToRestart)
#endif
		m_bMoveCamToAvoidGeom = true;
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
	m_bTargetJustBeenOnTrain = false;
	m_bInitialNoNodeStaticsSet = false;
	m_uiLongestTimeInMill = 5000;
	m_uiTimeLastChange = 0;
	m_uiTimeWeEnteredIdle = 0;
	m_bIdleOn = false;
	LODDistMultiplier = 1.0f;
	m_bCamDirectlyBehind = false;
	m_bCamDirectlyInFront = false;
	m_motionBlur = 0;
	m_bGarageFixedCamPositionSet = false;
	SetMotionBlur(255, 255, 255, 0, 0);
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
		if(PLAYER->GetPedState() == PED_ENTER_CAR ||
		   PLAYER->GetPedState() == PED_CARJACK ||
		   PLAYER->GetPedState() == PED_OPEN_DOOR)
			enteringCar = true;

		if(!enteringCar)
			if(Cams[ActiveCam].CamTargetEntity != pTargetEntity)
				Cams[ActiveCam].CamTargetEntity = pTargetEntity;
#endif
	}

	bool cantOpen = IsCarClosedToPlayer();

	FollowCarBeingEntered(this, cantOpen, enteringCar);

	if((IsPlayerAtCarDoor()) && !cantOpen){
		if(!enteringCar && CarZoomIndicator != CAM_ZOOM_1STPRS)
#ifdef GTA_PS2_STUFF
// dunno if this has any amazing effects
		{
#endif
			pTargetEntity = PLAYER->m_pMyVehicle;
		if(PLAYER->m_pMyVehicle == nil)
			pTargetEntity = PLAYER;
#ifdef GTA_PS2_STUFF
		}
#endif
	}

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
CCamera::SetCamPositionForFixedMode(const CVector &Source, const CVector &UpOffSet)
{
	m_vecFixedModeSource = Source;
	m_vecFixedModeUpOffSet = UpOffSet;
}













static void
SetNearClipNearSource(CCamera *camera, CVector &fwd)
{
	fwd = FindPlayerCoors() - camera->m_vecFixedModeSource;
	fwd.z = 0.0f;

	if(fwd.Magnitude() < 2.0f)
		// very close, fix near clip
		camera->SetNearClipScript(Max(fwd.Magnitude()*0.5f, 0.05f));
}

static bool
HasNoWheelCam(CVehicle *veh)
{
	return veh->IsBoat() || veh->GetModelIndex() == MI_RHINO;
}

bool
CCamera::IsItTimeForNewcam(int32 obbeMode, int32 time)
{
	CVehicle *veh;
	uint32 t = time;	// no annoying compiler warnings
	CVector fwd;

	if(obbeMode < 0)
		return true;
	switch(obbeMode){
	case OBBE_WHEEL:
		veh = FindPlayerVehicle();
		if(veh){
			if(HasNoWheelCam(veh))
				return true;
			if(!CWorld::GetIsLineOfSightClear(pTargetEntity->GetPosition(), Cams[ActiveCam].Source, true, false, false, false, false, false, false))
				return true;
		}
		if(CTimer::GetTimeInMilliseconds() > t+5000)
			return true;
		SetNearClipScript(0.6f);
		return false;
	case OBBE_1:
		if(FindPlayerVehicle() && FindPlayerVehicle()->IsBoat())
			return true;
		if(!CWorld::GetIsLineOfSightClear(FindPlayerCoors(), m_vecFixedModeSource, true, false, false, false, false, false, false))
			return true;

		fwd = FindPlayerCoors() - m_vecFixedModeSource;
		fwd.z = 0.0f;

		// too far and driving away from cam
		if(fwd.Magnitude() > 20.0f && DotProduct(FindPlayerSpeed(), fwd) > 0.0f)
			return true;
		// too close
		if(fwd.Magnitude() < 1.6f)
			return true;
		return false;
	case OBBE_2:
		if(FindPlayerVehicle() && FindPlayerVehicle()->IsBoat())
			return true;
		if(!CWorld::GetIsLineOfSightClear(FindPlayerCoors(), m_vecFixedModeSource, true, false, false, false, false, false, false))
			return true;

		SetNearClipNearSource(this, fwd);
		// too far and driving away from cam
		if(fwd.Magnitude() > 19.0f && DotProduct(FindPlayerSpeed(), fwd) > 0.0f)
			return true;
		// too close
		if(fwd.Magnitude() < 1.6f)
			return true;
		return false;
	case OBBE_3:
		if(!CWorld::GetIsLineOfSightClear(FindPlayerCoors(), m_vecFixedModeSource, true, false, false, false, false, false, false))
			return true;

		fwd = FindPlayerCoors() - m_vecFixedModeSource;
		fwd.z = 0.0f;

		// too far and driving away from cam
		if(fwd.Magnitude() > 28.0f && DotProduct(FindPlayerSpeed(), fwd) > 0.0f)
			return true;
		return false;
	case OBBE_1STPERSON:
		return CTimer::GetTimeInMilliseconds() > t+3000;
	case OBBE_5:
		if(FindPlayerVehicle() && FindPlayerVehicle()->IsBoat())
			return true;
		if(!CWorld::GetIsLineOfSightClear(FindPlayerCoors(), m_vecFixedModeSource, true, false, false, false, false, false, false))
			return true;

		fwd = FindPlayerCoors() - m_vecFixedModeSource;
		fwd.z = 0.0f;

		// too far and driving away from cam
		if(fwd.Magnitude() > 28.0f && DotProduct(FindPlayerSpeed(), fwd) > 0.0f)
			return true;
		return false;
	case OBBE_ONSTRING:
		return CTimer::GetTimeInMilliseconds() > t+3000;
	case OBBE_COPCAR:
		return CTimer::GetTimeInMilliseconds() > t+2000 && !FindPlayerVehicle()->GetIsOnScreen();
	case OBBE_COPCAR_WHEEL:
		if(FindPlayerVehicle() && FindPlayerVehicle()->IsBoat())
			return true;
		if(!CWorld::GetIsLineOfSightClear(pTargetEntity->GetPosition(), Cams[ActiveCam].Source, true, false, false, false, false, false, false))
			return true;
		if(CTimer::GetTimeInMilliseconds() > t+1000)
			return true;
		SetNearClipScript(0.6f);
		return false;

	// Ped modes
	case OBBE_9:
		if(!CWorld::GetIsLineOfSightClear(FindPlayerCoors(), m_vecFixedModeSource, true, false, false, false, false, false, false))
			return true;

		fwd = FindPlayerCoors() - m_vecFixedModeSource;
		fwd.z = 0.0f;

		// too far and driving away from cam
		if(fwd.Magnitude() > 20.0f && DotProduct(FindPlayerSpeed(), fwd) > 0.0f)
			return true;
		return false;
	case OBBE_10:
		if(!CWorld::GetIsLineOfSightClear(FindPlayerCoors(), m_vecFixedModeSource, true, false, false, false, false, false, false))
			return true;

		fwd = FindPlayerCoors() - m_vecFixedModeSource;
		fwd.z = 0.0f;

		// too far and driving away from cam
		if(fwd.Magnitude() > 8.0f && DotProduct(FindPlayerSpeed(), fwd) > 0.0f)
			return true;
		return false;
	case OBBE_11:
		if(!CWorld::GetIsLineOfSightClear(FindPlayerCoors(), m_vecFixedModeSource, true, false, false, false, false, false, false))
			return true;

		fwd = FindPlayerCoors() - m_vecFixedModeSource;
		fwd.z = 0.0f;

		// too far and driving away from cam
		if(fwd.Magnitude() > 25.0f && DotProduct(FindPlayerSpeed(), fwd) > 0.0f)
			return true;
		return false;
	case OBBE_12:
		if(!CWorld::GetIsLineOfSightClear(FindPlayerCoors(), m_vecFixedModeSource, true, false, false, false, false, false, false))
			return true;

		fwd = FindPlayerCoors() - m_vecFixedModeSource;
		fwd.z = 0.0f;

		// too far and driving away from cam
		if(fwd.Magnitude() > 8.0f && DotProduct(FindPlayerSpeed(), fwd) > 0.0f)
			return true;
		return false;
	case OBBE_13:
		return CTimer::GetTimeInMilliseconds() > t+5000;
	default:
		return false;
	}
}

static void
FindCamPosAheadOfPlayer(CVector &camPos, CVector &playerSpeed)
{
	camPos = FindPlayerCoors();
	playerSpeed = FindPlayerSpeed();
	playerSpeed.z = 0.0f;
	playerSpeed.Normalise();
	camPos += 30.0f*playerSpeed;
	camPos += 8.0f*CVector(playerSpeed.y, -playerSpeed.x, 0.0f);
}

static void
PlaceCamAboveGround(CVector &camPos, bool &foundGround, float &ground)
{
	ground = CWorld::FindGroundZFor3DCoord(camPos.x, camPos.y, camPos.z+5.0f, &foundGround);
	if(foundGround)
		camPos.z = ground + 1.5f;
	else{
		ground = CWorld::FindRoofZFor3DCoord(camPos.x, camPos.y, camPos.z-5.0f, &foundGround);
		if(foundGround)
			camPos.z = ground + 1.5f;
	}
}

static bool
IsOtherPoliceCar(CVehicle *veh)
{
	return veh->IsCar() && veh != FindPlayerVehicle() && veh->bIsLawEnforcer;
}

bool
CCamera::TryToStartNewCamMode(int obbeMode)
{
	CVehicle *veh;
	CVector target, camPos, playerSpeed, fwd;
	float ground;
	bool foundGround;
	int i;

	if(obbeMode < 0)
		return true;
	switch(obbeMode){
	case OBBE_WHEEL:
		veh = FindPlayerVehicle();
		if(veh == nil || veh->IsBoat() || veh->GetModelIndex() == MI_RHINO)
			return false;
		target = Multiply3x3(FindPlayerVehicle()->GetMatrix(), CVector(-1.4f, -2.3f, 0.3f));
		target += FindPlayerVehicle()->GetPosition();
		if(!CWorld::GetIsLineOfSightClear(veh->GetPosition(), target, true, false, false, false, false, false, false))
			return false;
		TakeControl(veh, CCam::MODE_WHEELCAM, JUMP_CUT, CAMCONTROL_OBBE);
		return true;
	case OBBE_1:
		camPos = FindPlayerCoors();
		playerSpeed = FindPlayerSpeed();
		playerSpeed.z = 0.0f;
		playerSpeed.Normalise();
		camPos += 20.0f*playerSpeed;
		camPos += 3.0f*CVector(playerSpeed.y, -playerSpeed.x, 0.0f);
		if(FindPlayerVehicle() && FindPlayerVehicle()->IsBoat())
			return false;

		PlaceCamAboveGround(camPos, foundGround, ground);
		if(!CWorld::GetIsLineOfSightClear(FindPlayerCoors(), camPos, true, false, false, false, false, false, false))
			return false;

		fwd = FindPlayerCoors() - camPos;
		fwd.z = 0.0f;
		// too far and driving away from cam
		if(fwd.Magnitude() > 20.0f && DotProduct(FindPlayerSpeed(), fwd) > 0.0f)
			return false;
		// too close
		if(fwd.Magnitude() < 1.6f)
			return true;

		SetCamPositionForFixedMode(camPos, CVector(0.0f, 0.0f, 0.0f));
		TakeControl(FindPlayerEntity(), CCam::MODE_FIXED, JUMP_CUT, CAMCONTROL_OBBE);
		return true;
	case OBBE_2:
		if(FindPlayerVehicle() && FindPlayerVehicle()->IsBoat())
			return false;
		camPos = FindPlayerCoors();
		playerSpeed = FindPlayerSpeed();
		playerSpeed.z = 0.0f;
		playerSpeed.Normalise();
		camPos += 16.0f*playerSpeed;
		camPos += 2.5f*CVector(playerSpeed.y, -playerSpeed.x, 0.0f);

		ground = CWorld::FindGroundZFor3DCoord(camPos.x, camPos.y, camPos.z+5.0f, &foundGround);
		if(foundGround)
			camPos.z = ground + 0.5f;
		else{
			ground = CWorld::FindRoofZFor3DCoord(camPos.x, camPos.y, camPos.z-5.0f, &foundGround);
			if(foundGround)
				camPos.z = ground + 0.5f;
		}
		if(!CWorld::GetIsLineOfSightClear(FindPlayerCoors(), camPos, true, false, false, false, false, false, false))
			return false;

		fwd = FindPlayerCoors() - camPos;
		fwd.z = 0.0f;
		// too far and driving away from cam
		if(fwd.Magnitude() > 19.0f && DotProduct(FindPlayerSpeed(), fwd) > 0.0f)
			return false;
		// too close
		if(fwd.Magnitude() < 1.6f)
			return true;

		SetCamPositionForFixedMode(camPos, CVector(0.0f, 0.0f, 0.0f));
		TakeControl(FindPlayerEntity(), CCam::MODE_FIXED, JUMP_CUT, CAMCONTROL_OBBE);
		return true;
	case OBBE_3:
		FindCamPosAheadOfPlayer(camPos, playerSpeed);

		if(!CWorld::GetIsLineOfSightClear(FindPlayerCoors(), camPos, true, false, false, false, false, false, false))
			return false;

		SetCamPositionForFixedMode(camPos, CVector(0.0f, 0.0f, 0.0f));
		TakeControl(FindPlayerEntity(), CCam::MODE_FIXED, JUMP_CUT, CAMCONTROL_OBBE);
		return true;
	case OBBE_1STPERSON:
		TakeControl(FindPlayerEntity(), CCam::MODE_FIXED, JUMP_CUT, CAMCONTROL_OBBE);
		return true;
	case OBBE_5:
		camPos = FindPlayerCoors();
		playerSpeed = FindPlayerSpeed();
		playerSpeed.z = 0.0f;
		playerSpeed.Normalise();
		camPos += 30.0f*playerSpeed;
		camPos += 6.0f*CVector(playerSpeed.y, -playerSpeed.x, 0.0f);

		ground = CWorld::FindGroundZFor3DCoord(camPos.x, camPos.y, camPos.z+5.0f, &foundGround);
		if(foundGround)
			camPos.z = ground + 3.5f;
		else{
			ground = CWorld::FindRoofZFor3DCoord(camPos.x, camPos.y, camPos.z-5.0f, &foundGround);
			if(foundGround)
				camPos.z = ground + 3.5f;
		}
		if(!CWorld::GetIsLineOfSightClear(FindPlayerCoors(), camPos, true, false, false, false, false, false, false))
			return false;

		SetCamPositionForFixedMode(camPos, CVector(0.0f, 0.0f, 0.0f));
		TakeControl(FindPlayerEntity(), CCam::MODE_FIXED, JUMP_CUT, CAMCONTROL_OBBE);
		return true;
	case OBBE_ONSTRING:
		TakeControl(FindPlayerEntity(), CCam::MODE_CAM_ON_A_STRING, JUMP_CUT, CAMCONTROL_OBBE);
		return true;
	case OBBE_COPCAR:
#ifdef FIX_BUGS
		if (CReplay::IsPlayingBack())
			return false;
#endif
		if(FindPlayerPed()->m_pWanted->GetWantedLevel() < 1)
			return false;
		if(FindPlayerVehicle() == nil)
			return false;
		if(FindPlayerVehicle() && FindPlayerVehicle()->IsBoat())
			return false;
		i = CPools::GetVehiclePool()->GetSize();
		while(--i >= 0){
			veh = CPools::GetVehiclePool()->GetSlot(i);
			if(veh && IsOtherPoliceCar(veh)){
				float dx = veh->GetPosition().x - FindPlayerCoors().x;
				float dy = veh->GetPosition().y - FindPlayerCoors().y;
				float dist = (veh->GetPosition() - FindPlayerCoors()).Magnitude();
				if(dist < 30.0f){
					if(dx*FindPlayerVehicle()->GetForward().x + dy*FindPlayerVehicle()->GetForward().y < 0.0f &&
					   veh->GetForward().x*FindPlayerVehicle()->GetForward().x + veh->GetForward().y*FindPlayerVehicle()->GetForward().y > 0.8f){
						TakeControl(veh, CCam::MODE_CAM_ON_A_STRING, JUMP_CUT, CAMCONTROL_OBBE);
						return true;
					}
				}
			}
		}
		return false;
	case OBBE_COPCAR_WHEEL:
#ifdef FIX_BUGS
		if (CReplay::IsPlayingBack())
			return false;
#endif
		if(FindPlayerPed()->m_pWanted->GetWantedLevel() < 1)
			return false;
		if(FindPlayerVehicle() == nil)
			return false;
		if(FindPlayerVehicle() && FindPlayerVehicle()->IsBoat())
			return false;
		i = CPools::GetVehiclePool()->GetSize();
		while(--i >= 0){
			veh = CPools::GetVehiclePool()->GetSlot(i);
			if(veh && veh->IsCar() && veh != FindPlayerVehicle() && veh->bIsLawEnforcer){
				float dx = veh->GetPosition().x - FindPlayerCoors().x;
				float dy = veh->GetPosition().y - FindPlayerCoors().y;
				float dist = (veh->GetPosition() - FindPlayerCoors()).Magnitude();
				if(dist < 30.0f){
					if(dx*FindPlayerVehicle()->GetForward().x + dy*FindPlayerVehicle()->GetForward().y < 0.0f &&
					   veh->GetForward().x*FindPlayerVehicle()->GetForward().x + veh->GetForward().y*FindPlayerVehicle()->GetForward().y > 0.8f){
						target = Multiply3x3(veh->GetMatrix(), CVector(-1.4f, -2.3f, 0.3f));
						target += veh->GetPosition();
						if(!CWorld::GetIsLineOfSightClear(veh->GetPosition(), target, true, false, false, false, false, false, false))
							return false;
						TakeControl(veh, CCam::MODE_WHEELCAM, JUMP_CUT, CAMCONTROL_OBBE);
						return true;
					}
				}
			}
		}
		return false;

	case OBBE_9:
		camPos = FindPlayerCoors();
		playerSpeed = FindPlayerSpeed();
		playerSpeed.z = 0.0f;
		playerSpeed.Normalise();
		camPos += 15.0f*playerSpeed;
		camPos += CVector(2.0f, 1.0f, 0.0f);

		ground = CWorld::FindGroundZFor3DCoord(camPos.x, camPos.y, camPos.z+5.0f, &foundGround);
		if(foundGround)
			camPos.z = ground + 0.5f;
		else{
			ground = CWorld::FindRoofZFor3DCoord(camPos.x, camPos.y, camPos.z-5.0f, &foundGround);
			if(foundGround)
				camPos.z = ground + 0.5f;
		}
		if(!CWorld::GetIsLineOfSightClear(FindPlayerCoors(), camPos, true, false, false, false, false, false, false))
			return false;

		SetCamPositionForFixedMode(camPos, CVector(0.0f, 0.0f, 0.0f));
		TakeControl(FindPlayerEntity(), CCam::MODE_FIXED, JUMP_CUT, CAMCONTROL_OBBE);
		return true;
	case OBBE_10:
		camPos = FindPlayerCoors();
		playerSpeed = FindPlayerSpeed();
		playerSpeed.z = 0.0f;
		playerSpeed.Normalise();
		camPos += 5.0f*playerSpeed;
		camPos += CVector(2.0f, 1.0f, 0.5f);

		if(!CWorld::GetIsLineOfSightClear(FindPlayerCoors(), camPos, true, false, false, false, false, false, false))
			return false;

		SetCamPositionForFixedMode(camPos, CVector(0.0f, 0.0f, 0.0f));
		TakeControl(FindPlayerEntity(), CCam::MODE_FIXED, JUMP_CUT, CAMCONTROL_OBBE);
		return true;
	case OBBE_11:
		camPos = FindPlayerCoors();
		playerSpeed = FindPlayerSpeed();
		playerSpeed.z = 0.0f;
		playerSpeed.Normalise();
		camPos += 20.0f*playerSpeed;
		camPos += CVector(2.0f, 1.0f, 20.0f);

		if(!CWorld::GetIsLineOfSightClear(FindPlayerCoors(), camPos, true, false, false, false, false, false, false))
			return false;

		SetCamPositionForFixedMode(camPos, CVector(0.0f, 0.0f, 0.0f));
		TakeControl(FindPlayerEntity(), CCam::MODE_FIXED, JUMP_CUT, CAMCONTROL_OBBE);
		return true;
	case OBBE_12:
		camPos = FindPlayerCoors();
		playerSpeed = FindPlayerSpeed();
		playerSpeed.z = 0.0f;
		playerSpeed.Normalise();
		camPos += 5.0f*playerSpeed;
		camPos += CVector(2.0f, 1.0f, 10.5f);

		if(!CWorld::GetIsLineOfSightClear(FindPlayerCoors(), camPos, true, false, false, false, false, false, false))
			return false;

		SetCamPositionForFixedMode(camPos, CVector(0.0f, 0.0f, 0.0f));
		TakeControl(FindPlayerEntity(), CCam::MODE_FIXED, JUMP_CUT, CAMCONTROL_OBBE);
		return true;
	case OBBE_13:
#ifdef FIX_BUGS
		TakeControl(FindPlayerEntity(), CCam::MODE_TOP_DOWN_PED, JUMP_CUT, CAMCONTROL_OBBE);
#else
		TakeControl(FindPlayerEntity(), CCam::MODE_TOPDOWN, JUMP_CUT, CAMCONTROL_OBBE);
#endif
		return true;
	default:
		return false;
	}
}

int32 SequenceOfCams[16] = {
	OBBE_WHEEL, OBBE_COPCAR, OBBE_3, OBBE_1, OBBE_3, OBBE_COPCAR_WHEEL,
	OBBE_2, OBBE_3, OBBE_COPCAR_WHEEL, OBBE_COPCAR, OBBE_2, OBBE_3,
	OBBE_5, OBBE_3,
	OBBE_ONSTRING	// actually unused...
};

void
CCamera::ProcessObbeCinemaCameraCar(void)
{
	static int OldMode = -1;
	static int32 TimeForNext = 0;
	int i = 0;

	if(!bDidWeProcessAnyCinemaCam){
		OldMode = -1;
		CHud::SetHelpMessage(TheText.Get("CINCAM"), true);
	}

	if(!bDidWeProcessAnyCinemaCam || IsItTimeForNewcam(SequenceOfCams[OldMode], TimeForNext)){
		// This is very strange code...
		for(OldMode = (OldMode+1) % 14;
		    !TryToStartNewCamMode(SequenceOfCams[OldMode]) && i <= 14;
		    OldMode = (OldMode+1) % 14)
			i++;
		TimeForNext = CTimer::GetTimeInMilliseconds();
		if(i >= 14){
			OldMode = 14;
			TryToStartNewCamMode(SequenceOfCams[14]);
		}
	}

	m_iModeObbeCamIsInForCar = OldMode;
	bDidWeProcessAnyCinemaCam = true;
}

int32 SequenceOfPedCams[5] = { OBBE_9, OBBE_10, OBBE_11, OBBE_12, OBBE_13 };

void
CCamera::ProcessObbeCinemaCameraPed(void)
{
	// static bool bObbePedProcessed = false;	// unused
	static int PedOldMode = -1;
	static int32 PedTimeForNext = 0;

	if(!bDidWeProcessAnyCinemaCam)
		PedOldMode = -1;

	if(!bDidWeProcessAnyCinemaCam || IsItTimeForNewcam(SequenceOfPedCams[PedOldMode], PedTimeForNext)){
		for(PedOldMode = (PedOldMode+1) % 5;
		    !TryToStartNewCamMode(SequenceOfPedCams[PedOldMode]);
		    PedOldMode = (PedOldMode+1) % 5);
		PedTimeForNext = CTimer::GetTimeInMilliseconds();
	}
	bDidWeProcessAnyCinemaCam = true;
}

void
CCamera::DontProcessObbeCinemaCamera(void)
{
	bDidWeProcessAnyCinemaCam = false;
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

void
CCamera::SetZoomValueCamStringScript(int16 dist)
{
#ifdef FREE_CAM
	if (bFreeCam) {
		switch (dist) {
		case 0: m_fCarZoomValueScript = ((CVehicle*)Cams[ActiveCam].CamTargetEntity)->IsBoat() ? FREE_BOAT_ZOOM_VALUE_1 : FREE_CAR_ZOOM_VALUE_1; break;
		case 1: m_fCarZoomValueScript = ((CVehicle*)Cams[ActiveCam].CamTargetEntity)->IsBoat() ? FREE_BOAT_ZOOM_VALUE_2 : FREE_CAR_ZOOM_VALUE_2; break;
		case 2: m_fCarZoomValueScript = ((CVehicle*)Cams[ActiveCam].CamTargetEntity)->IsBoat() ? FREE_BOAT_ZOOM_VALUE_3 : FREE_CAR_ZOOM_VALUE_3; break;
		default: break;
		}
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














