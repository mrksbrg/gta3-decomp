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
#include "CameraProcessSteps.h"

#ifndef PS2_CAM_TRANSITION
static void
TakeUpOfTransition(CCamera *camera, CVector &up)
{
	if(camera->m_bLookingAtPlayer)
		up = CVector(0.0f, 0.0f, 1.0f);
	else
		up = camera->m_vecUpWhenInterPol;
}
#endif

#ifdef PS2_CAM_TRANSITION
static void
FindCamsAtPlayer(CCamera *camera, bool &lookingAtPlayerNow, bool &wasLookingAtPlayer)
{
	if(camera->Cams[camera->ActiveCam].Mode == CCam::MODE_SYPHON ||
	   camera->Cams[camera->ActiveCam].Mode == CCam::MODE_SYPHON_CRIM_IN_FRONT ||
	   camera->Cams[camera->ActiveCam].Mode == CCam::MODE_FOLLOWPED ||
	   camera->Cams[camera->ActiveCam].Mode == CCam::MODE_SPECIAL_FIXED_FOR_SYPHON)
		lookingAtPlayerNow = true;
	if(camera->Cams[(camera->ActiveCam+1)%2].Mode == CCam::MODE_SYPHON ||
	   camera->Cams[(camera->ActiveCam+1)%2].Mode == CCam::MODE_SYPHON_CRIM_IN_FRONT ||
	   camera->Cams[(camera->ActiveCam+1)%2].Mode == CCam::MODE_FOLLOWPED ||
	   camera->Cams[(camera->ActiveCam+1)%2].Mode == CCam::MODE_SPECIAL_FIXED_FOR_SYPHON)	// checked twice for some reason
		wasLookingAtPlayer = true;
}
#endif

#ifdef PS2_CAM_TRANSITION
static bool
IsPedBeforeAndAfter(CCamera *camera)
{
	return !camera->m_vecDoingSpecialInterPolation &&
		(camera->Cams[camera->ActiveCam].Mode == CCam::MODE_FOLLOWPED || camera->Cams[camera->ActiveCam].Mode == CCam::MODE_FIGHT_CAM) &&
		(camera->Cams[(camera->ActiveCam+1)%2].Mode == CCam::MODE_FOLLOWPED || camera->Cams[(camera->ActiveCam+1)%2].Mode == CCam::MODE_FIGHT_CAM);
}
#endif

#ifdef PS2_CAM_TRANSITION
static void
KeepAwayFromPlayer(CCamera *camera, CVector &CamSource, float Beta)
{
	float PlayerDist = (camera->pTargetEntity->GetPosition() - CamSource).Magnitude2D();
	float MinDist = Min(camera->Cams[(camera->ActiveCam+1)%2].m_fMinDistAwayFromCamWhenInterPolating, camera->Cams[camera->ActiveCam].m_fMinDistAwayFromCamWhenInterPolating);
	if(PlayerDist < MinDist){
		CamSource.x = camera->pTargetEntity->GetPosition().x - MinDist*Cos(Beta - HALFPI);
		CamSource.y = camera->pTargetEntity->GetPosition().y - MinDist*Sin(Beta - HALFPI);
	}else{
		CamSource.x = camera->pTargetEntity->GetPosition().x - PlayerDist*Cos(Beta - HALFPI);
		CamSource.y = camera->pTargetEntity->GetPosition().y - PlayerDist*Sin(Beta - HALFPI);
	}
}
#endif

#ifdef PS2_CAM_TRANSITION
static void
PullOutOfWall(CCamera *camera, CVector &CamSource)
{
	CColPoint colpoint;
	CEntity *entity = nil;
	if(CWorld::ProcessLineOfSight(camera->pTargetEntity->GetPosition(), CamSource, colpoint, entity, true, false, false, true, false, true, true)){
		CamSource = colpoint.point;
		RwCameraSetNearClipPlane(Scene.camera, 0.05f);
	}
}
#endif

#ifdef PS2_CAM_TRANSITION
static void
KeepMinDistance(CCamera *camera, CVector &CamSource)
{
	CVector CamToTarget = camera->pTargetEntity->GetPosition() - CamSource;
	float tmpBeta = CGeneral::GetATanOfXY(CamToTarget.x, CamToTarget.y);
	float PlayerDist = (camera->pTargetEntity->GetPosition() - CamSource).Magnitude2D();
	float MinDist = Min(camera->Cams[(camera->ActiveCam+1)%2].m_fMinDistAwayFromCamWhenInterPolating, camera->Cams[camera->ActiveCam].m_fMinDistAwayFromCamWhenInterPolating);
	if(PlayerDist < MinDist){
		CamSource.x = camera->pTargetEntity->GetPosition().x - MinDist*Cos(tmpBeta - HALFPI);
		CamSource.y = camera->pTargetEntity->GetPosition().y - MinDist*Sin(tmpBeta - HALFPI);
	}
}
#endif

#ifdef PS2_CAM_TRANSITION
static void
WaitWhenFar(CCamera *camera, bool &setWait)
{
	CVector playerDist;
	playerDist.x = FindPlayerPed()->GetPosition().x - camera->GetPosition().x;
	playerDist.y = FindPlayerPed()->GetPosition().y - camera->GetPosition().y;
	playerDist.z = FindPlayerPed()->GetPosition().z - camera->GetPosition().z;
	if(playerDist.Magnitude() > 17.5f &&
	   (camera->Cams[camera->ActiveCam].Mode == CCam::MODE_SYPHON || camera->Cams[camera->ActiveCam].Mode == CCam::MODE_SYPHON_CRIM_IN_FRONT))
		setWait = true;
}
#endif

#ifdef PS2_CAM_TRANSITION
static void
SetAxesAcross(const CVector &CamFront, CVector &CamUp, CVector &CamRight)
{
	CamRight = CrossProduct(CamFront, CamUp);
	CamRight.Normalise();
	CamUp = CrossProduct(CamRight, CamFront);
	CamUp.Normalise();
}
#endif

#ifdef PS2_CAM_TRANSITION
static void
TurnTheShortWay(CCamera *camera, float &DeltaBeta)
{
	if(camera->m_uiTransitionJUSTStarted){
		while(DeltaBeta > PI) DeltaBeta -= TWOPI;
		while(DeltaBeta <= -PI) DeltaBeta += TWOPI;
		camera->m_uiTransitionJUSTStarted = false;
	}else{
		if(DeltaBeta < camera->m_fOldBetaDiff)
			while(Abs(DeltaBeta - camera->m_fOldBetaDiff) > PI) DeltaBeta += TWOPI;
		else
			while(Abs(DeltaBeta - camera->m_fOldBetaDiff) > PI) DeltaBeta -= TWOPI;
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
			FindCamsAtPlayer(this, lookingAtPlayerNow, wasLookingAtPlayer);

			if(IsPedBeforeAndAfter(this))
				transitionPedMode = true;
		}

		if(lookingAtPlayerNow && wasLookingAtPlayer){
			WaitWhenFar(this, setWait);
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

		TurnTheShortWay(this, DeltaBeta);
		m_fOldBetaDiff = DeltaBeta;
		float Beta = inter*DeltaBeta + Beta_other;

		CVector FudgedTargetCoors;
		if(lookingAtPlayerNow && wasLookingAtPlayer){
			// BUG? how is this interpolation ever used when values are overwritten below?
			KeepAwayFromPlayer(this, CamSource, Beta);

			PullOutOfWall(this, CamSource);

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
			KeepMinDistance(this, CamSource);
			CamFront = FudgedTargetCoors - CamSource;
			CamFront.Normalise();
			CamUp = CVector(0.0f, 0.0f, 1.0f);
			CamUp.Normalise();
			SetAxesAcross(CamFront, CamUp, CamRight);
		}else{
			CamFront.x = Cos(Alpha) * Sin(Beta);
			CamFront.y = Cos(Alpha) * -Cos(Beta);
			CamFront.z = Sin(Alpha);
			CamFront.Normalise();
			CamUp = inter*Cams[ActiveCam].Up + (1.0f-inter)*Cams[(ActiveCam+1)%2].Up;
			CamUp.Normalise();
			SetAxesAcross(CamFront, CamUp, CamRight);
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
			TakeUpOfTransition(this, CamUp);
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
