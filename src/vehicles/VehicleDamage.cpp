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

#ifdef FIX_BUGS
// I think they meant that
#define DAMAGE_FLEE_IN_CAR_PROBABILITY_VALUE (MYRAND_MAX * 35 / 100)
#define DAMAGE_FLEE_ON_FOOT_PROBABILITY_VALUE (MYRAND_MAX * 70 / 100)
#else
#define DAMAGE_FLEE_IN_CAR_PROBABILITY_VALUE (35000)
#define DAMAGE_FLEE_ON_FOOT_PROBABILITY_VALUE (70000)
#endif

#define DAMAGE_HEALTH_TO_FLEE_ALWAYS (200.0f)
#define DAMAGE_HEALTH_TO_CATCH_FIRE (250.0f)

static void
MakeOccupantsFlee(CVehicle *veh)
{
	if (veh->pDriver) {
		veh->SetStatus(STATUS_ABANDONED);
		veh->pDriver->bFleeAfterExitingCar = true;
		veh->pDriver->SetObjective(OBJECTIVE_LEAVE_CAR, veh);
	}
	for (int i = 0; i < veh->m_nNumMaxPassengers; i++) {
		if (veh->pPassengers[i]) {
			veh->pPassengers[i]->bFleeAfterExitingCar = true;
			veh->pPassengers[i]->SetObjective(OBJECTIVE_LEAVE_CAR, veh);
		}
	}
}

static void
RememberWhoSetFire(CAutomobile *pThisCar, CEntity *damagedBy)
{
	pThisCar->m_pSetOnFireEntity = damagedBy;
	if (damagedBy)
		damagedBy->RegisterReference((CEntity**)&pThisCar->m_pSetOnFireEntity);
}

static void
SetEngineOnFire(CVehicle *veh, CEntity *damagedBy)
{
	CAutomobile* pThisCar = (CAutomobile*)veh;
	pThisCar->Damage.SetEngineStatus(ENGINE_STATUS_ON_FIRE);
	RememberWhoSetFire(pThisCar, damagedBy);
}

static bool
IsPoliceCarHitByPlayer(CVehicle *vehicle, CEntity *damagedBy)
{
	return vehicle->GetModelIndex() == MI_POLICE && damagedBy == FindPlayerPed() && damagedBy != nil && !vehicle->bHasBeenOwnedByPlayer;
}

static bool
IsScaredByShots(CVehicle *vehicle, bool bFrightensDriver)
{
	return bFrightensDriver && vehicle->m_randomSeed > DAMAGE_FLEE_ON_FOOT_PROBABILITY_VALUE;
}

static bool
DoesDriverFlee(CVehicle *vehicle, bool bFrightensDriver)
{
	return vehicle->m_fHealth < DAMAGE_HEALTH_TO_FLEE_ALWAYS ||
		IsScaredByShots(vehicle, bFrightensDriver);
}

static bool
IsNotPlayer(CEntity *entity)
{
	return entity != FindPlayerPed() && entity != FindPlayerVehicle();
}

static bool
IsProtectedFrom(CVehicle *vehicle, CEntity *damagedBy)
{
	return vehicle->bOnlyDamagedByPlayer && (IsNotPlayer(damagedBy));
}

static void
FleeIfDriving(CVehicle *vehicle)
{
	switch (vehicle->GetStatus()) {
	case STATUS_SIMPLE:
	case STATUS_PHYSICS:
		MakeOccupantsFlee(vehicle);
		break;
	default:
		break;
	}
}

static void
FleeInCar(CVehicle *vehicle)
{
	CCarCtrl::SwitchVehicleToRealPhysics(vehicle);
	vehicle->AutoPilot.m_nDrivingStyle = DRIVINGSTYLE_AVOID_CARS;
	vehicle->AutoPilot.m_nCruiseSpeed = GAME_SPEED_TO_CARAI_SPEED * vehicle->pHandling->Transmission.fMaxCruiseVelocity;
	vehicle->SetStatus(STATUS_PHYSICS);
}

static void
RememberWhoBlowsUp(CVehicle *vehicle, CEntity *damagedBy)
{
	vehicle->m_pBlowUpEntity = damagedBy;
	if (damagedBy)
		damagedBy->RegisterReference((CEntity**)&vehicle->m_pBlowUpEntity);
}

static void
BlowUpLater(CVehicle *vehicle, CEntity *damagedBy)
{
	vehicle->m_nBombTimer = 1000 + CGeneral::GetRandomNumber() & 0x7FF;
	RememberWhoBlowsUp(vehicle, damagedBy);
}

static bool
CatchesFireNow(CVehicle *vehicle, float oldHealth)
{
	return oldHealth >= DAMAGE_HEALTH_TO_CATCH_FIRE && vehicle->m_fHealth < DAMAGE_HEALTH_TO_CATCH_FIRE;
}

static bool
CanDriverFlee(CVehicle *vehicle, bool bFrightensDriver)
{
	return vehicle->VehicleCreatedBy == RANDOM_VEHICLE &&
		(DoesDriverFlee(vehicle, bFrightensDriver));
}

static void
ReactToDamage(CVehicle *vehicle, CEntity *damagedBy, float oldHealth, bool bFrightensDriver)
{
	if (CanDriverFlee(vehicle, bFrightensDriver)) {
		FleeIfDriving(vehicle);
	}
	if (CatchesFireNow(vehicle, oldHealth)) {
		if (vehicle->IsCar()) {
			SetEngineOnFire(vehicle, damagedBy);
		}
	}
}

static void
Explode(CVehicle *vehicle, CEntity *damagedBy, eWeaponType weaponType)
{
	if (weaponType == WEAPONTYPE_EXPLOSION) {
		// between 1000 and 3047. Also not very nice: can't be saved by respray or cheat
		BlowUpLater(vehicle, damagedBy);
	}
	else
		vehicle->BlowUpCar(damagedBy);
}

static bool
IsCruisingRandomly(CVehicle *vehicle)
{
	return vehicle->VehicleCreatedBy == RANDOM_VEHICLE && vehicle->pDriver &&
		(vehicle->GetStatus() == STATUS_SIMPLE || vehicle->GetStatus() == STATUS_PHYSICS) &&
		vehicle->AutoPilot.m_nCarMission == MISSION_CRUISE;
}

static bool
IsProofAgainst(CVehicle *vehicle, eWeaponType weaponType, bool &bFrightensDriver)
{
	switch (weaponType) {
	case WEAPONTYPE_UNARMED:
	case WEAPONTYPE_BASEBALLBAT:
		if (vehicle->bMeleeProof)
			return true;
		break;
	case WEAPONTYPE_COLT45:
	case WEAPONTYPE_UZI:
	case WEAPONTYPE_SHOTGUN:
	case WEAPONTYPE_AK47:
	case WEAPONTYPE_M16:
	case WEAPONTYPE_SNIPERRIFLE:
	case WEAPONTYPE_TOTAL_INVENTORY_WEAPONS:
	case WEAPONTYPE_UZI_DRIVEBY:
		if (vehicle->bBulletProof)
			return true;
		bFrightensDriver = true;
		break;
	case WEAPONTYPE_ROCKETLAUNCHER:
	case WEAPONTYPE_MOLOTOV:
	case WEAPONTYPE_GRENADE:
	case WEAPONTYPE_EXPLOSION:
		if (vehicle->bExplosionProof)
			return true;
		bFrightensDriver = true;
		break;
	case WEAPONTYPE_FLAMETHROWER:
		if (vehicle->bFireProof)
			return true;
		break;
	case WEAPONTYPE_RAMMEDBYCAR:
		if (vehicle->bCollisionProof)
			return true;
		break;
	default:
		break;
	}
	return false;
}

static void
FleeIfCruising(CVehicle *vehicle)
{
	if (IsCruisingRandomly(vehicle)) {
		if (vehicle->m_randomSeed < DAMAGE_FLEE_IN_CAR_PROBABILITY_VALUE) {
			FleeInCar(vehicle);
		}
	}
}

static bool
CannotBeDamagedBy(CVehicle *vehicle, CEntity *damagedBy)
{
	if (!vehicle->bCanBeDamaged)
		return true;
	if (IsProtectedFrom(vehicle, damagedBy))
		return true;
	return false;
}

void
CVehicle::InflictDamage(CEntity* damagedBy, eWeaponType weaponType, float damage)
{
	if (CannotBeDamagedBy(this, damagedBy))
		return;
	bool bFrightensDriver = false;
	if (IsProofAgainst(this, weaponType, bFrightensDriver))
		return;
	if (m_fHealth > 0.0f) {
		FleeIfCruising(this);
		m_nLastWeaponDamage = weaponType;
		float oldHealth = m_fHealth;
		if (m_fHealth > damage) {
			m_fHealth -= damage;
			ReactToDamage(this, damagedBy, oldHealth, bFrightensDriver);
		}
		else {
			m_fHealth = 0.0f;
			Explode(this, damagedBy, weaponType);
		}
	}
#ifdef FIX_BUGS // removing dumb case when shooting police car in player's own garage gives wanted level
	if (IsPoliceCarHitByPlayer(this, damagedBy))
#else
	if (GetModelIndex() == MI_POLICE && damagedBy == FindPlayerPed())
#endif
		FindPlayerPed()->SetWantedLevelNoDrop(1);
}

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
