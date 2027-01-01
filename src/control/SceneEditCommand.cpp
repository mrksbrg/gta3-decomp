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
	typedef void (*ProcessCommandOfMovie)(void);
	// A command that needs one function only
	struct tCommandOfMovie
	{
		int16 command;
		ProcessCommandOfMovie process;
	};
	static const tCommandOfMovie aCommands[] = {
		{ MOVIE_NEW_ACTOR, AddActorToMovie },
		{ MOVIE_MOVE_ACTOR, ProcessMoveActorCommand },
		{ MOVIE_SELECT_ACTOR, SelectActor },
		{ MOVIE_DELETE_ACTOR, ProcessDeleteActorCommand },
		{ MOVIE_NEW_VEHICLE, AddVehicleToMovie },
		{ MOVIE_MOVE_VEHICLE, SelectAndMoveVehicle },
		{ MOVIE_SELECT_VEHICLE, SelectVehicle },
		{ MOVIE_DELETE_VEHICLE, ProcessDeleteVehicleCommand },
		{ MOVIE_GIVE_WEAPON, ProcessGiveWeaponCommand },
		{ MOVIE_GOTO, ChooseWhoGoesWhere },
		{ MOVIE_GOTO_WAIT, ChooseWhoGoesWhere },
		{ MOVIE_GET_IN_CAR, ProcessGetInCommand },
		{ MOVIE_GET_OUT_CAR, LetActorGetOutOfCar },
		{ MOVIE_KILL, ProcessKillCommand },
		{ MOVIE_WAIT, ProcessWaitCommand },
		{ MOVIE_POSITION_CAMERA, ProcessPositionCameraCommand },
		{ MOVIE_SET_CAMERA_TARGET, ProcessCameraTargetCommand },
		{ MOVIE_SAVE_MOVIE, SaveMovie },
		{ MOVIE_LOAD_MOVIE, LoadMovie },
	};
	if (!m_bCommandActive) {
		ClearForNewCommand();
		ChooseCommand();
		return;
	}
	for (const tCommandOfMovie &row : aCommands) {
		if (row.command == m_nCurrentCommand) {
			row.process();
			return;
		}
	}
	switch (m_nCurrentCommand) {
	case MOVIE_DO_NOTHING:
		m_bCommandActive = false;
		break;
	case MOVIE_FLEE:
		ChooseWhoFlees();
		CancelFleeOnCircle();
		break;
	case MOVIE_SELECT_CAMERA_MODE:
		m_bCommandActive = false;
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
