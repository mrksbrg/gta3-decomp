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

static void
RemovePassengerFromSeats(CVehicle *vehicle, CPed *p, int numSeats)
{
	for (int i = 0; i < numSeats; i++){
		if (vehicle->pPassengers[i] == p){
			ForgetPassenger(vehicle, i);
			return;
		}
	}
}

void
CVehicle::RemovePassenger(CPed *p)
{
	if (IsTrain()){
		RemovePassengerFromSeats(this, p, ARRAY_SIZE(pPassengers));
		return;
	}
	RemovePassengerFromSeats(this, p, m_nNumMaxPassengers);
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
