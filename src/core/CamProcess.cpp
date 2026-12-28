#include "common.h"
#include "Boat.h"
#include "Pad.h"
#include "General.h"
#include "Camera.h"

#ifdef FREE_CAM
extern int nPreviousMode;
#endif

static float
FindOrientation(CEntity *entity)
{
	if(entity->GetForward().x == 0.0f && entity->GetForward().y == 0.0f)
		return 0.0f;
	else
		return CGeneral::GetATanOfXY(entity->GetForward().x, entity->GetForward().y);
}

static void
TurnTo(CCam *cam, int32 direction)
{
	if(cam->DirectionWasLooking != direction)
		TheCamera.m_bJust_Switched = true;
	cam->DirectionWasLooking = direction;
}

static bool
IsVehicleMode(int32 Mode)
{
	return Mode == CCam::MODE_CAM_ON_A_STRING || Mode == CCam::MODE_1STPERSON || Mode == CCam::MODE_BEHINDBOAT;
}

static bool
IsFirstPersonMode(int32 Mode)
{
	return Mode == CCam::MODE_SNIPER || Mode == CCam::MODE_ROCKETLAUNCHER || Mode == CCam::MODE_M16_1STPERSON ||
	   Mode == CCam::MODE_1STPERSON || Mode == CCam::MODE_HELICANNON_1STPERSON;
}

static void
LookOutOfCar(CCam *cam)
{
	if(CPad::GetPad(0)->GetLookBehindForCar()){
		cam->LookBehind();
		TurnTo(cam, LOOKING_BEHIND);
	}else if(CPad::GetPad(0)->GetLookLeft()){
		cam->LookLeft();
		TurnTo(cam, LOOKING_LEFT);
	}else if(CPad::GetPad(0)->GetLookRight()){
		cam->LookRight();
		TurnTo(cam, LOOKING_RIGHT);
	}else{
		TurnTo(cam, LOOKING_FORWARD);
	}
}

static void
LookBehindOnFoot(CCam *cam)
{
	if(CPad::GetPad(0)->GetLookBehindForPed()){
		cam->LookBehind();
		TurnTo(cam, LOOKING_BEHIND);
	}else
		cam->DirectionWasLooking = LOOKING_FORWARD;
}

static float
FindSpeedOfVehicle(CEntity *entity)
{
	CVector Fwd(0.0f, 0.0f, 0.0f);
	Fwd.x = entity->GetForward().x;
	Fwd.y = entity->GetForward().y;
	Fwd.Normalise();
	float FwdLength = Fwd.Magnitude2D();
	if(FwdLength != 0.0f){
		Fwd.x /= FwdLength;
		Fwd.y /= FwdLength;
	}

	float FwdSpeedX = ((CVehicle*)entity)->GetMoveSpeed().x * Fwd.x;
	float FwdSpeedY = ((CVehicle*)entity)->GetMoveSpeed().y * Fwd.y;
	if(FwdSpeedX + FwdSpeedY > 0.0f)
		return Min(Sqrt(SQR(FwdSpeedX) + SQR(FwdSpeedY))/0.9f, 1.0f);
	else
		return -Min(Sqrt(SQR(FwdSpeedX) + SQR(FwdSpeedY))/1.8f, 0.5f);
}

static void
LookAround(CCam *cam)
{
	if(&TheCamera.Cams[TheCamera.ActiveCam] == cam){
		if(IsVehicleMode(cam->Mode) &&
		   cam->CamTargetEntity->IsVehicle()){
			LookOutOfCar(cam);
		}
		if(cam->Mode == CCam::MODE_FOLLOWPED && cam->CamTargetEntity->IsPed()){
			LookBehindOnFoot(cam);
		}
	}
}

static void
FindTrueAngles(CCam *cam)
{
	CVector TargetToCam = cam->Source - cam->m_cvecTargetCoorsForFudgeInter;
	float DistOnGround = TargetToCam.Magnitude2D();
	cam->m_fTrueBeta = CGeneral::GetATanOfXY(TargetToCam.x, TargetToCam.y);
	cam->m_fTrueAlpha = CGeneral::GetATanOfXY(DistOnGround, TargetToCam.z);
	if(TheCamera.m_uiTransitionState == 0)
		cam->KeepTrackOfTheSpeed(cam->Source, cam->m_cvecTargetCoorsForFudgeInter, cam->Up, cam->m_fTrueAlpha, cam->m_fTrueBeta, cam->FOV);
}

static void
FollowPedAsChosen(CCam *cam, const CVector &CameraTarget, float TargetOrientation, float TargetSpeedVar)
{
#ifdef PC_PLAYER_CONTROLS
	if(CCamera::m_bUseMouse3rdPerson)
		cam->Process_FollowPedWithMouse(CameraTarget, TargetOrientation, cam->SpeedVar, TargetSpeedVar);
	else
#endif
#ifdef FREE_CAM
		if(CCamera::bFreeCam)
			cam->Process_FollowPed_Rotation(CameraTarget, TargetOrientation, cam->SpeedVar, TargetSpeedVar);
		else
#endif
		cam->Process_FollowPed(CameraTarget, TargetOrientation, cam->SpeedVar, TargetSpeedVar);
}

static void
FollowCarAsChosen(CCam *cam, const CVector &CameraTarget, float TargetOrientation, float TargetSpeedVar)
{
#ifdef FREE_CAM
	if(CCamera::bFreeCam && !CVehicle::bCheat5)
		cam->Process_FollowCar_SA(CameraTarget, TargetOrientation, cam->SpeedVar, TargetSpeedVar);
	else
#endif
		cam->Process_Cam_On_A_String(CameraTarget, TargetOrientation, cam->SpeedVar, TargetSpeedVar);
}

static void
DecideOnCollisionCheck(CCam *cam)
{
	cam->m_iFrameNumWereAt++;
	if(cam->m_iFrameNumWereAt > cam->m_iDoCollisionCheckEveryNumOfFrames)
		cam->m_iFrameNumWereAt = 1;
	cam->m_bCollisionChecksOn = cam->m_iFrameNumWereAt == cam->m_iDoCollisionChecksOnFrameNum;
}

void
CCam::Process(void)
{
	CVector CameraTarget;
	float TargetSpeedVar = 0.0f;
	float TargetOrientation = 0.0f;

	if(CamTargetEntity == nil)
		CamTargetEntity = TheCamera.pTargetEntity;

	DecideOnCollisionCheck(this);

	if(m_bCamLookingAtVector){
		CameraTarget = m_cvecCamFixedModeVector;
	}else if(CamTargetEntity->IsVehicle()){
		CameraTarget = CamTargetEntity->GetPosition();

		TargetOrientation = FindOrientation(CamTargetEntity);

		TargetSpeedVar = FindSpeedOfVehicle(CamTargetEntity);
		SpeedVar = 0.895f*SpeedVar + 0.105*TargetSpeedVar;
	}else{
		CameraTarget = CamTargetEntity->GetPosition();

		TargetOrientation = FindOrientation(CamTargetEntity);
		TargetSpeedVar = 0.0f;
		SpeedVar = 0.0f;
	}

	switch(Mode){
	case MODE_TOPDOWN:
	case MODE_GTACLASSIC:
		Process_TopDown(CameraTarget, TargetOrientation, SpeedVar, TargetSpeedVar);
		break;
	case MODE_BEHINDCAR:
		Process_BehindCar(CameraTarget, TargetOrientation, SpeedVar, TargetSpeedVar);
		break;
	case MODE_FOLLOWPED:
		FollowPedAsChosen(this, CameraTarget, TargetOrientation, TargetSpeedVar);
		break;
//	case MODE_AIMING:
	case MODE_DEBUG:
		Process_Debug(CameraTarget, TargetOrientation, SpeedVar, TargetSpeedVar);
		break;
	case MODE_SNIPER:
		Process_Sniper(CameraTarget, TargetOrientation, SpeedVar, TargetSpeedVar);
		break;
	case MODE_ROCKETLAUNCHER:
		Process_Rocket(CameraTarget, TargetOrientation, SpeedVar, TargetSpeedVar);
		break;
	case MODE_MODELVIEW:
		Process_ModelView(CameraTarget, TargetOrientation, SpeedVar, TargetSpeedVar);
		break;
	case MODE_BILL:
		Process_Bill(CameraTarget, TargetOrientation, SpeedVar, TargetSpeedVar);
		break;
	case MODE_SYPHON:
		Process_Syphon(CameraTarget, TargetOrientation, SpeedVar, TargetSpeedVar);
		break;
	case MODE_CIRCLE:
		Process_Circle(CameraTarget, TargetOrientation, SpeedVar, TargetSpeedVar);
		break;
//	case MODE_CHEESYZOOM:
	case MODE_WHEELCAM:
		Process_WheelCam(CameraTarget, TargetOrientation, SpeedVar, TargetSpeedVar);
		break;
	case MODE_FIXED:
		Process_Fixed(CameraTarget, TargetOrientation, SpeedVar, TargetSpeedVar);
		break;
	case MODE_1STPERSON:
		Process_1stPerson(CameraTarget, TargetOrientation, SpeedVar, TargetSpeedVar);
		break;
	case MODE_FLYBY:
		Process_FlyBy(CameraTarget, TargetOrientation, SpeedVar, TargetSpeedVar);
		break;
	case MODE_CAM_ON_A_STRING:
		FollowCarAsChosen(this, CameraTarget, TargetOrientation, TargetSpeedVar);
		break;
	case MODE_REACTION:
		Process_ReactionCam(CameraTarget, TargetOrientation, SpeedVar, TargetSpeedVar);
		break;
	case MODE_FOLLOW_PED_WITH_BIND:
		Process_FollowPed_WithBinding(CameraTarget, TargetOrientation, SpeedVar, TargetSpeedVar);
		break;
	case MODE_CHRIS:
		Process_Chris_With_Binding_PlusRotation(CameraTarget, TargetOrientation, SpeedVar, TargetSpeedVar);
		break;
	case MODE_BEHINDBOAT:
#ifdef FREE_CAM
		if (CCamera::bFreeCam)
			Process_FollowCar_SA(CameraTarget, TargetOrientation, SpeedVar, TargetSpeedVar);
		else
#endif
			Process_BehindBoat(CameraTarget, TargetOrientation, SpeedVar, TargetSpeedVar);
		break;
	case MODE_PLAYER_FALLEN_WATER:
		Process_Player_Fallen_Water(CameraTarget, TargetOrientation, SpeedVar, TargetSpeedVar);
		break;
	case MODE_CAM_ON_TRAIN_ROOF:
		Process_Cam_On_Train_Roof(CameraTarget, TargetOrientation, SpeedVar, TargetSpeedVar);
		break;
	case MODE_CAM_RUNNING_SIDE_TRAIN:
		Process_Cam_Running_Side_Train(CameraTarget, TargetOrientation, SpeedVar, TargetSpeedVar);
		break;
	case MODE_BLOOD_ON_THE_TRACKS:
		Process_Blood_On_The_Tracks(CameraTarget, TargetOrientation, SpeedVar, TargetSpeedVar);
		break;
	case MODE_IM_THE_PASSENGER_WOOWOO:
		Process_Im_The_Passenger_Woo_Woo(CameraTarget, TargetOrientation, SpeedVar, TargetSpeedVar);
		break;
	case MODE_SYPHON_CRIM_IN_FRONT:
		Process_Syphon_Crim_In_Front(CameraTarget, TargetOrientation, SpeedVar, TargetSpeedVar);
		break;
	case MODE_PED_DEAD_BABY:
		ProcessPedsDeadBaby();
		break;
//	case MODE_PILLOWS_PAPS:
//	case MODE_LOOK_AT_CARS:
	case MODE_ARRESTCAM_ONE:
		ProcessArrestCamOne();
		break;
	case MODE_ARRESTCAM_TWO:
		ProcessArrestCamTwo();
		break;
	case MODE_M16_1STPERSON:
	case MODE_HELICANNON_1STPERSON:	// miami
		Process_M16_1stPerson(CameraTarget, TargetOrientation, SpeedVar, TargetSpeedVar);
		break;
	case MODE_SPECIAL_FIXED_FOR_SYPHON:
		Process_SpecialFixedForSyphon(CameraTarget, TargetOrientation, SpeedVar, TargetSpeedVar);
		break;
	case MODE_FIGHT_CAM:
		Process_Fight_Cam(CameraTarget, TargetOrientation, SpeedVar, TargetSpeedVar);
		break;
	case MODE_TOP_DOWN_PED:
		Process_TopDownPed(CameraTarget, TargetOrientation, SpeedVar, TargetSpeedVar);
		break;
	case MODE_SNIPER_RUNABOUT:
	case MODE_ROCKETLAUNCHER_RUNABOUT:
	case MODE_1STPERSON_RUNABOUT:
	case MODE_M16_1STPERSON_RUNABOUT:
	case MODE_FIGHT_CAM_RUNABOUT:
		Process_1rstPersonPedOnPC(CameraTarget, TargetOrientation, SpeedVar, TargetSpeedVar);
		break;
#ifdef GTA_SCENE_EDIT
	case MODE_EDITOR:
		Process_Editor(CameraTarget, TargetOrientation, SpeedVar, TargetSpeedVar);
		break;
#endif
	default:
		Source = CVector(0.0f, 0.0f, 0.0f);
		Front = CVector(0.0f, 1.0f, 0.0f);
		Up = CVector(0.0f, 0.0f, 1.0f);
	}

#ifdef FREE_CAM
	nPreviousMode = Mode;
#endif
	FindTrueAngles(this);

	// Look Behind, Left, Right
	LookingBehind = false;
	LookingLeft = false;
	LookingRight = false;
	SourceBeforeLookBehind = Source;
	LookAround(this);

	if(IsFirstPersonMode(Mode) || GetWeaponFirstPersonOn())
		ClipIfPedInFrontOfPlayer();
}
