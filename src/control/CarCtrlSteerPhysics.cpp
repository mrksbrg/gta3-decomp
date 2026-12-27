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

static void
EndTempActionWhenTimeIsOver(CVehicle* pVehicle)
{
	if (CTimer::GetTimeInMilliseconds() > pVehicle->AutoPilot.m_nTimeTempAction)
		pVehicle->AutoPilot.m_nTempAction = TEMPACT_NONE;
}

static void
SetPedalsToReverse(CVehicle* pVehicle, float& accel, float& brake)
{
	if (DotProduct(pVehicle->GetMoveSpeed(), pVehicle->GetForward()) > 0.04f){
		accel = 0.0f;
		brake = 0.5f;
	}else{
		accel = -0.5f;
		brake = 0.0f;
	}
}

static void
EndWaitingWhenTimeIsOver(CVehicle* pVehicle)
{
	if (CTimer::GetTimeInMilliseconds() > pVehicle->AutoPilot.m_nTimeTempAction){
		pVehicle->AutoPilot.m_nTempAction = TEMPACT_NONE;
		pVehicle->AutoPilot.m_nAntiReverseTimer = CTimer::GetTimeInMilliseconds();
		pVehicle->AutoPilot.m_nTimeTempAction = CTimer::GetTimeInMilliseconds();
	}
}

static void
UseOnlyHandbrake(float& accel, float& brake, bool& handbrake)
{
	accel = 0.0f;
	brake = 0.0f;
	handbrake = true;
}

static void
UseOnlyFullGas(float& accel, float& brake, bool& handbrake)
{
	accel = 1.0f;
	brake = 0.0f;
	handbrake = false;
}

static float
FindSwerveToSideAndBack(CVehicle* pVehicle)
{
	float swerve = (pVehicle->AutoPilot.m_nTempAction == TEMPACT_SWERVERIGHT) ? 0.15f : -0.15f;
	if (CTimer::GetTimeInMilliseconds() > pVehicle->AutoPilot.m_nTimeTempAction - 1000)
		swerve = -swerve;
	return swerve;
}

static void
ApplyPedalsAndHandbrake(CVehicle* pVehicle, float accel, float brake, bool handbrake)
{
	pVehicle->bIsHandbrakeOn = handbrake;
	pVehicle->m_fGasPedal = accel;
	pVehicle->m_fBrakePedal = brake;
}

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
		SteerAICarWithPhysics_OnlyMission(pVehicle, &swerve, &accel, &brake, &handbrake);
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
		SteerAICarWithPhysics_OnlyMission(pVehicle, &swerve, &accel, &brake, &handbrake);
		break;
	}
	pVehicle->m_fSteerAngle = swerve;
	ApplyPedalsAndHandbrake(pVehicle, accel, brake, handbrake);
}
