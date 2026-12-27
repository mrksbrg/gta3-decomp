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
#include "SceneEditHelpers.h"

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

void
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

void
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

void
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

void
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

void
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

void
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

void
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

void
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

void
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

void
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

void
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

void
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

void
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

void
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

void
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

void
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

void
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

void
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

void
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
#endif
