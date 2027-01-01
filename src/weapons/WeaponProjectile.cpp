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

#ifdef FREE_CAM
struct CachedAimOfThrow
{
	float dist;
	CVector pos;
	CVector camSource;
	CVector camFront;
	CVector camUp;
};

static bool
Find3rdPersonCamTargetVectorFromCachedVectors(const CachedAimOfThrow &aim, CVector& source, CVector& target)
{
	if (CPad::GetPad(0)->GetLookBehindForPed()) {
		source = aim.pos;
		target = aim.dist * FindPlayerPed()->GetForward() + source;
		return false;
	} else {
		float angleX = DEGTORAD((TheCamera.m_f3rdPersonCHairMultX - 0.5f) * 1.8f * 0.5f * TheCamera.Cams[TheCamera.ActiveCam].FOV * CDraw::GetAspectRatio());
		float angleY = DEGTORAD((0.5f - TheCamera.m_f3rdPersonCHairMultY) * 1.8f * 0.5f * TheCamera.Cams[TheCamera.ActiveCam].FOV);
		source = aim.camSource;
		target = aim.camFront;
		target += aim.camUp * Tan(angleY);
		target += CrossProduct(aim.camFront, aim.camUp) * Tan(angleX);
		target.Normalise();
		source += DotProduct(aim.pos - source, target) * target;
		target = aim.dist * target + source;
		return true;
	}
}
#endif

static bool
IsFirstPersonMode(int16 mode)
{
	return mode == CCam::MODE_M16_1STPERSON || mode == CCam::MODE_SNIPER || mode == CCam::MODE_ROCKETLAUNCHER;
}

static bool
CanAimRocket(int16 mode)
{
	return IsFirstPersonMode(mode)
		|| mode == CCam::MODE_M16_1STPERSON_RUNABOUT
		|| mode == CCam::MODE_SNIPER_RUNABOUT
		|| mode == CCam::MODE_ROCKETLAUNCHER_RUNABOUT;
}

static void
HandleBlockedProjectile(CWeapon *weapon, CEntity *shooter, CVector *fireSource, CVector &source)
{
	if ( weapon->m_eWeaponType != WEAPONTYPE_GRENADE )
		CProjectileInfo::RemoveNotAdd(shooter, weapon->m_eWeaponType, *fireSource);
	else
	{
		if ( shooter->IsPed() )
		{
			source    = shooter->GetPosition() - shooter->GetForward();
			source.z -= 0.4f;

			if ( !CWorld::TestSphereAgainstWorld(source, 0.5f, nil, { false, false, true, false, false, false }) )
				CProjectileInfo::AddProjectile(shooter, weapon->m_eWeaponType, source, 0.0f);
			else
				CProjectileInfo::RemoveNotAdd(shooter, weapon->m_eWeaponType, *fireSource);
		}
	}
}

static void
StartInFrontOfShooter(CEntity *shooter, CVector *fireSource)
{
	float dot = DotProduct(*fireSource-shooter->GetPosition(), shooter->GetForward());
	if ( dot < 0.3f )
		*fireSource += (0.3f-dot) * shooter->GetForward();
}

static void
ReachFurtherWhenAbove(CEntity *shooter, CVector &target)
{
	if ( target.z - shooter->GetPosition().z > 0.0f )
		target += 0.6f*shooter->GetForward();
}

bool
CWeapon::FireProjectile(CEntity *shooter, CVector *fireSource, float power)
{
	ASSERT(shooter!=nil);
	ASSERT(fireSource!=nil);

	CVector source, target;

	if ( m_eWeaponType == WEAPONTYPE_ROCKETLAUNCHER )
	{
		source = *fireSource;

		if ( shooter->IsPed() && ((CPed*)shooter)->IsPlayer() )
		{
			int16 mode = TheCamera.Cams[TheCamera.ActiveCam].Mode;
			if (!( CanAimRocket(mode)) )
			{
				return false;
			}

			*fireSource += TheCamera.Cams[TheCamera.ActiveCam].Front;
		}
		else
			*fireSource += shooter->GetForward();

		target = *fireSource;
	}
	else
	{
		StartInFrontOfShooter(shooter, fireSource);

		target = *fireSource;

		ReachFurtherWhenAbove(shooter, target);

		source = *fireSource - shooter->GetPosition();

		source = *fireSource - DotProduct(source, shooter->GetForward()) * shooter->GetForward();
	}

	if (CWorld::GetIsLineOfSightClear(source, target, { true, true, false, true, false, false, false })) {
		CProjectileInfo::AddProjectile(shooter, m_eWeaponType, *fireSource, power);
		return true;
	}

	HandleBlockedProjectile(this, shooter, fireSource, source);

	return true;
}

void
CWeapon::GenerateFlameThrowerParticles(CVector pos, CVector dir)
{
	dir *= 0.7f;
	CParticle::AddParticle(PARTICLE_FIREBALL, pos, dir);

	dir *= 0.7f;
	CParticle::AddParticle(PARTICLE_FIREBALL, pos, dir);

	dir *= 0.7f;
	CParticle::AddParticle(PARTICLE_FIREBALL, pos, dir);

	dir *= 0.7f;
	CParticle::AddParticle(PARTICLE_FIREBALL, pos, dir);

	dir *= 0.7f;
	CParticle::AddParticle(PARTICLE_FIREBALL, pos, dir);
}

bool
CWeapon::FireAreaEffect(CEntity *shooter, CVector *fireSource)
{
	ASSERT(shooter!=nil);
	ASSERT(fireSource!=nil);

	CWeaponInfo *info = GetInfo();

	float heading = RADTODEG(shooter->GetForward().Heading());

	CVector source;
	CVector target;
	CVector dir;

	if ( shooter == FindPlayerPed() && TheCamera.Cams[0].Using3rdPersonMouseCam() )
	{
#ifdef FREE_CAM
		if (CCamera::bFreeCam) {
			CPlayerPed *shooterPed = (CPlayerPed*)shooter;
			Find3rdPersonCamTargetVectorFromCachedVectors({ info->m_fRange, *fireSource, shooterPed->m_cachedCamSource, shooterPed->m_cachedCamFront, shooterPed->m_cachedCamUp }, source, target);
		}
		else
#endif
		{
			TheCamera.Find3rdPersonCamTargetVector(info->m_fRange, *fireSource, source, target);
		}
		float norm = (1.0f / info->m_fRange);
		dir = (target - source) * norm;
	}
	else
	{
		float angle = DEGTORAD(heading);
		dir         = CVector(-Sin(angle)*0.5f, Cos(angle)*0.5f, 0.0f);
		target      = *fireSource + dir;
	}

	CShotInfo::AddShot(shooter, m_eWeaponType, *fireSource, target);
	CWeapon::GenerateFlameThrowerParticles(*fireSource, dir);

	return true;
}
