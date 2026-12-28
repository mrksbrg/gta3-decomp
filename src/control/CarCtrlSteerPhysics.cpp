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
#include "CarCtrlSteerPedals.h"

void CCarCtrl::SteerAICarWithPhysics(CVehicle* pVehicle)
{
	float swerve;
	float accel;
	float brake;
	bool handbrake;
	switch (pVehicle->AutoPilot.m_nTempAction){
	case TEMPACT_WAIT:
		swerve = 0.0f;
		accel = 0.0f;
		brake = 0.2f;
		handbrake = false;
		EndWaitingWhenTimeIsOver(pVehicle);
		break;
	case TEMPACT_REVERSE:
		SteerAICarWithPhysics_OnlyMission(pVehicle, { &swerve, &accel, &brake, &handbrake });
		handbrake = false;
		swerve = -swerve;
		SetPedalsToReverse(pVehicle, accel, brake);
		EndTempActionWhenTimeIsOver(pVehicle);
		break;
	case TEMPACT_HANDBRAKETURNLEFT:
		swerve = -1.0f; // It seems like this should be swerve = 1.0f (fixed in VC)
		UseOnlyHandbrake(accel, brake, handbrake);
		EndTempActionWhenTimeIsOver(pVehicle);
		break;
	case TEMPACT_HANDBRAKETURNRIGHT:
		swerve = 1.0f; // It seems like this should be swerve = -1.0f (fixed in VC)
		UseOnlyHandbrake(accel, brake, handbrake);
		EndTempActionWhenTimeIsOver(pVehicle);
		break;
	case TEMPACT_HANDBRAKESTRAIGHT:
		swerve = 0.0f;
		UseOnlyHandbrake(accel, brake, handbrake);
		EndTempActionWhenTimeIsOver(pVehicle);
		break;
	case TEMPACT_TURNLEFT:
		swerve = 1.0f;
		UseOnlyFullGas(accel, brake, handbrake);
		EndTempActionWhenTimeIsOver(pVehicle);
		break;
	case TEMPACT_TURNRIGHT:
		swerve = -1.0f;
		UseOnlyFullGas(accel, brake, handbrake);
		EndTempActionWhenTimeIsOver(pVehicle);
		break;
	case TEMPACT_GOFORWARD:
		swerve = 0.0f;
		accel = 0.5f;
		brake = 0.0f;
		handbrake = false;
		EndTempActionWhenTimeIsOver(pVehicle);
		break;
	case TEMPACT_SWERVELEFT:
	case TEMPACT_SWERVERIGHT:
		swerve = FindSwerveToSideAndBack(pVehicle);
		accel = 0.0f;
		brake = 0.001f;
		handbrake = false;
		EndTempActionWhenTimeIsOver(pVehicle);
		break;
	default:
		SteerAICarWithPhysics_OnlyMission(pVehicle, { &swerve, &accel, &brake, &handbrake });
		break;
	}
	pVehicle->m_fSteerAngle = swerve;
	ApplyPedalsAndHandbrake(pVehicle, accel, brake, handbrake);
}
