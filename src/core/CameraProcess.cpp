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

#ifdef IMPROVED_CAMERA
#define KEYJUSTDOWN(k) ControlsManager.GetIsKeyboardKeyJustDown((RsKeyCodes)k)
#define KEYDOWN(k) ControlsManager.GetIsKeyboardKeyDown((RsKeyCodes)k)
#define CTRLJUSTDOWN(key) \
	       ((KEYDOWN(rsLCTRL) || KEYDOWN(rsRCTRL)) && KEYJUSTDOWN((RsKeyCodes)key) || \
	        (KEYJUSTDOWN(rsLCTRL) || KEYJUSTDOWN(rsRCTRL)) && KEYDOWN((RsKeyCodes)key))
#define CTRLDOWN(key) ((KEYDOWN(rsLCTRL) || KEYDOWN(rsRCTRL)) && KEYDOWN((RsKeyCodes)key))
#endif

static bool
IsFreeToLookAtPlayer(CCamera *camera)
{
	return !camera->m_bLookingAtVector && camera->m_bLookingAtPlayer && !CCullZones::CamStairsForPlayer() && !camera->m_bPlayerIsInGarage;
}

static bool
HasPedLookedAround(CCamera *camera, int OtherCam)
{
	return camera->Cams[OtherCam].CamTargetEntity &&
	       camera->pTargetEntity && camera->pTargetEntity->IsPed() &&
	       !camera->Cams[OtherCam].CamTargetEntity->IsVehicle() &&
	       camera->Cams[camera->ActiveCam].Mode != CCam::MODE_TOP_DOWN_PED && camera->Cams[camera->ActiveCam].DirectionWasLooking != LOOKING_FORWARD;
}

static void
TurnOtherCamBack(CCamera *camera)
{
	if(camera->m_uiTransitionState != 0){
		int OtherCam = (camera->ActiveCam+1)%2;
		if(HasPedLookedAround(camera, OtherCam)){
			camera->Cams[OtherCam].Source = camera->Cams[camera->ActiveCam%2].SourceBeforeLookBehind;
			camera->Orientation += PI;
		}
	}
}

static bool
MustUpdateTarget(CCamera *camera)
{
	return camera->m_bLookingAtPlayer || camera->m_bTargetJustBeenOnTrain || camera->WhoIsInControlOfTheCamera == CAMCONTROL_OBBE;
}

static bool
IsInTippedCar(int mode)
{
	return mode == CCam::MODE_1STPERSON && FindPlayerVehicle() && FindPlayerVehicle()->GetUp().z < 0.2f;
}

static void
UpdateTargets(CCamera *camera)
{
	// Update target entity
	if(MustUpdateTarget(camera))
		camera->UpdateTargetEntity();
	if(camera->pTargetEntity == nil)
		camera->pTargetEntity = FindPlayerPed();
	if(camera->Cams[camera->ActiveCam].CamTargetEntity == nil)
		camera->Cams[camera->ActiveCam].CamTargetEntity = camera->pTargetEntity;
	if(camera->Cams[(camera->ActiveCam+1)%2].CamTargetEntity == nil)
		camera->Cams[(camera->ActiveCam+1)%2].CamTargetEntity = camera->pTargetEntity;
}

static float
FindBetaOfDirection(const CVector &dir)
{
	if(dir.x == 0.0f && dir.y == 0.0f)
		return 0.0f;
	else
		return CGeneral::GetATanOfXY(dir.x, dir.y);
}

static void
StopFinishedTransition(CCamera *camera)
{
	if(camera->m_uiTransitionState != 0){
#ifdef PS2_CAM_TRANSITION
		if(!camera->m_bWaitForInterpolToFinish){
			camera->Cams[(camera->ActiveCam+1)%2].Process();
			camera->Cams[(camera->ActiveCam+1)%2].ProcessSpecialHeightRoutines();
		}
#else
		// done in CamControl on PS2 it seems
		if(CTimer::GetTimeInMilliseconds() > camera->m_uiTransitionDuration+camera->m_uiTimeTransitionStart){
			camera->m_uiTransitionState = 0;
			camera->m_vecDoingSpecialInterPolation = false;
			camera->m_bWaitForInterpolToFinish = false;
		}
#endif
	}
}

static void
MakeAxesUpright(CCamera *camera, CVector &CamFront, CVector &CamUp)
{
	CVector CamRight;

	if(camera->Cams[camera->ActiveCam].Mode == CCam::MODE_TOPDOWN || camera->Cams[camera->ActiveCam].Mode == CCam::MODE_TOP_DOWN_PED){
		CamFront.Normalise();
		CamRight = CVector(-1.0f, 0.0f, 0.0f);
		CamUp = CrossProduct(CamFront, CamRight);
		CamUp.Normalise();
	}else{
		CamFront.Normalise();
		CamUp.Normalise();
		CamRight = CrossProduct(CamFront, CamUp);
		CamRight.Normalise();
		CamUp = CrossProduct(CamRight, CamFront);
		CamUp.Normalise();
	}
}

static void
MoveInFrontOfWall(CCamera *camera, CVector &CamSource)
{
	if(camera->m_uiTransitionState != 0)
		if(IsFreeToLookAtPlayer(camera)){
			CEntity *entity = nil;
			CColPoint colPoint;
			if(CWorld::ProcessLineOfSight(camera->pTargetEntity->GetPosition(), CamSource, colPoint, entity, true, false, false, true, false, true, true)){
				CamSource = colPoint.point;
				RwCameraSetNearClipPlane(Scene.camera, 0.05f);
			}
		}
}

static void
ProcessShake(CCamera *camera)
{
	// Process Shake
	float shakeStrength = camera->m_fCamShakeForce - 0.28f*(CTimer::GetTimeInMilliseconds()-camera->m_uiCamShakeStart)/1000.0f;
	shakeStrength = Clamp(shakeStrength, 0.0f, 2.0f);
	int shakeRand = CGeneral::GetRandomNumber();
	float shakeOffset = shakeStrength*0.1f;
	camera->GetMatrix().GetPosition().x += shakeOffset * ((shakeRand & 0xF) - 7);
	camera->GetMatrix().GetPosition().y += shakeOffset * (((shakeRand & 0xF0) >> 4) - 7);
	camera->GetMatrix().GetPosition().z += shakeOffset * (((shakeRand & 0xF00) >> 8) - 7);

	if(shakeOffset > 0.0f && camera->m_BlurType != MOTION_BLUR_SNIPER)
		camera->SetMotionBlurAlpha(Min((int)(shakeStrength*255.0f) + 25, 150));
}

static void
MoveRwCamera(CCamera *camera)
{
	if(camera->WorldViewerBeingUsed){
		RwFrame *frame = RwCameraGetFrame(camera->m_pRwCamera);
		CVector Source = camera->Cams[2].Source;
		CVector Front = camera->Cams[2].Front;
		CVector Up = camera->Cams[2].Up;

		camera->GetMatrix().GetRight() = CrossProduct(Up, Front);
		camera->GetMatrix().GetForward() = Front;
		camera->GetMatrix().GetUp() = Up;
		camera->GetMatrix().GetPosition() = Source;

		CDraw::SetFOV(camera->Cams[2].FOV);
		camera->m_vecGameCamPos = camera->Cams[camera->ActiveCam].Source;

		*RwMatrixGetPos(RwFrameGetMatrix(frame)) = camera->GetPosition();
		*RwMatrixGetAt(RwFrameGetMatrix(frame)) = camera->GetForward();
		*RwMatrixGetUp(RwFrameGetMatrix(frame)) = camera->GetUp();
		*RwMatrixGetRight(RwFrameGetMatrix(frame)) = camera->GetRight();
		RwMatrixUpdate(RwFrameGetMatrix(frame));
		RwFrameUpdateObjects(frame);
	}else{
		RwFrame *frame = RwCameraGetFrame(camera->m_pRwCamera);
		camera->m_vecGameCamPos = camera->GetPosition();
		*RwMatrixGetPos(RwFrameGetMatrix(frame)) = camera->GetPosition();
		*RwMatrixGetAt(RwFrameGetMatrix(frame)) = camera->GetForward();
		*RwMatrixGetUp(RwFrameGetMatrix(frame)) = camera->GetUp();
		*RwMatrixGetRight(RwFrameGetMatrix(frame)) = camera->GetRight();
		RwMatrixUpdate(RwFrameGetMatrix(frame));
		RwFrameUpdateObjects(frame);
	}
}

static void
SetLodDistance(CCamera *camera)
{
	if(!CCutsceneMgr::IsRunning() || CCutsceneMgr::UseLodMultiplier()){
		camera->LODDistMultiplier = 70.0f/CDraw::GetFOV();
#ifndef FIX_BUGS
		// makes no sense and gone in VC
		camera->LODDistMultiplier *= CDraw::GetAspectRatio()/(4.0f/3.0f);
#endif
	}else
		camera->LODDistMultiplier = 1.0f;
#if GTA_VERSION > GTA3_PS2_160
	camera->GenerationDistMultiplier = camera->LODDistMultiplier;
	camera->LODDistMultiplier *= CRenderer::ms_lodDistScale;
#else
	camera->GenerationDistMultiplier = 1.0f;	// temporary
#endif
}

static void
KeepTrackOfSpeed(CCamera *camera)
{
	if(camera->m_bJustInitalised || camera->m_bJust_Switched){
		camera->m_PreviousCameraPosition = camera->GetPosition();
		camera->m_bJustInitalised = false;
	}
	camera->m_CameraSpeedSoFar += (camera->GetPosition() - camera->m_PreviousCameraPosition).Magnitude();
	camera->m_iNumFramesSoFar++;
	if(camera->m_iNumFramesSoFar == camera->m_iWorkOutSpeedThisNumFrames){
		camera->m_CameraAverageSpeed = camera->m_CameraSpeedSoFar / camera->m_iWorkOutSpeedThisNumFrames;
		camera->m_CameraSpeedSoFar = 0.0f;
		camera->m_iNumFramesSoFar = 0;
	}
	camera->m_PreviousCameraPosition = camera->GetPosition();
}

static void
ProcessFades(CCamera *camera)
{
	if(camera->m_bFading)
		camera->ProcessFade();
	if(camera->m_bMusicFading)
		camera->ProcessMusicFade();
	if(camera->m_WideScreenOn)
		camera->ProcessWideScreenOn();
}

static void
SwitchWorldViewer(CCamera *camera)
{
#ifdef IMPROVED_CAMERA
	if(CPad::GetPad(1)->GetCircleJustDown() || CTRLJUSTDOWN('B')){
#else
	if(CPad::GetPad(1)->GetCircleJustDown()){
#endif
		camera->WorldViewerBeingUsed = !camera->WorldViewerBeingUsed;
		if(camera->WorldViewerBeingUsed)
			camera->InitialiseCameraForDebugMode();
		else
			CPad::m_bMapPadOneToPadTwo = false;
	}
}

static void
ProcessDebugCamera(CCamera *camera)
{
	if(!gbModelViewer)
		camera->Cams[camera->ActiveCam].PrintMode();
	if(camera->WorldViewerBeingUsed)
		camera->Cams[2].Process();
}

static void
UpdateDistanceToWater(CCamera *camera)
{
	if((CTimer::GetFrameCounter()&0xF) == 3)
		camera->DistanceToWater = CWaterLevel::CalcDistanceToWater(camera->GetPosition().x, camera->GetPosition().y);
}

static void
TurnCamBack(CCamera *camera)
{
	if(camera->Cams[camera->ActiveCam].DirectionWasLooking != LOOKING_FORWARD && camera->Cams[camera->ActiveCam].Mode != CCam::MODE_TOP_DOWN_PED){
		camera->Cams[camera->ActiveCam].Source = camera->Cams[camera->ActiveCam].SourceBeforeLookBehind;
		camera->Orientation += PI;
	}
}

#ifndef PS2_CAM_TRANSITION
static void
LookJustAtPlayer(CCamera *camera, CVector &CamSource, float inter, float PlayerMinDist)
{
	if(camera->m_bItsOkToLookJustAtThePlayer){
		camera->m_vecTargetWhenInterPol.x = FindPlayerPed()->GetPosition().x;
		camera->m_vecTargetWhenInterPol.y = FindPlayerPed()->GetPosition().y;
		camera->m_fBetaWhenInterPol = camera->m_fStartingBetaForInterPol + inter*camera->m_fBetaSpeedAtStartInter;

		float dist = (CamSource - camera->m_vecTargetWhenInterPol).Magnitude2D();
		if(dist < PlayerMinDist){
			if(dist > 0.0f){
				CamSource.x = camera->m_vecTargetWhenInterPol.x + PlayerMinDist*Cos(camera->m_fBetaWhenInterPol);
				CamSource.y = camera->m_vecTargetWhenInterPol.y + PlayerMinDist*Sin(camera->m_fBetaWhenInterPol);
			}else{
				// can only be 0.0 now...
				float beta = CGeneral::GetATanOfXY(camera->Cams[camera->ActiveCam].Front.x, camera->Cams[camera->ActiveCam].Front.y);
				CamSource.x = camera->m_vecTargetWhenInterPol.x + PlayerMinDist*Cos(beta);
				CamSource.y = camera->m_vecTargetWhenInterPol.y + PlayerMinDist*Sin(beta);
			}
		}else{
			CamSource.x = camera->m_vecTargetWhenInterPol.x + dist*Cos(camera->m_fBetaWhenInterPol);
			CamSource.y = camera->m_vecTargetWhenInterPol.y + dist*Sin(camera->m_fBetaWhenInterPol);
		}
	}
}
#endif

#ifndef PS2_CAM_TRANSITION
static float
FindFractionOfTransition(CCamera *camera)
{
	uint32 currentTime = CTimer::GetTimeInMilliseconds() - camera->m_uiTimeTransitionStart;
	if(currentTime >= camera->m_uiTransitionDuration)
		currentTime = camera->m_uiTransitionDuration;
	return (float) currentTime / camera->m_uiTransitionDuration;
}
#endif

#ifndef PS2_CAM_TRANSITION
static float
FindStopMovingInter(CCamera *camera, float fractionInter)
{
	float inter;
	if(camera->m_fFractionInterToStopMoving == 0.0f)
		inter = 0.0f;
	else
		inter = (camera->m_fFractionInterToStopMoving - fractionInter)/camera->m_fFractionInterToStopMoving;
	inter = 0.5f - 0.5*Cos(inter*PI);	// smooth it
	return inter;
}
#endif

#ifndef PS2_CAM_TRANSITION
static float
FindCatchUpInter(CCamera *camera, float fractionInter)
{
	float inter;
	if(camera->m_fFractionInterToStopCatchUp == 0.0f)
		inter = 0.0f;
	else
		inter = (fractionInter - camera->m_fFractionInterToStopMoving)/camera->m_fFractionInterToStopCatchUp;
	inter = 0.5f - 0.5*Cos(inter*PI);	// smooth it
	return inter;
}
#endif

static bool
IsLookingAroundInVehicle(CCamera *camera)
{
	return camera->Cams[camera->ActiveCam].DirectionWasLooking != LOOKING_FORWARD && camera->pTargetEntity->IsVehicle();
}

#ifdef PS2_CAM_TRANSITION
static void
TakeOldCameraValues(CCamera *camera, bool WasPreviouslyInterSyhonFollowPed, const CVector &PreviousFudgedTargetCoors)
{
	if(camera->m_vecDoingSpecialInterPolation){
		camera->Cams[(camera->ActiveCam+1)%2].Source = camera->m_vecOldSourceForInter;
		camera->Cams[(camera->ActiveCam+1)%2].Front = camera->m_vecOldFrontForInter;
		camera->Cams[(camera->ActiveCam+1)%2].Up = camera->m_vecOldUpForInter;
		camera->Cams[(camera->ActiveCam+1)%2].FOV = camera->m_vecOldFOVForInter;
		if(WasPreviouslyInterSyhonFollowPed)
			camera->Cams[(camera->ActiveCam+1)%2].m_cvecTargetCoorsForFudgeInter.z = PreviousFudgedTargetCoors.z;
	}
}
#endif

void
CCamera::Process(void)
{
	// static bool InterpolatorNotInitialised = true;	// unused
	static CVector PreviousFudgedTargetCoors;	// only PS2
	static float PlayerMinDist = 1.6f;	// not on PS2
	static bool WasPreviouslyInterSyhonFollowPed = false;	// only used on PS2
	float FOV = 0.0f;
	float oldBeta, newBeta;
	float deltaBeta = 0.0f;
	bool lookLRBVehicle = false;
	CVector CamFront, CamUp, CamRight, CamSource, Target;

	m_bJust_Switched = false;
	m_RealPreviousCameraPosition = GetPosition();

	UpdateTargets(this);

	CamControl();
	ProcessFades(this);

	SwitchWorldViewer(this);

	RwCameraSetNearClipPlane(Scene.camera, DEFAULT_NEAR);

	oldBeta = FindBetaOfDirection(Cams[ActiveCam].Front);

	Cams[ActiveCam].Process();
	Cams[ActiveCam].ProcessSpecialHeightRoutines();

	newBeta = FindBetaOfDirection(Cams[ActiveCam].Front);


	// Stop transition when it's done
	StopFinishedTransition(this);

	if(m_bUseNearClipScript)
		RwCameraSetNearClipPlane(Scene.camera, m_fNearClipScript);

	deltaBeta = newBeta - oldBeta;
	while(deltaBeta >= PI) deltaBeta -= 2*PI;
	while(deltaBeta < -PI) deltaBeta += 2*PI;
	if(Abs(deltaBeta) > 0.3f)
		m_bJust_Switched = true;

	// Debug stuff
	ProcessDebugCamera(this);

	if(IsLookingAroundInVehicle(this))
		lookLRBVehicle = true;

	if(m_uiTransitionState != 0 && !lookLRBVehicle){
		// Process transition
#ifdef PS2_CAM_TRANSITION
		bool lookingAtPlayerNow = false;
		bool wasLookingAtPlayer = false;
		bool transitionPedMode = false;
		bool setWait = false;
		if(Cams[ActiveCam].CamTargetEntity == Cams[(ActiveCam+1)%2].CamTargetEntity){
			if(Cams[ActiveCam].Mode == CCam::MODE_SYPHON ||
			   Cams[ActiveCam].Mode == CCam::MODE_SYPHON_CRIM_IN_FRONT ||
			   Cams[ActiveCam].Mode == CCam::MODE_FOLLOWPED ||
			   Cams[ActiveCam].Mode == CCam::MODE_SPECIAL_FIXED_FOR_SYPHON)
				lookingAtPlayerNow = true;
			if(Cams[(ActiveCam+1)%2].Mode == CCam::MODE_SYPHON ||
			   Cams[(ActiveCam+1)%2].Mode == CCam::MODE_SYPHON_CRIM_IN_FRONT ||
			   Cams[(ActiveCam+1)%2].Mode == CCam::MODE_FOLLOWPED ||
			   Cams[(ActiveCam+1)%2].Mode == CCam::MODE_SPECIAL_FIXED_FOR_SYPHON)	// checked twice for some reason
				wasLookingAtPlayer = true;

			if(!m_vecDoingSpecialInterPolation &&
			   (Cams[ActiveCam].Mode == CCam::MODE_FOLLOWPED || Cams[ActiveCam].Mode == CCam::MODE_FIGHT_CAM) &&
			   (Cams[(ActiveCam+1)%2].Mode == CCam::MODE_FOLLOWPED || Cams[(ActiveCam+1)%2].Mode == CCam::MODE_FIGHT_CAM))
				transitionPedMode = true;
		}

		if(lookingAtPlayerNow && wasLookingAtPlayer){
			CVector playerDist;
			playerDist.x = FindPlayerPed()->GetPosition().x - GetPosition().x;
			playerDist.y = FindPlayerPed()->GetPosition().y - GetPosition().y;
			playerDist.z = FindPlayerPed()->GetPosition().z - GetPosition().z;
			if(playerDist.Magnitude() > 17.5f &&
			   (Cams[ActiveCam].Mode == CCam::MODE_SYPHON || Cams[ActiveCam].Mode == CCam::MODE_SYPHON_CRIM_IN_FRONT))
				setWait = true;
		}
		if(setWait)
			m_bWaitForInterpolToFinish = true;


		uint32 currentTime = CTimer::GetTimeInMilliseconds() - m_uiTimeTransitionStart;
		if(currentTime >= m_uiTransitionDuration)
			currentTime = m_uiTransitionDuration;
		float inter = (float) currentTime / m_uiTransitionDuration;
		inter = 0.5f - 0.5*Cos(inter*PI);	// smooth it

		TakeOldCameraValues(this, WasPreviouslyInterSyhonFollowPed, PreviousFudgedTargetCoors);

		CamSource = inter*Cams[ActiveCam].Source + (1.0f-inter)*Cams[(ActiveCam+1)%2].Source;
		FOV = inter*Cams[ActiveCam].FOV + (1.0f-inter)*Cams[(ActiveCam+1)%2].FOV;

		CVector tmpFront = Cams[(ActiveCam+1)%2].Front;
		float Alpha_other = CGeneral::GetATanOfXY(tmpFront.Magnitude2D(), tmpFront.z);
		if(Alpha_other > PI) Alpha_other -= TWOPI;
		float Beta_other = 0.0f;
		if(tmpFront.x != 0.0f || tmpFront.y != 0.0f)
			Beta_other = CGeneral::GetATanOfXY(-tmpFront.y, tmpFront.x);
		tmpFront = Cams[ActiveCam].Front;
		float Alpha_active = CGeneral::GetATanOfXY(tmpFront.Magnitude2D(), tmpFront.z);
		if(Alpha_active > PI) Alpha_active -= TWOPI;
		float Beta_active = 0.0f;
		if(tmpFront.x != 0.0f || tmpFront.y != 0.0f)
			Beta_active = CGeneral::GetATanOfXY(-tmpFront.y, tmpFront.x);

		float DeltaBeta = Beta_active - Beta_other;
		float Alpha = inter*Alpha_active + (1.0f-inter)*Alpha_other;

		if(m_uiTransitionJUSTStarted){
			while(DeltaBeta > PI) DeltaBeta -= TWOPI;
			while(DeltaBeta <= -PI) DeltaBeta += TWOPI;
			m_uiTransitionJUSTStarted = false;
		}else{
			if(DeltaBeta < m_fOldBetaDiff)
				while(Abs(DeltaBeta - m_fOldBetaDiff) > PI) DeltaBeta += TWOPI;
			else
				while(Abs(DeltaBeta - m_fOldBetaDiff) > PI) DeltaBeta -= TWOPI;
		}
		m_fOldBetaDiff = DeltaBeta;
		float Beta = inter*DeltaBeta + Beta_other;

		CVector FudgedTargetCoors;
		if(lookingAtPlayerNow && wasLookingAtPlayer){
			// BUG? how is this interpolation ever used when values are overwritten below?
			float PlayerDist = (pTargetEntity->GetPosition() - CamSource).Magnitude2D();
			float MinDist = Min(Cams[(ActiveCam+1)%2].m_fMinDistAwayFromCamWhenInterPolating, Cams[ActiveCam].m_fMinDistAwayFromCamWhenInterPolating);
			if(PlayerDist < MinDist){
				CamSource.x = pTargetEntity->GetPosition().x - MinDist*Cos(Beta - HALFPI);
				CamSource.y = pTargetEntity->GetPosition().y - MinDist*Sin(Beta - HALFPI);
			}else{
				CamSource.x = pTargetEntity->GetPosition().x - PlayerDist*Cos(Beta - HALFPI);
				CamSource.y = pTargetEntity->GetPosition().y - PlayerDist*Sin(Beta - HALFPI);
			}

			CColPoint colpoint;
			CEntity *entity = nil;
			if(CWorld::ProcessLineOfSight(pTargetEntity->GetPosition(), CamSource, colpoint, entity, true, false, false, true, false, true, true)){
				CamSource = colpoint.point;
				RwCameraSetNearClipPlane(Scene.camera, 0.05f);
			}

			CamFront = pTargetEntity->GetPosition() - CamSource;
			FudgedTargetCoors = inter*Cams[ActiveCam].m_cvecTargetCoorsForFudgeInter + (1.0f-inter)*Cams[(ActiveCam+1)%2].m_cvecTargetCoorsForFudgeInter;
			PreviousFudgedTargetCoors = FudgedTargetCoors;
			CamFront.Normalise();
			CamUp = CVector(0.0f, 0.0f, 1.0f);
			CamRight = CrossProduct(CamFront, CamUp);
			CamRight.Normalise();
			CamUp = CrossProduct(CamRight, CamFront);

			WasPreviouslyInterSyhonFollowPed = true;
		}else
			WasPreviouslyInterSyhonFollowPed = false;

		if(transitionPedMode){
			FudgedTargetCoors = inter*Cams[ActiveCam].m_cvecTargetCoorsForFudgeInter + (1.0f-inter)*Cams[(ActiveCam+1)%2].m_cvecTargetCoorsForFudgeInter;
			PreviousFudgedTargetCoors = FudgedTargetCoors;
			CVector CamToTarget = pTargetEntity->GetPosition() - CamSource;
			float tmpBeta = CGeneral::GetATanOfXY(CamToTarget.x, CamToTarget.y);
			float PlayerDist = (pTargetEntity->GetPosition() - CamSource).Magnitude2D();
			float MinDist = Min(Cams[(ActiveCam+1)%2].m_fMinDistAwayFromCamWhenInterPolating, Cams[ActiveCam].m_fMinDistAwayFromCamWhenInterPolating);
			if(PlayerDist < MinDist){
				CamSource.x = pTargetEntity->GetPosition().x - MinDist*Cos(tmpBeta - HALFPI);
				CamSource.y = pTargetEntity->GetPosition().y - MinDist*Sin(tmpBeta - HALFPI);
			}
			CamFront = FudgedTargetCoors - CamSource;
			CamFront.Normalise();
			CamUp = CVector(0.0f, 0.0f, 1.0f);
			CamUp.Normalise();
			CamRight = CrossProduct(CamFront, CamUp);
			CamRight.Normalise();
			CamUp = CrossProduct(CamRight, CamFront);
			CamUp.Normalise();
		}else{
			CamFront.x = Cos(Alpha) * Sin(Beta);
			CamFront.y = Cos(Alpha) * -Cos(Beta);
			CamFront.z = Sin(Alpha);
			CamFront.Normalise();
			CamUp = inter*Cams[ActiveCam].Up + (1.0f-inter)*Cams[(ActiveCam+1)%2].Up;
			CamUp.Normalise();
			CamRight = CrossProduct(CamFront, CamUp);
			CamRight.Normalise();
			CamUp = CrossProduct(CamRight, CamFront);
			CamUp.Normalise();
		}
#else
		float fractionInter = FindFractionOfTransition(this);

		if(fractionInter <= m_fFractionInterToStopMoving){
			float inter = FindStopMovingInter(this, fractionInter);

			m_vecSourceWhenInterPol = m_cvecStartingSourceForInterPol + inter*m_cvecSourceSpeedAtStartInter;
			m_vecTargetWhenInterPol = m_cvecStartingTargetForInterPol + inter*m_cvecTargetSpeedAtStartInter;
			m_vecUpWhenInterPol = m_cvecStartingUpForInterPol + inter*m_cvecUpSpeedAtStartInter;
			m_fFOVWhenInterPol = m_fStartingFOVForInterPol + inter*m_fFOVSpeedAtStartInter;

			CamSource = m_vecSourceWhenInterPol;

			LookJustAtPlayer(this, CamSource, inter, PlayerMinDist);

			CamFront = m_vecTargetWhenInterPol - CamSource;
			StoreValuesDuringInterPol(CamSource, m_vecTargetWhenInterPol, m_vecUpWhenInterPol, m_fFOVWhenInterPol);
			Target = m_vecTargetWhenInterPol;
			CamFront.Normalise();
			if(m_bLookingAtPlayer)
				CamUp = CVector(0.0f, 0.0f, 1.0f);
			else
				CamUp = m_vecUpWhenInterPol;
			CamUp.Normalise();

			MakeAxesUpright(this, CamFront, CamUp);
			FOV = m_fFOVWhenInterPol;
		}else if(fractionInter > m_fFractionInterToStopMoving && fractionInter <= 1.0f){
			float inter = FindCatchUpInter(this, fractionInter);

			CamSource = m_vecSourceWhenInterPol + inter*(Cams[ActiveCam].Source - m_vecSourceWhenInterPol);
			FOV = m_fFOVWhenInterPol + inter*(Cams[ActiveCam].FOV - m_fFOVWhenInterPol);
			Target = m_vecTargetWhenInterPol + inter*(Cams[ActiveCam].m_cvecTargetCoorsForFudgeInter - m_vecTargetWhenInterPol);
			CamUp = m_vecUpWhenInterPol + inter*(Cams[ActiveCam].Up - m_vecUpWhenInterPol);
			deltaBeta = Cams[ActiveCam].m_fTrueBeta - m_fBetaWhenInterPol;
			MakeAngleLessThan180(deltaBeta);
			float interpBeta = m_fBetaWhenInterPol + inter*deltaBeta;

			if(m_bItsOkToLookJustAtThePlayer){
				Target.x = FindPlayerPed()->GetPosition().x;
				Target.y = FindPlayerPed()->GetPosition().y;

				float dist = (CamSource - Target).Magnitude2D();
				if(dist < PlayerMinDist){
					if(dist > 0.0f){
						CamSource.x = Target.x + PlayerMinDist*Cos(interpBeta);
						CamSource.y = Target.y + PlayerMinDist*Sin(interpBeta);
					}else{
						// can only be 0.0 now...
						float beta = CGeneral::GetATanOfXY(Cams[ActiveCam].Front.x, Cams[ActiveCam].Front.y);
						CamSource.x = Target.x + PlayerMinDist*Cos(beta);
						CamSource.y = Target.y + PlayerMinDist*Sin(beta);
					}
				}else{
					CamSource.x = Target.x + dist*Cos(interpBeta);
					CamSource.y = Target.y + dist*Sin(interpBeta);
				}
			}

			CamFront = Target - CamSource;
			StoreValuesDuringInterPol(CamSource, Target, CamUp, FOV);
			CamFront.Normalise();
			if(m_bLookingAtPlayer)
				CamUp = CVector(0.0f, 0.0f, 1.0f);

			MakeAxesUpright(this, CamFront, CamUp);
#ifndef FIX_BUGS
			// BUG: FOV was already interpolated but m_fFOVWhenInterPol was not
			FOV = m_fFOVWhenInterPol;
#endif
		}

		CVector Dist = CamSource - Target;
		float DistOnGround = Dist.Magnitude2D();
		float Alpha = CGeneral::GetATanOfXY(DistOnGround, Dist.z);
		float Beta = CGeneral::GetATanOfXY(Dist.x, Dist.y);
		Cams[ActiveCam].KeepTrackOfTheSpeed(CamSource, Target, CamUp, Alpha, Beta, FOV);
#endif
	}else{
		// No transition, take Cam values directly
		if(WorldViewerBeingUsed){
			CamSource = Cams[2].Source;
			CamFront = Cams[2].Front;
			CamUp = Cams[2].Up;
			FOV = Cams[2].FOV;
		}else{
			CamSource = Cams[ActiveCam].Source;
			CamFront = Cams[ActiveCam].Front;
			CamUp = Cams[ActiveCam].Up;
			FOV = Cams[ActiveCam].FOV;
		}
		WasPreviouslyInterSyhonFollowPed = false;	// only used on PS2
	}

	MoveInFrontOfWall(this, CamSource);

	GetMatrix().GetRight() = CrossProduct(CamUp, CamFront);	// actually Left
	GetMatrix().GetForward() = CamFront;
	GetMatrix().GetUp() = CamUp;
	GetMatrix().GetPosition() = CamSource;

	ProcessShake(this);
	if(IsInTippedCar(Cams[ActiveCam].Mode))
		SetMotionBlur(230, 230, 230, 215, MOTION_BLUR_LIGHT_SCENE);

	CalculateDerivedValues();
	CDraw::SetFOV(FOV);

	// Set RW camera
	MoveRwCamera(this);

	CDraw::SetNearClipZ(RwCameraGetNearClipPlane(m_pRwCamera));
	CDraw::SetFarClipZ(RwCameraGetFarClipPlane(m_pRwCamera));

	UpdateSoundDistances();

	UpdateDistanceToWater(this);

	// LOD dist
	SetLodDistance(this);

	// Keep track of speed
	KeepTrackOfSpeed(this);

	// PS2 normalizes a CVector2D GetForward() here. is it used anywhere?

	TurnCamBack(this);

	TurnOtherCamBack(this);

	m_bCameraJustRestored = false;
}

void
CCamera::InitialiseCameraForDebugMode(void)
{
	if(FindPlayerVehicle())
		Cams[2].Source = FindPlayerVehicle()->GetPosition();
	else if(FindPlayerPed())
		Cams[2].Source = FindPlayerPed()->GetPosition();
	Cams[2].Alpha = 0.0f;
	Cams[2].Beta = 0.0f;
	Cams[2].Mode = CCam::MODE_DEBUG;
}

void
CCamera::CamShake(float strength, float x, float y, float z)
{
	CVector Dist = Cams[ActiveCam].Source - CVector(x, y, z);
	// a bit complicated...
	float dist2d = Sqrt(SQR(Dist.x) + SQR(Dist.y));
	float dist3d = Sqrt(SQR(dist2d) + SQR(Dist.z));
	if(dist3d > 100.0f) dist3d = 100.0f;
	if(dist3d < 0.0f) dist3d = 0.0f;
	float mult = 1.0f - dist3d/100.0f;

	float curForce = mult*(m_fCamShakeForce - (CTimer::GetTimeInMilliseconds() - m_uiCamShakeStart)/1000.0f);
	strength = mult*strength;
	if(Clamp(curForce, 0.0f, 2.0f) < strength){
		m_fCamShakeForce = strength;
		m_uiCamShakeStart = CTimer::GetTimeInMilliseconds();
	}
}

// This seems to be CCamera::CamShake(float) on PS2
void
CamShakeNoPos(CCamera *cam, float strength)
{
	float curForce = cam->m_fCamShakeForce - (CTimer::GetTimeInMilliseconds() - cam->m_uiCamShakeStart)/1000.0f;
	if(Clamp(curForce, 0.0f, 2.0f) < strength){
		cam->m_fCamShakeForce = strength;
		cam->m_uiCamShakeStart = CTimer::GetTimeInMilliseconds();
	}
}
