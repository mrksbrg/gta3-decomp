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
		cam->KeepTrackOfTheSpeed({ &cam->Source, &cam->m_cvecTargetCoorsForFudgeInter, &cam->Up, &cam->m_fTrueAlpha, &cam->m_fTrueBeta, &cam->FOV });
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

typedef void (CCam::*ProcessFunction)(const CVector &, float, float, float);

struct tModeProcess
{
	int16 mode;
	ProcessFunction process;
};

static const tModeProcess aModeProcesses[] = {
	{ CCam::MODE_TOPDOWN, &CCam::Process_TopDown },
	{ CCam::MODE_GTACLASSIC, &CCam::Process_TopDown },
	{ CCam::MODE_BEHINDCAR, &CCam::Process_BehindCar },
	{ CCam::MODE_DEBUG, &CCam::Process_Debug },
	{ CCam::MODE_SNIPER, &CCam::Process_Sniper },
	{ CCam::MODE_ROCKETLAUNCHER, &CCam::Process_Rocket },
	{ CCam::MODE_MODELVIEW, &CCam::Process_ModelView },
	{ CCam::MODE_BILL, &CCam::Process_Bill },
	{ CCam::MODE_SYPHON, &CCam::Process_Syphon },
	{ CCam::MODE_CIRCLE, &CCam::Process_Circle },
	{ CCam::MODE_WHEELCAM, &CCam::Process_WheelCam },
	{ CCam::MODE_FIXED, &CCam::Process_Fixed },
	{ CCam::MODE_1STPERSON, &CCam::Process_1stPerson },
	{ CCam::MODE_FLYBY, &CCam::Process_FlyBy },
	{ CCam::MODE_REACTION, &CCam::Process_ReactionCam },
	{ CCam::MODE_FOLLOW_PED_WITH_BIND, &CCam::Process_FollowPed_WithBinding },
	{ CCam::MODE_CHRIS, &CCam::Process_Chris_With_Binding_PlusRotation },
	{ CCam::MODE_PLAYER_FALLEN_WATER, &CCam::Process_Player_Fallen_Water },
	{ CCam::MODE_CAM_ON_TRAIN_ROOF, &CCam::Process_Cam_On_Train_Roof },
	{ CCam::MODE_CAM_RUNNING_SIDE_TRAIN, &CCam::Process_Cam_Running_Side_Train },
	{ CCam::MODE_BLOOD_ON_THE_TRACKS, &CCam::Process_Blood_On_The_Tracks },
	{ CCam::MODE_IM_THE_PASSENGER_WOOWOO, &CCam::Process_Im_The_Passenger_Woo_Woo },
	{ CCam::MODE_SYPHON_CRIM_IN_FRONT, &CCam::Process_Syphon_Crim_In_Front },
	{ CCam::MODE_M16_1STPERSON, &CCam::Process_M16_1stPerson },
	{ CCam::MODE_HELICANNON_1STPERSON, &CCam::Process_M16_1stPerson },
	{ CCam::MODE_SPECIAL_FIXED_FOR_SYPHON, &CCam::Process_SpecialFixedForSyphon },
	{ CCam::MODE_FIGHT_CAM, &CCam::Process_Fight_Cam },
	{ CCam::MODE_TOP_DOWN_PED, &CCam::Process_TopDownPed },
	{ CCam::MODE_SNIPER_RUNABOUT, &CCam::Process_1rstPersonPedOnPC },
	{ CCam::MODE_ROCKETLAUNCHER_RUNABOUT, &CCam::Process_1rstPersonPedOnPC },
	{ CCam::MODE_1STPERSON_RUNABOUT, &CCam::Process_1rstPersonPedOnPC },
	{ CCam::MODE_M16_1STPERSON_RUNABOUT, &CCam::Process_1rstPersonPedOnPC },
	{ CCam::MODE_FIGHT_CAM_RUNABOUT, &CCam::Process_1rstPersonPedOnPC },
#ifdef GTA_SCENE_EDIT
	{ CCam::MODE_EDITOR, &CCam::Process_Editor },
#endif
};

static bool
ProcessModeOfTable(CCam *cam, const CVector &CameraTarget, float TargetOrientation, float TargetSpeedVar)
{
	for(const tModeProcess &row : aModeProcesses)
		if(row.mode == cam->Mode){
			(cam->*row.process)(CameraTarget, TargetOrientation, cam->SpeedVar, TargetSpeedVar);
			return true;
		}
	return false;
}

static void
ProcessModeWithoutTarget(CCam *cam)
{
	switch(cam->Mode){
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
	default:
		cam->Source = CVector(0.0f, 0.0f, 0.0f);
		cam->Front = CVector(0.0f, 1.0f, 0.0f);
		cam->Up = CVector(0.0f, 0.0f, 1.0f);
	}
}

static void
ProcessCurrentMode(CCam *cam, const CVector &CameraTarget, float TargetOrientation, float TargetSpeedVar)
{
	if(ProcessModeOfTable(cam, CameraTarget, TargetOrientation, TargetSpeedVar))
		return;

	switch(cam->Mode){
	case CCam::MODE_FOLLOWPED:
		FollowPedAsChosen(cam, CameraTarget, TargetOrientation, TargetSpeedVar);
		break;
//	case CCam::MODE_AIMING:
//	case CCam::MODE_CHEESYZOOM:
	case CCam::MODE_CAM_ON_A_STRING:
		FollowCarAsChosen(cam, CameraTarget, TargetOrientation, TargetSpeedVar);
		break;
	case CCam::MODE_BEHINDBOAT:
#ifdef FREE_CAM
		if (CCamera::bFreeCam)
			cam->Process_FollowCar_SA(CameraTarget, TargetOrientation, cam->SpeedVar, TargetSpeedVar);
		else
#endif
			cam->Process_BehindBoat(CameraTarget, TargetOrientation, cam->SpeedVar, TargetSpeedVar);
		break;
	default:
		ProcessModeWithoutTarget(cam);
		break;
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
