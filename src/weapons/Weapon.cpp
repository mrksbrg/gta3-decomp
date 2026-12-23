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
RegisterShot(CWeapon *weapon, CEntity *shooter)
{
	bool isPlayer = false;

	if (shooter->IsPed())
	{
		CPed* shooterPed = (CPed*)shooter;

		shooterPed->bIsShooting = true;

		if (shooterPed->IsPlayer())
			isPlayer = true;

		DMAudio.PlayOneShot(shooterPed->m_audioEntityId, SOUND_WEAPON_SHOT_FIRED, 0.0f);
	}

	if (weapon->m_nAmmoInClip > 0) weapon->m_nAmmoInClip--;
	if (UsesUpAmmo(weapon, isPlayer)) weapon->m_nAmmoTotal--;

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
		float distToTarget = (shooter->GetPosition() - ((CPed*)shooter)->m_pSeekTarget->GetPosition()).Magnitude();
		float power = Clamp((distToTarget-10.0f)*0.02f, 0.2f, 1.0f);

		fired = weapon->FireProjectile(shooter, source, power);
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

		switch ( m_eWeaponType )
		{
			case WEAPONTYPE_SHOTGUN:
			{
				fired = FireShotgun(shooter, source);

				break;
			}

			case WEAPONTYPE_COLT45:
			case WEAPONTYPE_UZI:
			case WEAPONTYPE_AK47:
			{
				fired = FireInstantHit(shooter, source);

				break;
			}

			case WEAPONTYPE_SNIPERRIFLE:
			{
				fired = FireSniper(shooter);

				break;
			}

			case WEAPONTYPE_M16:
			{
				FireM16(this, shooter, source, fired);

				break;
			}

			case WEAPONTYPE_ROCKETLAUNCHER:
			{
				FireAtSeekTarget(this, shooter, source, fired);

				break;
			}

			case WEAPONTYPE_MOLOTOV:
			case WEAPONTYPE_GRENADE:
			{
				ThrowProjectile(this, shooter, source, fired);

				break;
			}

			case WEAPONTYPE_FLAMETHROWER:
			{
				fired = FireAreaEffect(shooter, source);

				break;
			}

			case WEAPONTYPE_DETONATOR:
			{
				CWorld::UseDetonator(shooter);
				m_nAmmoTotal  = 1;
				m_nAmmoInClip = m_nAmmoTotal;
				fired = true;

				break;
			}

			case WEAPONTYPE_HELICANNON:
			{
				FireHeliCannon(this, shooter, source, fired);

				break;
			}

			default:
			{
				debug("Unknown weapon type, Weapon.cpp");
				break;
			}
		}

		if (fired)
		{
			RegisterShot(this, shooter);

			if (m_nAmmoInClip == 0)
			{
				if (m_nAmmoTotal == 0)
					return true;

				m_eWeaponState = WEAPONSTATE_RELOADING;
				m_nTimer = CTimer::GetTimeInMilliseconds() + GetInfo()->m_nReload;

				if (shooter == FindPlayerPed())
				{
					if (CWorld::Players[CWorld::PlayerInFocus].m_bFastReload)
						m_nTimer = CTimer::GetTimeInMilliseconds() + GetInfo()->m_nReload / 4;
				}

				return true;
			}

			CountShotOfPlayer(this, shooter);
		}
	}
	else
	{
		StartMelee(this, shooter, source);
	}

	if ( m_eWeaponType == WEAPONTYPE_UNARMED || m_eWeaponType == WEAPONTYPE_BASEBALLBAT )
		return true;
	else
		return fired;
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
DivesFromShot(CPed *ped)
{
	return ped != FindPlayerPed() && !((uint8)(ped->m_randomSeed ^ CGeneral::GetRandomNumber()) & 31);
}

static void
MaybeDiveFromShot(CPed *ped, CPhysical *shooter)
{
	if ( DivesFromShot(ped) )
		ped->SetEvasiveDive(shooter, 1);
}

static bool
IsAtShotHeight(CPed *ped, float minz, float maxz)
{
	return ped->GetPosition().z > minz && ped->GetPosition().z < maxz;
}

void
CWeapon::MakePedsJumpAtShot(CPhysical *shooter, CVector *source, CVector *target)
{
	ASSERT(shooter!=nil);
	ASSERT(source!=nil);
	ASSERT(target!=nil);

	float minx = Min(source->x, target->x) - 2.0f;
	float maxx = Max(source->x, target->x) + 2.0f;
	float miny = Min(source->y, target->y) - 2.0f;
	float maxy = Max(source->y, target->y) + 2.0f;
	float minz = Min(source->z, target->z) - 2.0f;
	float maxz = Max(source->z, target->z) + 2.0f;

	for ( int32 i = CPools::GetPedPool()->GetSize() - 1; i >= 0; i--)
	{
		CPed *ped = CPools::GetPedPool()->GetSlot(i);

		if ( ped )
		{
			if (   ped->GetPosition().x > minx && ped->GetPosition().x < maxx
				&& ped->GetPosition().y > miny && ped->GetPosition().y < maxy
				&& IsAtShotHeight(ped, minz, maxz) )
			{
				MaybeDiveFromShot(ped, shooter);
			}
		}
	}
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

	CWorld::ProcessLineOfSight(source, target, foundCol, foundEnt, true, false, false, false, false, false, false);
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

			CExplosion::AddExplosion(object, FindPlayerPed(), EXPLOSION_BARREL, object->GetPosition()+CVector(0.0f,0.0f,0.5f), 100);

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
	return CWorld::ProcessLineOfSight(point1, point2, point, entity, checkBuildings, checkVehicles, checkPeds, checkObjects, checkDummies, ignoreSeeThrough, ignoreSomeObjects);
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
