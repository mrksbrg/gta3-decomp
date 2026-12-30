#include "common.h"

#include "Garages.h"
#include "main.h"
#include "Vehicle.h"

void CGarages::SetTargetCarForMissonGarage(int16 garage, CVehicle * pVehicle)
{
	assert(garage >= 0 && garage < NUM_GARAGES);
	if (pVehicle) {
		aGarages[garage].m_pTarget = pVehicle;
		if (aGarages[garage].m_eGarageState == GS_CLOSEDCONTAINSCAR)
			aGarages[garage].m_eGarageState = GS_FULLYCLOSED;
	}
	else
		aGarages[garage].m_pTarget = nil;
}

bool CGarages::HasCarBeenDroppedOffYet(int16 garage)
{
	return aGarages[garage].m_eGarageState == GS_CLOSEDCONTAINSCAR;
}

void CGarages::DeActivateGarage(int16 garage)
{
	aGarages[garage].m_bDeactivated = true;
}

void CGarages::ActivateGarage(int16 garage)
{
	aGarages[garage].m_bDeactivated = false;
	if (aGarages[garage].m_eGarageType == GARAGE_FORCARTOCOMEOUTOF && aGarages[garage].m_eGarageState == GS_FULLYCLOSED)
		aGarages[garage].m_eGarageState = GS_OPENING;
}

bool CGarages::IsGarageOpen(int16 garage)
{
	return aGarages[garage].IsOpen();
}

bool CGarages::IsGarageClosed(int16 garage)
{
	return aGarages[garage].IsClosed();
}

static bool
IsClosedOrClosing(uint8 state)
{
	return state == GS_FULLYCLOSED || state == GS_CLOSING || state == GS_CLOSEDCONTAINSCAR;
}

void CGarage::OpenThisGarage()
{
	if (IsClosedOrClosing(m_eGarageState))
		m_eGarageState = GS_OPENING;
}

void CGarage::CloseThisGarage()
{
	if (m_eGarageState == GS_OPENED || m_eGarageState == GS_OPENING)
		m_eGarageState = GS_CLOSING;
}

bool CGarages::HasResprayHappened(int16 garage)
{
	bool result = aGarages[garage].m_bResprayHappened;
	aGarages[garage].m_bResprayHappened = false;
	return result;
}

bool CGarages::IsThisCarWithinGarageArea(int16 garage, CEntity * pCar)
{
	return aGarages[garage].IsEntityEntirelyInside3D(pCar, 0.0f);
}

bool CGarages::HasCarBeenCrushed(int32 handle)
{
	return CrushedCarId == handle;
}

void CGarages::PlayerArrestedOrDied()
{
	static int GarageToBeTidied = 0; // lol
	for (int i = 0; i < NUM_GARAGES; i++) {
		if (aGarages[i].m_eGarageType != GARAGE_NONE)
			aGarages[i].PlayerArrestedOrDied();
	}
	MessageEndTime = 0;
	MessageStartTime = 0;
}

static void
CloseDoorIfNotClosed(CGarage *garage)
{
	switch (garage->m_eGarageState) {
	case GS_OPENED:
	case GS_CLOSING:
	case GS_OPENING:
		garage->m_eGarageState = GS_CLOSING;
		break;
	default:
		break;
	}
}

typedef void (*DoorFunction)(CGarage *garage);

struct tDoorAfterFailure
{
	uint8 type;
	DoorFunction moveDoor;
};

static const tDoorAfterFailure aDoorsAfterFailure[] = {
	{ GARAGE_MISSION, CloseDoorIfNotClosed },
	{ GARAGE_COLLECTORSITEMS, CloseDoorIfNotClosed },
	{ GARAGE_COLLECTSPECIFICCARS, CloseDoorIfNotClosed },
	{ GARAGE_COLLECTCARS_1, CloseDoorIfNotClosed },
	{ GARAGE_COLLECTCARS_2, CloseDoorIfNotClosed },
	{ GARAGE_COLLECTCARS_3, CloseDoorIfNotClosed },
	{ GARAGE_FORCARTOCOMEOUTOF, CloseDoorIfNotClosed },
	{ GARAGE_60SECONDS, CloseDoorIfNotClosed },
	{ GARAGE_MISSION_KEEPCAR, CloseDoorIfNotClosed },
	{ GARAGE_FOR_SCRIPT_TO_OPEN, CloseDoorIfNotClosed },
	{ GARAGE_HIDEOUT_ONE, CloseDoorIfNotClosed },
	{ GARAGE_HIDEOUT_TWO, CloseDoorIfNotClosed },
	{ GARAGE_HIDEOUT_THREE, CloseDoorIfNotClosed },
	{ GARAGE_FOR_SCRIPT_TO_OPEN_AND_CLOSE, CloseDoorIfNotClosed },
	{ GARAGE_KEEPS_OPENING_FOR_SPECIFIC_CAR, CloseDoorIfNotClosed },
	{ GARAGE_MISSION_KEEPCAR_REMAINCLOSED, CloseDoorIfNotClosed },
};

static void
CloseDoorOfUsualGarage(CGarage *garage)
{
	for (const tDoorAfterFailure &row : aDoorsAfterFailure)
		if (row.type == garage->m_eGarageType) {
			row.moveDoor(garage);
			return;
		}
}

static void
OpenDoorIfNotOpened(uint8 &state)
{
	switch (state) {
	case GS_FULLYCLOSED:
	case GS_CLOSING:
	case GS_OPENING:
		state = GS_OPENING;
		break;
	default:
		break;
	}
}

void CGarage::PlayerArrestedOrDied()
{
	switch (m_eGarageType) {
	case GARAGE_BOMBSHOP1:
	case GARAGE_BOMBSHOP2:
	case GARAGE_BOMBSHOP3:
	case GARAGE_RESPRAY:
	case GARAGE_CRUSHER:
		OpenDoorIfNotOpened(m_eGarageState);
		break;
	default:
		CloseDoorOfUsualGarage(this);
		break;
	}
}
