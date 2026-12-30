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

typedef void (*CarryOutFunction)(CVehicle *pVehicle);

struct tCarMission
{
	uint8 mission;
	CarryOutFunction carryOut;
};

static const tCarMission aCarMissions[] = {
	{ MISSION_RAMPLAYER_FARAWAY, RamPlayerFromFarAway },
	{ MISSION_RAMPLAYER_CLOSE, RamPlayerNearby },
	{ MISSION_BLOCKPLAYER_FARAWAY, BlockPlayerFromFarAway },
	{ MISSION_BLOCKPLAYER_CLOSE, BlockPlayerNearby },
	{ MISSION_GOTOCOORDS_STRAIGHT, DriveStraightToPlace },
	{ MISSION_EMERGENCYVEHICLE_STOP, StopEmergencyVehicle },
	{ MISSION_GOTO_COORDS_STRAIGHT_ACCURATE, DriveStraightToExactPlace },
	{ MISSION_RAMCAR_FARAWAY, RamCarFromFarAway },
	{ MISSION_RAMCAR_CLOSE, RamCarNearby },
	{ MISSION_BLOCKCAR_FARAWAY, BlockCarFromFarAway },
	{ MISSION_BLOCKCAR_CLOSE, BlockCarNearby },
};

static void
CarryOutChase(CVehicle *pVehicle)
{
	for (const tCarMission &row : aCarMissions)
		if (row.mission == pVehicle->AutoPilot.m_nCarMission) {
			row.carryOut(pVehicle);
			return;
		}

	JoinChase(pVehicle);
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

static void
ActByGivenStatus(CVehicle *pVehicle, uint8 status)
{
	switch (status){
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

void
ActByStatus(CVehicle *pVehicle)
{
	ActByGivenStatus(pVehicle, pVehicle->GetStatus());
}
