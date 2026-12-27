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
static bool
IsGoingToCoords(CVehicle *pVehicle)
{
	return pVehicle->AutoPilot.m_nCarMission == MISSION_GOTOCOORDS ||
		pVehicle->AutoPilot.m_nCarMission == MISSION_GOTOCOORDS_STRAIGHT;
}

void
CreateMovieActor(void)
{
	CPed* pPed = new CCivilianPed(PEDTYPE_SPECIAL, CSceneEdit::m_nPedmodelId);
	pPed->CharCreatedBy = MISSION_CHAR;
	CWorld::Add(pPed);
	pPed->SetPosition(CSceneEdit::m_vecCurrentPosition);
	pPed->SetOrientation(0.0f, 0.0f, 0.0f);
	for (int i = 0; i < CSceneEdit::NUM_ACTORS_IN_MOVIE; i++) {
		if (CSceneEdit::pActors[i] == nil) {
			CSceneEdit::m_nActor = i;
			CSceneEdit::pActors[i] = pPed;
			break;
		}
	}
}

void
CreateMovieVehicle(void)
{
	CVehicle* pVehicle = new CAutomobile(CSceneEdit::m_nVehiclemodelId, MISSION_VEHICLE);
	pVehicle->SetStatus(STATUS_PHYSICS);
	pVehicle->SetPosition(CSceneEdit::m_vecCurrentPosition);
	pVehicle->SetOrientation(0.0f, 0.0f, 0.0f);
	CWorld::Add(pVehicle);
	for (int i = 0; i < CSceneEdit::NUM_VEHICLES_IN_MOVIE; i++) {
		if (CSceneEdit::pVehicles[i] == nil) {
			CSceneEdit::m_nVehicle = i;
			CSceneEdit::pVehicles[i] = pVehicle;
			break;
		}
	}
}

void
DriveMovieActorToPosition(void)
{
	if (!IsGoingToCoords(CSceneEdit::pActors[CSceneEdit::m_nActor]->m_pMyVehicle)) {
		if ((CSceneEdit::pActors[CSceneEdit::m_nActor]->m_pMyVehicle->GetPosition() - CSceneEdit::m_vecGotoPosition).Magnitude() < 5.0f) {
			if (CCarCtrl::JoinCarWithRoadSystemGotoCoors(CSceneEdit::pActors[CSceneEdit::m_nActor]->m_pMyVehicle, CSceneEdit::m_vecGotoPosition, false))
				CSceneEdit::pActors[CSceneEdit::m_nActor]->m_pMyVehicle->AutoPilot.m_nCarMission = MISSION_GOTOCOORDS_STRAIGHT;
			else
				CSceneEdit::pActors[CSceneEdit::m_nActor]->m_pMyVehicle->AutoPilot.m_nCarMission = MISSION_GOTOCOORDS;
			CSceneEdit::pActors[CSceneEdit::m_nActor]->m_pMyVehicle->SetStatus(STATUS_PHYSICS);
			CSceneEdit::pActors[CSceneEdit::m_nActor]->m_pMyVehicle->bEngineOn = true;
			CSceneEdit::pActors[CSceneEdit::m_nActor]->m_pMyVehicle->AutoPilot.m_nCruiseSpeed = Max(16, CSceneEdit::pActors[CSceneEdit::m_nActor]->m_pMyVehicle->AutoPilot.m_nCruiseSpeed);
			CSceneEdit::pActors[CSceneEdit::m_nActor]->m_pMyVehicle->AutoPilot.m_nAntiReverseTimer = CTimer::GetTimeInMilliseconds();
			if (CSceneEdit::m_nCurrentCommand != CSceneEdit::MOVIE_GOTO_WAIT)
				++CSceneEdit::m_nCurrentMovieCommand;
		}
		else
			++CSceneEdit::m_nCurrentMovieCommand;
	}
}
#endif
