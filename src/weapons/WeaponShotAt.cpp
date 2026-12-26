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

static bool
IsBesideShotX(CPed *ped, float minx, float maxx)
{
	return ped->GetPosition().x > minx && ped->GetPosition().x < maxx;
}

static bool
IsBesideShotY(CPed *ped, float miny, float maxy)
{
	return ped->GetPosition().y > miny && ped->GetPosition().y < maxy;
}

// The strip along a shot in which people take fright, seen from above
struct ShotStrip
{
	float minx;
	float maxx;
	float miny;
	float maxy;
};

static bool
IsBesideShot(CPed *ped, const ShotStrip &strip)
{
	return IsBesideShotX(ped, strip.minx, strip.maxx)
		&& IsBesideShotY(ped, strip.miny, strip.maxy);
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
			if (   IsBesideShot(ped, { minx, maxx, miny, maxy })
				&& IsAtShotHeight(ped, minz, maxz) )
			{
				MaybeDiveFromShot(ped, shooter);
			}
		}
	}
}
