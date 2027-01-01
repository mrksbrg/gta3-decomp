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

uint16 gReloadSampleTime[WEAPONTYPE_LAST_WEAPONTYPE] =
{
	0,			// UNARMED
	0,			// BASEBALLBAT
	250,		// COLT45
	400,		// UZI
	650,		// SHOTGUN
	300,		// AK47
	300,		// M16
	423,		// SNIPERRIFLE
	400,		// ROCKETLAUNCHER
	0,			// FLAMETHROWER
	0,			// MOLOTOV
	0,			// GRENADE
	0,			// DETONATOR
	0			// HELICANNON
};

CWeaponInfo *
CWeapon::GetInfo()
{
	CWeaponInfo *info = CWeaponInfo::GetWeaponInfo(m_eWeaponType);
	ASSERT(info!=nil);
	return info;
}

void
CWeapon::InitialiseWeapons(void)
{
	CWeaponInfo::Initialise();
	CShotInfo::Initialise();
	CExplosion::Initialise();
	CProjectileInfo::Initialise();
	CBulletInfo::Initialise();
}

void
CWeapon::ShutdownWeapons(void)
{
	CWeaponInfo::Shutdown();
	CShotInfo::Shutdown();
	CExplosion::Shutdown();
	CProjectileInfo::Shutdown();
	CBulletInfo::Shutdown();
}

void
CWeapon::UpdateWeapons(void)
{
	CShotInfo::Update();
	CExplosion::Update();
	CProjectileInfo::Update();
	CBulletInfo::Update();
}

void
CWeapon::Initialise(eWeaponType type, int32 ammo)
{
	m_eWeaponType = type;
	m_eWeaponState = WEAPONSTATE_READY;
	if (ammo > 99999)
		m_nAmmoTotal = 99999;
	else
		m_nAmmoTotal = ammo;
	m_nAmmoInClip = 0;
	Reload();
	m_nTimer = 0;
}

static void
FillClip(CWeapon *weapon, CWeaponInfo *info)
{
	if (weapon->m_nAmmoTotal >= info->m_nAmountofAmmunition)
		weapon->m_nAmmoInClip = info->m_nAmountofAmmunition;
	else
		weapon->m_nAmmoInClip = weapon->m_nAmmoTotal;
}

void
CWeapon::Reload(void)
{
	if (m_nAmmoTotal == 0)
		return;

	CWeaponInfo *info = GetInfo();

	FillClip(this, info);
}

static bool
HasJustPassed(uint32 timePassed)
{
	return CTimer::GetPreviousTimeInMilliseconds() < timePassed && CTimer::GetTimeInMilliseconds() >= timePassed;
}

static void
PlayShotgunReload(CWeapon *weapon, int32 audioEntity)
{
	if ( weapon->m_eWeaponType == WEAPONTYPE_SHOTGUN && AEHANDLE_IS_OK(audioEntity) )
	{
		uint32 timePassed = weapon->m_nTimer - gReloadSampleTime[WEAPONTYPE_SHOTGUN];
		if ( HasJustPassed(timePassed) )
			DMAudio.PlayOneShot(audioEntity, SOUND_WEAPON_RELOAD, 0.0f);
	}
}

static void
UpdateReloading(CWeapon *weapon, int32 audioEntity)
{
	if  ( AEHANDLE_IS_OK(audioEntity) && weapon->m_eWeaponType < WEAPONTYPE_LAST_WEAPONTYPE )
	{
		uint32 timePassed = weapon->m_nTimer - gReloadSampleTime[weapon->m_eWeaponType];
		if ( HasJustPassed(timePassed) )
			DMAudio.PlayOneShot(audioEntity, SOUND_WEAPON_RELOAD, 0.0f);
	}

	if ( CTimer::GetTimeInMilliseconds() > weapon->m_nTimer )
	{
		weapon->Reload();
		weapon->m_eWeaponState = WEAPONSTATE_READY;
	}
}

void
CWeapon::Update(int32 audioEntity)
{
	switch ( m_eWeaponState )
	{
		case WEAPONSTATE_MELEE_MADECONTACT:
		{
			m_eWeaponState = WEAPONSTATE_READY;
			break;
		}

		case WEAPONSTATE_FIRING:
		{
			PlayShotgunReload(this, audioEntity);

			if ( CTimer::GetTimeInMilliseconds() > m_nTimer )
			{
				if ( GetInfo()->m_eWeaponFire != WEAPON_FIRE_MELEE && m_nAmmoTotal == 0 )
					m_eWeaponState = WEAPONSTATE_OUT_OF_AMMO;
				else
					m_eWeaponState = WEAPONSTATE_READY;
			}

			break;
		}

		case WEAPONSTATE_RELOADING:
		{
			UpdateReloading(this, audioEntity);

			break;
		}
		default: break;
	}
}

bool
CWeapon::IsTypeMelee(void)
{
	return m_eWeaponType == WEAPONTYPE_UNARMED || m_eWeaponType == WEAPONTYPE_BASEBALLBAT;
}

bool
CWeapon::IsType2Handed(void)
{
	return m_eWeaponType >= WEAPONTYPE_SHOTGUN && m_eWeaponType <= WEAPONTYPE_FLAMETHROWER && m_eWeaponType != WEAPONTYPE_ROCKETLAUNCHER;
}

static bool
IsBuilding(CEntity *foundEnt)
{
	return foundEnt && foundEnt->IsBuilding();
}

static bool
IsJustBelow(float diff)
{
	return diff < 0.0f && diff > -3.0f;
}

bool
CWeapon::HitsGround(CEntity *holder, CVector *fireSource, CEntity *aimingTo)
{
	ASSERT(holder!=nil);
	ASSERT(aimingTo!=nil);

	if (!holder->IsPed() || !((CPed*)holder)->m_pSeekTarget)
		return false;

	CWeaponInfo *info = GetInfo();

	CVector adjustedOffset = info->m_vecFireOffset;
	adjustedOffset.z += 0.6f;

	CVector source, target;
	CEntity *foundEnt = nil;
	CColPoint foundCol;

	if (fireSource)
		source = *fireSource;
	else
		source = holder->GetMatrix() * adjustedOffset;

	CEntity *aimEntity = aimingTo ? aimingTo : ((CPed*)holder)->m_pSeekTarget;
	ASSERT(aimEntity!=nil);

	target = aimEntity->GetPosition();
	target.z += 0.6f;

	CWorld::ProcessLineOfSight(source, target, { &foundCol, &foundEnt, true, false, false, false, false, false }, false);
	if (IsBuilding(foundEnt)) {
		// That was supposed to be Magnitude, according to leftover code in assembly
		float diff = (foundCol.point.z - source.z);
		if (IsJustBelow(diff))
			return true;
	}

	return false;
}

static void
StartMoving(CObject *object)
{
	if ( object->GetIsStatic())
	{
		object->SetIsStatic(false);
		object->AddToMovingList();
	}
}

static void
ThrowUpwards(CObject *object, int32 mi)
{
	if ( MI_EXPLODINGBARREL == mi )
		object->m_vecMoveSpeed.z += 0.75f;
	else
		object->m_vecMoveSpeed.z += 0.45f;
}

static bool
ExplodesNow(CObject *object, int32 mi)
{
	return IsExplosiveThingModel(mi) && !object->bHasBeenDamaged;
}

void
CWeapon::BlowUpExplosiveThings(CEntity *thing)
{
#ifdef FIX_BUGS
	if ( thing && thing->IsObject() )
#else
	if ( thing )
#endif
	{
		CObject *object = (CObject*)thing;
		int32 mi = object->GetModelIndex();
		if ( ExplodesNow(object, mi) )
		{
			object->bHasBeenDamaged = true;

			CExplosion::AddExplosion({ object, FindPlayerPed() }, EXPLOSION_BARREL, object->GetPosition()+CVector(0.0f,0.0f,0.5f), 100);

			ThrowUpwards(object, mi);

			object->m_vecMoveSpeed.x += float((CGeneral::GetRandomNumber()&255) - 128) * 0.0002f;
			object->m_vecMoveSpeed.y += float((CGeneral::GetRandomNumber()&255) - 128) * 0.0002f;

			StartMoving(object);
		}
	}
}

bool
CWeapon::HasWeaponAmmoToBeUsed(void)
{
	switch (m_eWeaponType) {
		case WEAPONTYPE_UNARMED:
		case WEAPONTYPE_BASEBALLBAT:
			return true;
		default:
			return m_nAmmoTotal != 0;
	}
}

bool
CWeapon::ProcessLineOfSight(CVector const &point1, CVector const &point2, CColPoint &point, CEntity *&entity, eWeaponType type, CEntity *shooter, bool checkBuildings, bool checkVehicles, bool checkPeds, bool checkObjects, bool checkDummies, bool ignoreSeeThrough, bool ignoreSomeObjects)
{
	return CWorld::ProcessLineOfSight(point1, point2, { &point, &entity, checkBuildings, checkVehicles, checkPeds, checkObjects, checkDummies, ignoreSeeThrough }, ignoreSomeObjects);
}

#ifdef COMPATIBLE_SAVES
#define CopyFromBuf(buf, data) memcpy(&data, buf, sizeof(data)); SkipSaveBuf(buf, sizeof(data));
#define CopyToBuf(buf, data) memcpy(buf, &data, sizeof(data)); SkipSaveBuf(buf, sizeof(data));
void
CWeapon::Save(uint8*& buf)
{
	CopyToBuf(buf, m_eWeaponType);
	CopyToBuf(buf, m_eWeaponState);
	CopyToBuf(buf, m_nAmmoInClip);
	CopyToBuf(buf, m_nAmmoTotal);
	CopyToBuf(buf, m_nTimer);
	CopyToBuf(buf, m_bAddRotOffset);
	ZeroSaveBuf(buf, 3);
}

void
CWeapon::Load(uint8*& buf)
{
	CopyFromBuf(buf, m_eWeaponType);
	CopyFromBuf(buf, m_eWeaponState);
	CopyFromBuf(buf, m_nAmmoInClip);
	CopyFromBuf(buf, m_nAmmoTotal);
	CopyFromBuf(buf, m_nTimer);
	CopyFromBuf(buf, m_bAddRotOffset);
	SkipSaveBuf(buf, 3);
}

#undef CopyFromBuf
#undef CopyToBuf
#endif
