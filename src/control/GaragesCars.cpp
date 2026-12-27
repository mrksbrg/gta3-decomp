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
#define CRUSHER_CRANE_SPEED (0.005f)

// Distances
#define DISTANCE_TO_ACTIVATE_GARAGE (8.0f)
#define DISTANCE_TO_ACTIVATE_KEEPCAR_GARAGE (17.0f)
#define DISTANCE_TO_CLOSE_MISSION_GARAGE (30.0f)
#define DISTANCE_TO_CLOSE_COLLECTSPECIFICCARS_GARAGE (25.0f)
#define DISTANCE_TO_CLOSE_COLLECTCARS_GARAGE (40.0f)

// Time
#define TIME_TO_CRUSH_CAR (3000)
#define TIME_TO_PROCESS_KEEPCAR_GARAGE (2000)

// Collect specific cars stuff
#define REWARD_FOR_FIRST_POLICE_CAR (5000)
#define REWARD_FOR_FIRST_BANK_VAN (5000)
#define MAX_POLICE_CARS_TO_COLLECT (10)
#define MAX_BANK_VANS_TO_COLLECT (10)

// Collect cars stuff
#define MAX_SPEED_TO_SHOW_COLLECTED_MESSAGE (0.03f)

// Crusher stuff
#define CRUSHER_VEHICLE_TEST_SPAN (8)
#define CRUSHER_MIN_REWARD (25)
#define CRUSHER_MAX_REWARD (125)
#define CRUSHER_REWARD_COEFFICIENT (1.0f/500000)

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
		if (IsPlayerInCarAtDoor(this)) {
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

static void
HoldCarInCrusher(CGarage *garage)
{
	if (garage->m_fDoorPos < TWOPI / 5) {
		garage->m_pTarget->bUsesCollision = false;
		garage->m_pTarget->bAffectedByGravity = false;
		garage->m_pTarget->SetMoveSpeed(0.0f, 0.0f, 0.0f);
	}
	else {
		garage->m_pTarget->SetMoveSpeed(garage->m_pTarget->GetMoveSpeed() * Pow(0.8f, CTimer::GetTimeStep()));
	}
}

void CGarage::UpdateCarCrusher()
{
	switch (m_eGarageState) {
	case GS_OPENED:
	{
		int i = CPools::GetVehiclePool()->GetSize() * (CTimer::GetFrameCounter() % CRUSHER_VEHICLE_TEST_SPAN) / CRUSHER_VEHICLE_TEST_SPAN;
		int end = CPools::GetVehiclePool()->GetSize() * (CTimer::GetFrameCounter() % CRUSHER_VEHICLE_TEST_SPAN + 1) / CRUSHER_VEHICLE_TEST_SPAN;
		for (; i < end; i++) {
			CVehicle* pVehicle = CPools::GetVehiclePool()->GetSlot(i);
			if (!pVehicle)
				continue;
			if (pVehicle->IsCar() && IsEntityEntirelyInside3D(pVehicle, 0.0f)) {
				m_eGarageState = GS_CLOSING;
				m_pTarget = pVehicle;
				m_pTarget->RegisterReference((CEntity**)&m_pTarget);
			}
		}
		break;
	}
	case GS_CLOSING:
		if (m_pTarget) {
			m_fDoorPos = Max(0.0f, m_fDoorPos - CRUSHER_CRANE_SPEED * CTimer::GetTimeStep());
			HoldCarInCrusher(this);
			if (m_fDoorPos == 0.0f) {
				CGarages::CrushedCarId = CPools::GetVehiclePool()->GetIndex(m_pTarget);
				float reward = Min(CRUSHER_MAX_REWARD, CRUSHER_MIN_REWARD + m_pTarget->pHandling->nMonetaryValue * m_pTarget->m_fHealth * CRUSHER_REWARD_COEFFICIENT);
				CWorld::Players[CWorld::PlayerInFocus].m_nMoney += reward;
				DestroyVehicleAndDriverAndPassengers(m_pTarget);
				++CStats::CarsCrushed;
				m_pTarget = nil;
				m_eGarageState = GS_AFTERDROPOFF;
				m_nTimeToStartAction = CTimer::GetTimeInMilliseconds() + TIME_TO_CRUSH_CAR;
				DMAudio.PlayOneShot(hGarages, SOUND_GARAGE_DOOR_CLOSED, 1.0f);
			}
		}
		else
			m_eGarageState = GS_OPENING;
		UpdateCrusherAngle();
		break;
	case GS_AFTERDROPOFF:
		if (CTimer::GetTimeInMilliseconds() <= m_nTimeToStartAction) {
			UpdateCrusherShake((myrand() & 0xFF - 128) * 0.0002f, (myrand() & 0xFF - 128) * 0.0002f);
		}
		else {
			UpdateCrusherShake(0.0f, 0.0f);
			m_eGarageState = GS_OPENING;
		}
		break;
	case GS_OPENING:
		m_fDoorPos = Min(HALFPI, m_fDoorPos + CTimer::GetTimeStep() * CRUSHER_CRANE_SPEED);
		if (m_fDoorPos == HALFPI) {
			m_eGarageState = GS_OPENED;
			DMAudio.PlayOneShot(hGarages, SOUND_GARAGE_DOOR_OPENED, 1.0f);
		}
		UpdateCrusherAngle();
		break;
	//case GS_FULLYCLOSED:
	//case GS_CLOSEDCONTAINSCAR:
	//case GS_OPENEDCONTAINSCAR:
	default:
		break;
	}
	if (!FindPlayerVehicle() && (CTimer::GetFrameCounter() & 0x1F) == 0x17 && IsEntityEntirelyInside(FindPlayerPed()))
		FindPlayerPed()->InflictDamage(nil, WEAPONTYPE_RAMMEDBYCAR, 300.0f, PEDPIECE_TORSO, 0);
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

static bool
IsMissionCarGone(CGarage *garage)
{
	return garage->m_pTarget && garage->IsEntityEntirelyOutside(garage->m_pTarget, 0.0f) && !garage->IsAnyOtherCarTouchingGarage(nil);
}

void CGarage::UpdateGarageForMissionCar()
{
	switch (m_eGarageState) {
	case GS_OPENED:
		if (((CVector2D)FindPlayerCoors() - CVector2D(GetGarageCenterX(), GetGarageCenterY())).MagnitudeSqr() > SQR(DISTANCE_TO_CLOSE_MISSION_GARAGE)) {
			if (IsMissionCarGone(this)) {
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
