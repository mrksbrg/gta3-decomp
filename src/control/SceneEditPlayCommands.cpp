#include "common.h"

#include "SceneEdit.h"
#include "Automobile.h"
#include "Camera.h"
#include "CarCtrl.h"
#include "CivilianPed.h"
#include "FileMgr.h"
#include "ModelIndices.h"
#include "Pad.h"
#include "Ped.h"
#include "Population.h"
#include "Streaming.h"
#include "Vehicle.h"
#include "WeaponInfo.h"
#include "World.h"
#include "SceneEditPlayHelpers.h"
#include "SceneEditPlayCommands.h"

#ifdef GTA_SCENE_EDIT
void
RecordAgainIfTriangle(void)
{
	if (CPad::GetPad(1)->GetTriangleJustDown()) {
		CSceneEdit::m_nCurrentCommand = CSceneEdit::MOVIE_DO_NOTHING;
		CSceneEdit::m_bRecording = true;
		CSceneEdit::ReInitialise();
	}
}

void
PlayKill(void)
{
	CSceneEdit::m_nActor = CSceneEdit::Movie[CSceneEdit::m_nCurrentMovieCommand].m_nActorId;
	CSceneEdit::m_nActor2 = CSceneEdit::Movie[CSceneEdit::m_nCurrentMovieCommand].m_nActor2Id;
	CSceneEdit::pActors[CSceneEdit::m_nActor]->SetObjective(OBJECTIVE_KILL_CHAR_ON_FOOT, CSceneEdit::pActors[CSceneEdit::m_nActor2]);
	if (CSceneEdit::pActors[CSceneEdit::m_nActor2]->GetPedState() == PED_DEAD)
		++CSceneEdit::m_nCurrentMovieCommand;
}

void
PlayGetOutOfCar(void)
{
	CSceneEdit::m_nActor = CSceneEdit::Movie[CSceneEdit::m_nCurrentMovieCommand].m_nActorId;
	if (CSceneEdit::pActors[CSceneEdit::m_nActor]->bInVehicle)
		CSceneEdit::pActors[CSceneEdit::m_nActor]->SetObjective(OBJECTIVE_LEAVE_CAR);
	else
		++CSceneEdit::m_nCurrentMovieCommand;
}

void
PlayGetInCar(void)
{
	CSceneEdit::m_nActor = CSceneEdit::Movie[CSceneEdit::m_nCurrentMovieCommand].m_nActorId;
	if (!CSceneEdit::pActors[CSceneEdit::m_nActor]->bInVehicle){
		CSceneEdit::m_nVehicle = CSceneEdit::Movie[CSceneEdit::m_nCurrentMovieCommand].m_nVehicleId;
		CSceneEdit::pActors[CSceneEdit::m_nActor]->SetObjective(OBJECTIVE_ENTER_CAR_AS_DRIVER, CSceneEdit::pVehicles[CSceneEdit::m_nVehicle]);
	}
	else
		++CSceneEdit::m_nCurrentMovieCommand;
}

void
PlayGoto(void)
{
	CSceneEdit::m_nActor = CSceneEdit::Movie[CSceneEdit::m_nCurrentMovieCommand].m_nActorId;
	CSceneEdit::m_vecGotoPosition = CSceneEdit::Movie[CSceneEdit::m_nCurrentMovieCommand].m_vecPosition;
	if (CSceneEdit::pActors[CSceneEdit::m_nActor]->bInVehicle) {
		DriveMovieActorToPosition();
	}
	else {
		if (CSceneEdit::pActors[CSceneEdit::m_nActor]->m_objective != OBJECTIVE_GOTO_AREA_ON_FOOT) {
			CSceneEdit::pActors[CSceneEdit::m_nActor]->SetObjective(OBJECTIVE_GOTO_AREA_ON_FOOT, CSceneEdit::m_vecGotoPosition);
			++CSceneEdit::m_nCurrentMovieCommand;
		}
	}
}

static bool
WaitsForVehicleModel(void)
{
	if (!CStreaming::HasModelLoaded(CSceneEdit::m_nVehiclemodelId)) {
		CStreaming::RequestModel(CSceneEdit::m_nVehiclemodelId, 0);
#ifdef FIX_BUGS
		CStreaming::LoadAllRequestedModels(false); // otherwise gets stuck :(
#endif
		return true;
	}
	return false;
}

void
PlayNewVehicle(void)
{
	CSceneEdit::m_nVehiclemodelId = CSceneEdit::Movie[CSceneEdit::m_nCurrentMovieCommand].m_nModelIndex;
	CSceneEdit::m_vecCurrentPosition = CSceneEdit::Movie[CSceneEdit::m_nCurrentMovieCommand].m_vecPosition;
	if (WaitsForVehicleModel())
		return;
	CreateMovieVehicle();
	CSceneEdit::m_nNumVehicles++;
	CSceneEdit::m_nCurrentMovieCommand++;
}

void
PlayNewActor(void)
{
	CSceneEdit::m_nPedmodelId = CSceneEdit::Movie[CSceneEdit::m_nCurrentMovieCommand].m_nModelIndex;
	CSceneEdit::m_vecCurrentPosition = CSceneEdit::Movie[CSceneEdit::m_nCurrentMovieCommand].m_vecPosition;
	if (!CStreaming::HasModelLoaded(CSceneEdit::m_nPedmodelId)) {
		CStreaming::RequestModel(CSceneEdit::m_nPedmodelId, 0);
#ifdef FIX_BUGS
		CStreaming::LoadAllRequestedModels(false); // otherwise gets stuck :(
#endif
		return;
	}
	CreateMovieActor();
	CSceneEdit::m_nNumActors++;
	CSceneEdit::m_nCurrentMovieCommand++;
}
#endif
