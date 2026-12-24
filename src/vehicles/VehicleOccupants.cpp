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

bool
CVehicle::ShufflePassengersToMakeSpace(void)
{
	if (m_nNumPassengers >= m_nNumMaxPassengers)
		return false;
	if (CanLeaveLeftRear(this)) {
		if (IsSeatOpen(this, 2, CAR_DOOR_FLAG_RR)) {
			pPassengers[2] = pPassengers[1];
			pPassengers[1] = nil;
			pPassengers[2]->m_vehDoor = CAR_DOOR_RR;
			return true;
		}
		if (IsSeatOpen(this, 0, CAR_DOOR_FLAG_RF)) {
			pPassengers[0] = pPassengers[1];
			pPassengers[1] = nil;
			pPassengers[0]->m_vehDoor = CAR_DOOR_RF;
			return true;
		}
		return false;
	}
	if (CanLeaveRightRear(this)) {
		if (IsSeatOpen(this, 1, CAR_DOOR_FLAG_LR)) {
			pPassengers[1] = pPassengers[2];
			pPassengers[2] = nil;
			pPassengers[1]->m_vehDoor = CAR_DOOR_LR;
			return true;
		}
		if (IsSeatOpen(this, 0, CAR_DOOR_FLAG_RF)) {
			pPassengers[0] = pPassengers[2];
			pPassengers[2] = nil;
			pPassengers[0]->m_vehDoor = CAR_DOOR_RF;
			return true;
		}
		return false;
	}
	if (CanLeaveRightFront(this)) {
		if (IsSeatOpen(this, 1, CAR_DOOR_FLAG_LR)) {
			pPassengers[1] = pPassengers[0];
			pPassengers[0] = nil;
			pPassengers[1]->m_vehDoor = CAR_DOOR_LR;
			return true;
		}
		if (IsSeatOpen(this, 2, CAR_DOOR_FLAG_RR)) {
			pPassengers[2] = pPassengers[0];
			pPassengers[0] = nil;
			pPassengers[2]->m_vehDoor = CAR_DOOR_RR;
			return true;
		}
		return false;
	}
	return false;
}

static bool
HasNoLoneDriver(CVehicle *vehicle)
{
	return !vehicle->pDriver || vehicle->m_nNumPassengers != 0 || vehicle->GetStatus() == STATUS_WRECKED;
}

bool
CVehicle::IsVehicleNormal(void)
{
	if (HasNoLoneDriver(this))
		return false;
	switch (GetModelIndex()){
	case MI_FIRETRUCK:
	case MI_AMBULAN:
	case MI_TAXI:
	case MI_POLICE:
	case MI_ENFORCER:
	case MI_BUS:
	case MI_RHINO:
	case MI_BARRACKS:
	case MI_DODO:
	case MI_COACH:
	case MI_CABBIE:
	case MI_RCBANDIT:
	case MI_BORGNINE:
		return false;
	default:
		return true;
	}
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

bool
CVehicle::CanBeDeleted(void)
{
	int i;

	if(IsSomeoneGettingInOrOut(this))
		return false;

	if(pDriver){
		// This looks like it was inlined
		if(pDriver->CharCreatedBy == MISSION_CHAR)
			return false;
		if(IsNotDrivingOrDead(pDriver))
			return false;
	}

	for(i = 0; i < ARRAY_SIZE(pPassengers); i++){
		// Same check as above
		if(pPassengers[i]){
			if(pPassengers[i]->CharCreatedBy == MISSION_CHAR)
				return false;
			if(IsNotDrivingOrDead(pPassengers[i]))
				return false;
		}
		// and then again... probably because something was inlined
		if(pPassengers[i]){
			if(IsNotDrivingOrDead(pPassengers[i]))
				return false;
		}
	}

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

bool
CVehicle::CanPedExitCar(void)
{
	CVector up = GetUp();
	if(up.z > 0.1f || up.z < -0.1f){
#ifdef VC_PED_PORTS
		if (IsBoat())
			return true;
#endif
		// can't exit when car is moving too fast
		if(m_vecMoveSpeed.MagnitudeSqr() > 0.005f)
			return false;
		// if car is slow enough, check turn speed
		if(IsTurningFast(this))
			return false;
		return true;
	}else{
		// What is this? just > replaced by >= ??

		// can't exit when car is moving too fast
		if(m_vecMoveSpeed.MagnitudeSqr() >= 0.005f)
			return false;
		// if car is slow enough, check turn speed
		if(IsTurningAtAll(this))
			return false;
		return true;
	}
}

CPed*
CVehicle::SetUpDriver(void)
{
	if(pDriver)
		return pDriver;
	if(VehicleCreatedBy != RANDOM_VEHICLE)
		return nil;

	pDriver = CPopulation::AddPedInCar(this);
	pDriver->m_pMyVehicle = this;
	pDriver->m_pMyVehicle->RegisterReference((CEntity**)&pDriver->m_pMyVehicle);
	pDriver->bInVehicle = true;
	pDriver->SetPedState(PED_DRIVING);
	if(bIsBus)
		pDriver->bRenderPedInCar = false;
	return pDriver;
}

CPed*
CVehicle::SetupPassenger(int n)
{
	if(pPassengers[n])
		return pPassengers[n];

	pPassengers[n] = CPopulation::AddPedInCar(this);
	pPassengers[n]->m_pMyVehicle = this;
	pPassengers[n]->m_pMyVehicle->RegisterReference((CEntity**)&pPassengers[n]->m_pMyVehicle);
	pPassengers[n]->bInVehicle = true;
	pPassengers[n]->SetPedState(PED_DRIVING);
	if(bIsBus)
		pPassengers[n]->bRenderPedInCar = false;
	++m_nNumPassengers;
	return pPassengers[n];
}

static bool
IsOtherTaxi(CVehicle *veh)
{
	return veh->GetModelIndex() == MI_CABBIE || veh->GetModelIndex() == MI_BORGNINE;
}

static void
GiveFreebie(CVehicle *veh, CPed *driver)
{
	if(veh->GetModelIndex() == MI_AMBULAN)
		FindPlayerPed()->m_fHealth = Min(FindPlayerPed()->m_fHealth + 20.0f, 100.0f);
	else if(veh->GetModelIndex() == MI_TAXI)
		CWorld::Players[CWorld::PlayerInFocus].m_nMoney += 25;
	else if(veh->GetModelIndex() == MI_POLICE)
		driver->GiveWeapon(WEAPONTYPE_SHOTGUN, 5);
	else if(veh->GetModelIndex() == MI_ENFORCER)
		driver->m_fArmour = Max(driver->m_fArmour, 100.0f);
	else if(IsOtherTaxi(veh))
		CWorld::Players[CWorld::PlayerInFocus].m_nMoney += 25;
}

static void
PushDownBy(CVehicle *vehicle, CPed *ped)
{
	vehicle->ApplyTurnForce(0.0f, 0.0f, -0.2f*ped->m_fMass,
		ped->GetPosition().x - vehicle->GetPosition().x,
		ped->GetPosition().y - vehicle->GetPosition().y,
		0.0f);
}

static bool
IsPlayerInFreebieCar(CVehicle *vehicle, CPed *driver)
{
	return vehicle->bFreebies && driver == FindPlayerPed();
}

void
CVehicle::SetDriver(CPed *driver)
{
	pDriver = driver;
	pDriver->RegisterReference((CEntity**)&pDriver);

	if(IsPlayerInFreebieCar(this, driver)){
		GiveFreebie(this, driver);
		bFreebies = false;
	}

	PushDownBy(this, driver);
}

static void
SeatPassenger(CVehicle *vehicle, CPed *passenger, int n)
{
	vehicle->pPassengers[n] = passenger;
	vehicle->m_nNumPassengers++;
}

bool
CVehicle::AddPassenger(CPed *passenger)
{
	int i;

	PushDownBy(this, passenger);

	for(i = 0; i < m_nNumMaxPassengers; i++)
		if(pPassengers[i] == nil){
			SeatPassenger(this, passenger, i);
			return true;
		}
	return false;
}

static bool
IsSeatFree(CVehicle *vehicle, uint8 n)
{
	return n < vehicle->m_nNumMaxPassengers && vehicle->pPassengers[n] == nil;
}

bool
CVehicle::AddPassenger(CPed *passenger, uint8 n)
{
	if(bIsBus)
		return AddPassenger(passenger);

	PushDownBy(this, passenger);

	if(IsSeatFree(this, n)){
		SeatPassenger(this, passenger, n);
		return true;
	}
	return false;
}

void
CVehicle::RemoveDriver(void)
{
#ifdef FIX_BUGS
	if (GetStatus() != STATUS_WRECKED)
#endif
		SetStatus(STATUS_ABANDONED);
	pDriver = nil;
}

static void
ForgetPassenger(CVehicle *vehicle, int i)
{
	vehicle->pPassengers[i] = nil;
	vehicle->m_nNumPassengers--;
}

void
CVehicle::RemovePassenger(CPed *p)
{
	if (IsTrain()){
		for (int i = 0; i < ARRAY_SIZE(pPassengers); i++){
			if (pPassengers[i] == p) {
				ForgetPassenger(this, i);
				return;
			}
		}
		return;
	}
	for (int i = 0; i < m_nNumMaxPassengers; i++){
		if (pPassengers[i] == p){
			ForgetPassenger(this, i);
			return;
		}
	}
}

void
DestroyVehicleAndDriverAndPassengers(CVehicle* pVehicle)
{
	if (pVehicle->pDriver) {
		CDarkel::RegisterKillByPlayer(pVehicle->pDriver, WEAPONTYPE_UNIDENTIFIED);
		pVehicle->pDriver->FlagToDestroyWhenNextProcessed();
	}
	for (int i = 0; i < pVehicle->m_nNumMaxPassengers; i++) {
		if (pVehicle->pPassengers[i]) {
			CDarkel::RegisterKillByPlayer(pVehicle->pPassengers[i], WEAPONTYPE_UNIDENTIFIED);
			pVehicle->pPassengers[i]->FlagToDestroyWhenNextProcessed();
		}
	}
	CWorld::Remove(pVehicle);
	delete pVehicle;
}
