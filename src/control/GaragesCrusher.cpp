#include "common.h"
#include "Garages.h"
#include "DMAudio.h"
#include "HandlingMgr.h"
#include "Replay.h"
#include "Stats.h"

extern int32 hGarages;

#define CRUSHER_CRANE_SPEED (0.005f)

// Time
#define TIME_TO_CRUSH_CAR (3000)

// Crusher stuff
#define CRUSHER_VEHICLE_TEST_SPAN (8)
#define CRUSHER_MIN_REWARD (25)
#define CRUSHER_MAX_REWARD (125)
#define CRUSHER_REWARD_COEFFICIENT (1.0f/500000)

static void
MoveCrusherDown(CGarage *garage)
{
	if (garage->m_pTarget) {
		garage->m_fDoorPos = Max(0.0f, garage->m_fDoorPos - CRUSHER_CRANE_SPEED * CTimer::GetTimeStep());
		if (garage->m_fDoorPos < TWOPI / 5) {
			garage->m_pTarget->bUsesCollision = false;
			garage->m_pTarget->bAffectedByGravity = false;
			garage->m_pTarget->SetMoveSpeed(0.0f, 0.0f, 0.0f);
		}
		else {
			garage->m_pTarget->SetMoveSpeed(garage->m_pTarget->GetMoveSpeed() * Pow(0.8f, CTimer::GetTimeStep()));
		}
		if (garage->m_fDoorPos == 0.0f) {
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
	}
	else
		garage->m_eGarageState = GS_OPENING;
}

static void
MoveCrusherUp(CGarage *garage)
{
	garage->m_fDoorPos = Min(HALFPI, garage->m_fDoorPos + CTimer::GetTimeStep() * CRUSHER_CRANE_SPEED);
	if (garage->m_fDoorPos == HALFPI) {
		garage->m_eGarageState = GS_OPENED;
		DMAudio.PlayOneShot(hGarages, SOUND_GARAGE_DOOR_OPENED, 1.0f);
	}
}

static void
ShakeCrusher(CGarage *garage)
{
	if (CTimer::GetTimeInMilliseconds() <= garage->m_nTimeToStartAction) {
		garage->UpdateCrusherShake((myrand() & 0xFF - 128) * 0.0002f, (myrand() & 0xFF - 128) * 0.0002f);
	}
	else {
		garage->UpdateCrusherShake(0.0f, 0.0f);
		garage->m_eGarageState = GS_OPENING;
	}
}

static bool
IsTimeToCrushPlayer(CGarage *garage)
{
	return !FindPlayerVehicle() && (CTimer::GetFrameCounter() & 0x1F) == 0x17 && garage->IsEntityEntirelyInside(FindPlayerPed());
}

static void
CrushPlayer(CGarage *garage)
{
	if (IsTimeToCrushPlayer(garage))
		FindPlayerPed()->InflictDamage(nil, WEAPONTYPE_RAMMEDBYCAR, 300.0f, { PEDPIECE_TORSO, 0 });
}

static void
FindCarToCrush(CGarage *garage)
{
	int i = CPools::GetVehiclePool()->GetSize() * (CTimer::GetFrameCounter() % CRUSHER_VEHICLE_TEST_SPAN) / CRUSHER_VEHICLE_TEST_SPAN;
	int end = CPools::GetVehiclePool()->GetSize() * (CTimer::GetFrameCounter() % CRUSHER_VEHICLE_TEST_SPAN + 1) / CRUSHER_VEHICLE_TEST_SPAN;
	for (; i < end; i++) {
		CVehicle* pVehicle = CPools::GetVehiclePool()->GetSlot(i);
		if (!pVehicle)
			continue;
		if (pVehicle->IsCar() && garage->IsEntityEntirelyInside3D(pVehicle, 0.0f)) {
			garage->m_eGarageState = GS_CLOSING;
			garage->m_pTarget = pVehicle;
			garage->m_pTarget->RegisterReference((CEntity**)&garage->m_pTarget);
		}
	}
}

void CGarage::UpdateCarCrusher()
{
	switch (m_eGarageState) {
	case GS_OPENED:
	{
		FindCarToCrush(this);
		break;
	}
	case GS_CLOSING:
		MoveCrusherDown(this);
		UpdateCrusherAngle();
		break;
	case GS_AFTERDROPOFF:
		ShakeCrusher(this);
		break;
	case GS_OPENING:
		MoveCrusherUp(this);
		UpdateCrusherAngle();
		break;
	//case GS_FULLYCLOSED:
	//case GS_CLOSEDCONTAINSCAR:
	//case GS_OPENEDCONTAINSCAR:
	default:
		break;
	}
	CrushPlayer(this);
}
