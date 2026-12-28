#include "common.h"
#include "main.h"
#include "General.h"
#include "Timer.h"
#include "Pad.h"
#include "Vehicle.h"
#include "Pools.h"
#include "HandlingMgr.h"
#include "CarCtrl.h"
#include "Population.h"
#include "ModelIndices.h"
#include "World.h"
#include "Lights.h"
#include "PointLights.h"
#include "Renderer.h"
#include "DMAudio.h"
#include "Radar.h"
#include "Fire.h"
#include "Darkel.h"
#include "SaveBuf.h"
#include "ValueTable.h"

static bool
CanLeaveLeftRear(CVehicle *vehicle)
{
	return vehicle->pPassengers[1] &&
		!(vehicle->m_nGettingInFlags & CAR_DOOR_FLAG_LR) &&
		vehicle->IsRoomForPedToLeaveCar(CAR_DOOR_LR, nil);
}

static bool
CanLeaveRightRear(CVehicle *vehicle)
{
	return vehicle->pPassengers[2] &&
		!(vehicle->m_nGettingInFlags & CAR_DOOR_FLAG_RR) &&
		vehicle->IsRoomForPedToLeaveCar(CAR_DOOR_RR, nil);
}

static bool
CanLeaveRightFront(CVehicle *vehicle)
{
	return vehicle->pPassengers[0] &&
		!(vehicle->m_nGettingInFlags & CAR_DOOR_FLAG_RF) &&
		vehicle->IsRoomForPedToLeaveCar(CAR_DOOR_RF, nil);
}

static bool
IsSeatOpen(CVehicle *vehicle, int seat, int32 doorFlag)
{
	return !vehicle->pPassengers[seat] && !(vehicle->m_nGettingInFlags & doorFlag);
}

static void
MovePassenger(CVehicle *vehicle, int fromSeat, int toSeat, uint32 door)
{
	vehicle->pPassengers[toSeat] = vehicle->pPassengers[fromSeat];
	vehicle->pPassengers[fromSeat] = nil;
	vehicle->pPassengers[toSeat]->m_vehDoor = door;
}

static bool
MoveToLeftRear(CVehicle *vehicle, int fromSeat)
{
	if (IsSeatOpen(vehicle, 1, CAR_DOOR_FLAG_LR)) {
		MovePassenger(vehicle, fromSeat, 1, CAR_DOOR_LR);
		return true;
	}
	return false;
}

static bool
MoveFromLeftRear(CVehicle *vehicle)
{
	if (IsSeatOpen(vehicle, 2, CAR_DOOR_FLAG_RR)) {
		MovePassenger(vehicle, 1, 2, CAR_DOOR_RR);
		return true;
	}
	if (IsSeatOpen(vehicle, 0, CAR_DOOR_FLAG_RF)) {
		MovePassenger(vehicle, 1, 0, CAR_DOOR_RF);
		return true;
	}
	return false;
}

static bool
MoveFromRightRear(CVehicle *vehicle)
{
	if (MoveToLeftRear(vehicle, 2))
		return true;
	if (IsSeatOpen(vehicle, 0, CAR_DOOR_FLAG_RF)) {
		MovePassenger(vehicle, 2, 0, CAR_DOOR_RF);
		return true;
	}
	return false;
}

static bool
MoveFromRightFront(CVehicle *vehicle)
{
	if (MoveToLeftRear(vehicle, 0))
		return true;
	if (IsSeatOpen(vehicle, 2, CAR_DOOR_FLAG_RR)) {
		MovePassenger(vehicle, 0, 2, CAR_DOOR_RR);
		return true;
	}
	return false;
}

bool
CVehicle::ShufflePassengersToMakeSpace(void)
{
	if (m_nNumPassengers >= m_nNumMaxPassengers)
		return false;
	if (CanLeaveLeftRear(this))
		return MoveFromLeftRear(this);
	if (CanLeaveRightRear(this))
		return MoveFromRightRear(this);
	if (CanLeaveRightFront(this))
		return MoveFromRightFront(this);
	return false;
}

static bool
HasNoLoneDriver(CVehicle *vehicle)
{
	return !vehicle->pDriver || vehicle->m_nNumPassengers != 0 || vehicle->GetStatus() == STATUS_WRECKED;
}

static const ValueRow<int32, bool> NormalityOfModels[] = {
	{ MI_FIRETRUCK, false },
	{ MI_AMBULAN, false },
	{ MI_TAXI, false },
	{ MI_POLICE, false },
	{ MI_ENFORCER, false },
	{ MI_BUS, false },
	{ MI_RHINO, false },
	{ MI_BARRACKS, false },
	{ MI_DODO, false },
	{ MI_COACH, false },
	{ MI_CABBIE, false },
	{ MI_RCBANDIT, false },
	{ MI_BORGNINE, false },
};

bool
CVehicle::IsVehicleNormal(void)
{
	if (HasNoLoneDriver(this))
		return false;
	return FindValue<int32, bool>(NormalityOfModels, GetModelIndex(), true);
}

static bool
IsNotDrivingOrDead(CPed *ped)
{
	return ped->GetPedState() != PED_DRIVING &&
		ped->GetPedState() != PED_DEAD;
}

static bool
IsSomeoneGettingInOrOut(CVehicle *vehicle)
{
	return vehicle->m_nNumGettingIn || vehicle->m_nGettingOutFlags;
}

static bool
IsNeededInCar(CPed *ped)
{
	return ped->CharCreatedBy == MISSION_CHAR || IsNotDrivingOrDead(ped);
}

static bool
IsAnyPassengerNeeded(CVehicle *vehicle)
{
	int i;

	for(i = 0; i < ARRAY_SIZE(vehicle->pPassengers); i++){
		// Same check as above
		if(vehicle->pPassengers[i]){
			if(IsNeededInCar(vehicle->pPassengers[i]))
				return true;
		}
		// and then again... probably because something was inlined
		if(vehicle->pPassengers[i]){
			if(IsNotDrivingOrDead(vehicle->pPassengers[i]))
				return true;
		}
	}
	return false;
}

static bool
IsDriverNeeded(CVehicle *vehicle)
{
	if(vehicle->pDriver){
		// This looks like it was inlined
		if(IsNeededInCar(vehicle->pDriver))
			return true;
	}
	return false;
}

bool
CVehicle::CanBeDeleted(void)
{
	if(IsSomeoneGettingInOrOut(this))
		return false;

	if (IsDriverNeeded(this))
		return false;

	if(IsAnyPassengerNeeded(this))
		return false;

	switch(VehicleCreatedBy){
	case RANDOM_VEHICLE: return true;
	case MISSION_VEHICLE: return false;
	case PARKED_VEHICLE: return true;
	case PERMANENT_VEHICLE: return false;
	}
	return true;
}

static bool
IsLockedForPeds(CVehicle *vehicle)
{
	return vehicle->m_nDoorLock == CARLOCK_LOCKED_INITIALLY ||
		vehicle->m_nDoorLock == CARLOCK_LOCKED_PLAYER_INSIDE;
}

static bool
IsLockedForAll(CVehicle *vehicle)
{
	return vehicle->m_nDoorLock == CARLOCK_LOCKED ||
	   IsLockedForPeds(vehicle);
}

bool
CVehicle::CanPedOpenLocks(CPed *ped)
{
	if(IsLockedForAll(this))
		return false;
	if(ped->IsPlayer() && m_nDoorLock == CARLOCK_LOCKOUT_PLAYER_ONLY)
		return false;
	return true;
}

static bool
IsMovingFast(CVehicle *vehicle)
{
	return vehicle->m_vecMoveSpeed.MagnitudeSqr() > sq(0.2f);
}

bool
CVehicle::CanPedEnterCar(void)
{
	// can't enter when car is on side
	if(GetUp().z > 0.1f || GetUp().z < -0.1f){
		// also when car is moving too fast
		if(IsMovingFast(this))
			return false;
		if(m_vecTurnSpeed.MagnitudeSqr() > sq(0.2f))
			return false;
		return true;
	}
	return false;
}

static bool
IsTurningAtAll(CVehicle *vehicle)
{
	return Abs(vehicle->m_vecTurnSpeed.x) >= 0.01f ||
		Abs(vehicle->m_vecTurnSpeed.y) >= 0.01f ||
		Abs(vehicle->m_vecTurnSpeed.z) >= 0.01f;
}

static bool
IsTurningFast(CVehicle *vehicle)
{
	return Abs(vehicle->m_vecTurnSpeed.x) > 0.01f ||
	   Abs(vehicle->m_vecTurnSpeed.y) > 0.01f ||
	   Abs(vehicle->m_vecTurnSpeed.z) > 0.01f;
}

static bool
IsStandingStill(CVehicle *vehicle)
{
	// can't exit when car is moving too fast
	if(vehicle->m_vecMoveSpeed.MagnitudeSqr() >= 0.005f)
		return false;
	// if car is slow enough, check turn speed
	if(IsTurningAtAll(vehicle))
		return false;
	return true;
}

static bool
IsSlowEnoughToExit(CVehicle *vehicle)
{
	// can't exit when car is moving too fast
	if(vehicle->m_vecMoveSpeed.MagnitudeSqr() > 0.005f)
		return false;
	// if car is slow enough, check turn speed
	if(IsTurningFast(vehicle))
		return false;
	return true;
}

bool
CVehicle::CanPedExitCar(void)
{
	CVector up = GetUp();
	if(up.z > 0.1f || up.z < -0.1f){
#ifdef VC_PED_PORTS
		if (IsBoat())
			return true;
#endif
		return IsSlowEnoughToExit(this);
	}else{
		// What is this? just > replaced by >= ??

		return IsStandingStill(this);
	}
}
