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

#ifdef GTA_SCENE_EDIT
void CSceneEdit::LoadMovie(void)
{
	ReInitialise();
	CFileMgr::SetDir("DATA");
	int fid = CFileMgr::OpenFile("movie.dat", "r");
#ifdef FIX_BUGS
	if (fid >= 0)
#endif
	{
		CFileMgr::Read(fid, (char*)&Movie, sizeof(Movie));
		CFileMgr::Read(fid, (char*)&m_nNumMovieCommands, sizeof(m_nNumMovieCommands));
		CFileMgr::CloseFile(fid);
	}
	CFileMgr::SetDir("");
	m_bCommandActive = false;
}

void CSceneEdit::SaveMovie(void)
{
	CFileMgr::SetDir("DATA");
	int fid = CFileMgr::OpenFileForWriting("movie.dat");
	if (fid >= 0) {
		CFileMgr::Write(fid, (char*)&Movie, sizeof(Movie));
		CFileMgr::Write(fid, (char*)&m_nNumMovieCommands, sizeof(m_nNumMovieCommands));
		CFileMgr::CloseFile(fid);
	}
	CFileMgr::SetDir("");
	m_bCommandActive = false;
}

static void
RemoveVehicle(CVehicle*& pVehicle)
{
	if (pVehicle) {
		CWorld::Remove(pVehicle);
		delete pVehicle;
		pVehicle = nil;
	}
}

void CSceneEdit::InitPlayback(void)
{
	m_nVehiclemodelId = MI_INFERNUS;
	m_nPedmodelId = MI_MALE01;
	m_bCommandActive = false;
	m_nNumActors = 0;
	m_nNumVehicles = 0;
	m_nActor = -1;
	m_nActor2 = -1;
	m_nVehicle = -1;
	m_nVehicle2 = -1;
	TheCamera.Cams[TheCamera.ActiveCam].ResetStatics = true;
	m_vecCamHeading = TheCamera.Cams[TheCamera.ActiveCam].Front;
	for (int i = 0; i < NUM_ACTORS_IN_MOVIE; i++) {
		if (pActors[i]) {
			CPopulation::RemovePed(pActors[i]);
			pActors[i] = nil;
		}
	}
	m_nCurrentActor = 0;
	for (int i = 0; i < NUM_VEHICLES_IN_MOVIE; i++) {
		RemoveVehicle(pVehicles[i]);
	}
	m_nCurrentVehicle = 0;
	m_vecGotoPosition = CVector(0.0f, 0.0f, 0.0f);
	m_nCurrentMovieCommand = MOVIE_DO_NOTHING;
	m_bDrawGotoArrow = false;
}

static void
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

static void
PlayNewVehicle(void)
{
	CSceneEdit::m_nVehiclemodelId = CSceneEdit::Movie[CSceneEdit::m_nCurrentMovieCommand].m_nModelIndex;
	CSceneEdit::m_vecCurrentPosition = CSceneEdit::Movie[CSceneEdit::m_nCurrentMovieCommand].m_vecPosition;
	if (!CStreaming::HasModelLoaded(CSceneEdit::m_nVehiclemodelId)) {
		CStreaming::RequestModel(CSceneEdit::m_nVehiclemodelId, 0);
#ifdef FIX_BUGS
		CStreaming::LoadAllRequestedModels(false); // otherwise gets stuck :(
#endif
		return;
	}
	CreateMovieVehicle();
	CSceneEdit::m_nNumVehicles++;
	CSceneEdit::m_nCurrentMovieCommand++;
}

static void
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

static void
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

static void
PlayGetOutOfCar(void)
{
	CSceneEdit::m_nActor = CSceneEdit::Movie[CSceneEdit::m_nCurrentMovieCommand].m_nActorId;
	if (CSceneEdit::pActors[CSceneEdit::m_nActor]->bInVehicle)
		CSceneEdit::pActors[CSceneEdit::m_nActor]->SetObjective(OBJECTIVE_LEAVE_CAR);
	else
		++CSceneEdit::m_nCurrentMovieCommand;
}

static void
PlayKill(void)
{
	CSceneEdit::m_nActor = CSceneEdit::Movie[CSceneEdit::m_nCurrentMovieCommand].m_nActorId;
	CSceneEdit::m_nActor2 = CSceneEdit::Movie[CSceneEdit::m_nCurrentMovieCommand].m_nActor2Id;
	CSceneEdit::pActors[CSceneEdit::m_nActor]->SetObjective(OBJECTIVE_KILL_CHAR_ON_FOOT, CSceneEdit::pActors[CSceneEdit::m_nActor2]);
	if (CSceneEdit::pActors[CSceneEdit::m_nActor2]->GetPedState() == PED_DEAD)
		++CSceneEdit::m_nCurrentMovieCommand;
}

static void
RecordAgainIfTriangle(void)
{
	if (CPad::GetPad(1)->GetTriangleJustDown()) {
		CSceneEdit::m_nCurrentCommand = CSceneEdit::MOVIE_DO_NOTHING;
		CSceneEdit::m_bRecording = true;
		CSceneEdit::ReInitialise();
	}
}

void CSceneEdit::PlayBack(void)
{
	m_nCurrentCommand = Movie[m_nCurrentMovieCommand].m_nCommandId;
	if (m_nCurrentMovieCommand >= m_nNumMovieCommands) {
		RecordAgainIfTriangle();
		return;
	}
	switch (m_nCurrentCommand) {
	case MOVIE_DO_NOTHING:
	case MOVIE_MOVE_ACTOR:
	case MOVIE_SELECT_ACTOR:
	case MOVIE_DELETE_ACTOR:
	case MOVIE_MOVE_VEHICLE:
	case MOVIE_SELECT_VEHICLE:
	case MOVIE_DELETE_VEHICLE:
		break;
	case MOVIE_NEW_ACTOR:
	{
		PlayNewActor();
		break;
	}
	case MOVIE_NEW_VEHICLE:
	{
		PlayNewVehicle();
		break;
	}
	case MOVIE_GIVE_WEAPON:
		m_nActor = Movie[m_nCurrentMovieCommand].m_nActorId;
		m_nWeaponType = Movie[m_nCurrentMovieCommand].m_nModelIndex;
		pActors[m_nActor]->GiveWeapon((eWeaponType)m_nWeaponType, 1000);
		pActors[m_nActor]->AddWeaponModel(CWeaponInfo::GetWeaponInfo(pActors[m_nActor]->GetWeapon()->m_eWeaponType)->m_nModelId);
		pActors[m_nActor]->SetCurrentWeapon(m_nWeaponType);
		m_nCurrentMovieCommand++;
		break;
	case MOVIE_GOTO:
	case MOVIE_GOTO_WAIT:
		PlayGoto();
		break;
	case MOVIE_GET_IN_CAR:
		PlayGetInCar();
		break;
	case MOVIE_GET_OUT_CAR:
		PlayGetOutOfCar();
		break;
	case MOVIE_KILL:
		PlayKill();
		break;
	case MOVIE_FLEE:
		m_nActor = Movie[m_nCurrentMovieCommand].m_nActorId;
		m_nActor2 = Movie[m_nCurrentMovieCommand].m_nActor2Id;
		pActors[m_nActor]->SetObjective(OBJECTIVE_FLEE_CHAR_ON_FOOT_ALWAYS, pActors[m_nActor2]);
		++m_nCurrentMovieCommand;
		break;
	case MOVIE_WAIT:
		m_nActor = Movie[m_nCurrentMovieCommand].m_nActorId;
		pActors[m_nActor]->SetObjective(OBJECTIVE_WAIT_ON_FOOT);
		++m_nCurrentMovieCommand;
		break;
	case MOVIE_POSITION_CAMERA:
		TheCamera.Cams[TheCamera.ActiveCam].Source = Movie[m_nCurrentMovieCommand].m_vecPosition;
		m_vecCamHeading = Movie[m_nCurrentMovieCommand].m_vecCamera;
		TheCamera.Cams[TheCamera.ActiveCam].Front = m_vecCamHeading;
		++m_nCurrentMovieCommand;
		break;
	case MOVIE_SET_CAMERA_TARGET:
		m_bCameraFollowActor = true;
		TheCamera.Cams[TheCamera.ActiveCam].CamTargetEntity = pActors[Movie[m_nNumMovieCommands].m_nActorId];
		TheCamera.pTargetEntity = pActors[Movie[m_nNumMovieCommands].m_nActorId];
		TheCamera.m_bLookingAtPlayer = false;
		++m_nCurrentMovieCommand;
		break;
	case MOVIE_SELECT_CAMERA_MODE:
		m_bCommandActive = false; // this is wrong
		break;
	}
}
#endif
