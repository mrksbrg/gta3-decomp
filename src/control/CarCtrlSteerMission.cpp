#include "common.h"

#include "CarCtrl.h"

#include "CarAI.h"
#include "General.h"
#include "ModelIndices.h"
#include "PathFind.h"
#include "PlayerInfo.h"
#include "Timer.h"
#include "TrafficLights.h"
#include "Vehicle.h"

static bool
CanTurnIntoPlayer(CVehicle* pVehicle, float targetSpeed, float distanceToTarget)
{
	return 12.0f * targetSpeed + 2.0f > distanceToTarget && pVehicle->AutoPilot.m_nTempAction == TEMPACT_NONE;
}

static CVector2D
FindPositionToRamPlayer(CVehicle* pVehicle, CVector2D targetPos)
{
	if (FindPlayerVehicle()){
		if (pVehicle->m_randomSeed & 1 && DotProduct(FindPlayerVehicle()->GetForward(), pVehicle->GetForward()) > 0.5f){
			float targetWidth = FindPlayerVehicle()->GetColModel()->boundingBox.max.x;
			float ownWidth = pVehicle->GetColModel()->boundingBox.max.x;
			if (pVehicle->m_randomSeed & 2){
				targetPos += (targetWidth + ownWidth - 0.2f) * FindPlayerVehicle()->GetRight();
			}else{
				targetPos -= (targetWidth + ownWidth - 0.2f) * FindPlayerVehicle()->GetRight();
			}
			float targetSpeed = FindPlayerVehicle()->GetMoveSpeed().Magnitude();
			float distanceToTarget = ((CVector2D)pVehicle->GetPosition() - targetPos).Magnitude();
			if (CanTurnIntoPlayer(pVehicle, targetSpeed, distanceToTarget)){
				pVehicle->AutoPilot.m_nTempAction = (pVehicle->m_randomSeed & 2) ? TEMPACT_TURNLEFT : TEMPACT_TURNRIGHT;
				pVehicle->AutoPilot.m_nTimeTempAction = CTimer::GetTimeInMilliseconds() + 250;
			}
		}else{
			targetPos += FindPlayerVehicle()->GetRight() / 160 * ((pVehicle->m_randomSeed & 0xFF) - 128);
		}
	}
	return targetPos;
}

struct tPathMission
{
	uint8 mission;
};

static const tPathMission aPathMissions[] = {
	{ MISSION_CRUISE },
	{ MISSION_RAMPLAYER_FARAWAY },
	{ MISSION_BLOCKPLAYER_FARAWAY },
	{ MISSION_GOTOCOORDS },
	{ MISSION_GOTOCOORDS_ACCURATE },
	{ MISSION_RAMCAR_FARAWAY },
	{ MISSION_BLOCKCAR_FARAWAY },
};

static void
SteerToPlayerOrPoint(CVehicle* pVehicle, const CarControls &controls)
{
	switch (pVehicle->AutoPilot.m_nCarMission) {
	case MISSION_RAMPLAYER_CLOSE:
	{
		CVector2D targetPos = FindPlayerCoors();
		targetPos = FindPositionToRamPlayer(pVehicle, targetPos);
		CCarCtrl::SteerAICarWithPhysicsHeadingForTarget(pVehicle, FindPlayerVehicle(), CVector2D(targetPos.x, targetPos.y), { controls.pSwerve, controls.pAccel, controls.pBrake, controls.pHandbrake });
		return;
	}
	case MISSION_BLOCKPLAYER_CLOSE:
		CCarCtrl::SteerAICarWithPhysicsTryingToBlockTarget(pVehicle, CVector2D(FindPlayerCoors().x, FindPlayerCoors().y), CVector2D(FindPlayerSpeed().x, FindPlayerSpeed().y), { controls.pSwerve, controls.pAccel, controls.pBrake, controls.pHandbrake });
		return;
	case MISSION_BLOCKPLAYER_HANDBRAKESTOP:
		CCarCtrl::SteerAICarWithPhysicsTryingToBlockTarget_Stop(pVehicle, CVector2D(FindPlayerCoors().x, FindPlayerCoors().y), CVector2D(FindPlayerSpeed().x, FindPlayerSpeed().y), { controls.pSwerve, controls.pAccel, controls.pBrake, controls.pHandbrake });
		return;
	case MISSION_GOTOCOORDS_STRAIGHT:
	case MISSION_GOTO_COORDS_STRAIGHT_ACCURATE:
		CCarCtrl::SteerAICarWithPhysicsHeadingForTarget(pVehicle, nil, CVector2D(pVehicle->AutoPilot.m_vecDestinationCoors.x, pVehicle->AutoPilot.m_vecDestinationCoors.y), { controls.pSwerve, controls.pAccel, controls.pBrake, controls.pHandbrake });
		return;
	default:
		return;
	}
}

static void
SteerToOtherCar(CVehicle* pVehicle, const CarControls &controls)
{
	switch (pVehicle->AutoPilot.m_nCarMission) {
	case MISSION_RAMCAR_CLOSE:
		CCarCtrl::SteerAICarWithPhysicsHeadingForTarget(pVehicle, pVehicle->AutoPilot.m_pTargetCar, CVector2D(pVehicle->AutoPilot.m_pTargetCar->GetPosition().x, pVehicle->AutoPilot.m_pTargetCar->GetPosition().y), { controls.pSwerve, controls.pAccel, controls.pBrake, controls.pHandbrake });
		return;
	case MISSION_BLOCKCAR_CLOSE:
		CCarCtrl::SteerAICarWithPhysicsTryingToBlockTarget(pVehicle, CVector2D(pVehicle->AutoPilot.m_pTargetCar->GetPosition().x, pVehicle->AutoPilot.m_pTargetCar->GetPosition().y), CVector2D(pVehicle->AutoPilot.m_pTargetCar->GetMoveSpeed().x, pVehicle->AutoPilot.m_pTargetCar->GetMoveSpeed().y), { controls.pSwerve, controls.pAccel, controls.pBrake, controls.pHandbrake });
		return;
	case MISSION_BLOCKCAR_HANDBRAKESTOP:
		CCarCtrl::SteerAICarWithPhysicsTryingToBlockTarget_Stop(pVehicle, CVector2D(pVehicle->AutoPilot.m_pTargetCar->GetPosition().x, pVehicle->AutoPilot.m_pTargetCar->GetPosition().y), CVector2D(pVehicle->AutoPilot.m_pTargetCar->GetMoveSpeed().x, pVehicle->AutoPilot.m_pTargetCar->GetMoveSpeed().y), { controls.pSwerve, controls.pAccel, controls.pBrake, controls.pHandbrake });
		return;
	default:
		SteerToPlayerOrPoint(pVehicle, controls);
		break;
	}
}

void CCarCtrl::SteerAICarWithPhysics_OnlyMission(CVehicle* pVehicle, const CarControls &controls)
{
	for (const tPathMission &row : aPathMissions) {
		if (row.mission == pVehicle->AutoPilot.m_nCarMission) {
			SteerAICarWithPhysicsFollowPath(pVehicle, { controls.pSwerve, controls.pAccel, controls.pBrake, controls.pHandbrake });
			return;
		}
	}

	switch (pVehicle->AutoPilot.m_nCarMission) {
	case MISSION_NONE:
		*controls.pSwerve = 0.0f;
		*controls.pAccel = 0.0f;
		*controls.pBrake = 0.5f;
		*controls.pHandbrake = true;
		return;
	case MISSION_EMERGENCYVEHICLE_STOP:
	case MISSION_STOP_FOREVER:
		*controls.pSwerve = 0.0f;
		*controls.pAccel = 0.0f;
		*controls.pHandbrake = true;
		*controls.pBrake = 0.5f;
		return;
	default:
		SteerToOtherCar(pVehicle, controls);
		break;
	}
}
