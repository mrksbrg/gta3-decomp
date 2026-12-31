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
#include "CameraPs2Transition.h"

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

#ifndef PS2_CAM_TRANSITION
struct OrbitAroundPlayer
{
	float beta;
	float minDist;
};

static void
CircleAroundPlayer(CCamera *camera, CVector &CamSource, const CVector &Target, const OrbitAroundPlayer &orbit)
{
	float dist = (CamSource - Target).Magnitude2D();
	if(dist < orbit.minDist){
		if(dist > 0.0f){
			CamSource.x = Target.x + orbit.minDist*Cos(orbit.beta);
			CamSource.y = Target.y + orbit.minDist*Sin(orbit.beta);
		}else{
			// can only be 0.0 now...
			float beta = CGeneral::GetATanOfXY(camera->Cams[camera->ActiveCam].Front.x, camera->Cams[camera->ActiveCam].Front.y);
			CamSource.x = Target.x + orbit.minDist*Cos(beta);
			CamSource.y = Target.y + orbit.minDist*Sin(beta);
		}
	}else{
		CamSource.x = Target.x + dist*Cos(orbit.beta);
		CamSource.y = Target.y + dist*Sin(orbit.beta);
	}
}
#endif

// Where the camera stands and how it looks
struct CameraView
{
	CVector Source;
	CVector Front;
	CVector Up;
	float FOV;
};

static void
TakeViewOfCam(CCamera *camera, CameraView &view)
{
	if(camera->WorldViewerBeingUsed){
		view.Source = camera->Cams[2].Source;
		view.Front = camera->Cams[2].Front;
		view.Up = camera->Cams[2].Up;
		view.FOV = camera->Cams[2].FOV;
	}else{
		view.Source = camera->Cams[camera->ActiveCam].Source;
		view.Front = camera->Cams[camera->ActiveCam].Front;
		view.Up = camera->Cams[camera->ActiveCam].Up;
		view.FOV = camera->Cams[camera->ActiveCam].FOV;
	}
}

void
CCamera::Process(void)
{
	// static bool InterpolatorNotInitialised = true;	// unused
	static CVector PreviousFudgedTargetCoors;	// only PS2
	static float PlayerMinDist = 1.6f;	// not on PS2
	static bool WasPreviouslyInterSyhonFollowPed = false;	// only used on PS2
	float oldBeta, newBeta;
	float deltaBeta = 0.0f;
	bool lookLRBVehicle = false;
	CVector CamRight, Target;
	CameraView view = { CVector(), CVector(), CVector(), 0.0f };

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

		view.Source = inter*Cams[ActiveCam].Source + (1.0f-inter)*Cams[(ActiveCam+1)%2].Source;
		view.FOV = inter*Cams[ActiveCam].FOV + (1.0f-inter)*Cams[(ActiveCam+1)%2].FOV;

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
			KeepAwayFromPlayer(this, view.Source, Beta);

			PullOutOfWall(this, view.Source);

			view.Front = pTargetEntity->GetPosition() - view.Source;
			FudgedTargetCoors = inter*Cams[ActiveCam].m_cvecTargetCoorsForFudgeInter + (1.0f-inter)*Cams[(ActiveCam+1)%2].m_cvecTargetCoorsForFudgeInter;
			PreviousFudgedTargetCoors = FudgedTargetCoors;
			view.Front.Normalise();
			view.Up = CVector(0.0f, 0.0f, 1.0f);
			CamRight = CrossProduct(view.Front, view.Up);
			CamRight.Normalise();
			view.Up = CrossProduct(CamRight, view.Front);

			WasPreviouslyInterSyhonFollowPed = true;
		}else
			WasPreviouslyInterSyhonFollowPed = false;

		if(transitionPedMode){
			FudgedTargetCoors = inter*Cams[ActiveCam].m_cvecTargetCoorsForFudgeInter + (1.0f-inter)*Cams[(ActiveCam+1)%2].m_cvecTargetCoorsForFudgeInter;
			PreviousFudgedTargetCoors = FudgedTargetCoors;
			KeepMinDistance(this, view.Source);
			view.Front = FudgedTargetCoors - view.Source;
			view.Front.Normalise();
			view.Up = CVector(0.0f, 0.0f, 1.0f);
			view.Up.Normalise();
			SetAxesAcross(view.Front, view.Up, CamRight);
		}else{
			view.Front.x = Cos(Alpha) * Sin(Beta);
			view.Front.y = Cos(Alpha) * -Cos(Beta);
			view.Front.z = Sin(Alpha);
			view.Front.Normalise();
			view.Up = inter*Cams[ActiveCam].Up + (1.0f-inter)*Cams[(ActiveCam+1)%2].Up;
			view.Up.Normalise();
			SetAxesAcross(view.Front, view.Up, CamRight);
		}
#else
		float fractionInter = FindFractionOfTransition(this);

		if(fractionInter <= m_fFractionInterToStopMoving){
			float inter = FindStopMovingInter(this, fractionInter);

			m_vecSourceWhenInterPol = m_cvecStartingSourceForInterPol + inter*m_cvecSourceSpeedAtStartInter;
			m_vecTargetWhenInterPol = m_cvecStartingTargetForInterPol + inter*m_cvecTargetSpeedAtStartInter;
			m_vecUpWhenInterPol = m_cvecStartingUpForInterPol + inter*m_cvecUpSpeedAtStartInter;
			m_fFOVWhenInterPol = m_fStartingFOVForInterPol + inter*m_fFOVSpeedAtStartInter;

			view.Source = m_vecSourceWhenInterPol;

			LookJustAtPlayer(this, view.Source, inter, PlayerMinDist);

			view.Front = m_vecTargetWhenInterPol - view.Source;
			StoreValuesDuringInterPol(view.Source, m_vecTargetWhenInterPol, m_vecUpWhenInterPol, m_fFOVWhenInterPol);
			Target = m_vecTargetWhenInterPol;
			view.Front.Normalise();
			TakeUpOfTransition(this, view.Up);
			view.Up.Normalise();

			MakeAxesUpright(this, view.Front, view.Up);
			view.FOV = m_fFOVWhenInterPol;
		}else if(fractionInter > m_fFractionInterToStopMoving && fractionInter <= 1.0f){
			float inter = FindCatchUpInter(this, fractionInter);

			view.Source = m_vecSourceWhenInterPol + inter*(Cams[ActiveCam].Source - m_vecSourceWhenInterPol);
			view.FOV = m_fFOVWhenInterPol + inter*(Cams[ActiveCam].FOV - m_fFOVWhenInterPol);
			Target = m_vecTargetWhenInterPol + inter*(Cams[ActiveCam].m_cvecTargetCoorsForFudgeInter - m_vecTargetWhenInterPol);
			view.Up = m_vecUpWhenInterPol + inter*(Cams[ActiveCam].Up - m_vecUpWhenInterPol);
			deltaBeta = Cams[ActiveCam].m_fTrueBeta - m_fBetaWhenInterPol;
			MakeAngleLessThan180(deltaBeta);
			float interpBeta = m_fBetaWhenInterPol + inter*deltaBeta;

			if(m_bItsOkToLookJustAtThePlayer){
				Target.x = FindPlayerPed()->GetPosition().x;
				Target.y = FindPlayerPed()->GetPosition().y;

				CircleAroundPlayer(this, view.Source, Target, { interpBeta, PlayerMinDist });
			}

			view.Front = Target - view.Source;
			StoreValuesDuringInterPol(view.Source, Target, view.Up, view.FOV);
			view.Front.Normalise();
			if(m_bLookingAtPlayer)
				view.Up = CVector(0.0f, 0.0f, 1.0f);

			MakeAxesUpright(this, view.Front, view.Up);
#ifndef FIX_BUGS
			// BUG: FOV was already interpolated but m_fFOVWhenInterPol was not
			view.FOV = m_fFOVWhenInterPol;
#endif
		}

		CVector Dist = view.Source - Target;
		float DistOnGround = Dist.Magnitude2D();
		float Alpha = CGeneral::GetATanOfXY(DistOnGround, Dist.z);
		float Beta = CGeneral::GetATanOfXY(Dist.x, Dist.y);
		Cams[ActiveCam].KeepTrackOfTheSpeed(view.Source, Target, view.Up, Alpha, Beta, view.FOV);
#endif
	}else{
		// No transition, take Cam values directly
		TakeViewOfCam(this, view);
		WasPreviouslyInterSyhonFollowPed = false;	// only used on PS2
	}

	MoveInFrontOfWall(this, view.Source);

	GetMatrix().GetRight() = CrossProduct(view.Up, view.Front);	// actually Left
	GetMatrix().GetForward() = view.Front;
	GetMatrix().GetUp() = view.Up;
	GetMatrix().GetPosition() = view.Source;

	ProcessShake(this);
	if(IsInTippedCar(Cams[ActiveCam].Mode))
		SetMotionBlur(CMotionBlurColour(230, 230, 230, 215), MOTION_BLUR_LIGHT_SCENE);

	CalculateDerivedValues();
	CDraw::SetFOV(view.FOV);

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
