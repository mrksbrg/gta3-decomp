#include "common.h"
#include "General.h"
#include "Pools.h"
#include "HandlingMgr.h"
#include "CarCtrl.h"
#include "World.h"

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
IsProofAgainstBlast(CVehicle *vehicle, eWeaponType weaponType, bool &bFrightensDriver)
{
	switch (weaponType) {
	case WEAPONTYPE_ROCKETLAUNCHER:
	case WEAPONTYPE_MOLOTOV:
	case WEAPONTYPE_GRENADE:
	case WEAPONTYPE_EXPLOSION:
		if (vehicle->bExplosionProof)
			return true;
		bFrightensDriver = true;
		break;
	default:
		break;
	}
	return false;
}

struct tBulletWeapon
{
	eWeaponType weaponType;
};

static const tBulletWeapon aBulletWeapons[] = {
	{ WEAPONTYPE_COLT45 },
	{ WEAPONTYPE_UZI },
	{ WEAPONTYPE_SHOTGUN },
	{ WEAPONTYPE_AK47 },
	{ WEAPONTYPE_M16 },
	{ WEAPONTYPE_SNIPERRIFLE },
	{ WEAPONTYPE_TOTAL_INVENTORY_WEAPONS },
	{ WEAPONTYPE_UZI_DRIVEBY },
};

static bool
IsProofAgainstBullets(CVehicle *vehicle, eWeaponType weaponType, bool &bFrightensDriver)
{
	for (const tBulletWeapon &row : aBulletWeapons) {
		if (row.weaponType == weaponType) {
			if (vehicle->bBulletProof)
				return true;
			bFrightensDriver = true;
			return false;
		}
	}

	return IsProofAgainstBlast(vehicle, weaponType, bFrightensDriver);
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
	case WEAPONTYPE_FLAMETHROWER:
		if (vehicle->bFireProof)
			return true;
		break;
	case WEAPONTYPE_RAMMEDBYCAR:
		if (vehicle->bCollisionProof)
			return true;
		break;
	default:
		return IsProofAgainstBullets(vehicle, weaponType, bFrightensDriver);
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
