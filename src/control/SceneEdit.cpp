#include "common.h"

#include "SceneEdit.h"
#ifdef GTA_SCENE_EDIT
#include "Automobile.h"
#include "Camera.h"
#include "CarCtrl.h"
#include "CivilianPed.h"
#include "FileMgr.h"
#include "Font.h"
#include "ModelIndices.h"
#include "ModelInfo.h"
#include "Pad.h"
#include "Ped.h"
#include "Population.h"
#include "Text.h"
#include "Timecycle.h"
#include "Streaming.h"
#include "Vehicle.h"
#include "WeaponInfo.h"
#include "World.h"

bool CSceneEdit::m_bEditOn;
int32 CSceneEdit::m_bCameraFollowActor;
bool CSceneEdit::m_bRecording;
CVector CSceneEdit::m_vecCurrentPosition;
CVector CSceneEdit::m_vecCamHeading;
CVector CSceneEdit::m_vecGotoPosition;
int32 CSceneEdit::m_nVehicle;
int32 CSceneEdit::m_nVehicle2;
int32 CSceneEdit::m_nActor;
int32 CSceneEdit::m_nActor2;
int32 CSceneEdit::m_nVehiclemodelId;
int32 CSceneEdit::m_nPedmodelId;
int16 CSceneEdit::m_nCurrentMovieCommand;
int16 CSceneEdit::m_nNumActors;
int16 CSceneEdit::m_nNumMovieCommands;
int16 CSceneEdit::m_nCurrentCommand;
int16 CSceneEdit::m_nCurrentVehicle;
int16 CSceneEdit::m_nCurrentActor;
int16 CSceneEdit::m_nWeaponType;
bool CSceneEdit::m_bCommandActive;
bool CSceneEdit::m_bActorSelected;
bool CSceneEdit::m_bActor2Selected;
bool CSceneEdit::m_bVehicleSelected;
int16 CSceneEdit::m_nNumVehicles;
CPed* CSceneEdit::pActors[NUM_ACTORS_IN_MOVIE];
CVehicle* CSceneEdit::pVehicles[NUM_VEHICLES_IN_MOVIE];
bool CSceneEdit::m_bDrawGotoArrow;
CMovieCommand CSceneEdit::Movie[NUM_COMMANDS_IN_MOVIE];

#define SHADOW_OFFSET (2.0f)
#define ACTION_MESSAGE_X_RIGHT (60.0f)
#define ACTION_MESSAGE_Y (8.0f)
#define SELECTED_MESSAGE_X_RIGHT (60.0f)
#define SELECTED_MESSAGE_Y (248.0f)
#define COMMAND_NAME_X_RIGHT (60.0f)
#define COMMAND_NAME_Y (38.0f)
#define COMMAND_NAME_HEIGHT (16.0f)

#define NUM_COMMANDS_TO_DRAW (9)

static const char* pCommandStrings[] = {
	"do-nothing", "New Actor", "Move Actor", "Select Actor", "Delete Actor",
	"New Vehicle", "Move Vehicle", "Select Vehicle", "Delete Vehicle", "Give Weapon",
	"Goto", "Goto (wait)", "Get In Car", "Get Out Car", "Kill",
	"Flee", "Wait", "Position Camera", "Set Camera Target", "Select Camera Mode",
	"Save Movie", "Load Movie", "Play Movie", "END"
};

#ifdef CHECK_STRUCT_SIZES
static_assert(ARRAY_SIZE(pCommandStrings) == CSceneEdit::MOVIE_TOTAL_COMMANDS, "Scene edit: not all commands have names");
#endif

static bool
IsCarOrBoat(CVehicleModelInfo *pVehicleInfo)
{
	return pVehicleInfo->m_vehicleType == VEHICLE_TYPE_CAR || pVehicleInfo->m_vehicleType == VEHICLE_TYPE_BOAT;
}

static int32 NextValidModelId(int32 mi, int32 step)
{
	int32 result = -1;
	int32 i = mi;
	while (result == -1) {
		i += step;
		if (i < 0 || i > MODELINFOSIZE) {
			step = -step;
			continue;
		}
		CBaseModelInfo* pInfo = CModelInfo::GetModelInfo(i);
		CVehicleModelInfo* pVehicleInfo = (CVehicleModelInfo*)pInfo;
		if (!pInfo)
			continue;
		if (pInfo->GetModelType() == MITYPE_PED
#ifdef FIX_BUGS
			&& !(i >= MI_SPECIAL01 && i <= MI_SPECIAL04)
#endif
			|| pInfo->GetModelType() == MITYPE_VEHICLE &&
#ifdef FIX_BUGS
			IsCarOrBoat(pVehicleInfo))
#else // && and || priority failure it seems, also crashes on special models
			pVehicleInfo->m_vehicleType == VEHICLE_TYPE_CAR || pVehicleInfo->m_vehicleType == VEHICLE_TYPE_BOAT)
#endif
			result = i;
	}
	return result;
}

void CSceneEdit::Initialise(void)
{
	m_nActor = -1;
	m_nActor2 = -1;
	m_nVehicle = -1;
	m_nVehicle2 = -1;
	m_nCurrentCommand = MOVIE_NEW_ACTOR;
	m_nVehiclemodelId = MI_INFERNUS;
	m_nPedmodelId = MI_MALE01;
	m_nNumVehicles = 0;
	m_nNumActors = 0;
	m_nNumMovieCommands = 0;
	m_bCommandActive = false;
	m_bRecording = true;
	m_bEditOn = false;
	for (int i = 0; i < NUM_ACTORS_IN_MOVIE; i++)
		pActors[i] = nil;
	for (int i = 0; i < NUM_VEHICLES_IN_MOVIE; i++)
		pVehicles[i] = nil;
	m_vecCamHeading = TheCamera.Cams[TheCamera.ActiveCam].Front;
	m_vecGotoPosition = CVector(0.0f, 0.0f, 0.0f);
	m_bCameraFollowActor = false;
	TheCamera.Cams[TheCamera.ActiveCam].ResetStatics = true;
	m_bDrawGotoArrow = false;
}

static void
RemoveMovieActors(void)
{
	for (int i = 0; i < CSceneEdit::NUM_ACTORS_IN_MOVIE; i++) {
		if (CSceneEdit::pActors[i]) {
			CPopulation::RemovePed(CSceneEdit::pActors[i]);
			CSceneEdit::pActors[i] = nil;
		}
	}
}

static void
RemoveMovieVehicles(void)
{
	for (int i = 0; i < CSceneEdit::NUM_VEHICLES_IN_MOVIE; i++) {
		if (CSceneEdit::pVehicles[i]) {
			CWorld::Remove(CSceneEdit::pVehicles[i]);
			delete CSceneEdit::pVehicles[i];
			CSceneEdit::pVehicles[i] = nil;
		}
	}
}

void CSceneEdit::ReInitialise(void)
{
	m_nVehiclemodelId = MI_INFERNUS;
	m_nPedmodelId = MI_MALE01;
	m_nCurrentCommand = MOVIE_NEW_ACTOR;
	m_bEditOn = true;
	m_bRecording = true;
	m_bCommandActive = false;
#ifdef FIX_BUGS
	m_bCameraFollowActor = false;
	TheCamera.Cams[TheCamera.ActiveCam].ResetStatics = true; // not enough...
#endif
	m_nActor = -1;
	m_nActor2 = -1;
	m_nVehicle = -1;
	m_nVehicle2 = -1;
	m_nNumMovieCommands = 0;
	m_nCurrentMovieCommand = MOVIE_DO_NOTHING;
	m_nNumActors = 0;
	m_nNumVehicles = 0;
	RemoveMovieActors();
	RemoveMovieVehicles();
	for (int i = 0; i < NUM_COMMANDS_IN_MOVIE; i++) {
		Movie[i].m_nCommandId = MOVIE_DO_NOTHING;
		Movie[i].m_vecPosition = CVector(0.0f, 0.0f, 0.0f);
		Movie[i].m_vecCamera = CVector(0.0f, 0.0f, 0.0f);
		Movie[i].m_nActorId = -1;
		Movie[i].m_nActor2Id = -1;
		Movie[i].m_nVehicleId = -1;
		Movie[i].m_nModelIndex = 0;
	}
	m_vecGotoPosition = CVector(0.0f, 0.0f, 0.0f);
	m_bDrawGotoArrow = false;
}

void CSceneEdit::Update(void)
{
	if (!m_bEditOn)
		return;
	if (m_bRecording)
		ProcessCommand();
	else {
		if (m_bCameraFollowActor && m_nActor != -1) {
			if (pActors[m_nActor]->bInVehicle)
				TheCamera.TakeControl(pActors[m_nActor]->m_pMyVehicle, CCam::MODE_BEHINDCAR, JUMP_CUT, CAMCONTROL_SCRIPT);
			else
				TheCamera.TakeControl(pActors[m_nActor], CCam::MODE_FOLLOWPED, JUMP_CUT, CAMCONTROL_SCRIPT);
		}
		PlayBack();
	}
}

static void
SetCommandColour(int16 nCommandDrawn)
{
	if (nCommandDrawn == CSceneEdit::m_nCurrentCommand)
		CFont::SetColor(CRGBA(156, 91, 40, 255));
	else
		CFont::SetColor(CRGBA(193, 164, 120, 255));
}

static void
DrawCommandNames(char *str, wchar *wstr)
{
	for (int i = 0; i < NUM_COMMANDS_TO_DRAW; i++) {
		int16 nCommandDrawn = CSceneEdit::m_nCurrentCommand + i - NUM_COMMANDS_TO_DRAW / 2;
		if (nCommandDrawn >= CSceneEdit::MOVIE_TOTAL_COMMANDS)
			nCommandDrawn -= (CSceneEdit::MOVIE_TOTAL_COMMANDS - 1);
		if (nCommandDrawn <= CSceneEdit::MOVIE_DO_NOTHING)
			nCommandDrawn += (CSceneEdit::MOVIE_TOTAL_COMMANDS - 1);
		sprintf(str, "%s", pCommandStrings[nCommandDrawn]);
		AsciiToUnicode(str, wstr);
		CFont::SetColor(CRGBA(0, 0, 0, 255));
#ifdef FIX_BUGS
		CFont::PrintString(SCREEN_SCALE_FROM_RIGHT(COMMAND_NAME_X_RIGHT - SHADOW_OFFSET), SCREEN_SCALE_Y(COMMAND_NAME_Y + SHADOW_OFFSET + i * COMMAND_NAME_HEIGHT), wstr);
#else
		CFont::PrintString(SCREEN_SCALE_X(DEFAULT_SCREEN_WIDTH-COMMAND_NAME_X_RIGHT) + SHADOW_OFFSET, SCREEN_SCALE_FROM_BOTTOM(DEFAULT_SCREEN_HEIGHT-COMMAND_NAME_Y) + SHADOW_OFFSET + i * COMMAND_NAME_HEIGHT, wstr);
#endif
		SetCommandColour(nCommandDrawn);
#ifdef FIX_BUGS
		CFont::PrintString(SCREEN_SCALE_FROM_RIGHT(COMMAND_NAME_X_RIGHT), SCREEN_SCALE_Y(COMMAND_NAME_Y + i * COMMAND_NAME_HEIGHT), wstr);
#else
		CFont::PrintString(SCREEN_SCALE_X(DEFAULT_SCREEN_WIDTH-COMMAND_NAME_X_RIGHT), SCREEN_SCALE_FROM_BOTTOM(DEFAULT_SCREEN_HEIGHT-COMMAND_NAME_Y) + i * COMMAND_NAME_HEIGHT, wstr);
#endif
	}
}

void CSceneEdit::Draw(void)
{
	char str[200];
	wchar wstr[200];
	if (TheCamera.m_WideScreenOn)
		return;
#ifndef FIX_BUGS
	CFont::SetPropOff();
#endif
	CFont::SetBackgroundOff();
	CFont::SetScale(SCREEN_SCALE_X(0.8f), SCREEN_SCALE_Y(1.35f));
	CFont::SetCentreOn();
	CFont::SetRightJustifyOn();
	CFont::SetRightJustifyWrap(0.0f);
	CFont::SetBackGroundOnlyTextOff();
#ifdef FIX_BUGS
	CFont::SetFontStyle(FONT_BANK);
	CFont::SetPropOn();
	CFont::SetDropColor(CRGBA(0, 0, 0, 255));
	CFont::SetDropShadowPosition(1);
#else
	CFont::SetFontStyle(FONT_HEADING);
	CFont::SetPropOff();
#endif
	sprintf(str, "Action");
	AsciiToUnicode(str, wstr);
	CFont::SetColor(CRGBA(0, 0, 0, 255));
#ifdef FIX_BUGS
	CFont::PrintString(SCREEN_SCALE_FROM_RIGHT(ACTION_MESSAGE_X_RIGHT - SHADOW_OFFSET), SCREEN_SCALE_Y(ACTION_MESSAGE_Y + SHADOW_OFFSET), wstr);
#else
	CFont::PrintString(SCREEN_SCALE_X(DEFAULT_SCREEN_WIDTH-ACTION_MESSAGE_X_RIGHT) + SHADOW_OFFSET, SCREEN_SCALE_FROM_BOTTOM(DEFAULT_SCREEN_HEIGHT-ACTION_MESSAGE_Y) + SHADOW_OFFSET, wstr);
#endif
	CFont::SetColor(CRGBA(193, 164, 120, 255));
#ifdef FIX_BUGS
	CFont::PrintString(SCREEN_SCALE_FROM_RIGHT(ACTION_MESSAGE_X_RIGHT), SCREEN_SCALE_Y(ACTION_MESSAGE_Y), wstr);
#else
	CFont::PrintString(SCREEN_SCALE_X(DEFAULT_SCREEN_WIDTH-ACTION_MESSAGE_X_RIGHT), SCREEN_SCALE_FROM_BOTTOM(DEFAULT_SCREEN_HEIGHT-ACTION_MESSAGE_Y), wstr);
#endif
	sprintf(str, "Selected");
	AsciiToUnicode(str, wstr);
	CFont::SetColor(CRGBA(0, 0, 0, 255));
#ifdef FIX_BUGS
	CFont::PrintString(SCREEN_SCALE_FROM_RIGHT(SELECTED_MESSAGE_X_RIGHT - SHADOW_OFFSET), SCREEN_SCALE_Y(SELECTED_MESSAGE_Y + SHADOW_OFFSET), wstr);
#else
	CFont::PrintString(SCREEN_SCALE_X(DEFAULT_SCREEN_WIDTH-SELECTED_MESSAGE_X_RIGHT) + SHADOW_OFFSET, SCREEN_SCALE_FROM_BOTTOM(DEFAULT_SCREEN_HEIGHT-SELECTED_MESSAGE_Y) + SHADOW_OFFSET, wstr);
#endif
	CFont::SetColor(CRGBA(193, 164, 120, 255));
#ifdef FIX_BUGS
	CFont::PrintString(SCREEN_SCALE_FROM_RIGHT(SELECTED_MESSAGE_X_RIGHT), SCREEN_SCALE_Y(SELECTED_MESSAGE_Y), wstr);
#else
	CFont::PrintString(SCREEN_SCALE_X(DEFAULT_SCREEN_WIDTH-SELECTED_MESSAGE_X_RIGHT), SCREEN_SCALE_FROM_BOTTOM(DEFAULT_SCREEN_HEIGHT-SELECTED_MESSAGE_Y), wstr);
#endif
	CFont::SetCentreOff();
#ifdef FIX_BUGS
	CFont::SetScale(SCREEN_SCALE_X(0.7f), SCREEN_SCALE_Y(0.7f));
#else
	CFont::SetScale(0.7f, 0.7f);
#endif
#ifdef FIX_BUGS
	CFont::SetFontStyle(FONT_BANK);
#else
	CFont::SetFontStyle(FONT_HEADING);
#endif
	CFont::SetColor(CRGBA(0, 0, 0, 255));
	DrawCommandNames(str, wstr);
}

static void
ProcessGetOutCommand(void)
{
	if (CSceneEdit::m_bActorSelected) {
		if (CSceneEdit::pActors[CSceneEdit::m_nActor]->bInVehicle) {
			CSceneEdit::pActors[CSceneEdit::m_nActor]->SetObjective(OBJECTIVE_LEAVE_CAR);
			CSceneEdit::Movie[CSceneEdit::m_nNumMovieCommands].m_nCommandId = CSceneEdit::MOVIE_GET_OUT_CAR;
			CSceneEdit::Movie[CSceneEdit::m_nNumMovieCommands++].m_nActorId = CSceneEdit::m_nActor;
		}
		CSceneEdit::m_nActor = -1;
		CSceneEdit::m_bCommandActive = false;
	}
	if (CPad::GetPad(1)->GetCircleJustDown()) {
		CSceneEdit::pVehicles[CSceneEdit::m_nVehicle] = nil;
		CSceneEdit::m_nVehicle = -1;
		CSceneEdit::pActors[CSceneEdit::m_nActor] = nil;
		CSceneEdit::m_nActor = -1;
		CSceneEdit::m_bCommandActive = false;
	}
}

static void
ProcessGetInCommand(void)
{
	if (CSceneEdit::m_bActorSelected)
		CSceneEdit::SelectVehicle();
	else {
		CSceneEdit::SelectActor();
		if (CSceneEdit::m_nActor != -1)
			CSceneEdit::m_bCommandActive = true;
	}
	if (CSceneEdit::m_bVehicleSelected) {
		CSceneEdit::pActors[CSceneEdit::m_nActor]->SetObjective(OBJECTIVE_ENTER_CAR_AS_DRIVER, CSceneEdit::pVehicles[CSceneEdit::m_nVehicle]);
		CSceneEdit::Movie[CSceneEdit::m_nNumMovieCommands].m_nCommandId = CSceneEdit::MOVIE_GET_IN_CAR;
		CSceneEdit::Movie[CSceneEdit::m_nNumMovieCommands].m_nActorId = CSceneEdit::m_nActor;
		CSceneEdit::Movie[CSceneEdit::m_nNumMovieCommands++].m_nVehicleId = CSceneEdit::m_nVehicle;
		CSceneEdit::m_nVehicle = -1;
		CSceneEdit::m_bCommandActive = false;
	}
	if (CPad::GetPad(1)->GetCircleJustDown()) {
		CSceneEdit::pVehicles[CSceneEdit::m_nVehicle] = nil;
		CSceneEdit::m_nVehicle = -1;
		CSceneEdit::pActors[CSceneEdit::m_nActor] = nil;
		CSceneEdit::m_nActor = -1;
		CSceneEdit::m_bCommandActive = false;
	}
}

static void
ProcessDeleteActorCommand(void)
{
	CSceneEdit::SelectActor();
	if (CSceneEdit::m_bActorSelected) {
		CPopulation::RemovePed(CSceneEdit::pActors[CSceneEdit::m_nActor]);
		CSceneEdit::m_nCurrentActor = 0;
		--CSceneEdit::m_nNumActors;
#ifdef FIX_BUGS
		CSceneEdit::pActors[CSceneEdit::m_nActor] = nil;
		CSceneEdit::m_nActor = -1;
#else
		CSceneEdit::m_nActor = -1;
		CSceneEdit::pActors[CSceneEdit::m_nActor] = nil;
#endif
		CSceneEdit::SelectActor();
		CSceneEdit::m_bCommandActive = false;
	}
	else if (CPad::GetPad(1)->GetCircleJustDown()) {
		CSceneEdit::m_nActor = -1;
		CSceneEdit::m_bCommandActive = false;
	}
}

static bool
IsActorPairSelected(void)
{
	return CSceneEdit::m_bActorSelected && CSceneEdit::m_bActor2Selected
	       && CSceneEdit::m_nActor != -1 && CSceneEdit::m_nActor2 != -1 && CSceneEdit::m_nActor != CSceneEdit::m_nActor2;
}

static void
StartKill(void)
{
	CSceneEdit::pActors[CSceneEdit::m_nActor]->SetObjective(OBJECTIVE_KILL_CHAR_ON_FOOT, CSceneEdit::pActors[CSceneEdit::m_nActor2]);
	CSceneEdit::Movie[CSceneEdit::m_nNumMovieCommands].m_nCommandId = CSceneEdit::MOVIE_KILL;
	CSceneEdit::Movie[CSceneEdit::m_nNumMovieCommands].m_nActorId = CSceneEdit::m_nActor;
	CSceneEdit::Movie[CSceneEdit::m_nNumMovieCommands++].m_nActor2Id = CSceneEdit::m_nActor2;
	CSceneEdit::m_bCommandActive = false;
}

static void
ProcessKillCommand(void)
{
	if (!CSceneEdit::m_bActorSelected) {
		CSceneEdit::SelectActor();
		CSceneEdit::m_bCommandActive = true;
	}
	else if (!CSceneEdit::m_bActor2Selected) {
		CSceneEdit::SelectActor2();
		if (IsActorPairSelected()) {
			StartKill();
		}
	}
	if (CPad::GetPad(1)->GetCircleJustDown()) {
		CSceneEdit::pActors[CSceneEdit::m_nActor] = nil;
		CSceneEdit::m_nActor = -1;
		CSceneEdit::pActors[CSceneEdit::m_nActor2] = nil;
		CSceneEdit::m_nActor2 = -1;
		CSceneEdit::m_bCommandActive = false;
	}
}

static void
StartGoto(void)
{
	if (CSceneEdit::pActors[CSceneEdit::m_nActor]->bInVehicle) {
		if (CCarCtrl::JoinCarWithRoadSystemGotoCoors(CSceneEdit::pActors[CSceneEdit::m_nActor]->m_pMyVehicle, CSceneEdit::m_vecGotoPosition, false))
			CSceneEdit::pActors[CSceneEdit::m_nActor]->m_pMyVehicle->AutoPilot.m_nCarMission = MISSION_GOTOCOORDS_STRAIGHT;
		else
			CSceneEdit::pActors[CSceneEdit::m_nActor]->m_pMyVehicle->AutoPilot.m_nCarMission = MISSION_GOTOCOORDS;
		CSceneEdit::pActors[CSceneEdit::m_nActor]->m_pMyVehicle->SetStatus(STATUS_PHYSICS);
		CSceneEdit::pActors[CSceneEdit::m_nActor]->m_pMyVehicle->bEngineOn = true;
		CSceneEdit::pActors[CSceneEdit::m_nActor]->m_pMyVehicle->AutoPilot.m_nCruiseSpeed = Max(16, CSceneEdit::pActors[CSceneEdit::m_nActor]->m_pMyVehicle->AutoPilot.m_nCruiseSpeed);
		CSceneEdit::pActors[CSceneEdit::m_nActor]->m_pMyVehicle->AutoPilot.m_nAntiReverseTimer = CTimer::GetTimeInMilliseconds();
		TheCamera.TakeControl(CSceneEdit::pActors[CSceneEdit::m_nActor]->m_pMyVehicle, CCam::MODE_BEHINDCAR, JUMP_CUT, CAMCONTROL_SCRIPT);
	}
	else {
		CSceneEdit::pActors[CSceneEdit::m_nActor]->SetObjective(OBJECTIVE_GOTO_AREA_ON_FOOT, CSceneEdit::m_vecGotoPosition);
		TheCamera.TakeControl(CSceneEdit::pActors[CSceneEdit::m_nActor], CCam::MODE_FOLLOWPED, JUMP_CUT, CAMCONTROL_SCRIPT);
	}
	CSceneEdit::m_bDrawGotoArrow = false;
	CSceneEdit::Movie[CSceneEdit::m_nNumMovieCommands].m_nCommandId = CSceneEdit::MOVIE_GOTO;
	CSceneEdit::Movie[CSceneEdit::m_nNumMovieCommands].m_nActorId = CSceneEdit::m_nActor;
	CSceneEdit::Movie[CSceneEdit::m_nNumMovieCommands++].m_vecPosition = CSceneEdit::m_vecGotoPosition;
}

static void
ProcessDeleteVehicleCommand(void)
{
	CSceneEdit::SelectVehicle();
	if (CSceneEdit::m_bVehicleSelected) {
		CWorld::Remove(CSceneEdit::pVehicles[CSceneEdit::m_nVehicle]);
		delete CSceneEdit::pVehicles[CSceneEdit::m_nVehicle];
		CSceneEdit::m_nCurrentVehicle = 0;
		--CSceneEdit::m_nNumVehicles;
		CSceneEdit::pVehicles[CSceneEdit::m_nVehicle] = nil;
		CSceneEdit::m_nVehicle = -1;
		CSceneEdit::SelectVehicle();
		CSceneEdit::m_bCommandActive = false;
	}
	else if (CPad::GetPad(1)->GetCircleJustDown()) {
		CSceneEdit::pVehicles[CSceneEdit::m_nVehicle] = nil;
		CSceneEdit::m_nVehicle = -1;
		CSceneEdit::m_bCommandActive = false;
	}
}

static void
ProcessMoveActorCommand(void)
{
	CSceneEdit::SelectActor();
	if (CSceneEdit::m_bCommandActive)
		return;
	CSceneEdit::pActors[CSceneEdit::m_nActor]->SetPosition(CSceneEdit::m_vecCurrentPosition);
	if (CPad::GetPad(1)->GetTriangleJustDown()) {
		CSceneEdit::m_bCommandActive = false;
#ifndef FIX_BUGS // why? it crashes, also makes no sense
		CSceneEdit::pActors[CSceneEdit::m_nActor] = nil;
#endif
		CSceneEdit::SelectActor();
	}
}

static void
ProcessCameraTargetCommand(void)
{
	if (!CSceneEdit::m_bActorSelected) {
		CSceneEdit::SelectActor();
		CSceneEdit::m_bCommandActive = true;
	}
	else {
		TheCamera.Cams[TheCamera.ActiveCam].CamTargetEntity = CSceneEdit::pActors[CSceneEdit::m_nActor];
		if (CPad::GetPad(1)->GetTriangleJustDown()) {
			CSceneEdit::Movie[CSceneEdit::m_nNumMovieCommands].m_nCommandId = CSceneEdit::MOVIE_SET_CAMERA_TARGET;
			CSceneEdit::Movie[CSceneEdit::m_nNumMovieCommands++].m_nActorId = CSceneEdit::m_nActor;
			CSceneEdit::m_bCommandActive = false;
		}
	}
}

static void
ProcessWaitCommand(void)
{
	CSceneEdit::SelectActor();
	if (CSceneEdit::m_bActorSelected) {
		CSceneEdit::pActors[CSceneEdit::m_nActor]->SetObjective(OBJECTIVE_WAIT_ON_FOOT);
		CSceneEdit::Movie[CSceneEdit::m_nNumMovieCommands].m_nCommandId = CSceneEdit::MOVIE_WAIT;
		CSceneEdit::Movie[CSceneEdit::m_nNumMovieCommands++].m_nActorId = CSceneEdit::m_nActor;
	}
	if (CPad::GetPad(1)->GetCircleJustDown()) {
		CSceneEdit::pActors[CSceneEdit::m_nActor] = nil;
		CSceneEdit::m_nActor = -1;
		CSceneEdit::m_bCommandActive = false;
	}
}

static void
ProcessPositionCameraCommand(void)
{
	if (CPad::GetPad(1)->GetTriangleJustDown()) {
		CSceneEdit::Movie[CSceneEdit::m_nNumMovieCommands].m_nCommandId = CSceneEdit::MOVIE_POSITION_CAMERA;
		CSceneEdit::Movie[CSceneEdit::m_nNumMovieCommands].m_vecPosition = TheCamera.Cams[TheCamera.ActiveCam].Source;
		CSceneEdit::Movie[CSceneEdit::m_nNumMovieCommands++].m_vecCamera = CSceneEdit::m_vecCamHeading;
		CSceneEdit::m_bCommandActive = false;
	}
	if (CPad::GetPad(1)->GetCircleJustDown()) {
		CSceneEdit::m_bCommandActive = false;
	}
}

static void
ProcessGiveWeaponCommand(void)
{
	if (CSceneEdit::m_bActorSelected) {
		if (CSceneEdit::SelectWeapon()) {
			CSceneEdit::m_bCommandActive = false;
			CSceneEdit::Movie[CSceneEdit::m_nNumMovieCommands].m_nCommandId = CSceneEdit::MOVIE_GIVE_WEAPON;
			CSceneEdit::Movie[CSceneEdit::m_nNumMovieCommands].m_nActorId = CSceneEdit::m_nActor;
			CSceneEdit::Movie[CSceneEdit::m_nNumMovieCommands++].m_nModelIndex = CSceneEdit::m_nWeaponType;
		}
	}
	else {
		CSceneEdit::SelectActor();
		CSceneEdit::m_bCommandActive = true;
	}
}

static bool
HasActorArrived(void)
{
	return CSceneEdit::pActors[CSceneEdit::m_nActor]->bInVehicle && CSceneEdit::pActors[CSceneEdit::m_nActor]->m_pMyVehicle->AutoPilot.m_nCarMission == MISSION_NONE ||
	       !CSceneEdit::pActors[CSceneEdit::m_nActor]->bInVehicle && CSceneEdit::pActors[CSceneEdit::m_nActor]->m_objective == OBJECTIVE_NONE;
}

static void
ChooseWhoFlees(void)
{
	if (!CSceneEdit::m_bActorSelected) {
		CSceneEdit::SelectActor();
		CSceneEdit::m_bCommandActive = true;
	}
	else if (!CSceneEdit::m_bActor2Selected) {
		CSceneEdit::SelectActor2();
		if (IsActorPairSelected()) {
			CSceneEdit::pActors[CSceneEdit::m_nActor]->SetObjective(OBJECTIVE_FLEE_CHAR_ON_FOOT_ALWAYS, CSceneEdit::pActors[CSceneEdit::m_nActor2]);
			CSceneEdit::Movie[CSceneEdit::m_nNumMovieCommands].m_nCommandId = CSceneEdit::MOVIE_FLEE;
			CSceneEdit::Movie[CSceneEdit::m_nNumMovieCommands].m_nActorId = CSceneEdit::m_nActor;
			CSceneEdit::Movie[CSceneEdit::m_nNumMovieCommands++].m_nActor2Id = CSceneEdit::m_nActor2;
			CSceneEdit::m_bCommandActive = false;
		}
	}
}

static void
PutNewActorInWorld(void)
{
	CPed* pPed = new CCivilianPed(PEDTYPE_SPECIAL, CSceneEdit::m_nPedmodelId);
	pPed->CharCreatedBy = MISSION_CHAR;
	pPed->SetPosition(CSceneEdit::m_vecCurrentPosition);
	pPed->SetOrientation(0.0f, 0.0f, 0.0f);
	CWorld::Add(pPed);
	pPed->bUsesCollision = false;
	pPed->bAffectedByGravity = false;
	for (int i = 0; i < CSceneEdit::NUM_ACTORS_IN_MOVIE; i++) {
		if (CSceneEdit::pActors[i] == nil) {
			CSceneEdit::m_nActor = i;
			CSceneEdit::pActors[i] = pPed;
			break;
		}
	}
}

static void
PutNewVehicleInWorld(void)
{
	CVehicle* pVehicle = new CAutomobile(CSceneEdit::m_nVehiclemodelId, MISSION_VEHICLE);
	pVehicle->SetStatus(STATUS_PHYSICS);
	pVehicle->SetPosition(CSceneEdit::m_vecCurrentPosition);
	pVehicle->SetOrientation(0.0f, 0.0f, 0.0f);
	CWorld::Add(pVehicle);
	pVehicle->bUsesCollision = false;
	pVehicle->bAffectedByGravity = false;
	for (int i = 0; i < CSceneEdit::NUM_VEHICLES_IN_MOVIE; i++) {
		if (CSceneEdit::pVehicles[i] == nil) {
			CSceneEdit::m_nVehicle = i;
			CSceneEdit::pVehicles[i] = pVehicle;
			break;
		}
	}
}

static void
ChooseCommand(void)
{
	if (CPad::GetPad(1)->GetDPadUpJustDown()) {
		if (--CSceneEdit::m_nCurrentCommand == CSceneEdit::MOVIE_DO_NOTHING)
			CSceneEdit::m_nCurrentCommand = CSceneEdit::MOVIE_END;
	}
	if (CPad::GetPad(1)->GetDPadDownJustDown()) {
		if (++CSceneEdit::m_nCurrentCommand == CSceneEdit::MOVIE_TOTAL_COMMANDS)
			CSceneEdit::m_nCurrentCommand = CSceneEdit::MOVIE_NEW_ACTOR;
	}
	if (CPad::GetPad(1)->GetTriangleJustDown()) {
		if (CSceneEdit::m_nCurrentCommand != CSceneEdit::MOVIE_DO_NOTHING)
			CSceneEdit::m_bCommandActive = true;
	}
}

static void
ChangeNewActorModel(int32 mi)
{
	CSceneEdit::m_nPedmodelId = mi;
	if (CSceneEdit::pActors[CSceneEdit::m_nActor]) {
		CWorld::Remove(CSceneEdit::pActors[CSceneEdit::m_nActor]);
		delete CSceneEdit::pActors[CSceneEdit::m_nActor];
	}
	CSceneEdit::pActors[CSceneEdit::m_nActor] = nil;
	CSceneEdit::m_nActor = -1;
}

static void
StopAtTarget(void)
{
	if (CSceneEdit::pActors[CSceneEdit::m_nActor]) // if there is something that requires this check the least, it's this one
		CSceneEdit::m_vecCamHeading = TheCamera.Cams[TheCamera.ActiveCam].CamTargetEntity->GetPosition() - TheCamera.Cams[TheCamera.ActiveCam].Source;
	CSceneEdit::m_bCommandActive = false;
	TheCamera.Cams[TheCamera.ActiveCam].Mode = CCam::MODE_FIGHT_CAM_RUNABOUT;
	CSceneEdit::m_vecCurrentPosition = CSceneEdit::pActors[CSceneEdit::m_nActor]->GetPosition();
	CSceneEdit::pActors[CSceneEdit::m_nActor]->SetObjective(OBJECTIVE_NONE);
}

static void
PlaceNewVehicle(void)
{
	CSceneEdit::pVehicles[CSceneEdit::m_nVehicle]->SetPosition(CSceneEdit::m_vecCurrentPosition);
	CSceneEdit::pVehicles[CSceneEdit::m_nVehicle]->SetOrientation(0.0f, 0.0f, 0.0f);
	int32 mi = CSceneEdit::m_nVehiclemodelId;
	if (CPad::GetPad(1)->GetLeftShoulder1JustDown())
		mi = NextValidModelId(CSceneEdit::m_nVehiclemodelId, -1);
	else if (CPad::GetPad(1)->GetRightShoulder1JustDown())
		mi = NextValidModelId(CSceneEdit::m_nVehiclemodelId, 1);
	if (mi == CSceneEdit::m_nVehiclemodelId) {
		if (CPad::GetPad(1)->GetTriangleJustDown()) {
			CSceneEdit::pVehicles[CSceneEdit::m_nVehicle]->bUsesCollision = true;
			CSceneEdit::pVehicles[CSceneEdit::m_nVehicle]->bAffectedByGravity = true;
			++CSceneEdit::m_nNumVehicles;
			CSceneEdit::Movie[CSceneEdit::m_nNumMovieCommands].m_nCommandId = CSceneEdit::MOVIE_NEW_VEHICLE;
			CSceneEdit::Movie[CSceneEdit::m_nNumMovieCommands].m_vecPosition = CSceneEdit::m_vecCurrentPosition;
			CSceneEdit::Movie[CSceneEdit::m_nNumMovieCommands].m_nModelIndex = CSceneEdit::m_nVehiclemodelId;
			CSceneEdit::Movie[CSceneEdit::m_nNumMovieCommands++].m_nVehicleId = CSceneEdit::m_nVehicle;
			CSceneEdit::m_nVehicle = -1;
			CSceneEdit::m_bCommandActive = false;
		}
		if (CPad::GetPad(1)->GetCircleJustDown()) {
			CWorld::Remove(CSceneEdit::pVehicles[CSceneEdit::m_nVehicle]);
			delete CSceneEdit::pVehicles[CSceneEdit::m_nVehicle];
			CSceneEdit::pVehicles[CSceneEdit::m_nVehicle] = nil;
			CSceneEdit::m_nVehicle = -1;
			CSceneEdit::m_bCommandActive = false;
		}
	}
	else {
		CSceneEdit::m_nVehiclemodelId = mi;
		if (CSceneEdit::pVehicles[CSceneEdit::m_nVehicle]) {
			CWorld::Remove(CSceneEdit::pVehicles[CSceneEdit::m_nVehicle]);
			delete CSceneEdit::pVehicles[CSceneEdit::m_nVehicle];
		}
		CSceneEdit::pVehicles[CSceneEdit::m_nVehicle] = nil;
		CSceneEdit::m_nVehicle = -1;
	}
}

static void
WaitForActorToArrive(void)
{
	if (!CSceneEdit::m_bDrawGotoArrow) {
		if (HasActorArrived()) {
			StopAtTarget();
			if (CSceneEdit::pActors[CSceneEdit::m_nActor]->bInVehicle)
				CSceneEdit::pActors[CSceneEdit::m_nActor]->m_pMyVehicle->AutoPilot.m_nCarMission = MISSION_NONE;
		}
	}
}

static void
PlaceNewActor(void)
{
	CSceneEdit::pActors[CSceneEdit::m_nActor]->SetPosition(CSceneEdit::m_vecCurrentPosition);
	CSceneEdit::pActors[CSceneEdit::m_nActor]->SetOrientation(0.0f, 0.0f, 0.0f);
	int32 mi = CSceneEdit::m_nPedmodelId;
	if (CPad::GetPad(1)->GetLeftShoulder1JustDown())
		mi = NextValidModelId(CSceneEdit::m_nPedmodelId, -1);
	else if (CPad::GetPad(1)->GetRightShoulder1JustDown())
		mi = NextValidModelId(CSceneEdit::m_nPedmodelId, 1);
	if (mi == CSceneEdit::m_nPedmodelId) {
		if (CPad::GetPad(1)->GetTriangleJustDown()) {
			CSceneEdit::pActors[CSceneEdit::m_nActor]->bUsesCollision = true;
			CSceneEdit::pActors[CSceneEdit::m_nActor]->bAffectedByGravity = true;
			++CSceneEdit::m_nNumActors;
			CSceneEdit::Movie[CSceneEdit::m_nNumMovieCommands].m_nCommandId = CSceneEdit::MOVIE_NEW_ACTOR;
			CSceneEdit::Movie[CSceneEdit::m_nNumMovieCommands].m_vecPosition = CSceneEdit::m_vecCurrentPosition;
			CSceneEdit::Movie[CSceneEdit::m_nNumMovieCommands].m_nModelIndex = CSceneEdit::m_nPedmodelId;
			CSceneEdit::Movie[CSceneEdit::m_nNumMovieCommands++].m_nActorId = CSceneEdit::m_nActor;
			CSceneEdit::m_nActor = -1;
			CSceneEdit::m_bCommandActive = false;
		}
		if (CPad::GetPad(1)->GetCircleJustDown()) {
			CWorld::Remove(CSceneEdit::pActors[CSceneEdit::m_nActor]);
			delete CSceneEdit::pActors[CSceneEdit::m_nActor];
			CSceneEdit::pActors[CSceneEdit::m_nActor] = nil;
			CSceneEdit::m_nActor = -1;
			CSceneEdit::m_bCommandActive = false;
		}
	}
	else {
		ChangeNewActorModel(mi);
	}
}

static void
PlaceGotoPosition(void)
{
	CSceneEdit::m_vecGotoPosition = CSceneEdit::m_vecCurrentPosition;
	if (CPad::GetPad(1)->GetTriangleJustDown()) {
		StartGoto();
	}
	WaitForActorToArrive();
	if (CPad::GetPad(1)->GetCircleJustDown()) {
		CSceneEdit::pActors[CSceneEdit::m_nActor] = nil;
		CSceneEdit::m_nActor = -1;
		CSceneEdit::m_bCommandActive = false;
	}
}

static void
PlaceMovedVehicle(void)
{
	CSceneEdit::pVehicles[CSceneEdit::m_nVehicle]->SetPosition(CSceneEdit::m_vecCurrentPosition);
	if (CPad::GetPad(1)->GetTriangleJustDown()) {
		CSceneEdit::m_bCommandActive = false;
#ifndef FIX_BUGS // again, why? works wrong
		CSceneEdit::pVehicles[CSceneEdit::m_nVehicle] = nil;
#endif
		CSceneEdit::m_nVehicle = -1;
	}
}

static void
CancelFleeOnCircle(void)
{
	if (CPad::GetPad(1)->GetCircleJustDown()) {
		CSceneEdit::pActors[CSceneEdit::m_nActor] = nil;
		CSceneEdit::m_nActor = -1;
		CSceneEdit::pActors[CSceneEdit::m_nActor2] = nil;
		CSceneEdit::m_nActor2 = -1;
		CSceneEdit::m_bCommandActive = false;
	}
}

void CSceneEdit::ProcessCommand(void)
{
	if (!m_bCommandActive) {
		ClearForNewCommand();
		ChooseCommand();
		return;
	}
	switch (m_nCurrentCommand) {
	case MOVIE_DO_NOTHING:
		m_bCommandActive = false;
		break;
	case MOVIE_NEW_ACTOR:
		if (m_nActor == -1) {
			if (m_nNumActors == NUM_ACTORS_IN_MOVIE)
				break;
			if (!CStreaming::HasModelLoaded(m_nPedmodelId)) {
				CStreaming::RequestModel(m_nPedmodelId, 0);
#ifdef FIX_BUGS
				CStreaming::LoadAllRequestedModels(false); // otherwise gets stuck :(
#endif
				break;
			}
			PutNewActorInWorld();
		}
		else {
			PlaceNewActor();
		}
		break;
	case MOVIE_MOVE_ACTOR:
		ProcessMoveActorCommand();
		break;
	case MOVIE_SELECT_ACTOR:
		SelectActor();
		break;
	case MOVIE_DELETE_ACTOR:
		ProcessDeleteActorCommand();
		break;
	case MOVIE_NEW_VEHICLE:
		if (m_nVehicle == -1) {
			if (m_nNumVehicles == NUM_VEHICLES_IN_MOVIE)
				break;
			if (!CStreaming::HasModelLoaded(m_nVehiclemodelId)) {
				CStreaming::RequestModel(m_nVehiclemodelId, 0);
#ifdef FIX_BUGS
				CStreaming::LoadAllRequestedModels(false); // otherwise gets stuck :(
#endif
				break;
			}
			PutNewVehicleInWorld();
		}
		else {
			PlaceNewVehicle();
		}
		break;
	case MOVIE_MOVE_VEHICLE:
		SelectVehicle();
		if (m_bCommandActive)
			break;
		PlaceMovedVehicle();
		break;
	case MOVIE_SELECT_VEHICLE:
		SelectVehicle();
		break;
	case MOVIE_DELETE_VEHICLE:
		ProcessDeleteVehicleCommand();
		break;
	case MOVIE_GIVE_WEAPON:
		ProcessGiveWeaponCommand();
		break;
	case MOVIE_GOTO:
	case MOVIE_GOTO_WAIT:
		if (!m_bActorSelected) {
			m_bDrawGotoArrow = true;
			SelectActor();
			if (m_nActor == -1)
				m_bCommandActive = true;
		}
		else {
			PlaceGotoPosition();
		}
		break;
	case MOVIE_GET_IN_CAR:
		ProcessGetInCommand();
		break;
	case MOVIE_GET_OUT_CAR:
		SelectActor();
		ProcessGetOutCommand();
		break;
	case MOVIE_KILL:
		ProcessKillCommand();
		break;
	case MOVIE_FLEE:
		ChooseWhoFlees();
		CancelFleeOnCircle();
		break;
	case MOVIE_WAIT:
		ProcessWaitCommand();
		break;
	case MOVIE_POSITION_CAMERA:
		ProcessPositionCameraCommand();
		break;
	case MOVIE_SET_CAMERA_TARGET:
		ProcessCameraTargetCommand();
		break;
	case MOVIE_SELECT_CAMERA_MODE:
		m_bCommandActive = false;
		break;
	case MOVIE_SAVE_MOVIE:
		SaveMovie();
		break;
	case MOVIE_LOAD_MOVIE:
		LoadMovie();
		break;
	case MOVIE_PLAY_MOVIE:
		InitPlayback();
		LoadMovie();
		m_bRecording = false;
		break;
	case MOVIE_END:
		m_bRecording = false;
		break;
	default:
		assert(0);
	}
}

void CSceneEdit::ClearForNewCommand(void)
{
	m_nActor = -1;
	m_nActor2 = -1;
	m_nVehicle = -1;
	m_bActorSelected = false;
	m_bActor2Selected = false;
	m_bVehicleSelected = false;
	m_bDrawGotoArrow = false;
}

#endif
