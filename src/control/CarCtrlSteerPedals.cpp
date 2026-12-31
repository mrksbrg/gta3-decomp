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

void
EndTempActionWhenTimeIsOver(CVehicle* pVehicle)
{
	if (CTimer::GetTimeInMilliseconds() > pVehicle->AutoPilot.m_nTimeTempAction)
		pVehicle->AutoPilot.m_nTempAction = TEMPACT_NONE;
}

void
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

void
EndWaitingWhenTimeIsOver(CVehicle* pVehicle)
{
	if (CTimer::GetTimeInMilliseconds() > pVehicle->AutoPilot.m_nTimeTempAction){
		pVehicle->AutoPilot.m_nTempAction = TEMPACT_NONE;
		pVehicle->AutoPilot.m_nAntiReverseTimer = CTimer::GetTimeInMilliseconds();
		pVehicle->AutoPilot.m_nTimeTempAction = CTimer::GetTimeInMilliseconds();
	}
}

void
UseOnlyHandbrake(float& accel, float& brake, bool& handbrake)
{
	accel = 0.0f;
	brake = 0.0f;
	handbrake = true;
}

void
UseOnlyFullGas(float& accel, float& brake, bool& handbrake)
{
	accel = 1.0f;
	brake = 0.0f;
	handbrake = false;
}

float
FindSwerveToSideAndBack(CVehicle* pVehicle)
{
	float swerve = (pVehicle->AutoPilot.m_nTempAction == TEMPACT_SWERVERIGHT) ? 0.15f : -0.15f;
	if (CTimer::GetTimeInMilliseconds() > pVehicle->AutoPilot.m_nTimeTempAction - 1000)
		swerve = -swerve;
	return swerve;
}

void
ApplyPedalsAndHandbrake(CVehicle* pVehicle, const CarPedals& pedals)
{
	pVehicle->bIsHandbrakeOn = pedals.handbrake;
	pVehicle->m_fGasPedal = pedals.accel;
	pVehicle->m_fBrakePedal = pedals.brake;
}
