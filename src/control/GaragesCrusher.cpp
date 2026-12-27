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
