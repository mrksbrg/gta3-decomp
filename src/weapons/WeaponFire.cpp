#include "common.h"
#include "Weapon.h"
#include "AnimBlendAssociation.h"
#include "AudioManager.h"
#include "BulletInfo.h"
#include "Camera.h"
#include "Coronas.h"
#include "DMAudio.h"
#include "Explosion.h"
#include "General.h"
#include "Glass.h"
#include "Heli.h"
#include "ModelIndices.h"
#include "Object.h"
#include "Pad.h"
#include "Particle.h"
#include "Ped.h"
#include "PointLights.h"
#include "Pools.h"
#include "ProjectileInfo.h"
#include "RpAnimBlend.h"
#include "ShotInfo.h"
#include "SpecialFX.h"
#include "Stats.h"
#include "TempColModels.h"
#include "Timer.h"
#include "Automobile.h"
#include "Boat.h"
#include "WaterLevel.h"
#include "WeaponInfo.h"
#include "World.h"
#include "SaveBuf.h"

static bool
IsPlayerInFirstPerson(CEntity *shooter)
{
	return (TheCamera.PlayerWeaponMode.Mode == CCam::MODE_HELICANNON_1STPERSON || TheCamera.PlayerWeaponMode.Mode == CCam::MODE_M16_1STPERSON )
		&& shooter == FindPlayerPed();
}

static bool
UsesUpAmmo(CWeapon *weapon, bool isPlayer)
{
	return weapon->m_nAmmoTotal > 0 && (weapon->m_nAmmoTotal < 25000 || isPlayer);
}

static bool
IsReadyFlamethrower(CWeapon *weapon)
{
	return weapon->m_eWeaponState == WEAPONSTATE_READY && weapon->m_eWeaponType == WEAPONTYPE_FLAMETHROWER;
}

static void
MarkPedAsShooting(CPed *shooterPed, bool &isPlayer)
{
	shooterPed->bIsShooting = true;

	if (shooterPed->IsPlayer())
		isPlayer = true;

	DMAudio.PlayOneShot(shooterPed->m_audioEntityId, SOUND_WEAPON_SHOT_FIRED, 0.0f);
}

static void
UseUpAmmo(CWeapon *weapon, bool isPlayer)
{
	if (weapon->m_nAmmoInClip > 0) weapon->m_nAmmoInClip--;
	if (UsesUpAmmo(weapon, isPlayer)) weapon->m_nAmmoTotal--;
}

static void
RegisterShot(CWeapon *weapon, CEntity *shooter)
{
	bool isPlayer = false;

	if (shooter->IsPed())
	{
		CPed* shooterPed = (CPed*)shooter;

		MarkPedAsShooting(shooterPed, isPlayer);
	}

	UseUpAmmo(weapon, isPlayer);

	if (IsReadyFlamethrower(weapon))
		DMAudio.PlayOneShot(((CPhysical*)shooter)->m_audioEntityId, SOUND_WEAPON_FLAMETHROWER_FIRE, 0.0f);

	weapon->m_eWeaponState = WEAPONSTATE_FIRING;
}

static bool
HasSeekTarget(CEntity *shooter)
{
	return shooter->IsPed() && ((CPed*)shooter)->m_pSeekTarget != nil;
}

static void
FireAtSeekTarget(CWeapon *weapon, CEntity *shooter, CVector *source, bool &fired)
{
	if ( HasSeekTarget(shooter) )
	{
		float distToTarget = (shooter->GetPosition() - ((CPed*)shooter)->m_pSeekTarget->GetPosition()).Magnitude();

		if ( distToTarget > 8.0f || ((CPed*)shooter)->IsPlayer() )
			fired = weapon->FireProjectile(shooter, source, 0.0f);
		else
			fired = false;
	}
	else
		fired = weapon->FireProjectile(shooter, source, 0.0f);
}

static void
ThrowAtSeekTarget(CWeapon *weapon, CEntity *shooter, CVector *source, bool &fired)
{
	float distToTarget = (shooter->GetPosition() - ((CPed*)shooter)->m_pSeekTarget->GetPosition()).Magnitude();
	float power = Clamp((distToTarget-10.0f)*0.02f, 0.2f, 1.0f);

	fired = weapon->FireProjectile(shooter, source, power);
}

static void
ThrowProjectile(CWeapon *weapon, CEntity *shooter, CVector *source, bool &fired)
{
	if ( shooter == FindPlayerPed() )
	{
		fired = weapon->FireProjectile(shooter, source, ((CPlayerPed*)shooter)->m_fAttackButtonCounter*0.0375f);
		if ( weapon->m_eWeaponType == WEAPONTYPE_GRENADE )
			CStats::KgsOfExplosivesUsed++;
	}
	else if ( HasSeekTarget(shooter) )
	{
		ThrowAtSeekTarget(weapon, shooter, source, fired);
	}
	else
		fired = weapon->FireProjectile(shooter, source, 0.3f);
}

static bool
IsPlayerAimingM16(CEntity *shooter)
{
	return TheCamera.PlayerWeaponMode.Mode == CCam::MODE_M16_1STPERSON && shooter == FindPlayerPed();
}

static void
FireM16(CWeapon *weapon, CEntity *shooter, CVector *source, bool &fired)
{
	if ( IsPlayerAimingM16(shooter) )
		fired = weapon->FireM16_1stPerson(shooter);
	else
		fired = weapon->FireInstantHit(shooter, source);
}

static void
StartMelee(CWeapon *weapon, CEntity *shooter, CVector *source)
{
	if ( weapon->m_eWeaponState != WEAPONSTATE_FIRING )
	{
		weapon->m_nTimer = CTimer::GetTimeInMilliseconds() + weapon->GetInfo()->m_nReload;
		weapon->m_eWeaponState = WEAPONSTATE_FIRING;
	}

	weapon->FireMelee(shooter, *source);
}

static void
CountShotOfPlayer(CWeapon *weapon, CEntity *shooter)
{
	weapon->m_nTimer = CTimer::GetTimeInMilliseconds() + 1000;
	if (shooter == FindPlayerPed())
		CStats::RoundsFiredByPlayer++;
}

static void
FireHeliCannon(CWeapon *weapon, CEntity *shooter, CVector *source, bool &fired)
{
	if ( IsPlayerInFirstPerson(shooter) )
	{
		fired = weapon->FireM16_1stPerson(shooter);
	}
	else
		fired = weapon->FireInstantHit(shooter, source);
}

static bool
CannotFire(CWeapon *weapon)
{
	return weapon->m_eWeaponState != WEAPONSTATE_READY && weapon->m_eWeaponState != WEAPONSTATE_FIRING;
}

static void
MoveSourceSideways(CEntity *shooter, CVector *source)
{
	float heading = RADTODEG(shooter->GetForward().Heading());
	float angle   = DEGTORAD(heading);
	(*source).x += -Sin(angle) * 0.15f;
	(*source).y +=  Cos(angle) * 0.15f;
}

static void
StartReload(CWeapon *weapon, CEntity *shooter)
{
	weapon->m_eWeaponState = WEAPONSTATE_RELOADING;
	weapon->m_nTimer = CTimer::GetTimeInMilliseconds() + weapon->GetInfo()->m_nReload;

	if (shooter == FindPlayerPed())
	{
		if (CWorld::Players[CWorld::PlayerInFocus].m_bFastReload)
			weapon->m_nTimer = CTimer::GetTimeInMilliseconds() + weapon->GetInfo()->m_nReload / 4;
	}
}

static void
SetOffDetonator(CWeapon *weapon, CEntity *shooter)
{
	CWorld::UseDetonator(shooter);
	weapon->m_nAmmoTotal  = 1;
	weapon->m_nAmmoInClip = weapon->m_nAmmoTotal;
}

static bool
HasToReload(CWeapon *weapon, CEntity *shooter)
{
	if (weapon->m_nAmmoInClip == 0)
	{
		if (weapon->m_nAmmoTotal == 0)
			return true;

		StartReload(weapon, shooter);

		return true;
	}
	return false;
}

static bool
EndsWithReload(CWeapon *weapon, CEntity *shooter, const bool &fired)
{
	if (fired)
	{
		RegisterShot(weapon, shooter);

		if (HasToReload(weapon, shooter))
			return true;

		CountShotOfPlayer(weapon, shooter);
	}
	return false;
}

static bool
IsFistOrBat(eWeaponType type)
{
	return type == WEAPONTYPE_UNARMED || type == WEAPONTYPE_BASEBALLBAT;
}

typedef void (*FireFunction)(CWeapon *weapon, CEntity *shooter, CVector *source, bool &fired);

struct AimedWeapon
{
	eWeaponType type;
	FireFunction fire;
};

static const AimedWeapon aAimedWeapons[] = {
	{ WEAPONTYPE_M16, FireM16 },
	{ WEAPONTYPE_ROCKETLAUNCHER, FireAtSeekTarget },
	{ WEAPONTYPE_MOLOTOV, ThrowProjectile },
	{ WEAPONTYPE_GRENADE, ThrowProjectile },
	{ WEAPONTYPE_HELICANNON, FireHeliCannon },
};

typedef bool (CWeapon::*FireMethod)(CEntity *shooter, CVector *fireSource);

struct PlainWeapon
{
	eWeaponType type;
	FireMethod fire;
};

static const PlainWeapon aPlainWeapons[] = {
	{ WEAPONTYPE_SHOTGUN, &CWeapon::FireShotgun },
	{ WEAPONTYPE_COLT45, &CWeapon::FireInstantHit },
	{ WEAPONTYPE_UZI, &CWeapon::FireInstantHit },
	{ WEAPONTYPE_AK47, &CWeapon::FireInstantHit },
	{ WEAPONTYPE_FLAMETHROWER, &CWeapon::FireAreaEffect },
};

static void
FirePlainWeapon(CWeapon *weapon, CEntity *shooter, CVector *source, bool &fired)
{
	for ( const PlainWeapon &plain : aPlainWeapons )
	{
		if ( plain.type == weapon->m_eWeaponType )
		{
			fired = (weapon->*plain.fire)(shooter, source);
			return;
		}
	}

	switch ( weapon->m_eWeaponType )
	{
		case WEAPONTYPE_SNIPERRIFLE:
		{
			fired = weapon->FireSniper(shooter);

			break;
		}

		case WEAPONTYPE_DETONATOR:
		{
			SetOffDetonator(weapon, shooter);
			fired = true;

			break;
		}

		default:
		{
			debug("Unknown weapon type, Weapon.cpp");
			break;
		}
	}
}

static void
FireByType(CWeapon *weapon, CEntity *shooter, CVector *source, bool &fired)
{
	for ( const AimedWeapon &aimed : aAimedWeapons )
	{
		if ( aimed.type == weapon->m_eWeaponType )
		{
			aimed.fire(weapon, shooter, source, fired);
			return;
		}
	}

	FirePlainWeapon(weapon, shooter, source, fired);
}

bool
CWeapon::Fire(CEntity *shooter, CVector *fireSource)
{
	ASSERT(shooter!=nil);

	CVector fireOffset(0.0f, 0.0f, 0.6f);
	CVector *source = fireSource;

	if (!fireSource)
	{
		fireOffset = shooter->GetMatrix() * fireOffset;
#ifdef FIX_BUGS
		static CVector tmp;
		tmp = fireOffset;
		source = &tmp;
#else
		source = &fireOffset;
#endif
		
	}
	if ( m_bAddRotOffset )
	{
		MoveSourceSideways(shooter, source);
	}

	if ( CannotFire(this) )
		return false;

	bool fired;

	if ( GetInfo()->m_eWeaponFire != WEAPON_FIRE_MELEE )
	{
		if ( m_nAmmoInClip <= 0 )
			return false;

		FireByType(this, shooter, source, fired);

		if (EndsWithReload(this, shooter, fired))
			return true;
	}
	else
	{
		StartMelee(this, shooter, source);
	}

	if ( IsFistOrBat(m_eWeaponType) )
		return true;
	else
		return fired;
}
