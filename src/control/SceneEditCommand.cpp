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

static void
AddActorToMovie(void)
{
	if (CSceneEdit::m_nActor == -1) {
		if (CSceneEdit::m_nNumActors == CSceneEdit::NUM_ACTORS_IN_MOVIE)
			return;
		if (!CStreaming::HasModelLoaded(CSceneEdit::m_nPedmodelId)) {
			CStreaming::RequestModel(CSceneEdit::m_nPedmodelId, 0);
#ifdef FIX_BUGS
			CStreaming::LoadAllRequestedModels(false); // otherwise gets stuck :(
#endif
			return;
		}
		PutNewActorInWorld();
	}
	else {
		PlaceNewActor();
	}
}

static void
AddVehicleToMovie(void)
{
	if (CSceneEdit::m_nVehicle == -1) {
		if (CSceneEdit::m_nNumVehicles == CSceneEdit::NUM_VEHICLES_IN_MOVIE)
			return;
		if (!CStreaming::HasModelLoaded(CSceneEdit::m_nVehiclemodelId)) {
			CStreaming::RequestModel(CSceneEdit::m_nVehiclemodelId, 0);
#ifdef FIX_BUGS
			CStreaming::LoadAllRequestedModels(false); // otherwise gets stuck :(
#endif
			return;
		}
		PutNewVehicleInWorld();
	}
	else {
		PlaceNewVehicle();
	}
}

static void
ChooseWhoGoesWhere(void)
{
	if (!CSceneEdit::m_bActorSelected) {
		CSceneEdit::m_bDrawGotoArrow = true;
		CSceneEdit::SelectActor();
		if (CSceneEdit::m_nActor == -1)
			CSceneEdit::m_bCommandActive = true;
	}
	else {
		PlaceGotoPosition();
	}
}

static void
SelectAndMoveVehicle(void)
{
	CSceneEdit::SelectVehicle();
	if (CSceneEdit::m_bCommandActive)
		return;
	PlaceMovedVehicle();
}

static void
LetActorGetOutOfCar(void)
{
	CSceneEdit::SelectActor();
	ProcessGetOutCommand();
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
		AddActorToMovie();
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
		AddVehicleToMovie();
		break;
	case MOVIE_MOVE_VEHICLE:
		SelectAndMoveVehicle();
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
		ChooseWhoGoesWhere();
		break;
	case MOVIE_GET_IN_CAR:
		ProcessGetInCommand();
		break;
	case MOVIE_GET_OUT_CAR:
		LetActorGetOutOfCar();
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

#endif
