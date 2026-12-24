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

	// Update target entity
	if(m_bLookingAtPlayer || m_bTargetJustBeenOnTrain || WhoIsInControlOfTheCamera == CAMCONTROL_OBBE)
		UpdateTargetEntity();
	if(pTargetEntity == nil)
		pTargetEntity = FindPlayerPed();
	if(Cams[ActiveCam].CamTargetEntity == nil)
		Cams[ActiveCam].CamTargetEntity = pTargetEntity;
	if(Cams[(ActiveCam+1)%2].CamTargetEntity == nil)
		Cams[(ActiveCam+1)%2].CamTargetEntity = pTargetEntity;

	CamControl();
	if(m_bFading)
		ProcessFade();
	if(m_bMusicFading)
		ProcessMusicFade();
	if(m_WideScreenOn)
		ProcessWideScreenOn();

#ifdef IMPROVED_CAMERA
	if(CPad::GetPad(1)->GetCircleJustDown() || CTRLJUSTDOWN('B')){
#else
	if(CPad::GetPad(1)->GetCircleJustDown()){
#endif
		WorldViewerBeingUsed = !WorldViewerBeingUsed;
		if(WorldViewerBeingUsed)
			InitialiseCameraForDebugMode();
		else
			CPad::m_bMapPadOneToPadTwo = false;
	}

	RwCameraSetNearClipPlane(Scene.camera, DEFAULT_NEAR);

	if(Cams[ActiveCam].Front.x == 0.0f && Cams[ActiveCam].Front.y == 0.0f)
		oldBeta = 0.0f;
	else
		oldBeta = CGeneral::GetATanOfXY(Cams[ActiveCam].Front.x, Cams[ActiveCam].Front.y);

	Cams[ActiveCam].Process();
	Cams[ActiveCam].ProcessSpecialHeightRoutines();

	if(Cams[ActiveCam].Front.x == 0.0f && Cams[ActiveCam].Front.y == 0.0f)
		newBeta = 0.0f;
	else
		newBeta = CGeneral::GetATanOfXY(Cams[ActiveCam].Front.x, Cams[ActiveCam].Front.y);


	// Stop transition when it's done
	if(m_uiTransitionState != 0){
#ifdef PS2_CAM_TRANSITION
		if(!m_bWaitForInterpolToFinish){
			Cams[(ActiveCam+1)%2].Process();
			Cams[(ActiveCam+1)%2].ProcessSpecialHeightRoutines();
		}
#else
		// done in CamControl on PS2 it seems
		if(CTimer::GetTimeInMilliseconds() > m_uiTransitionDuration+m_uiTimeTransitionStart){
			m_uiTransitionState = 0;
			m_vecDoingSpecialInterPolation = false;
			m_bWaitForInterpolToFinish = false;
		}
#endif
	}

	if(m_bUseNearClipScript)
		RwCameraSetNearClipPlane(Scene.camera, m_fNearClipScript);

	deltaBeta = newBeta - oldBeta;
	while(deltaBeta >= PI) deltaBeta -= 2*PI;
	while(deltaBeta < -PI) deltaBeta += 2*PI;
	if(Abs(deltaBeta) > 0.3f)
		m_bJust_Switched = true;

	// Debug stuff
	if(!gbModelViewer)
		Cams[ActiveCam].PrintMode();
	if(WorldViewerBeingUsed)
		Cams[2].Process();

	if(Cams[ActiveCam].DirectionWasLooking != LOOKING_FORWARD && pTargetEntity->IsVehicle())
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

		if(m_vecDoingSpecialInterPolation){
			Cams[(ActiveCam+1)%2].Source = m_vecOldSourceForInter;
			Cams[(ActiveCam+1)%2].Front = m_vecOldFrontForInter;
			Cams[(ActiveCam+1)%2].Up = m_vecOldUpForInter;
			Cams[(ActiveCam+1)%2].FOV = m_vecOldFOVForInter;
			if(WasPreviouslyInterSyhonFollowPed)
				Cams[(ActiveCam+1)%2].m_cvecTargetCoorsForFudgeInter.z = PreviousFudgedTargetCoors.z;
		}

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
		uint32 currentTime = CTimer::GetTimeInMilliseconds() - m_uiTimeTransitionStart;
		if(currentTime >= m_uiTransitionDuration)
			currentTime = m_uiTransitionDuration;
		float fractionInter = (float) currentTime / m_uiTransitionDuration;

		if(fractionInter <= m_fFractionInterToStopMoving){
			float inter;
			if(m_fFractionInterToStopMoving == 0.0f)
				inter = 0.0f;
			else
				inter = (m_fFractionInterToStopMoving - fractionInter)/m_fFractionInterToStopMoving;
			inter = 0.5f - 0.5*Cos(inter*PI);	// smooth it

			m_vecSourceWhenInterPol = m_cvecStartingSourceForInterPol + inter*m_cvecSourceSpeedAtStartInter;
			m_vecTargetWhenInterPol = m_cvecStartingTargetForInterPol + inter*m_cvecTargetSpeedAtStartInter;
			m_vecUpWhenInterPol = m_cvecStartingUpForInterPol + inter*m_cvecUpSpeedAtStartInter;
			m_fFOVWhenInterPol = m_fStartingFOVForInterPol + inter*m_fFOVSpeedAtStartInter;

			CamSource = m_vecSourceWhenInterPol;

			if(m_bItsOkToLookJustAtThePlayer){
				m_vecTargetWhenInterPol.x = FindPlayerPed()->GetPosition().x;
				m_vecTargetWhenInterPol.y = FindPlayerPed()->GetPosition().y;
				m_fBetaWhenInterPol = m_fStartingBetaForInterPol + inter*m_fBetaSpeedAtStartInter;

				float dist = (CamSource - m_vecTargetWhenInterPol).Magnitude2D();
				if(dist < PlayerMinDist){
					if(dist > 0.0f){
						CamSource.x = m_vecTargetWhenInterPol.x + PlayerMinDist*Cos(m_fBetaWhenInterPol);
						CamSource.y = m_vecTargetWhenInterPol.y + PlayerMinDist*Sin(m_fBetaWhenInterPol);
					}else{
						// can only be 0.0 now...
						float beta = CGeneral::GetATanOfXY(Cams[ActiveCam].Front.x, Cams[ActiveCam].Front.y);
						CamSource.x = m_vecTargetWhenInterPol.x + PlayerMinDist*Cos(beta);
						CamSource.y = m_vecTargetWhenInterPol.y + PlayerMinDist*Sin(beta);
					}
				}else{
					CamSource.x = m_vecTargetWhenInterPol.x + dist*Cos(m_fBetaWhenInterPol);
					CamSource.y = m_vecTargetWhenInterPol.y + dist*Sin(m_fBetaWhenInterPol);
				}
			}

			CamFront = m_vecTargetWhenInterPol - CamSource;
			StoreValuesDuringInterPol(CamSource, m_vecTargetWhenInterPol, m_vecUpWhenInterPol, m_fFOVWhenInterPol);
			Target = m_vecTargetWhenInterPol;
			CamFront.Normalise();
			if(m_bLookingAtPlayer)
				CamUp = CVector(0.0f, 0.0f, 1.0f);
			else
				CamUp = m_vecUpWhenInterPol;
			CamUp.Normalise();

			if(Cams[ActiveCam].Mode == CCam::MODE_TOPDOWN || Cams[ActiveCam].Mode == CCam::MODE_TOP_DOWN_PED){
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
			FOV = m_fFOVWhenInterPol;
		}else if(fractionInter > m_fFractionInterToStopMoving && fractionInter <= 1.0f){
			float inter;
			if(m_fFractionInterToStopCatchUp == 0.0f)
				inter = 0.0f;
			else
				inter = (fractionInter - m_fFractionInterToStopMoving)/m_fFractionInterToStopCatchUp;
			inter = 0.5f - 0.5*Cos(inter*PI);	// smooth it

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

			if(Cams[ActiveCam].Mode == CCam::MODE_TOPDOWN || Cams[ActiveCam].Mode == CCam::MODE_TOP_DOWN_PED){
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

	if(m_uiTransitionState != 0)
		if(IsFreeToLookAtPlayer(this)){
			CEntity *entity = nil;
			CColPoint colPoint;
			if(CWorld::ProcessLineOfSight(pTargetEntity->GetPosition(), CamSource, colPoint, entity, true, false, false, true, false, true, true)){
				CamSource = colPoint.point;
				RwCameraSetNearClipPlane(Scene.camera, 0.05f);
			}
		}

	GetMatrix().GetRight() = CrossProduct(CamUp, CamFront);	// actually Left
	GetMatrix().GetForward() = CamFront;
	GetMatrix().GetUp() = CamUp;
	GetMatrix().GetPosition() = CamSource;

	// Process Shake
	float shakeStrength = m_fCamShakeForce - 0.28f*(CTimer::GetTimeInMilliseconds()-m_uiCamShakeStart)/1000.0f;
	shakeStrength = Clamp(shakeStrength, 0.0f, 2.0f);
	int shakeRand = CGeneral::GetRandomNumber();
	float shakeOffset = shakeStrength*0.1f;
	GetMatrix().GetPosition().x += shakeOffset * ((shakeRand & 0xF) - 7);
	GetMatrix().GetPosition().y += shakeOffset * (((shakeRand & 0xF0) >> 4) - 7);
	GetMatrix().GetPosition().z += shakeOffset * (((shakeRand & 0xF00) >> 8) - 7);

	if(shakeOffset > 0.0f && m_BlurType != MOTION_BLUR_SNIPER)
		SetMotionBlurAlpha(Min((int)(shakeStrength*255.0f) + 25, 150));
	if(Cams[ActiveCam].Mode == CCam::MODE_1STPERSON && FindPlayerVehicle() && FindPlayerVehicle()->GetUp().z < 0.2f)
		SetMotionBlur(230, 230, 230, 215, MOTION_BLUR_LIGHT_SCENE);

	CalculateDerivedValues();
	CDraw::SetFOV(FOV);

	// Set RW camera
	if(WorldViewerBeingUsed){
		RwFrame *frame = RwCameraGetFrame(m_pRwCamera);
		CVector Source = Cams[2].Source;
		CVector Front = Cams[2].Front;
		CVector Up = Cams[2].Up;

		GetMatrix().GetRight() = CrossProduct(Up, Front);
		GetMatrix().GetForward() = Front;
		GetMatrix().GetUp() = Up;
		GetMatrix().GetPosition() = Source;

		CDraw::SetFOV(Cams[2].FOV);
		m_vecGameCamPos = Cams[ActiveCam].Source;

		*RwMatrixGetPos(RwFrameGetMatrix(frame)) = GetPosition();
		*RwMatrixGetAt(RwFrameGetMatrix(frame)) = GetForward();
		*RwMatrixGetUp(RwFrameGetMatrix(frame)) = GetUp();
		*RwMatrixGetRight(RwFrameGetMatrix(frame)) = GetRight();
		RwMatrixUpdate(RwFrameGetMatrix(frame));
		RwFrameUpdateObjects(frame);
	}else{
		RwFrame *frame = RwCameraGetFrame(m_pRwCamera);
		m_vecGameCamPos = GetPosition();
		*RwMatrixGetPos(RwFrameGetMatrix(frame)) = GetPosition();
		*RwMatrixGetAt(RwFrameGetMatrix(frame)) = GetForward();
		*RwMatrixGetUp(RwFrameGetMatrix(frame)) = GetUp();
		*RwMatrixGetRight(RwFrameGetMatrix(frame)) = GetRight();
		RwMatrixUpdate(RwFrameGetMatrix(frame));
		RwFrameUpdateObjects(frame);
	}

	CDraw::SetNearClipZ(RwCameraGetNearClipPlane(m_pRwCamera));
	CDraw::SetFarClipZ(RwCameraGetFarClipPlane(m_pRwCamera));

	UpdateSoundDistances();

	if((CTimer::GetFrameCounter()&0xF) == 3)
		DistanceToWater = CWaterLevel::CalcDistanceToWater(GetPosition().x, GetPosition().y);

	// LOD dist
	if(!CCutsceneMgr::IsRunning() || CCutsceneMgr::UseLodMultiplier()){
		LODDistMultiplier = 70.0f/CDraw::GetFOV();
#ifndef FIX_BUGS
		// makes no sense and gone in VC
		LODDistMultiplier *= CDraw::GetAspectRatio()/(4.0f/3.0f);
#endif
	}else
		LODDistMultiplier = 1.0f;
#if GTA_VERSION > GTA3_PS2_160
	GenerationDistMultiplier = LODDistMultiplier;
	LODDistMultiplier *= CRenderer::ms_lodDistScale;
#else
	GenerationDistMultiplier = 1.0f;	// temporary
#endif

	// Keep track of speed
	if(m_bJustInitalised || m_bJust_Switched){
		m_PreviousCameraPosition = GetPosition();
		m_bJustInitalised = false;
	}
	m_CameraSpeedSoFar += (GetPosition() - m_PreviousCameraPosition).Magnitude();
	m_iNumFramesSoFar++;
	if(m_iNumFramesSoFar == m_iWorkOutSpeedThisNumFrames){
		m_CameraAverageSpeed = m_CameraSpeedSoFar / m_iWorkOutSpeedThisNumFrames;
		m_CameraSpeedSoFar = 0.0f;
		m_iNumFramesSoFar = 0;
	}
	m_PreviousCameraPosition = GetPosition();

	// PS2 normalizes a CVector2D GetForward() here. is it used anywhere?

	if(Cams[ActiveCam].DirectionWasLooking != LOOKING_FORWARD && Cams[ActiveCam].Mode != CCam::MODE_TOP_DOWN_PED){
		Cams[ActiveCam].Source = Cams[ActiveCam].SourceBeforeLookBehind;
		Orientation += PI;
	}

	if(m_uiTransitionState != 0){
		int OtherCam = (ActiveCam+1)%2;
		if(Cams[OtherCam].CamTargetEntity &&
		   pTargetEntity && pTargetEntity->IsPed() &&
		   !Cams[OtherCam].CamTargetEntity->IsVehicle() &&
		   Cams[ActiveCam].Mode != CCam::MODE_TOP_DOWN_PED && Cams[ActiveCam].DirectionWasLooking != LOOKING_FORWARD){
			Cams[OtherCam].Source = Cams[ActiveCam%2].SourceBeforeLookBehind;
			Orientation += PI;
		}
	}

	m_bCameraJustRestored = false;
}

const float SOUND_DIST = 20.0f;

static bool
IsFirstPersonView(int16 mode)
{
	return mode == CCam::MODE_1STPERSON ||
	       mode == CCam::MODE_SNIPER ||
	       mode == CCam::MODE_SNIPER_RUNABOUT ||
	       mode == CCam::MODE_ROCKETLAUNCHER_RUNABOUT ||
	       mode == CCam::MODE_1STPERSON_RUNABOUT ||
	       mode == CCam::MODE_M16_1STPERSON_RUNABOUT ||
	       mode == CCam::MODE_FIGHT_CAM_RUNABOUT ||
	       mode == CCam::MODE_HELICANNON_1STPERSON ||
	       mode == CCam::MODE_M16_1STPERSON ||
	       mode == CCam::MODE_ROCKETLAUNCHER;
}

static float
BlendSoundDist(int n, float oldDist, float dist)
{
	float f = (n + 1) / 6.0f;
	return (1.0f-f)*oldDist + f*dist;
}

void
CCamera::UpdateSoundDistances(void)
{
	CVector center, end;
	CEntity *entity;
	CColPoint colPoint;
	int n;

	if(IsFirstPersonView(Cams[ActiveCam].Mode) && pTargetEntity->IsPed())
		center = GetPosition() + 0.5f*GetForward();
	else
		center = GetPosition() + 5.0f*GetForward();

	// check up
	n = CTimer::GetFrameCounter() % 12;
	if(n == 0){
		SoundDistUpAsReadOld = SoundDistUpAsRead;
		if(CWorld::ProcessVerticalLine(center, center.z+SOUND_DIST, colPoint, entity, true, false, false, false, true, false, nil))
			SoundDistUpAsRead = colPoint.point.z - center.z;
		else
			SoundDistUpAsRead = SOUND_DIST;
	}
	SoundDistUp = BlendSoundDist(n, SoundDistUpAsReadOld, SoundDistUpAsRead);

	// check left
	n = (CTimer::GetFrameCounter()+2) % 12;
	if(n == 0){
		SoundDistLeftAsReadOld = SoundDistLeftAsRead;
		end = center + SOUND_DIST*GetRight();
		if(CWorld::ProcessLineOfSight(center, end, colPoint, entity, true, false, false, false, true, true, true))
			SoundDistLeftAsRead = (colPoint.point - center).Magnitude();
		else
			SoundDistLeftAsRead = SOUND_DIST;
	}
	SoundDistLeft = BlendSoundDist(n, SoundDistLeftAsReadOld, SoundDistLeftAsRead);

	// check right
	// end = center - SOUND_DIST*GetRight();	// useless
	n = (CTimer::GetFrameCounter()+4) % 12;
	if(n == 0){
		SoundDistRightAsReadOld = SoundDistRightAsRead;
		end = center - SOUND_DIST*GetRight();
		if(CWorld::ProcessLineOfSight(center, end, colPoint, entity, true, false, false, false, true, true, true))
			SoundDistRightAsRead = (colPoint.point - center).Magnitude();
		else
			SoundDistRightAsRead = SOUND_DIST;
	}
	SoundDistRight = BlendSoundDist(n, SoundDistRightAsReadOld, SoundDistRightAsRead);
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
