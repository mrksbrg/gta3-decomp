#include "common.h"

#include "Vehicle.h"
#include "CarAIChase.h"
#include "CarAIDestination.h"
#include "CarAIMission.h"

#define DISTANCE_TO_SWITCH_DISTANCE_GOTO 20.0f

static bool
IsNearDestination(CVehicle *pVehicle, float distance)
{
	return (pVehicle->AutoPilot.m_vecDestinationCoors - pVehicle->GetPosition()).Magnitude2D() < distance ||
		pVehicle->AutoPilot.m_bIgnorePathfinding;
}

static void
CarryOutChase(CVehicle *pVehicle)
{
	switch (pVehicle->AutoPilot.m_nCarMission) {
	case MISSION_RAMPLAYER_FARAWAY:
		RamPlayerFromFarAway(pVehicle);
		break;
	case MISSION_RAMPLAYER_CLOSE:
		RamPlayerNearby(pVehicle);
		break;
	case MISSION_BLOCKPLAYER_FARAWAY:
		BlockPlayerFromFarAway(pVehicle);
		break;
	case MISSION_BLOCKPLAYER_CLOSE:
		BlockPlayerNearby(pVehicle);
		break;
	case MISSION_GOTOCOORDS_STRAIGHT:
		DriveStraightToPlace(pVehicle);
		break;
	case MISSION_EMERGENCYVEHICLE_STOP:
		StopEmergencyVehicle(pVehicle);
		break;
	case MISSION_GOTO_COORDS_STRAIGHT_ACCURATE:
		DriveStraightToExactPlace(pVehicle);
		break;
	case MISSION_RAMCAR_FARAWAY:
		RamCarFromFarAway(pVehicle);
		break;
	case MISSION_RAMCAR_CLOSE:
		RamCarNearby(pVehicle);
		break;
	case MISSION_BLOCKCAR_FARAWAY:
		BlockCarFromFarAway(pVehicle);
		break;
	case MISSION_BLOCKCAR_CLOSE:
		BlockCarNearby(pVehicle);
		break;
	default:
		JoinChase(pVehicle);
		break;
	}
}

static void
CarryOutMission(CVehicle *pVehicle)
{
	switch (pVehicle->AutoPilot.m_nCarMission) {
	case MISSION_GOTOCOORDS:
		if (IsNearDestination(pVehicle, DISTANCE_TO_SWITCH_DISTANCE_GOTO))
			pVehicle->AutoPilot.m_nCarMission = MISSION_GOTOCOORDS_STRAIGHT;
		break;
	case MISSION_GOTOCOORDS_ACCURATE:
		if (IsNearDestination(pVehicle, 20.0f))
			pVehicle->AutoPilot.m_nCarMission = MISSION_GOTO_COORDS_STRAIGHT_ACCURATE;
		break;
	default:
		CarryOutChase(pVehicle);
		break;
	}
}

void
ActByStatus(CVehicle *pVehicle)
{
	switch (pVehicle->GetStatus()){
	case STATUS_PLAYER:
	case STATUS_PLAYER_PLAYBACKFROMBUFFER:
	case STATUS_TRAIN_MOVING:
	case STATUS_TRAIN_NOT_MOVING:
	case STATUS_HELI:
	case STATUS_PLANE:
	case STATUS_PLAYER_REMOTE:
	case STATUS_PLAYER_DISABLED:
		break;
	case STATUS_SIMPLE:
	case STATUS_PHYSICS:
		CarryOutMission(pVehicle);
		break;
	case STATUS_ABANDONED:
	case STATUS_WRECKED:
		pVehicle->AutoPilot.m_nCarMission = MISSION_NONE;
		pVehicle->AutoPilot.m_nCruiseSpeed = 0;
		break;
	}
}
