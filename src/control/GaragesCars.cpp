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

static void
CloseMissionGarage(CGarage *garage)
{
	if (((CVector2D)FindPlayerCoors() - CVector2D(garage->GetGarageCenterX(), garage->GetGarageCenterY())).MagnitudeSqr() > SQR(DISTANCE_TO_CLOSE_MISSION_GARAGE)) {
		if ((CTimer::GetFrameCounter() & 0x1F) == 0 && !garage->IsAnyOtherCarTouchingGarage(nil)) {
			garage->m_eGarageState = GS_CLOSING;
			garage->m_bClosingWithoutTargetCar = true;
		}
	}
	else if (!FindPlayerVehicle() && garage->m_pTarget && garage->IsEntityEntirelyInside3D(garage->m_pTarget, 0.0f) &&
		!garage->IsAnyOtherCarTouchingGarage(garage->m_pTarget) && garage->IsEntityEntirelyOutside(FindPlayerPed(), 2.0f) &&
		!garage->IsAnyOtherCarTouchingGarage(garage->m_pTarget)) {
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
		m_fDoorPos = Max(0.0f, m_fDoorPos - (m_bRotatedDoor ? ROTATED_DOOR_CLOSE_SPEED : DEFAULT_DOOR_CLOSE_SPEED) * CTimer::GetTimeStep());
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
AimAtWantedModel(CGarage *garage)
{
	if (FindPlayerVehicle() && garage->m_nTargetModelIndex == FindPlayerVehicle()->GetModelIndex()) {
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

static void
CloseGarageForModel(CGarage *garage)
{
	if (!FindPlayerVehicle()) {
		if (garage->m_pTarget && garage->IsEntityEntirelyInside3D(garage->m_pTarget, 0.0f) && !garage->IsAnyOtherCarTouchingGarage(garage->m_pTarget)) {
			if (garage->IsEntityEntirelyOutside(FindPlayerPed(), 2.0f)) {
				HoldPlayer();
				garage->m_eGarageState = GS_CLOSING;
			}
		}
		else if (Abs(FindPlayerCoors().x - garage->GetGarageCenterX()) > DISTANCE_TO_CLOSE_COLLECTSPECIFICCARS_GARAGE ||
			Abs(FindPlayerCoors().y - garage->GetGarageCenterY()) > DISTANCE_TO_CLOSE_COLLECTSPECIFICCARS_GARAGE) {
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
		m_fDoorPos = Max(0.0f, m_fDoorPos - (m_bRotatedDoor ? ROTATED_DOOR_CLOSE_SPEED : DEFAULT_DOOR_CLOSE_SPEED) * CTimer::GetTimeStep());
		if (m_fDoorPos == 0.0f) {
			m_eGarageState = GS_FULLYCLOSED;
			DMAudio.PlayOneShot(hGarages, SOUND_GARAGE_DOOR_CLOSED, 1.0f);
			TakeModel(this);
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
		AimAtWantedModel(this);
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

static void
CloseOnUndamagedTarget(CGarage *garage)
{
	if (garage->m_pTarget && !FindPlayerVehicle() && garage->IsEntityEntirelyInside3D(garage->m_pTarget, 0.0f) &&
		!garage->IsAnyOtherCarTouchingGarage(garage->m_pTarget) && garage->IsEntityEntirelyOutside(FindPlayerPed(), 2.0f)) {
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
		CloseOnUndamagedTarget(this);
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
				ReleasePlayer();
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
			AnswerPlayerWithCar(this);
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
CrushCar(CGarage *garage)
{
	CGarages::CrushedCarId = CPools::GetVehiclePool()->GetIndex(garage->m_pTarget);
	float reward = Min(CRUSHER_MAX_REWARD, CRUSHER_MIN_REWARD + garage->m_pTarget->pHandling->nMonetaryValue * garage->m_pTarget->m_fHealth * CRUSHER_REWARD_COEFFICIENT);
	CWorld::Players[CWorld::PlayerInFocus].m_nMoney += reward;
	DestroyVehicleAndDriverAndPassengers(garage->m_pTarget);
	++CStats::CarsCrushed;
	garage->m_pTarget = nil;
	garage->m_eGarageState = GS_AFTERDROPOFF;
	garage->m_nTimeToStartAction = CTimer::GetTimeInMilliseconds() + TIME_TO_CRUSH_CAR;
	DMAudio.PlayOneShot(hGarages, SOUND_GARAGE_DOOR_CLOSED, 1.0f);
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
			if (m_fDoorPos < TWOPI / 5) {
				m_pTarget->bUsesCollision = false;
				m_pTarget->bAffectedByGravity = false;
				m_pTarget->SetMoveSpeed(0.0f, 0.0f, 0.0f);
			}
			else {
				m_pTarget->SetMoveSpeed(m_pTarget->GetMoveSpeed() * Pow(0.8f, CTimer::GetTimeStep()));
			}
			if (m_fDoorPos == 0.0f) {
				CrushCar(this);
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

static void
CloseRoundKeptCar(CGarage *garage)
{
	if (((CVector2D)FindPlayerCoors() - CVector2D(garage->GetGarageCenterX(), garage->GetGarageCenterY())).MagnitudeSqr() > SQR(DISTANCE_TO_CLOSE_MISSION_GARAGE) &&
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

void CGarage::UpdateGarageThatKeepsCar()
{
	switch (m_eGarageState) {
	case GS_OPENED:
		CloseRoundKeptCar(this);
		break;
	case GS_CLOSING:
		m_fDoorPos = Max(0.0f, m_fDoorPos - (m_bRotatedDoor ? ROTATED_DOOR_CLOSE_SPEED : DEFAULT_DOOR_CLOSE_SPEED) * CTimer::GetTimeStep());
		if (m_fDoorPos == 0.0f) {
			FinishKeepingCar(this);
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
