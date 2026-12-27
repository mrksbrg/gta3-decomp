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

void CGarage::UpdateMissionGarage()
{
	switch (m_eGarageState) {
	case GS_OPENED:
		if (((CVector2D)FindPlayerCoors() - CVector2D(GetGarageCenterX(), GetGarageCenterY())).MagnitudeSqr() > SQR(DISTANCE_TO_CLOSE_MISSION_GARAGE)) {
			if ((CTimer::GetFrameCounter() & 0x1F) == 0 && !IsAnyOtherCarTouchingGarage(nil)) {
				m_eGarageState = GS_CLOSING;
				m_bClosingWithoutTargetCar = true;
			}
		}
		else if (!FindPlayerVehicle() && m_pTarget && IsEntityEntirelyInside3D(m_pTarget, 0.0f) &&
			!IsAnyOtherCarTouchingGarage(m_pTarget) && IsEntityEntirelyOutside(FindPlayerPed(), 2.0f) &&
			!IsAnyOtherCarTouchingGarage(m_pTarget)) {
			CPad::GetPad(0)->SetDisablePlayerControls(PLAYERCONTROL_GARAGE);
			FindPlayerPed()->m_pWanted->m_bIgnoredByCops = true;
			m_eGarageState = GS_CLOSING;
			m_bClosingWithoutTargetCar = false;
		}
		break;
	case GS_CLOSING:
		m_fDoorPos = Max(0.0f, m_fDoorPos - (m_bRotatedDoor ? ROTATED_DOOR_CLOSE_SPEED : DEFAULT_DOOR_CLOSE_SPEED) * CTimer::GetTimeStep());
		if (m_fDoorPos == 0.0f) {
			DMAudio.PlayOneShot(hGarages, SOUND_GARAGE_DOOR_CLOSED, 1.0f);
			if (m_bClosingWithoutTargetCar)
				m_eGarageState = GS_FULLYCLOSED;
			else {
				if (m_pTarget) {
					m_eGarageState = GS_CLOSEDCONTAINSCAR;
					DestroyVehicleAndDriverAndPassengers(m_pTarget);
					m_pTarget = nil;
				}
				else {
					m_eGarageState = GS_FULLYCLOSED;
				}
				CPad::GetPad(0)->SetEnablePlayerControls(PLAYERCONTROL_GARAGE);
				FindPlayerPed()->m_pWanted->m_bIgnoredByCops = false;
			}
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
		m_fDoorPos = Min(m_fDoorHeight, m_fDoorPos + (m_bRotatedDoor ? ROTATED_DOOR_OPEN_SPEED : DEFAULT_DOOR_OPEN_SPEED) * CTimer::GetTimeStep());
		if (m_fDoorPos == m_fDoorHeight) {
			m_eGarageState = GS_OPENED;
			DMAudio.PlayOneShot(hGarages, SOUND_GARAGE_DOOR_OPENED, 1.0f);
		}
		UpdateDoorsHeight();
		break;
	//case GS_OPENEDCONTAINSCAR:
	//case GS_CLOSEDCONTAINSCAR:
	//case GS_AFTERDROPOFF:
	default:
		break;
	}
}

void CGarage::UpdateGarageForOneModel()
{
	switch (m_eGarageState) {
	case GS_OPENED:
		if (FindPlayerVehicle() && m_nTargetModelIndex == FindPlayerVehicle()->GetModelIndex()) {
			m_pTarget = FindPlayerVehicle();
			m_pTarget->RegisterReference((CEntity**)&m_pTarget);
		}
		if (!FindPlayerVehicle()) {
			if (m_pTarget && IsEntityEntirelyInside3D(m_pTarget, 0.0f) && !IsAnyOtherCarTouchingGarage(m_pTarget)) {
				if (IsEntityEntirelyOutside(FindPlayerPed(), 2.0f)) {
					CPad::GetPad(0)->SetDisablePlayerControls(PLAYERCONTROL_GARAGE);
					FindPlayerPed()->m_pWanted->m_bIgnoredByCops = true;
					m_eGarageState = GS_CLOSING;
				}
			}
			else if (Abs(FindPlayerCoors().x - GetGarageCenterX()) > DISTANCE_TO_CLOSE_COLLECTSPECIFICCARS_GARAGE ||
				Abs(FindPlayerCoors().y - GetGarageCenterY()) > DISTANCE_TO_CLOSE_COLLECTSPECIFICCARS_GARAGE) {
				m_eGarageState = GS_CLOSING;
				m_pTarget = nil;
			}
		}
		break;
	case GS_CLOSING:
		m_fDoorPos = Max(0.0f, m_fDoorPos - (m_bRotatedDoor ? ROTATED_DOOR_CLOSE_SPEED : DEFAULT_DOOR_CLOSE_SPEED) * CTimer::GetTimeStep());
		if (m_fDoorPos == 0.0f) {
			m_eGarageState = GS_FULLYCLOSED;
			DMAudio.PlayOneShot(hGarages, SOUND_GARAGE_DOOR_CLOSED, 1.0f);
			if (m_pTarget) {
				DestroyVehicleAndDriverAndPassengers(m_pTarget);
				m_pTarget = nil;
				CPad::GetPad(0)->SetEnablePlayerControls(PLAYERCONTROL_GARAGE);
				FindPlayerPed()->m_pWanted->m_bIgnoredByCops = false;
				int16 reward;
				switch (m_nTargetModelIndex) {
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
		UpdateDoorsHeight();
		break;
	case GS_FULLYCLOSED:
		if (FindPlayerVehicle() && m_nTargetModelIndex == FindPlayerVehicle()->GetModelIndex()) {
			if (CalcDistToGarageRectangleSquared(FindPlayerVehicle()->GetPosition().x, FindPlayerVehicle()->GetPosition().y) < SQR(DISTANCE_TO_ACTIVATE_GARAGE))
				m_eGarageState = GS_OPENING;
		}
		break;
	case GS_OPENING:
		if (FindPlayerVehicle() && m_nTargetModelIndex == FindPlayerVehicle()->GetModelIndex()) {
			m_pTarget = FindPlayerVehicle();
			m_pTarget->RegisterReference((CEntity**)&m_pTarget);
		}
		m_fDoorPos = Min(m_fDoorHeight, m_fDoorPos + (m_bRotatedDoor ? ROTATED_DOOR_OPEN_SPEED : DEFAULT_DOOR_OPEN_SPEED) * CTimer::GetTimeStep());
		if (m_fDoorPos == m_fDoorHeight) {
			m_eGarageState = GS_OPENED;
			DMAudio.PlayOneShot(hGarages, SOUND_GARAGE_DOOR_OPENED, 1.0f);
		}
		UpdateDoorsHeight();
		break;
	//case GS_OPENEDCONTAINSCAR:
	//case GS_CLOSEDCONTAINSCAR:
	//case GS_AFTERDROPOFF:
	default:
		break;
	}
}

void CGarage::UpdateGarageForCarList()
{
	switch (m_eGarageState) {
	case GS_OPENED:
		if (FindPlayerVehicle() && DoesCraigNeedThisCar(FindPlayerVehicle()->GetModelIndex())) {
			m_pTarget = FindPlayerVehicle();
			m_pTarget->RegisterReference((CEntity**)&m_pTarget);
		}
		if (Abs(FindPlayerCoors().x - GetGarageCenterX()) > DISTANCE_TO_CLOSE_COLLECTCARS_GARAGE ||
			Abs(FindPlayerCoors().y - GetGarageCenterY()) > DISTANCE_TO_CLOSE_COLLECTCARS_GARAGE) {
			m_eGarageState = GS_CLOSING;
			m_pTarget = nil;
			break;
		}
		if (m_pTarget && !FindPlayerVehicle() && IsEntityEntirelyInside3D(m_pTarget, 0.0f) &&
			!IsAnyOtherCarTouchingGarage(m_pTarget) && IsEntityEntirelyOutside(FindPlayerPed(), 2.0f)) {
#ifdef FIX_BUGS
			if (!m_pTarget->IsCar() ||
				((CAutomobile*)(m_pTarget))->Damage.GetEngineStatus() <= ENGINE_STATUS_ON_FIRE &&
				((CAutomobile*)(m_pTarget))->m_fFireBlowUpTimer == 0.0f) {
#else
			if (((CAutomobile*)(m_pTarget))->Damage.GetEngineStatus() <= ENGINE_STATUS_ON_FIRE &&
				((CAutomobile*)(m_pTarget))->m_fFireBlowUpTimer == 0.0f) {
#endif
				if (m_pTarget->GetStatus() != STATUS_WRECKED) {
					CPad::GetPad(0)->SetDisablePlayerControls(PLAYERCONTROL_GARAGE);
					FindPlayerPed()->m_pWanted->m_bIgnoredByCops = true;
					m_eGarageState = GS_CLOSING;
					TheCamera.SetCameraDirectlyBehindForFollowPed_CamOnAString();
				}
			}
		}
		break;
	case GS_CLOSING:
		m_fDoorPos = Max(0.0f, m_fDoorPos - (m_bRotatedDoor ? ROTATED_DOOR_CLOSE_SPEED : DEFAULT_DOOR_CLOSE_SPEED) * CTimer::GetTimeStep());
		if (m_fDoorPos == 0.0f) {
			m_eGarageState = GS_FULLYCLOSED;
			DMAudio.PlayOneShot(hGarages, SOUND_GARAGE_DOOR_CLOSED, 1.0f);
			if (m_pTarget) {
				MarkThisCarAsCollectedForCraig(m_pTarget->GetModelIndex());
				DestroyVehicleAndDriverAndPassengers(m_pTarget);
				m_pTarget = nil;
				CPad::GetPad(0)->SetEnablePlayerControls(PLAYERCONTROL_GARAGE);
				FindPlayerPed()->m_pWanted->m_bIgnoredByCops = false;
			}
		}
		UpdateDoorsHeight();
		break;
	case GS_FULLYCLOSED:
		if (FindPlayerVehicle() &&
			CalcSmallestDistToGarageDoorSquared(
				FindPlayerVehicle()->GetPosition().x,
				FindPlayerVehicle()->GetPosition().y
				) < SQR(DISTANCE_TO_ACTIVATE_GARAGE)) {
			if (DoesCraigNeedThisCar(FindPlayerVehicle()->GetModelIndex())) {
				if (FindPlayerVehicle()->VehicleCreatedBy == MISSION_VEHICLE)
					CGarages::TriggerMessage("GA_1A", -1, 5000, -1); // Come back when you're not so busy...
				else
					m_eGarageState = GS_OPENING;
			}
			else {
				if (HasCraigCollectedThisCar(FindPlayerVehicle()->GetModelIndex()))
					CGarages::TriggerMessage("GA_20", -1, 5000, -1); // We got more of these than we can shift. Sorry man, no deal.
				else if (FindPlayerSpeed().Magnitude() < MAX_SPEED_TO_SHOW_COLLECTED_MESSAGE)
					CGarages::TriggerMessage("GA_19", -1, 5000, -1); // We're not interested in that model.
			}
		}
		m_pTarget = nil;
		break;
	case GS_OPENING:
		if (FindPlayerVehicle() && DoesCraigNeedThisCar(FindPlayerVehicle()->GetModelIndex())) {
			m_pTarget = FindPlayerVehicle();
			m_pTarget->RegisterReference((CEntity**)&m_pTarget);
		}
		m_fDoorPos = Min(m_fDoorHeight, m_fDoorPos + (m_bRotatedDoor ? ROTATED_DOOR_OPEN_SPEED : DEFAULT_DOOR_OPEN_SPEED) * CTimer::GetTimeStep());
		if (m_fDoorPos == m_fDoorHeight) {
			m_eGarageState = GS_OPENED;
			DMAudio.PlayOneShot(hGarages, SOUND_GARAGE_DOOR_OPENED, 1.0f);
		}
		UpdateDoorsHeight();
		break;
	//case GS_OPENEDCONTAINSCAR:
	//case GS_CLOSEDCONTAINSCAR:
	//case GS_AFTERDROPOFF:
	default:
		break;
	}
}

void CGarage::UpdateGarageThatKeepsCar()
{
	switch (m_eGarageState) {
	case GS_OPENED:
		if (((CVector2D)FindPlayerCoors() - CVector2D(GetGarageCenterX(), GetGarageCenterY())).MagnitudeSqr() > SQR(DISTANCE_TO_CLOSE_MISSION_GARAGE) &&
			!IsAnyOtherCarTouchingGarage(nil)) {
			m_eGarageState = GS_CLOSING;
			m_bClosingWithoutTargetCar = true;
		}
		else if (m_pTarget && m_pTarget == FindPlayerVehicle() && IsStaticPlayerCarEntirelyInside() && !IsAnyCarBlockingDoor()) {
			CPad::GetPad(0)->SetDisablePlayerControls(PLAYERCONTROL_GARAGE);
			FindPlayerPed()->m_pWanted->m_bIgnoredByCops = true;
			m_eGarageState = GS_CLOSING;
			m_bClosingWithoutTargetCar = false;
		}
		break;
	case GS_CLOSING:
		m_fDoorPos = Max(0.0f, m_fDoorPos - (m_bRotatedDoor ? ROTATED_DOOR_CLOSE_SPEED : DEFAULT_DOOR_CLOSE_SPEED) * CTimer::GetTimeStep());
		if (m_fDoorPos == 0.0f) {
			DMAudio.PlayOneShot(hGarages, SOUND_GARAGE_DOOR_CLOSED, 1.0f);
			if (m_bClosingWithoutTargetCar)
				m_eGarageState = GS_FULLYCLOSED;
			else {
				if (m_pTarget) {
					m_eGarageState = GS_CLOSEDCONTAINSCAR;
					m_nTimeToStartAction = CTimer::GetTimeInMilliseconds() + TIME_TO_PROCESS_KEEPCAR_GARAGE;
					m_pTarget = nil;
				}
				else
					m_eGarageState = GS_FULLYCLOSED;
				CPad::GetPad(0)->SetEnablePlayerControls(PLAYERCONTROL_GARAGE);
				FindPlayerPed()->m_pWanted->m_bIgnoredByCops = false;
			}
		}
		UpdateDoorsHeight();
		break;
	case GS_FULLYCLOSED:
		if (FindPlayerVehicle() == m_pTarget && m_pTarget &&
			CalcDistToGarageRectangleSquared(
				FindPlayerVehicle()->GetPosition().x,
				FindPlayerVehicle()->GetPosition().y
				) < SQR(DISTANCE_TO_ACTIVATE_KEEPCAR_GARAGE))
			m_eGarageState = GS_OPENING;
		break;
	case GS_OPENING:
		m_fDoorPos = Min(m_fDoorHeight, m_fDoorPos + (m_bRotatedDoor ? ROTATED_DOOR_OPEN_SPEED : DEFAULT_DOOR_OPEN_SPEED) * CTimer::GetTimeStep());
		if (m_fDoorPos == m_fDoorHeight) {
			m_eGarageState = GS_OPENED;
			DMAudio.PlayOneShot(hGarages, SOUND_GARAGE_DOOR_OPENED, 1.0f);
		}
		UpdateDoorsHeight();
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

void CGarage::UpdateGarageForMissionCar()
{
	switch (m_eGarageState) {
	case GS_OPENED:
		if (((CVector2D)FindPlayerCoors() - CVector2D(GetGarageCenterX(), GetGarageCenterY())).MagnitudeSqr() > SQR(DISTANCE_TO_CLOSE_MISSION_GARAGE)) {
			if (m_pTarget && IsEntityEntirelyOutside(m_pTarget, 0.0f) && !IsAnyOtherCarTouchingGarage(nil)) {
				m_eGarageState = GS_CLOSING;
				m_bClosingWithoutTargetCar = true;
			}
		}
		break;
	case GS_CLOSING:
		m_fDoorPos = Max(0.0f, m_fDoorPos - (m_bRotatedDoor ? ROTATED_DOOR_CLOSE_SPEED : DEFAULT_DOOR_CLOSE_SPEED) * CTimer::GetTimeStep());
		if (m_fDoorPos == 0.0f) {
			m_eGarageState = GS_FULLYCLOSED;
			DMAudio.PlayOneShot(hGarages, SOUND_GARAGE_DOOR_CLOSED, 1.0f);
		}
		UpdateDoorsHeight();
		break;
	case GS_FULLYCLOSED:
		if (FindPlayerVehicle() == m_pTarget && m_pTarget &&
			CalcDistToGarageRectangleSquared(
				FindPlayerVehicle()->GetPosition().x,
				FindPlayerVehicle()->GetPosition().y
				) < SQR(DISTANCE_TO_ACTIVATE_GARAGE))
			m_eGarageState = GS_OPENING;
		break;
	case GS_OPENING:
		m_fDoorPos = Min(m_fDoorHeight, m_fDoorPos + (m_bRotatedDoor ? ROTATED_DOOR_OPEN_SPEED : DEFAULT_DOOR_OPEN_SPEED) * CTimer::GetTimeStep());
		if (m_fDoorPos == m_fDoorHeight) {
			m_eGarageState = GS_OPENED;
			DMAudio.PlayOneShot(hGarages, SOUND_GARAGE_DOOR_OPENED, 1.0f);
		}
		UpdateDoorsHeight();
		break;
	//case GS_OPENEDCONTAINSCAR:
	//case GS_CLOSEDCONTAINSCAR:
	//case GS_AFTERDROPOFF:
	default:
		break;
	}
}
