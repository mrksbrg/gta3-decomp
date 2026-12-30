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

static void
ProcessCurrentMode(CCam *cam, const CVector &CameraTarget, float TargetOrientation, float TargetSpeedVar)
{
	switch(cam->Mode){
	case CCam::MODE_TOPDOWN:
	case CCam::MODE_GTACLASSIC:
		cam->Process_TopDown(CameraTarget, TargetOrientation, cam->SpeedVar, TargetSpeedVar);
		break;
	case CCam::MODE_BEHINDCAR:
		cam->Process_BehindCar(CameraTarget, TargetOrientation, cam->SpeedVar, TargetSpeedVar);
		break;
	case CCam::MODE_FOLLOWPED:
		FollowPedAsChosen(cam, CameraTarget, TargetOrientation, TargetSpeedVar);
		break;
//	case CCam::MODE_AIMING:
	case CCam::MODE_DEBUG:
		cam->Process_Debug(CameraTarget, TargetOrientation, cam->SpeedVar, TargetSpeedVar);
		break;
	case CCam::MODE_SNIPER:
		cam->Process_Sniper(CameraTarget, TargetOrientation, cam->SpeedVar, TargetSpeedVar);
		break;
	case CCam::MODE_ROCKETLAUNCHER:
		cam->Process_Rocket(CameraTarget, TargetOrientation, cam->SpeedVar, TargetSpeedVar);
		break;
	case CCam::MODE_MODELVIEW:
		cam->Process_ModelView(CameraTarget, TargetOrientation, cam->SpeedVar, TargetSpeedVar);
		break;
	case CCam::MODE_BILL:
		cam->Process_Bill(CameraTarget, TargetOrientation, cam->SpeedVar, TargetSpeedVar);
		break;
	case CCam::MODE_SYPHON:
		cam->Process_Syphon(CameraTarget, TargetOrientation, cam->SpeedVar, TargetSpeedVar);
		break;
	case CCam::MODE_CIRCLE:
		cam->Process_Circle(CameraTarget, TargetOrientation, cam->SpeedVar, TargetSpeedVar);
		break;
//	case CCam::MODE_CHEESYZOOM:
	case CCam::MODE_WHEELCAM:
		cam->Process_WheelCam(CameraTarget, TargetOrientation, cam->SpeedVar, TargetSpeedVar);
		break;
	case CCam::MODE_FIXED:
		cam->Process_Fixed(CameraTarget, TargetOrientation, cam->SpeedVar, TargetSpeedVar);
		break;
	case CCam::MODE_1STPERSON:
		cam->Process_1stPerson(CameraTarget, TargetOrientation, cam->SpeedVar, TargetSpeedVar);
		break;
	case CCam::MODE_FLYBY:
		cam->Process_FlyBy(CameraTarget, TargetOrientation, cam->SpeedVar, TargetSpeedVar);
		break;
	case CCam::MODE_CAM_ON_A_STRING:
		FollowCarAsChosen(cam, CameraTarget, TargetOrientation, TargetSpeedVar);
		break;
	case CCam::MODE_REACTION:
		cam->Process_ReactionCam(CameraTarget, TargetOrientation, cam->SpeedVar, TargetSpeedVar);
		break;
	case CCam::MODE_FOLLOW_PED_WITH_BIND:
		cam->Process_FollowPed_WithBinding(CameraTarget, TargetOrientation, cam->SpeedVar, TargetSpeedVar);
		break;
	case CCam::MODE_CHRIS:
		cam->Process_Chris_With_Binding_PlusRotation(CameraTarget, TargetOrientation, cam->SpeedVar, TargetSpeedVar);
		break;
	case CCam::MODE_BEHINDBOAT:
#ifdef FREE_CAM
		if (CCamera::bFreeCam)
			cam->Process_FollowCar_SA(CameraTarget, TargetOrientation, cam->SpeedVar, TargetSpeedVar);
		else
#endif
			cam->Process_BehindBoat(CameraTarget, TargetOrientation, cam->SpeedVar, TargetSpeedVar);
		break;
	case CCam::MODE_PLAYER_FALLEN_WATER:
		cam->Process_Player_Fallen_Water(CameraTarget, TargetOrientation, cam->SpeedVar, TargetSpeedVar);
		break;
	case CCam::MODE_CAM_ON_TRAIN_ROOF:
		cam->Process_Cam_On_Train_Roof(CameraTarget, TargetOrientation, cam->SpeedVar, TargetSpeedVar);
		break;
	case CCam::MODE_CAM_RUNNING_SIDE_TRAIN:
		cam->Process_Cam_Running_Side_Train(CameraTarget, TargetOrientation, cam->SpeedVar, TargetSpeedVar);
		break;
	case CCam::MODE_BLOOD_ON_THE_TRACKS:
		cam->Process_Blood_On_The_Tracks(CameraTarget, TargetOrientation, cam->SpeedVar, TargetSpeedVar);
		break;
	case CCam::MODE_IM_THE_PASSENGER_WOOWOO:
		cam->Process_Im_The_Passenger_Woo_Woo(CameraTarget, TargetOrientation, cam->SpeedVar, TargetSpeedVar);
		break;
	case CCam::MODE_SYPHON_CRIM_IN_FRONT:
		cam->Process_Syphon_Crim_In_Front(CameraTarget, TargetOrientation, cam->SpeedVar, TargetSpeedVar);
		break;
	case CCam::MODE_PED_DEAD_BABY:
		cam->ProcessPedsDeadBaby();
		break;
//	case CCam::MODE_PILLOWS_PAPS:
//	case CCam::MODE_LOOK_AT_CARS:
	case CCam::MODE_ARRESTCAM_ONE:
		cam->ProcessArrestCamOne();
		break;
	case CCam::MODE_ARRESTCAM_TWO:
		cam->ProcessArrestCamTwo();
		break;
	case CCam::MODE_M16_1STPERSON:
	case CCam::MODE_HELICANNON_1STPERSON:	// miami
		cam->Process_M16_1stPerson(CameraTarget, TargetOrientation, cam->SpeedVar, TargetSpeedVar);
		break;
	case CCam::MODE_SPECIAL_FIXED_FOR_SYPHON:
		cam->Process_SpecialFixedForSyphon(CameraTarget, TargetOrientation, cam->SpeedVar, TargetSpeedVar);
		break;
	case CCam::MODE_FIGHT_CAM:
		cam->Process_Fight_Cam(CameraTarget, TargetOrientation, cam->SpeedVar, TargetSpeedVar);
		break;
	case CCam::MODE_TOP_DOWN_PED:
		cam->Process_TopDownPed(CameraTarget, TargetOrientation, cam->SpeedVar, TargetSpeedVar);
		break;
	case CCam::MODE_SNIPER_RUNABOUT:
	case CCam::MODE_ROCKETLAUNCHER_RUNABOUT:
	case CCam::MODE_1STPERSON_RUNABOUT:
	case CCam::MODE_M16_1STPERSON_RUNABOUT:
	case CCam::MODE_FIGHT_CAM_RUNABOUT:
		cam->Process_1rstPersonPedOnPC(CameraTarget, TargetOrientation, cam->SpeedVar, TargetSpeedVar);
		break;
#ifdef GTA_SCENE_EDIT
	case CCam::MODE_EDITOR:
		cam->Process_Editor(CameraTarget, TargetOrientation, cam->SpeedVar, TargetSpeedVar);
		break;
#endif
	default:
		cam->Source = CVector(0.0f, 0.0f, 0.0f);
		cam->Front = CVector(0.0f, 1.0f, 0.0f);
		cam->Up = CVector(0.0f, 0.0f, 1.0f);
	}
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

	ProcessCurrentMode(this, CameraTarget, TargetOrientation, TargetSpeedVar);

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
