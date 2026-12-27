#include "common.h"
#include "Garages.h"
#include "DMAudio.h"
#include "Hud.h"
#include "Replay.h"
#include "Text.h"

extern int32 hGarages;

#define ROTATED_DOOR_OPEN_SPEED (0.015f)
#define ROTATED_DOOR_CLOSE_SPEED (0.02f)
#define DEFAULT_DOOR_OPEN_SPEED (0.035f)
#define DEFAULT_DOOR_CLOSE_SPEED (0.04f)

// Distances
#define DISTANCE_TO_CLOSE_HIDEOUT_GARAGE_ON_FOOT (2.2f)
#define DISTANCE_TO_CLOSE_HIDEOUT_GARAGE_IN_CAR (15.0f)
#define DISTANCE_TO_FORCE_CLOSE_HIDEOUT_GARAGE (70.0f)
#define DISTANCE_TO_OPEN_HIDEOUT_GARAGE_ON_FOOT (1.7f)
#define DISTANCE_TO_OPEN_HIDEOUT_GARAGE_IN_CAR (10.0f)
#define DISTANCE_TO_SHOW_HIDEOUT_MESSAGE (5.0f)

// Hideout stuff
#define MAX_STORED_CARS_IN_INDUSTRIAL (1)
#define MAX_STORED_CARS_IN_COMMERCIAL (NUM_GARAGE_STORED_CARS)
#define MAX_STORED_CARS_IN_SUBURBAN (NUM_GARAGE_STORED_CARS)
#define HIDEOUT_DOOR_SPEED_COEFFICIENT (1.7f)
#define TIME_BETWEEN_HIDEOUT_MESSAGES (18000)

static void
StoreCarsOfHideOut(CGarage *garage)
{
	switch (garage->m_eGarageType) {
	case GARAGE_HIDEOUT_ONE:   garage->StoreAndRemoveCarsForThisHideout(CGarages::aCarsInSafeHouse1, MAX_STORED_CARS_IN_INDUSTRIAL); break;
	case GARAGE_HIDEOUT_TWO:   garage->StoreAndRemoveCarsForThisHideout(CGarages::aCarsInSafeHouse2, MAX_STORED_CARS_IN_COMMERCIAL); break;
	case GARAGE_HIDEOUT_THREE: garage->StoreAndRemoveCarsForThisHideout(CGarages::aCarsInSafeHouse3, MAX_STORED_CARS_IN_SUBURBAN);   break;
	default: break;
	}
}

static bool
RestoreCarsOfHideOut(CGarage *garage)
{
#ifdef FIX_BUGS
	bool bCreatedAllCars = false;
#else
	bool bCreatedAllCars;
#endif
	switch (garage->m_eGarageType) {
	case GARAGE_HIDEOUT_ONE:   bCreatedAllCars = garage->RestoreCarsForThisHideout(CGarages::aCarsInSafeHouse1); break;
	case GARAGE_HIDEOUT_TWO:   bCreatedAllCars = garage->RestoreCarsForThisHideout(CGarages::aCarsInSafeHouse2); break;
	case GARAGE_HIDEOUT_THREE: bCreatedAllCars = garage->RestoreCarsForThisHideout(CGarages::aCarsInSafeHouse3); break;
	default: break;
	}
	return bCreatedAllCars;
}

static void
SayThatGarageIsFull(CGarage *garage)
{
	if (garage->m_pDoor1) {
		if (((CVector2D)FindPlayerVehicle()->GetPosition() - (CVector2D)garage->m_pDoor1->GetPosition()).MagnitudeSqr() < SQR(DISTANCE_TO_SHOW_HIDEOUT_MESSAGE) &&
			CTimer::GetTimeInMilliseconds() - CGarages::LastTimeHelpMessage > TIME_BETWEEN_HIDEOUT_MESSAGES) {
			CHud::SetHelpMessage(TheText.Get("GA_21"), false); // You cannot store any more cars in this garage.
			CGarages::LastTimeHelpMessage = CTimer::GetTimeInMilliseconds();
		}
	}
}

static bool
IsFarEnoughToClose(float distance)
{
	return distance > SQR(DISTANCE_TO_CLOSE_HIDEOUT_GARAGE_IN_CAR) ||
		!FindPlayerVehicle() && distance > SQR(DISTANCE_TO_CLOSE_HIDEOUT_GARAGE_ON_FOOT);
}

static bool
IsOneCarTooMany(CGarage *garage)
{
	return FindPlayerVehicle() &&
		garage->CountCarsWithCenterPointWithinGarage(FindPlayerVehicle()) >=
		CGarages::FindMaxNumStoredCarsForGarage(garage->m_eGarageType);
}

static void
CloseHideOutWithoutPlayer(CGarage *garage)
{
	float distance = garage->CalcDistToGarageRectangleSquared(FindPlayerCoors().x, FindPlayerCoors().y);
	// Close car doors either if player is far, or if he is in vehicle and garage is full,
	// or if player is very very far so that we can remove whatever is blocking garage door without him noticing
	if (IsFarEnoughToClose(distance) &&
		!garage->IsAnyCarBlockingDoor())
		garage->m_eGarageState = GS_CLOSING;
	else if (IsOneCarTooMany(garage)) {
		garage->m_eGarageState = GS_CLOSING;
	}
	else if (distance > SQR(DISTANCE_TO_FORCE_CLOSE_HIDEOUT_GARAGE)) {
		garage->m_eGarageState = GS_CLOSING;
		garage->RemoveCarsBlockingDoorNotInside();
	}
}

static bool
IsNearEnoughToOpen(float distance)
{
	return distance < SQR(DISTANCE_TO_OPEN_HIDEOUT_GARAGE_ON_FOOT) ||
		distance < SQR(DISTANCE_TO_OPEN_HIDEOUT_GARAGE_IN_CAR) && FindPlayerVehicle();
}

static bool
IsNoRoomForPlayersCar(CGarage *garage)
{
	return FindPlayerVehicle() && CGarages::CountCarsInHideoutGarage(garage->m_eGarageType) >= CGarages::FindMaxNumStoredCarsForGarage(garage->m_eGarageType);
}

static void
OpenWhenCarsAreBack(CGarage *garage)
{
	bool bCreatedAllCars = RestoreCarsOfHideOut(garage);
	if (bCreatedAllCars)
		garage->m_eGarageState = GS_OPENING;
}

static void
OpenHideOutForPlayer(CGarage *garage)
{
	float distance = garage->CalcDistToGarageRectangleSquared(FindPlayerCoors().x, FindPlayerCoors().y);
	if (IsNearEnoughToOpen(distance)) {
		if (IsNoRoomForPlayersCar(garage)) {
			SayThatGarageIsFull(garage);
		}
		else {
			OpenWhenCarsAreBack(garage);
		}
	}
}

static void
OpenDoorOfHideOut(CGarage *garage)
{
	garage->m_fDoorPos = Min(garage->m_fDoorHeight, garage->m_fDoorPos + HIDEOUT_DOOR_SPEED_COEFFICIENT * (garage->m_bRotatedDoor ? ROTATED_DOOR_OPEN_SPEED : DEFAULT_DOOR_OPEN_SPEED) * CTimer::GetTimeStep());
	if (garage->m_fDoorPos == garage->m_fDoorHeight) {
		garage->m_eGarageState = GS_OPENED;
		DMAudio.PlayOneShot(hGarages, SOUND_GARAGE_DOOR_OPENED, 1.0f);
	}
	garage->UpdateDoorsHeight();
}

static void
FinishClosingHideOut(CGarage *garage)
{
	if (!garage->IsPlayerOutsideGarage())
		garage->m_eGarageState = GS_OPENING;
	else if (garage->m_fDoorPos == 0.0f) {
		DMAudio.PlayOneShot(hGarages, SOUND_GARAGE_DOOR_CLOSED, 1.0f);
		garage->m_eGarageState = GS_FULLYCLOSED;
		StoreCarsOfHideOut(garage);
	}
}

void CGarage::UpdateHideOutGarage()
{
	switch (m_eGarageState) {
	case GS_OPENED:
	{
		CloseHideOutWithoutPlayer(this);
		break;
	}
	case GS_CLOSING:
		m_fDoorPos = Max(0.0f, m_fDoorPos - HIDEOUT_DOOR_SPEED_COEFFICIENT * (m_bRotatedDoor ? ROTATED_DOOR_CLOSE_SPEED : DEFAULT_DOOR_CLOSE_SPEED) * CTimer::GetTimeStep());
		FinishClosingHideOut(this);
		UpdateDoorsHeight();
		break;
	case GS_FULLYCLOSED:
	{
		OpenHideOutForPlayer(this);
		break;
	}
	case GS_OPENING:
		OpenDoorOfHideOut(this);
		break;
	//case GS_OPENEDCONTAINSCAR:
	//case GS_CLOSEDCONTAINSCAR:
	//case GS_AFTERDROPOFF:
	default:
		break;
	}
}
