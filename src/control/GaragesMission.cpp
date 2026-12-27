#include "common.h"
#include "Garages.h"
#include "DMAudio.h"
#include "Pad.h"
#include "Replay.h"
#include "Wanted.h"

extern int32 hGarages;

#define ROTATED_DOOR_OPEN_SPEED (0.015f)
#define ROTATED_DOOR_CLOSE_SPEED (0.02f)
#define DEFAULT_DOOR_OPEN_SPEED (0.035f)
#define DEFAULT_DOOR_CLOSE_SPEED (0.04f)

// Distances
#define DISTANCE_TO_ACTIVATE_GARAGE (8.0f)
#define DISTANCE_TO_ACTIVATE_KEEPCAR_GARAGE (17.0f)
#define DISTANCE_TO_CLOSE_MISSION_GARAGE (30.0f)

// Time
#define TIME_TO_PROCESS_KEEPCAR_GARAGE (2000)

static void
RaiseDoor(CGarage *garage)
{
	garage->m_fDoorPos = Min(garage->m_fDoorHeight, garage->m_fDoorPos + (garage->m_bRotatedDoor ? ROTATED_DOOR_OPEN_SPEED : DEFAULT_DOOR_OPEN_SPEED) * CTimer::GetTimeStep());
	if (garage->m_fDoorPos == garage->m_fDoorHeight) {
		garage->m_eGarageState = GS_OPENED;
		DMAudio.PlayOneShot(hGarages, SOUND_GARAGE_DOOR_OPENED, 1.0f);
	}
	garage->UpdateDoorsHeight();
}

static void
LowerDoor(CGarage *garage)
{
	garage->m_fDoorPos = Max(0.0f, garage->m_fDoorPos - (garage->m_bRotatedDoor ? ROTATED_DOOR_CLOSE_SPEED : DEFAULT_DOOR_CLOSE_SPEED) * CTimer::GetTimeStep());
}

static void
HoldPlayer(void)
{
	CPad::GetPad(0)->SetDisablePlayerControls(PLAYERCONTROL_GARAGE);
	FindPlayerPed()->m_pWanted->m_bIgnoredByCops = true;
}

static void
ReleasePlayer(void)
{
	CPad::GetPad(0)->SetEnablePlayerControls(PLAYERCONTROL_GARAGE);
	FindPlayerPed()->m_pWanted->m_bIgnoredByCops = false;
}

static bool
IsPlayerFarFromMissionGarage(CGarage *garage)
{
	return ((CVector2D)FindPlayerCoors() - CVector2D(garage->GetGarageCenterX(), garage->GetGarageCenterY())).MagnitudeSqr() > SQR(DISTANCE_TO_CLOSE_MISSION_GARAGE);
}

static bool
IsMissionCarDelivered(CGarage *garage)
{
	return !FindPlayerVehicle() && garage->m_pTarget && garage->IsEntityEntirelyInside3D(garage->m_pTarget, 0.0f) &&
		!garage->IsAnyOtherCarTouchingGarage(garage->m_pTarget) && garage->IsEntityEntirelyOutside(FindPlayerPed(), 2.0f) &&
		!garage->IsAnyOtherCarTouchingGarage(garage->m_pTarget);
}

static void
CloseWithTargetCar(CGarage *garage)
{
	HoldPlayer();
	garage->m_eGarageState = GS_CLOSING;
	garage->m_bClosingWithoutTargetCar = false;
}

static void
CloseMissionGarage(CGarage *garage)
{
	if (IsPlayerFarFromMissionGarage(garage)) {
		if ((CTimer::GetFrameCounter() & 0x1F) == 0 && !garage->IsAnyOtherCarTouchingGarage(nil)) {
			garage->m_eGarageState = GS_CLOSING;
			garage->m_bClosingWithoutTargetCar = true;
		}
	}
	else if (IsMissionCarDelivered(garage)) {
		CloseWithTargetCar(garage);
	}
}

static void
FinishMissionGarage(CGarage *garage)
{
	DMAudio.PlayOneShot(hGarages, SOUND_GARAGE_DOOR_CLOSED, 1.0f);
	if (garage->m_bClosingWithoutTargetCar)
		garage->m_eGarageState = GS_FULLYCLOSED;
	else {
		if (garage->m_pTarget) {
			garage->m_eGarageState = GS_CLOSEDCONTAINSCAR;
			DestroyVehicleAndDriverAndPassengers(garage->m_pTarget);
			garage->m_pTarget = nil;
		}
		else {
			garage->m_eGarageState = GS_FULLYCLOSED;
		}
		ReleasePlayer();
	}
}

static void
OpenForTarget(CGarage *garage)
{
	if (FindPlayerVehicle() == garage->m_pTarget && garage->m_pTarget) {
		if (garage->CalcDistToGarageRectangleSquared(
			FindPlayerVehicle()->GetPosition().x,
			FindPlayerVehicle()->GetPosition().y) < SQR(DISTANCE_TO_ACTIVATE_GARAGE))
			garage->m_eGarageState = GS_OPENING;
	}
}

void CGarage::UpdateMissionGarage()
{
	switch (m_eGarageState) {
	case GS_OPENED:
		CloseMissionGarage(this);
		break;
	case GS_CLOSING:
		LowerDoor(this);
		if (m_fDoorPos == 0.0f) {
			FinishMissionGarage(this);
		}
		UpdateDoorsHeight();
		break;
	case GS_FULLYCLOSED:
		OpenForTarget(this);
		break;
	case GS_OPENING:
		RaiseDoor(this);
		break;
	//case GS_OPENEDCONTAINSCAR:
	//case GS_CLOSEDCONTAINSCAR:
	//case GS_AFTERDROPOFF:
	default:
		break;
	}
}

static bool
IsPlayerParkedInKeptCar(CGarage *garage)
{
	return garage->m_pTarget && garage->m_pTarget == FindPlayerVehicle() && garage->IsStaticPlayerCarEntirelyInside() && !garage->IsAnyCarBlockingDoor();
}

static void
CloseRoundKeptCar(CGarage *garage)
{
	if (IsPlayerFarFromMissionGarage(garage) &&
		!garage->IsAnyOtherCarTouchingGarage(nil)) {
		garage->m_eGarageState = GS_CLOSING;
		garage->m_bClosingWithoutTargetCar = true;
	}
	else if (IsPlayerParkedInKeptCar(garage)) {
		CloseWithTargetCar(garage);
	}
}

static void
FinishKeepingCar(CGarage *garage)
{
	DMAudio.PlayOneShot(hGarages, SOUND_GARAGE_DOOR_CLOSED, 1.0f);
	if (garage->m_bClosingWithoutTargetCar)
		garage->m_eGarageState = GS_FULLYCLOSED;
	else {
		if (garage->m_pTarget) {
			garage->m_eGarageState = GS_CLOSEDCONTAINSCAR;
			garage->m_nTimeToStartAction = CTimer::GetTimeInMilliseconds() + TIME_TO_PROCESS_KEEPCAR_GARAGE;
			garage->m_pTarget = nil;
		}
		else
			garage->m_eGarageState = GS_FULLYCLOSED;
		ReleasePlayer();
	}
}

static bool
IsTargetBroughtBack(CGarage *garage, float distance)
{
	return FindPlayerVehicle() == garage->m_pTarget && garage->m_pTarget &&
	garage->CalcDistToGarageRectangleSquared(
		FindPlayerVehicle()->GetPosition().x,
		FindPlayerVehicle()->GetPosition().y
		) < SQR(distance);
}

static void
CloseKeepingGarage(CGarage *garage)
{
	LowerDoor(garage);
	if (garage->m_fDoorPos == 0.0f) {
		FinishKeepingCar(garage);
	}
	garage->UpdateDoorsHeight();
}

static void
OpenAgainInTime(CGarage *garage)
{
	if (garage->m_eGarageType == GARAGE_MISSION_KEEPCAR && CTimer::GetTimeInMilliseconds() > garage->m_nTimeToStartAction)
		garage->m_eGarageState = GS_OPENING;
}

void CGarage::UpdateGarageThatKeepsCar()
{
	switch (m_eGarageState) {
	case GS_OPENED:
		CloseRoundKeptCar(this);
		break;
	case GS_CLOSING:
		CloseKeepingGarage(this);
		break;
	case GS_FULLYCLOSED:
		if (IsTargetBroughtBack(this, DISTANCE_TO_ACTIVATE_KEEPCAR_GARAGE))
			m_eGarageState = GS_OPENING;
		break;
	case GS_OPENING:
		RaiseDoor(this);
		break;
	case GS_CLOSEDCONTAINSCAR:
		OpenAgainInTime(this);
		break;
	//case GS_OPENEDCONTAINSCAR:
	//case GS_AFTERDROPOFF:
	default:
		break;
	}
}

static bool
IsMissionCarGone(CGarage *garage)
{
	return garage->m_pTarget && garage->IsEntityEntirelyOutside(garage->m_pTarget, 0.0f) && !garage->IsAnyOtherCarTouchingGarage(nil);
}

static void
CloseBehindMissionCar(CGarage *garage)
{
	if (IsPlayerFarFromMissionGarage(garage)) {
		if (IsMissionCarGone(garage)) {
			garage->m_eGarageState = GS_CLOSING;
			garage->m_bClosingWithoutTargetCar = true;
		}
	}
}

void CGarage::UpdateGarageForMissionCar()
{
	switch (m_eGarageState) {
	case GS_OPENED:
		CloseBehindMissionCar(this);
		break;
	case GS_CLOSING:
		LowerDoor(this);
		if (m_fDoorPos == 0.0f) {
			m_eGarageState = GS_FULLYCLOSED;
			DMAudio.PlayOneShot(hGarages, SOUND_GARAGE_DOOR_CLOSED, 1.0f);
		}
		UpdateDoorsHeight();
		break;
	case GS_FULLYCLOSED:
		if (IsTargetBroughtBack(this, DISTANCE_TO_ACTIVATE_GARAGE))
			m_eGarageState = GS_OPENING;
		break;
	case GS_OPENING:
		RaiseDoor(this);
		break;
	//case GS_OPENEDCONTAINSCAR:
	//case GS_CLOSEDCONTAINSCAR:
	//case GS_AFTERDROPOFF:
	default:
		break;
	}
}
