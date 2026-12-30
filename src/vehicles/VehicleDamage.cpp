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

static bool
IsGunFired(CVehicle *vehicle)
{
	return CPad::GetPad(0)->GetCarGunFired() && !vehicle->bGunSwitchedOff;
}

static void
ReloadWhenEmpty(CVehicle *vehicle)
{
	if(vehicle->m_nAmmoInClip == 0){
		vehicle->m_nAmmoInClip = 20;
		vehicle->m_nGunFiringTime = CTimer::GetTimeInMilliseconds() + 1400;
	}
}

static void
ReloadAfterPause(CVehicle *vehicle)
{
	if(CTimer::GetTimeInMilliseconds() > vehicle->m_nGunFiringTime + 1400)
		vehicle->m_nAmmoInClip = 20;
}

void
CVehicle::DoFixedMachineGuns(void)
{
	if(IsGunFired(this)){
		if(CTimer::GetTimeInMilliseconds() > m_nGunFiringTime + 150){
			CVector source, target;
			float dx, dy, len;

			dx = GetForward().x;
			dy = GetForward().y;
			len = Sqrt(SQR(dx) + SQR(dy));
			if(len < 0.1f) len = 0.1f;
			dx /= len;
			dy /= len;

			m_nGunFiringTime = CTimer::GetTimeInMilliseconds();

			source = GetMatrix() * CVector(2.0f, 2.5f, 1.0f);
			target = source + CVector(dx, dy, 0.0f)*60.0f;
			target += CVector(
				((CGeneral::GetRandomNumber()&0xFF)-128) * 0.015f,
				((CGeneral::GetRandomNumber()&0xFF)-128) * 0.015f,
				((CGeneral::GetRandomNumber()&0xFF)-128) * 0.02f);
			CWeapon::DoTankDoomAiming(this, pDriver, &source, &target);
			FireOneInstantHitRound(&source, &target, 15);

			source = GetMatrix() * CVector(-2.0f, 2.5f, 1.0f);
			target = source + CVector(dx, dy, 0.0f)*60.0f;
			target += CVector(
				((CGeneral::GetRandomNumber()&0xFF)-128) * 0.015f,
				((CGeneral::GetRandomNumber()&0xFF)-128) * 0.015f,
				((CGeneral::GetRandomNumber()&0xFF)-128) * 0.02f);
			CWeapon::DoTankDoomAiming(this, pDriver, &source, &target);
			FireOneInstantHitRound(&source, &target, 15);

			DMAudio.PlayOneShot(m_audioEntityId, SOUND_WEAPON_SHOT_FIRED, 0.0f);

			m_nAmmoInClip--;
			ReloadWhenEmpty(this);
		}
	}else{
		ReloadAfterPause(this);
	}
}

static void
CoolEngine(CAutomobile *car)
{
	if(car->Damage.GetEngineStatus() >= ENGINE_STATUS_ON_FIRE)
		car->Damage.SetEngineStatus(ENGINE_STATUS_ON_FIRE-10);
	car->m_fFireBlowUpTimer = 0.0f;
}

void
CVehicle::ExtinguishCarFire(void)
{
	m_fHealth = Max(m_fHealth, 300.0f);
	if(m_pCarFire)
		m_pCarFire->Extinguish();
	if(IsCar()){
		CAutomobile *car = (CAutomobile*)this;
		CoolEngine(car);
	}
}

static bool
IsBombTicking(CVehicle *vehicle, int prev)
{
	return vehicle->IsCar() && ((CAutomobile*)vehicle)->m_bombType == CARBOMB_TIMEDACTIVE && (vehicle->m_nBombTimer & 0xFE00) != (prev & 0xFE00);
}

static void
CountDownBomb(CVehicle *vehicle, int tick)
{
	if(tick > vehicle->m_nBombTimer)
		vehicle->m_nBombTimer = 0;
	else
		vehicle->m_nBombTimer -= tick;
}

void
CVehicle::ProcessDelayedExplosion(void)
{
	if(m_nBombTimer == 0)
		return;

	int tick = CTimer::GetTimeStep()/60.0f*1000.0f;
	int16 prev = m_nBombTimer;
	CountDownBomb(this, tick);

	if(IsBombTicking(this, prev))
		DMAudio.PlayOneShot(m_audioEntityId, SOUND_CAR_BOMB_TICK, 0.0f);

	if (m_nBombTimer == 0){
		if(FindPlayerVehicle() != this && m_pBlowUpEntity == FindPlayerPed())
			CWorld::Players[CWorld::PlayerInFocus].AwardMoneyForExplosion(this);
		BlowUpCar(m_pBlowUpEntity);
	}
}
