#include "common.h"
#include "CarAI.h"
#include "Pools.h"

static bool
IsEmergencyVehicle(CVehicle *vehicle)
{
	return vehicle->bIsLawEnforcer || vehicle->bIsAmbulanceOnDuty || vehicle->bIsFireTruckOnDuty;
}

static void
SwerveOutOfTheWay(CVehicle *vehicle, const CVector2D &forward, const CVector2D &distance)
{
	if (vehicle->AutoPilot.m_nTempAction != TEMPACT_SWERVELEFT && vehicle->AutoPilot.m_nTempAction != TEMPACT_SWERVERIGHT){
		vehicle->AutoPilot.m_nTempAction = (distance.x * forward.y - distance.y * forward.x > 0.0f) ?
			TEMPACT_SWERVELEFT : TEMPACT_SWERVERIGHT;
		vehicle->AutoPilot.m_nTimeTempAction = CTimer::GetTimeInMilliseconds() + 2000;
	}
}

static void
WaitForAWhile(CVehicle *vehicle)
{
	vehicle->AutoPilot.m_nTempAction = TEMPACT_WAIT;
	vehicle->AutoPilot.m_nTimeTempAction = CTimer::GetTimeInMilliseconds() + 2000;
}

static void
MakeWay(CVehicle *vehicle, const CVector2D &forward, const CVector2D &distance, float correlation)
{
	if (correlation > 0.8f && DotProduct2D(forward, vehicle->GetForward()) > 0.7f){
		SwerveOutOfTheWay(vehicle, forward, distance);
		vehicle->SetStatus(STATUS_PHYSICS);
	}else{
		if (DotProduct2D(vehicle->GetMoveSpeed(), distance) < 0.0f && vehicle->AutoPilot.m_nTempAction != TEMPACT_WAIT){
			WaitForAWhile(vehicle);
		}
	}
}

static bool
IsNotOrdinaryTraffic(CVehicle *vehicle)
{
	if (!vehicle->IsCar() && !vehicle->IsBike())
		return true;
	if (vehicle->GetStatus() != STATUS_SIMPLE && vehicle->GetStatus() != STATUS_PHYSICS)
		return true;
	if (vehicle->VehicleCreatedBy != RANDOM_VEHICLE)
		return true;
	if (IsEmergencyVehicle(vehicle))
		return true;
	return false;
}

static bool
IsOnOtherLevel(CVehicle *pVehicle, CVehicle *vehicle)
{
	return Abs(pVehicle->GetPosition().z - vehicle->GetPosition().z) >= 5.0f;
}

static bool
IsStanding(CVehicle *vehicle)
{
	return vehicle->GetMoveSpeed().Magnitude2D() <= 0.05f;
}

static bool
CanMakeWay(CVehicle *pVehicle, CVehicle *vehicle)
{
	if (!vehicle)
		return false;
	if (IsNotOrdinaryTraffic(vehicle))
		return false;
	if (vehicle == pVehicle)
		return false;
	if (IsOnOtherLevel(pVehicle, vehicle))
		return false;
	return true;
}

static void
MakeWayIfAhead(CVehicle *pVehicle, CVehicle *vehicle, const CVector2D &forward, float projection)
{
	if (!CanMakeWay(pVehicle, vehicle))
		return;
	CVector2D distance = vehicle->GetPosition() - pVehicle->GetPosition();
	if (distance.Magnitude() >= projection)
		return;
	if (IsStanding(vehicle))
		return;
	float correlation = DotProduct2D(forward, distance) / distance.Magnitude();
	if (correlation <= 0.0f)
		return;
	MakeWay(vehicle, forward, distance, correlation);
}

void CCarAI::MakeWayForCarWithSiren(CVehicle *pVehicle)
{
	float flatSpeed = pVehicle->GetMoveSpeed().Magnitude2D();
	if (flatSpeed < 0.1f)
		return;
	CVector2D forward = pVehicle->GetMoveSpeed() / flatSpeed;
	float projection = flatSpeed * 45 + 20;
	int i = CPools::GetVehiclePool()->GetSize();
	while (--i >= 0) {
		CVehicle* vehicle = CPools::GetVehiclePool()->GetSlot(i);
		MakeWayIfAhead(pVehicle, vehicle, forward, projection);
	}
}
