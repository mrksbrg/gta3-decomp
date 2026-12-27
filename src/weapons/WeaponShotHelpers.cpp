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
#include "WeaponShotHelpers.h"

static int32
FindSpeedOfSparks(eWeaponType weaponType)
{
	if ( weaponType == WEAPONTYPE_M16 )
		return 4;
	return 1;
}

void
ShowShotOfAK47(CWeapon *weapon, CEntity *shooter, CVector *fireSource, const CVector2D &ahead)
{
	CPointLights::AddLight(CPointLights::LIGHT_POINT,
		*fireSource, CVector(0.0f, 0.0f, 0.0f), 5.0f,
		1.0f, 0.8f, 0.0f, CPointLights::FOG_NONE, false);

	CVector gunflashPos = *fireSource;
	gunflashPos += CVector(0.06f*ahead.x, 0.06f*ahead.y, 0.0f);
	CParticle::AddParticle(PARTICLE_GUNFLASH_NOANIM, gunflashPos, CVector(0.0f, 0.0f, 0.0f), nil, 0.10f);
	gunflashPos += CVector(0.06f*ahead.x, 0.06f*ahead.y, 0.0f);
	CParticle::AddParticle(PARTICLE_GUNFLASH_NOANIM, gunflashPos, CVector(0.0f, 0.0f, 0.0f), nil, 0.08f);
	gunflashPos += CVector(0.05f*ahead.x, 0.05f*ahead.y, 0.0f);
	CParticle::AddParticle(PARTICLE_GUNFLASH_NOANIM, gunflashPos, CVector(0.0f, 0.0f, 0.0f), nil, 0.06f);
	gunflashPos += CVector(0.04f*ahead.x, 0.04f*ahead.y, 0.0f);
	CParticle::AddParticle(PARTICLE_GUNFLASH_NOANIM, gunflashPos, CVector(0.0f, 0.0f, 0.0f), nil, 0.04f);

	CVector gunsmokePos = *fireSource;
	float rnd = CGeneral::GetRandomNumberInRange(0.05f, 0.25f);
	CParticle::AddParticle(PARTICLE_GUNSMOKE2, gunsmokePos, CVector(ahead.x*rnd, ahead.y*rnd, 0.0f));

	CVector gunshellPos = *fireSource;
	gunshellPos -= CVector(0.5f*ahead.x, 0.5f*ahead.y, 0.0f);
	CVector dir = CrossProduct(CVector(ahead.x, ahead.y, 0.0f), CVector(0.0f, 0.0f, 5.0f));
	dir.Normalise2D();
	weapon->AddGunshell(shooter, gunshellPos, CVector2D(dir.x, dir.y), 0.018f);
}

void
ShowShotOfM16(CWeapon *weapon, CEntity *shooter, CVector *fireSource, const CVector2D &ahead)
{
	CPointLights::AddLight(CPointLights::LIGHT_POINT,
		*fireSource, CVector(0.0f, 0.0f, 0.0f), 5.0f,
		1.0f, 0.8f, 0.0f, CPointLights::FOG_NONE, false);

	CVector gunflashPos = *fireSource;
	CParticle::AddParticle(PARTICLE_GUNFLASH_NOANIM, gunflashPos, CVector(0.0f, 0.0f, 0.0f), nil, 0.08f);
	gunflashPos += CVector(0.06f*ahead.x, 0.06f*ahead.y, 0.0f);
	CParticle::AddParticle(PARTICLE_GUNFLASH_NOANIM, gunflashPos, CVector(0.0f, 0.0f, 0.0f), nil, 0.06f);
	gunflashPos += CVector(0.06f*ahead.x, 0.06f*ahead.y, 0.0f);
	CParticle::AddParticle(PARTICLE_GUNFLASH_NOANIM, gunflashPos, CVector(0.0f, 0.0f, 0.0f), nil, 0.06f);

	gunflashPos = *fireSource;
	gunflashPos += CVector(-0.1f*ahead.x, -0.1f*ahead.y, 0.0f);
	gunflashPos.z += 0.04f;
	CParticle::AddParticle(PARTICLE_GUNFLASH_NOANIM, gunflashPos, CVector(0.0f, 0.0f, 0.0f), nil, 0.04f);
	gunflashPos.z += 0.04f;
	CParticle::AddParticle(PARTICLE_GUNFLASH_NOANIM, gunflashPos, CVector(0.0f, 0.0f, 0.0f), nil, 0.02f);
	gunflashPos.z += 0.03f;
	CParticle::AddParticle(PARTICLE_GUNFLASH_NOANIM, gunflashPos, CVector(0.0f, 0.0f, 0.0f), nil, 0.02f);

	gunflashPos = *fireSource;
	gunflashPos += CVector(-0.1f*ahead.x, -0.1f*ahead.y, 0.0f);
	gunflashPos.z -= 0.04f;
	CParticle::AddParticle(PARTICLE_GUNFLASH_NOANIM, gunflashPos, CVector(0.0f, 0.0f, 0.0f), nil, 0.04f);
	gunflashPos.z -= 0.04f;
	CParticle::AddParticle(PARTICLE_GUNFLASH_NOANIM, gunflashPos, CVector(0.0f, 0.0f, 0.0f), nil, 0.02f);
	gunflashPos.z -= 0.03f;
	CParticle::AddParticle(PARTICLE_GUNFLASH_NOANIM, gunflashPos, CVector(0.0f, 0.0f, 0.0f), nil, 0.02f);

	CVector offset = CrossProduct(CVector(ahead.x, ahead.y, 0.0f), CVector(0.0f, 0.0f, 5.0f));
	offset.Normalise2D();

	gunflashPos = *fireSource;
	gunflashPos += CVector(-0.1f*ahead.x, -0.1f*ahead.y, 0.0f);
	gunflashPos += CVector(0.06f*offset.x, 0.06f*offset.y, 0.0f);
	CParticle::AddParticle(PARTICLE_GUNFLASH_NOANIM, gunflashPos, CVector(0.0f, 0.0f, 0.0f), nil, 0.04f);
	gunflashPos += CVector(0.04f*offset.x, 0.04f*offset.y, 0.0f);
	CParticle::AddParticle(PARTICLE_GUNFLASH_NOANIM, gunflashPos, CVector(0.0f, 0.0f, 0.0f), nil, 0.03f);
	gunflashPos += CVector(0.03f*offset.x, 0.03f*offset.y, 0.0f);
	CParticle::AddParticle(PARTICLE_GUNFLASH_NOANIM, gunflashPos, CVector(0.0f, 0.0f, 0.0f), nil, 0.02f);

	gunflashPos = *fireSource;
	gunflashPos += CVector(-0.1f*ahead.x, -0.1f*ahead.y, 0.0f);
	gunflashPos -= CVector(0.06f*offset.x, 0.06f*offset.y, 0.0f);
	CParticle::AddParticle(PARTICLE_GUNFLASH_NOANIM, gunflashPos, CVector(0.0f, 0.0f, 0.0f), nil, 0.04f);
	gunflashPos -= CVector(0.04f*offset.x, 0.04f*offset.y, 0.0f);
	CParticle::AddParticle(PARTICLE_GUNFLASH_NOANIM, gunflashPos, CVector(0.0f, 0.0f, 0.0f), nil, 0.03f);
	gunflashPos -= CVector(0.03f*offset.x, 0.03f*offset.y, 0.0f);
	CParticle::AddParticle(PARTICLE_GUNFLASH_NOANIM, gunflashPos, CVector(0.0f, 0.0f, 0.0f), nil, 0.02f);

	CVector gunsmokePos = *fireSource;
	float rnd = CGeneral::GetRandomNumberInRange(0.05f, 0.25f);
	CParticle::AddParticle(PARTICLE_GUNSMOKE2, gunsmokePos, CVector(ahead.x*rnd, ahead.y*rnd, 0.0f));

	CVector gunshellPos = *fireSource;
	gunshellPos -= CVector(0.65f*ahead.x, 0.65f*ahead.y, 0.0f);
	CVector dir = CrossProduct(CVector(ahead.x, ahead.y, 0.0f), CVector(0.0f, 0.0f, 5.0f));
	dir.Normalise2D();
	weapon->AddGunshell(shooter, gunshellPos, CVector2D(dir.x, dir.y), 0.02f);
}

void
MissTargetALittle(CVector &target, int32 inaccuracy)
{
	target.x += CGeneral::GetRandomNumberInRange(-0.2f, 0.2f) * inaccuracy;
	target.y += CGeneral::GetRandomNumberInRange(-0.2f, 0.2f) * inaccuracy;
	target.z += CGeneral::GetRandomNumberInRange(-0.1f, 0.1f) * inaccuracy;
}

bool
IsMovingOnBothAxes(const CVector &vel)
{
	return Abs(vel.x) > 0.0f && Abs(vel.y) > 0.0f;
}

void
AimStraightAhead(CEntity *shooter, CVector *fireSource, CWeaponInfo *info, CVector &target)
{
	float shooterHeading = RADTODEG(shooter->GetForward().Heading());
	float shooterAngle   = DEGTORAD(shooterHeading);

	CVector2D rotOffset(-Sin(shooterAngle), Cos(shooterAngle));
	rotOffset.Normalise();

	target   = *fireSource;
	target.x += rotOffset.x * info->m_fRange;
	target.y += rotOffset.y * info->m_fRange;
}

void
MakeSparksOnHeli(eWeaponType weaponType, CVector *source, CVector *target)
{
	int32 rotSpeed = FindSpeedOfSparks(weaponType);

	CVector bulletPos;
	if ( CHeli::TestBulletCollision(source, target, &bulletPos, 4) )
	{
		for ( int32 i = 0; i < 16; i++ )
			CParticle::AddParticle(PARTICLE_SPARK, bulletPos, CVector(0.0f, 0.0f, 0.0f), nil, 0.0f, rotSpeed);
	}
}
