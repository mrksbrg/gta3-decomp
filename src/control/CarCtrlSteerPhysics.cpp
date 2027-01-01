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

typedef void (*SetPedals)(float& accel, float& brake, bool& handbrake);

struct tFixedSteering
{
	uint8 action;
	float swerve;
	SetPedals setPedals;
};

static const tFixedSteering aFixedSteerings[] = {
	{ TEMPACT_HANDBRAKETURNLEFT, -1.0f, UseOnlyHandbrake }, // It seems like this should be swerve = 1.0f (fixed in VC)
	{ TEMPACT_HANDBRAKETURNRIGHT, 1.0f, UseOnlyHandbrake }, // It seems like this should be swerve = -1.0f (fixed in VC)
	{ TEMPACT_HANDBRAKESTRAIGHT, 0.0f, UseOnlyHandbrake },
	{ TEMPACT_TURNLEFT, 1.0f, UseOnlyFullGas },
	{ TEMPACT_TURNRIGHT, -1.0f, UseOnlyFullGas },
};

static void
SteerInOtherWay(CVehicle *pVehicle)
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
		CCarCtrl::SteerAICarWithPhysics_OnlyMission(pVehicle, { &swerve, &accel, &brake, &handbrake });
		handbrake = false;
		swerve = -swerve;
		SetPedalsToReverse(pVehicle, accel, brake);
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
		CCarCtrl::SteerAICarWithPhysics_OnlyMission(pVehicle, { &swerve, &accel, &brake, &handbrake });
		break;
	}
	pVehicle->m_fSteerAngle = swerve;
	ApplyPedalsAndHandbrake(pVehicle, { accel, brake, handbrake });
}

void CCarCtrl::SteerAICarWithPhysics(CVehicle* pVehicle)
{
	float swerve;
	float accel;
	float brake;
	bool handbrake;
	for (const tFixedSteering &row : aFixedSteerings) {
		if (row.action == pVehicle->AutoPilot.m_nTempAction) {
			swerve = row.swerve;
			row.setPedals(accel, brake, handbrake);
			EndTempActionWhenTimeIsOver(pVehicle);
			pVehicle->m_fSteerAngle = swerve;
			ApplyPedalsAndHandbrake(pVehicle, { accel, brake, handbrake });
			return;
		}
	}

	SteerInOtherWay(pVehicle);
}
