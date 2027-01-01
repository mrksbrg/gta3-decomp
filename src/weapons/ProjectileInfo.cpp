#include "common.h"

#include "Camera.h"
#include "General.h"
#include "Heli.h"
#include "ModelIndices.h"
#include "Particle.h"
#include "Ped.h"
#include "Plane.h"
#include "ProjectileInfo.h"
#include "Projectile.h"
#include "Explosion.h"
#include "Weapon.h"
#include "World.h"

#ifdef SQUEEZE_PERFORMANCE
uint32 projectileInUse;
#endif

CProjectileInfo gaProjectileInfo[NUM_PROJECTILES];
CProjectile *CProjectileInfo::ms_apProjectile[NUM_PROJECTILES];

void
CProjectileInfo::Initialise()
{
	debug("Initialising CProjectileInfo...\n");

	for (int i = 0; i < ARRAY_SIZE(ms_apProjectile); i++) {
		ms_apProjectile[i] = nil;
		gaProjectileInfo[i].m_eWeaponType = WEAPONTYPE_GRENADE;
		gaProjectileInfo[i].m_pSource = nil;
		gaProjectileInfo[i].m_nExplosionTime = 0;
		gaProjectileInfo[i].m_bInUse = false;
	}

	debug("CProjectileInfo ready\n");

#ifdef SQUEEZE_PERFORMANCE
	projectileInUse = 0;
#endif
}

void
CProjectileInfo::Shutdown()
{
	debug("Shutting down CProjectileInfo...\n");
	debug("CProjectileInfo shut down\n");
}

CProjectileInfo*
CProjectileInfo::GetProjectileInfo(int32 id)
{
	return &gaProjectileInfo[id];
}

void
CProjectileInfo::RemoveProjectile(CProjectileInfo *info, CProjectile *projectile)
{
	RemoveNotAdd(info->m_pSource, info->m_eWeaponType, projectile->GetPosition());
#ifdef SQUEEZE_PERFORMANCE
	projectileInUse--;
#endif

	info->m_bInUse = false;
	CWorld::Remove(projectile);
	delete projectile;
}

void
CProjectileInfo::RemoveNotAdd(CEntity *entity, eWeaponType weaponType, CVector pos)
{
	switch (weaponType)
	{
	case WEAPONTYPE_GRENADE:
		CExplosion::AddExplosion({ nil, entity }, EXPLOSION_GRENADE, pos, 0);
		break;
	case WEAPONTYPE_MOLOTOV:
		CExplosion::AddExplosion({ nil, entity }, EXPLOSION_MOLOTOV, pos, 0);
		break;
	case WEAPONTYPE_ROCKETLAUNCHER:
		CExplosion::AddExplosion({ nil, entity }, EXPLOSION_ROCKET, pos, 0);
		break;
	default: break;
	}
}

static bool
IsPedGone(CPed *ped)
{
	return ped != nil && ped->IsPed() && !ped->IsPointerValid();
}

static bool
HitsAircraft(CVector &pos)
{
	return CHeli::TestRocketCollision(&pos) || CPlane::TestRocketCollision(&pos);
}

static bool
HasProjectileHit(CVector &pos, int i)
{
	return CProjectileInfo::ms_apProjectile[i]->bHasCollided
		|| !CWorld::GetIsLineOfSightClear(gaProjectileInfo[i].m_vecPos, pos, { true, true, true, true, false, false, false })
		|| gaProjectileInfo[i].m_eWeaponType == WEAPONTYPE_ROCKETLAUNCHER && (HitsAircraft(pos));
}

static void
ForgetPedThatIsGone(CPed *ped, int i)
{
	if (IsPedGone(ped))
		gaProjectileInfo[i].m_pSource = nil;
}

static void
AddRocketSmoke(int i)
{
	if (gaProjectileInfo[i].m_eWeaponType == WEAPONTYPE_ROCKETLAUNCHER) {
		CParticle::AddParticle(PARTICLE_SMOKE, CProjectileInfo::ms_apProjectile[i]->GetPosition(), CVector(0.0f, 0.0f, 0.0f));
	}
}

static void
FlyRocket(int i)
{
	CVector pos = CProjectileInfo::ms_apProjectile[i]->GetPosition();
	CWorld::pIgnoreEntity = CProjectileInfo::ms_apProjectile[i];
	if (HasProjectileHit(pos, i)) {
		CProjectileInfo::RemoveProjectile(&gaProjectileInfo[i], CProjectileInfo::ms_apProjectile[i]);
	}
	CWorld::pIgnoreEntity = nil;
}

static void
FlyUntilHit(int i)
{
	if (gaProjectileInfo[i].m_eWeaponType == WEAPONTYPE_ROCKETLAUNCHER) {
		FlyRocket(i);
	} else if (gaProjectileInfo[i].m_eWeaponType == WEAPONTYPE_MOLOTOV) {
		CVector pos = CProjectileInfo::ms_apProjectile[i]->GetPosition();
		CWorld::pIgnoreEntity = CProjectileInfo::ms_apProjectile[i];

		if (gaProjectileInfo[i].m_pSource == nil 
			|| ((gaProjectileInfo[i].m_vecPos - gaProjectileInfo[i].m_pSource->GetPosition()).MagnitudeSqr() >= 2.0f))
		{
			if (HasProjectileHit(pos, i)) {
				CProjectileInfo::RemoveProjectile(&gaProjectileInfo[i], CProjectileInfo::ms_apProjectile[i]);
			}
		}
		CWorld::pIgnoreEntity = nil;
	}
}

void
CProjectileInfo::Update()
{
#ifdef SQUEEZE_PERFORMANCE
	if (projectileInUse == 0)
		return;
#endif

	for (int i = 0; i < ARRAY_SIZE(gaProjectileInfo); i++) {
		if (!gaProjectileInfo[i].m_bInUse) continue;

		CPed *ped = (CPed*)gaProjectileInfo[i].m_pSource;
		ForgetPedThatIsGone(ped, i);

		if (ms_apProjectile[i] == nil) {
#ifdef SQUEEZE_PERFORMANCE
			projectileInUse--;
#endif

			gaProjectileInfo[i].m_bInUse = false;
			continue;
		}

		AddRocketSmoke(i);

		if (CTimer::GetTimeInMilliseconds() <= gaProjectileInfo[i].m_nExplosionTime) {
			FlyUntilHit(i);
		} else {
			RemoveProjectile(&gaProjectileInfo[i], ms_apProjectile[i]);
		}

		gaProjectileInfo[i].m_vecPos = ms_apProjectile[i]->GetPosition();
	}
}

static bool
IsOfExplosiveKind(int i)
{
	return gaProjectileInfo[i].m_eWeaponType == WEAPONTYPE_ROCKETLAUNCHER ||
	       gaProjectileInfo[i].m_eWeaponType == WEAPONTYPE_MOLOTOV ||
	       gaProjectileInfo[i].m_eWeaponType == WEAPONTYPE_GRENADE;
}

static void
DeleteProjectile(int i)
{
	gaProjectileInfo[i].m_bInUse = false;
	CWorld::Remove(CProjectileInfo::ms_apProjectile[i]);
	delete CProjectileInfo::ms_apProjectile[i];
}

struct ValueInRange
{
	float value;
	float min;
	float max;
};

static bool
IsBetween(const ValueInRange &checked)
{
	return checked.value >= checked.min && checked.value <= checked.max;
}

static bool
IsInsideArea(const CVector &pos, const ProjectileArea &area)
{
	return IsBetween({ pos.x, area.x1, area.x2 }) && IsBetween({ pos.y, area.y1, area.y2 }) && IsBetween({ pos.z, area.z1, area.z2 });
}

static void
RemoveProjectileIfAsked(int i, bool remove)
{
	if (remove) {
#ifdef SQUEEZE_PERFORMANCE
		projectileInUse--;
#endif

		DeleteProjectile(i);
	}
}

bool
CProjectileInfo::IsProjectileInRange(const ProjectileArea &area, bool remove)
{
	bool result = false;
	for (int i = 0; i < ARRAY_SIZE(ms_apProjectile); i++) {
		if (!gaProjectileInfo[i].m_bInUse)
			continue;

		if (!IsOfExplosiveKind(i))
			continue;

		const CVector &pos = ms_apProjectile[i]->GetPosition();
		if (!(IsInsideArea(pos, area)))
			continue;

		result = true;
		RemoveProjectileIfAsked(i, remove);
	}
	return result;
}

void
CProjectileInfo::RemoveAllProjectiles()
{
#ifdef SQUEEZE_PERFORMANCE
	if (projectileInUse == 0)
		return;
#endif

	for (int i = 0; i < ARRAY_SIZE(ms_apProjectile); i++) {
		if (gaProjectileInfo[i].m_bInUse) {
#ifdef SQUEEZE_PERFORMANCE
			projectileInUse--;
#endif

			DeleteProjectile(i);
		}
	}
}

bool
CProjectileInfo::RemoveIfThisIsAProjectile(CObject *object)
{
#ifdef SQUEEZE_PERFORMANCE
	if (projectileInUse == 0)
		return false;
#endif

	int i = 0;
	while (ms_apProjectile[i++] != object) {
		if (i >= ARRAY_SIZE(ms_apProjectile))
			return false;
	}

#ifdef SQUEEZE_PERFORMANCE
	projectileInUse--;
#endif

	DeleteProjectile(i);
	ms_apProjectile[i] = nil;
	return true;
}
