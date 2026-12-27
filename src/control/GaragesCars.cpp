#include "common.h"
#include "Garages.h"
#include "DMAudio.h"
#include "HandlingMgr.h"
#include "Pad.h"
#include "Replay.h"
#include "Stats.h"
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
#define DISTANCE_TO_CLOSE_COLLECTSPECIFICCARS_GARAGE (25.0f)
#define DISTANCE_TO_CLOSE_COLLECTCARS_GARAGE (40.0f)

// Time
#define TIME_TO_PROCESS_KEEPCAR_GARAGE (2000)

// Collect specific cars stuff
#define REWARD_FOR_FIRST_POLICE_CAR (5000)
#define REWARD_FOR_FIRST_BANK_VAN (5000)
#define MAX_POLICE_CARS_TO_COLLECT (10)
#define MAX_BANK_VANS_TO_COLLECT (10)

// Collect cars stuff
#define MAX_SPEED_TO_SHOW_COLLECTED_MESSAGE (0.03f)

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
CloseMissionGarage(CGarage *garage)
{
	if (IsPlayerFarFromMissionGarage(garage)) {
		if ((CTimer::GetFrameCounter() & 0x1F) == 0 && !garage->IsAnyOtherCarTouchingGarage(nil)) {
			garage->m_eGarageState = GS_CLOSING;
			garage->m_bClosingWithoutTargetCar = true;
		}
	}
	else if (IsMissionCarDelivered(garage)) {
		HoldPlayer();
		garage->m_eGarageState = GS_CLOSING;
		garage->m_bClosingWithoutTargetCar = false;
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
		if (FindPlayerVehicle() == m_pTarget && m_pTarget) {
			if (CalcDistToGarageRectangleSquared(
				FindPlayerVehicle()->GetPosition().x,
				FindPlayerVehicle()->GetPosition().y) < SQR(DISTANCE_TO_ACTIVATE_GARAGE))
				m_eGarageState = GS_OPENING;
		}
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
IsPlayerInWantedModel(CGarage *garage)
{
	return FindPlayerVehicle() && garage->m_nTargetModelIndex == FindPlayerVehicle()->GetModelIndex();
}

static void
AimAtWantedModel(CGarage *garage)
{
	if (IsPlayerInWantedModel(garage)) {
		garage->m_pTarget = FindPlayerVehicle();
		garage->m_pTarget->RegisterReference((CEntity**)&garage->m_pTarget);
	}
}

static void
TakeModel(CGarage *garage)
{
	if (garage->m_pTarget) {
		DestroyVehicleAndDriverAndPassengers(garage->m_pTarget);
		garage->m_pTarget = nil;
		ReleasePlayer();
		int16 reward;
		switch (garage->m_nTargetModelIndex) {
		case MI_POLICE:
			reward = REWARD_FOR_FIRST_POLICE_CAR * (MAX_POLICE_CARS_TO_COLLECT - CGarages::PoliceCarsCollected++) / MAX_POLICE_CARS_TO_COLLECT;
			break;
		case MI_SECURICA:
			reward = REWARD_FOR_FIRST_BANK_VAN * (MAX_BANK_VANS_TO_COLLECT - CGarages::BankVansCollected++) / MAX_BANK_VANS_TO_COLLECT;
			break;
#ifdef FIX_BUGS // not possible though
		default:
			reward = 0;
			break;
#endif
		}
		if (reward > 0) {
			CWorld::Players[CWorld::PlayerInFocus].m_nMoney += reward;
			CGarages::TriggerMessage("GA_10", reward, 4000, -1); // Nice one. Here's your $~1~
			DMAudio.PlayFrontEndSound(SOUND_GARAGE_VEHICLE_ACCEPTED, 1);
		}
		else {
			CGarages::TriggerMessage("GA_11", -1, 4000, -1); // We got these wheels already. It's worthless to us!
			DMAudio.PlayFrontEndSound(SOUND_GARAGE_VEHICLE_DECLINED, 1);
		}
	}
}

static bool
IsWantedCarAloneInside(CGarage *garage)
{
	return garage->m_pTarget && garage->IsEntityEntirelyInside3D(garage->m_pTarget, 0.0f) && !garage->IsAnyOtherCarTouchingGarage(garage->m_pTarget);
}

static bool
IsPlayerFurtherAwayThan(CGarage *garage, float distance)
{
	return Abs(FindPlayerCoors().x - garage->GetGarageCenterX()) > distance ||
		Abs(FindPlayerCoors().y - garage->GetGarageCenterY()) > distance;
}

static void
CloseGarageForModel(CGarage *garage)
{
	if (!FindPlayerVehicle()) {
		if (IsWantedCarAloneInside(garage)) {
			if (garage->IsEntityEntirelyOutside(FindPlayerPed(), 2.0f)) {
				HoldPlayer();
				garage->m_eGarageState = GS_CLOSING;
			}
		}
		else if (IsPlayerFurtherAwayThan(garage, DISTANCE_TO_CLOSE_COLLECTSPECIFICCARS_GARAGE)) {
			garage->m_eGarageState = GS_CLOSING;
			garage->m_pTarget = nil;
		}
	}
}

void CGarage::UpdateGarageForOneModel()
{
	switch (m_eGarageState) {
	case GS_OPENED:
		AimAtWantedModel(this);
		CloseGarageForModel(this);
		break;
	case GS_CLOSING:
		LowerDoor(this);
		if (m_fDoorPos == 0.0f) {
			m_eGarageState = GS_FULLYCLOSED;
			DMAudio.PlayOneShot(hGarages, SOUND_GARAGE_DOOR_CLOSED, 1.0f);
			TakeModel(this);
		}
		UpdateDoorsHeight();
		break;
	case GS_FULLYCLOSED:
		if (IsPlayerInWantedModel(this)) {
			if (CalcDistToGarageRectangleSquared(FindPlayerVehicle()->GetPosition().x, FindPlayerVehicle()->GetPosition().y) < SQR(DISTANCE_TO_ACTIVATE_GARAGE))
				m_eGarageState = GS_OPENING;
		}
		break;
	case GS_OPENING:
		AimAtWantedModel(this);
		RaiseDoor(this);
		break;
	//case GS_OPENEDCONTAINSCAR:
	//case GS_CLOSEDCONTAINSCAR:
	//case GS_AFTERDROPOFF:
	default:
		break;
	}
}

static void
AimAtCarForCraig(CGarage *garage)
{
	if (FindPlayerVehicle() && garage->DoesCraigNeedThisCar(FindPlayerVehicle()->GetModelIndex())) {
		garage->m_pTarget = FindPlayerVehicle();
		garage->m_pTarget->RegisterReference((CEntity**)&garage->m_pTarget);
	}
}

static void
AnswerPlayerWithCar(CGarage *garage)
{
	if (garage->DoesCraigNeedThisCar(FindPlayerVehicle()->GetModelIndex())) {
		if (FindPlayerVehicle()->VehicleCreatedBy == MISSION_VEHICLE)
			CGarages::TriggerMessage("GA_1A", -1, 5000, -1); // Come back when you're not so busy...
		else
			garage->m_eGarageState = GS_OPENING;
	}
	else {
		if (garage->HasCraigCollectedThisCar(FindPlayerVehicle()->GetModelIndex()))
			CGarages::TriggerMessage("GA_20", -1, 5000, -1); // We got more of these than we can shift. Sorry man, no deal.
		else if (FindPlayerSpeed().Magnitude() < MAX_SPEED_TO_SHOW_COLLECTED_MESSAGE)
			CGarages::TriggerMessage("GA_19", -1, 5000, -1); // We're not interested in that model.
	}
}

static bool
IsCarForListDelivered(CGarage *garage)
{
	return garage->m_pTarget && !FindPlayerVehicle() && garage->IsEntityEntirelyInside3D(garage->m_pTarget, 0.0f) &&
		!garage->IsAnyOtherCarTouchingGarage(garage->m_pTarget) && garage->IsEntityEntirelyOutside(FindPlayerPed(), 2.0f);
}

static void
CloseOnUndamagedTarget(CGarage *garage)
{
	if (IsCarForListDelivered(garage)) {
#ifdef FIX_BUGS
		if (!garage->m_pTarget->IsCar() ||
			((CAutomobile*)(garage->m_pTarget))->Damage.GetEngineStatus() <= ENGINE_STATUS_ON_FIRE &&
			((CAutomobile*)(garage->m_pTarget))->m_fFireBlowUpTimer == 0.0f) {
#else
		if (((CAutomobile*)(garage->m_pTarget))->Damage.GetEngineStatus() <= ENGINE_STATUS_ON_FIRE &&
			((CAutomobile*)(garage->m_pTarget))->m_fFireBlowUpTimer == 0.0f) {
#endif
			if (garage->m_pTarget->GetStatus() != STATUS_WRECKED) {
				HoldPlayer();
				garage->m_eGarageState = GS_CLOSING;
				TheCamera.SetCameraDirectlyBehindForFollowPed_CamOnAString();
			}
		}
	}
}

static bool
IsPlayerInCarAtDoor(CGarage *garage)
{
	return FindPlayerVehicle() &&
	garage->CalcSmallestDistToGarageDoorSquared(
		FindPlayerVehicle()->GetPosition().x,
		FindPlayerVehicle()->GetPosition().y
		) < SQR(DISTANCE_TO_ACTIVATE_GARAGE);
}

void CGarage::UpdateGarageForCarList()
{
	switch (m_eGarageState) {
	case GS_OPENED:
		AimAtCarForCraig(this);
		if (IsPlayerFurtherAwayThan(this, DISTANCE_TO_CLOSE_COLLECTCARS_GARAGE)) {
			m_eGarageState = GS_CLOSING;
			m_pTarget = nil;
			break;
		}
		CloseOnUndamagedTarget(this);
		break;
	case GS_CLOSING:
		LowerDoor(this);
		if (m_fDoorPos == 0.0f) {
			m_eGarageState = GS_FULLYCLOSED;
			DMAudio.PlayOneShot(hGarages, SOUND_GARAGE_DOOR_CLOSED, 1.0f);
			if (m_pTarget) {
				MarkThisCarAsCollectedForCraig(m_pTarget->GetModelIndex());
				DestroyVehicleAndDriverAndPassengers(m_pTarget);
				m_pTarget = nil;
				ReleasePlayer();
			}
		}
		UpdateDoorsHeight();
		break;
	case GS_FULLYCLOSED:
		if (IsPlayerInCarAtDoor(this)) {
			AnswerPlayerWithCar(this);
		}
		m_pTarget = nil;
		break;
	case GS_OPENING:
		AimAtCarForCraig(this);
		RaiseDoor(this);
		break;
	//case GS_OPENEDCONTAINSCAR:
	//case GS_CLOSEDCONTAINSCAR:
	//case GS_AFTERDROPOFF:
	default:
		break;
	}
}

static void
CloseRoundKeptCar(CGarage *garage)
{
	if (IsPlayerFarFromMissionGarage(garage) &&
		!garage->IsAnyOtherCarTouchingGarage(nil)) {
		garage->m_eGarageState = GS_CLOSING;
		garage->m_bClosingWithoutTargetCar = true;
	}
	else if (garage->m_pTarget && garage->m_pTarget == FindPlayerVehicle() && garage->IsStaticPlayerCarEntirelyInside() && !garage->IsAnyCarBlockingDoor()) {
		HoldPlayer();
		garage->m_eGarageState = GS_CLOSING;
		garage->m_bClosingWithoutTargetCar = false;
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

void CGarage::UpdateGarageThatKeepsCar()
{
	switch (m_eGarageState) {
	case GS_OPENED:
		CloseRoundKeptCar(this);
		break;
	case GS_CLOSING:
		LowerDoor(this);
		if (m_fDoorPos == 0.0f) {
			FinishKeepingCar(this);
		}
		UpdateDoorsHeight();
		break;
	case GS_FULLYCLOSED:
		if (IsTargetBroughtBack(this, DISTANCE_TO_ACTIVATE_KEEPCAR_GARAGE))
			m_eGarageState = GS_OPENING;
		break;
	case GS_OPENING:
		RaiseDoor(this);
		break;
	case GS_CLOSEDCONTAINSCAR:
		if (m_eGarageType == GARAGE_MISSION_KEEPCAR && CTimer::GetTimeInMilliseconds() > m_nTimeToStartAction)
			m_eGarageState = GS_OPENING;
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

void CGarage::UpdateGarageForMissionCar()
{
	switch (m_eGarageState) {
	case GS_OPENED:
		if (IsPlayerFarFromMissionGarage(this)) {
			if (IsMissionCarGone(this)) {
				m_eGarageState = GS_CLOSING;
				m_bClosingWithoutTargetCar = true;
			}
		}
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
