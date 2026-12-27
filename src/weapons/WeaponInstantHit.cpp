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
static bool
Find3rdPersonCamTargetVectorFromCachedVectors(float dist, CVector pos, CVector& source, CVector& target, CVector camSource, CVector camFront, CVector camUp)
{
	if (CPad::GetPad(0)->GetLookBehindForPed()) {
		source = pos;
		target = dist * FindPlayerPed()->GetForward() + source;
		return false;
	} else {
		float angleX = DEGTORAD((TheCamera.m_f3rdPersonCHairMultX - 0.5f) * 1.8f * 0.5f * TheCamera.Cams[TheCamera.ActiveCam].FOV * CDraw::GetAspectRatio());
		float angleY = DEGTORAD((0.5f - TheCamera.m_f3rdPersonCHairMultY) * 1.8f * 0.5f * TheCamera.Cams[TheCamera.ActiveCam].FOV);
		source = camSource;
		target = camFront;
		target += camUp * Tan(angleY);
		target += CrossProduct(camFront, camUp) * Tan(angleX);
		target.Normalise();
		source += DotProduct(pos - source, target) * target;
		target = dist * target + source;
		return true;
	}
}
#endif

static bool
IsLeaderOfShooter(CEntity *shooter, CEntity *victim)
{
	return victim && shooter->IsPed() && victim == ((CPed*)shooter)->m_leader;
}

static void
ShowUziShot(CWeapon *weapon, CEntity *shooter, CVector *fireSource, CVector2D &ahead, const CVector &vel, bool shooterMoving)
{
	CPointLights::AddLight(CPointLights::LIGHT_POINT,
			*fireSource, CVector(0.0f, 0.0f, 0.0f), 5.0f,
			1.0f, 0.8f, 0.0f, CPointLights::FOG_NONE, false);

	CVector gunflashPos = *fireSource;

	if ( shooterMoving )
		gunflashPos += CVector(1.5f*vel.x, 1.5f*vel.y, 0.0f);

	CParticle::AddParticle(PARTICLE_GUNFLASH_NOANIM, gunflashPos, CVector(0.0f, 0.0f, 0.0f), nil, 0.07f);
	gunflashPos += CVector(0.06f*ahead.x, 0.06f*ahead.y, 0.0f);
	CParticle::AddParticle(PARTICLE_GUNFLASH_NOANIM, gunflashPos, CVector(0.0f, 0.0f, 0.0f), nil, 0.05f);
	gunflashPos += CVector(0.04f*ahead.x, 0.04f*ahead.y, 0.0f);
	CParticle::AddParticle(PARTICLE_GUNFLASH_NOANIM, gunflashPos, CVector(0.0f, 0.0f, 0.0f), nil, 0.04f);
	gunflashPos += CVector(0.04f*ahead.x, 0.04f*ahead.y, 0.0f);
	CParticle::AddParticle(PARTICLE_GUNFLASH_NOANIM, gunflashPos, CVector(0.0f, 0.0f, 0.0f), nil, 0.03f);
	gunflashPos += CVector(0.03f*ahead.x, 0.03f*ahead.y, 0.0f);
	CParticle::AddParticle(PARTICLE_GUNFLASH_NOANIM, gunflashPos, CVector(0.0f, 0.0f, 0.0f), nil, 0.03f);
	gunflashPos += CVector(0.03f*ahead.x, 0.03f*ahead.y, 0.0f);
	CParticle::AddParticle(PARTICLE_GUNFLASH_NOANIM, gunflashPos, CVector(0.0f, 0.0f, 0.0f), nil, 0.02f);
	gunflashPos += CVector(0.02f*ahead.x, 0.02f*ahead.y, 0.0f);
	CParticle::AddParticle(PARTICLE_GUNFLASH_NOANIM, gunflashPos, CVector(0.0f, 0.0f, 0.0f), nil, 0.01f);

	CVector gunsmokePos = *fireSource;
	float rnd = CGeneral::GetRandomNumberInRange(0.05f, 0.25f);
	CParticle::AddParticle(PARTICLE_GUNSMOKE2, gunsmokePos, CVector(ahead.x*rnd, ahead.y*rnd, 0.0f));

	CVector gunshellPos = *fireSource;
	gunshellPos -= CVector(0.2f*ahead.x, 0.2f*ahead.y, 0.0f);
	CVector dir = CrossProduct(CVector(ahead.x, ahead.y, 0.0f), CVector(0.0f, 0.0f, 5.0f));
	dir.Normalise2D();
	weapon->AddGunshell(shooter, gunshellPos, CVector2D(dir.x, dir.y), 0.015f);
}

static void
ShowColtShot(CWeapon *weapon, CEntity *shooter, CVector *fireSource, CVector2D &ahead, const CVector &vel, bool shooterMoving)
{
	CPointLights::AddLight(CPointLights::LIGHT_POINT,
			*fireSource, CVector(0.0f, 0.0f, 0.0f), 5.0f,
			1.0f, 0.8f, 0.0f, CPointLights::FOG_NONE, false);

	CVector gunflashPos = *fireSource;

	if ( shooterMoving )
		gunflashPos += CVector(1.5f*vel.x, 1.5f*vel.y, 0.0f);

	CParticle::AddParticle(PARTICLE_GUNFLASH_NOANIM, gunflashPos, CVector(0.0f, 0.0f, 0.0f), nil, 0.06f);
	gunflashPos += CVector(0.06f*ahead.x, 0.06f*ahead.y, 0.0f);
	CParticle::AddParticle(PARTICLE_GUNFLASH_NOANIM, gunflashPos, CVector(0.0f, 0.0f, 0.0f), nil, 0.04f);
	gunflashPos += CVector(0.04f*ahead.x, 0.04f*ahead.y, 0.0f);
	CParticle::AddParticle(PARTICLE_GUNFLASH_NOANIM, gunflashPos, CVector(0.0f, 0.0f, 0.0f), nil, 0.02f);

	CVector gunsmokePos = *fireSource;
	CParticle::AddParticle(PARTICLE_GUNSMOKE2, gunsmokePos, CVector(ahead.x*0.10f, ahead.y*0.10f, 0.0f), nil, 0.005f);
	CParticle::AddParticle(PARTICLE_GUNSMOKE2, gunsmokePos, CVector(ahead.x*0.15f, ahead.y*0.15f, 0.0f), nil, 0.015f);
	CParticle::AddParticle(PARTICLE_GUNSMOKE2, gunsmokePos, CVector(ahead.x*0.20f, ahead.y*0.20f, 0.0f), nil, 0.025f);

	CVector gunshellPos = *fireSource;
	gunshellPos -= CVector(0.2f*ahead.x, 0.2f*ahead.y, 0.0f);
	CVector dir = CrossProduct(CVector(ahead.x, ahead.y, 0.0f), CVector(0.0f, 0.0f, 5.0f));
	dir.Normalise2D();
	weapon->AddGunshell(shooter, gunshellPos, CVector2D(dir.x, dir.y), 0.015f);
}

static void
AimAtThreat(CEntity *shooter, CPed *shooterPed, CVector &target)
{
	CPed *threatAttack = (CPed*)shooterPed->m_pPointGunAt;
	if ( threatAttack->IsPed() )
	{
		threatAttack->m_pedIK.GetComponentPosition(target, PED_MID);
		threatAttack->ReactToPointGun(shooter);
	}
	else
		target = threatAttack->GetPosition();
}

static void
AimAlongGun(CPed *shooterPed, CWeaponInfo *info, CVector &target)
{
	target.x = info->m_fRange;
	target.y = 0.0f;
	target.z = 0.0f;

	shooterPed->TransformToNode(target, PED_HANDR);
}

static bool
IsAimedWithMouse(CEntity *shooter)
{
	return shooter == FindPlayerPed() && TheCamera.Cams[0].Using3rdPersonMouseCam();
}

static bool
PointsGunAtTarget(CPed *shooterPed)
{
	return shooterPed->m_pedIK.m_flags & CPedIK::GUN_POINTED_SUCCESSFULLY;
}

static void
AimAtFullRange(CVector *fireSource, CWeaponInfo *info, CVector &target)
{
	target -= *fireSource;
	target *= info->m_fRange / target.Magnitude();
	target += *fireSource;
}

static void
CountShotOfPlayer(CEntity *shooter, CVector *fireSource, CVector &target)
{
	if ( shooter == FindPlayerPed() )
	{
		CStats::InstantHitsFiredByPlayer++;
		if ( !(CTimer::GetFrameCounter() & 3) )
			CWeapon::MakePedsJumpAtShot((CPhysical*)shooter, fireSource, &target);
	}
}

static int32
FindSpeedOfSparks(eWeaponType weaponType)
{
	if ( weaponType == WEAPONTYPE_M16 )
		return 4;
	return 1;
}

static void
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

static void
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

static void
MissTargetALittle(CVector &target, int32 inaccuracy)
{
	target.x += CGeneral::GetRandomNumberInRange(-0.2f, 0.2f) * inaccuracy;
	target.y += CGeneral::GetRandomNumberInRange(-0.2f, 0.2f) * inaccuracy;
	target.z += CGeneral::GetRandomNumberInRange(-0.1f, 0.1f) * inaccuracy;
}

static bool
IsMovingOnBothAxes(const CVector &vel)
{
	return Abs(vel.x) > 0.0f && Abs(vel.y) > 0.0f;
}

static void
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

bool
CWeapon::FireInstantHit(CEntity *shooter, CVector *fireSource)
{
	ASSERT(shooter!=nil);
	ASSERT(fireSource!=nil);

	CWeaponInfo *info = GetInfo();

	CVector source, target;
	CColPoint point;
	CEntity *victim = nil;

	float heading = RADTODEG(shooter->GetForward().Heading());
	float angle   = DEGTORAD(heading);

	CVector2D ahead(-Sin(angle), Cos(angle));
	ahead.Normalise();

	CVector vel = ((CPed *)shooter)->m_vecMoveSpeed;
	int32 shooterMoving = false;
	if ( IsMovingOnBothAxes(vel) )
		shooterMoving = true;

	if ( shooter == FindPlayerPed() )
	{
		static float prev_heading = 0.0f;
		prev_heading = ((CPed*)shooter)->m_fRotationCur;
	}

	if ( shooter->IsPed() && ((CPed *)shooter)->m_pPointGunAt )
	{
		CPed *shooterPed = (CPed *)shooter;
		if ( PointsGunAtTarget(shooterPed) )
		{
			int32 accuracy   = shooterPed->m_wepAccuracy;
			int32 inaccuracy = 100-accuracy;

			if ( accuracy != 100 )
				FindPlayerPed();	//what ?

			AimAtThreat(shooter, shooterPed, target);

			AimAtFullRange(fireSource, info, target);

			if ( inaccuracy != 0 )
			{
				MissTargetALittle(target, inaccuracy);
			}

			CWorld::bIncludeDeadPeds = true;
			ProcessLineOfSight(*fireSource, target, point, victim, m_eWeaponType, shooter, true, true, true, true, true, true, false);
			CWorld::bIncludeDeadPeds = false;
		}
		else
		{
			AimAlongGun(shooterPed, info, target);

			ProcessLineOfSight(*fireSource, target, point, victim, m_eWeaponType, shooter, true, true, true, true, true, true, false);
		}
#ifdef FIX_BUGS
		// fix muzzleflash rotation
		heading = CGeneral::GetAngleBetweenPoints(fireSource->x, fireSource->y, target.x, target.y);
		angle = DEGTORAD(heading);

		ahead = CVector2D(-Sin(angle), Cos(angle));
		ahead.Normalise();
#endif
	}
	else if ( IsAimedWithMouse(shooter) )
	{
		CVector src, trgt;
#ifdef FREE_CAM
		if (CCamera::bFreeCam) {
			CPlayerPed *shooterPed = (CPlayerPed*)shooter;
			Find3rdPersonCamTargetVectorFromCachedVectors(info->m_fRange, *fireSource, src, trgt, shooterPed->m_cachedCamSource, shooterPed->m_cachedCamFront, shooterPed->m_cachedCamUp);
			if ((shooterPed->m_pedIK.m_flags & CPedIK::GUN_POINTED_SUCCESSFULLY) == 0) {
				trgt.x = info->m_fRange;
				trgt.y = 0.0f;
				trgt.z = 0.0f;

				shooterPed->TransformToNode(trgt, PED_HANDR);
			}
		} else
#endif
		{
			TheCamera.Find3rdPersonCamTargetVector(info->m_fRange, *fireSource, src, trgt);
		}

#ifdef FIX_BUGS
		// fix muzzleflash rotation
		heading = CGeneral::GetAngleBetweenPoints(src.x, src.y, trgt.x, trgt.y);
		angle = DEGTORAD(heading);

		ahead = CVector2D(-Sin(angle), Cos(angle));
		ahead.Normalise();
#endif

		CWorld::bIncludeDeadPeds = true;
		ProcessLineOfSight(src, trgt,point, victim, m_eWeaponType, shooter, true, true, true, true, true, true, false);
		CWorld::bIncludeDeadPeds = false;

		int32 rotSpeed = FindSpeedOfSparks(m_eWeaponType);

		CVector bulletPos;
		if ( CHeli::TestBulletCollision(&src, &trgt, &bulletPos, 4) )
		{
			for ( int32 i = 0; i < 16; i++ )
				CParticle::AddParticle(PARTICLE_SPARK, bulletPos, CVector(0.0f, 0.0f, 0.0f), nil, 0.0f, rotSpeed);
		}
	}
	else
	{
		AimStraightAhead(shooter, fireSource, info, target);

		if ( shooter->IsPed() )
			DoDoomAiming(shooter, fireSource, &target);

		ProcessLineOfSight(*fireSource, target, point, victim, m_eWeaponType, shooter, true, true, true, true, true, true, false);

		int32 rotSpeed = FindSpeedOfSparks(m_eWeaponType);

		CVector bulletPos;
		if ( CHeli::TestBulletCollision(fireSource, &target, &bulletPos, 4) )
		{
			for ( int32 i = 0; i < 16; i++ )
				CParticle::AddParticle(PARTICLE_SPARK, bulletPos, CVector(0.0f, 0.0f, 0.0f), nil, 0.0f, rotSpeed);
		}
	}

	if ( IsLeaderOfShooter(shooter, victim) )
		return false;

	CEventList::RegisterEvent(EVENT_GUNSHOT, EVENT_ENTITY_PED, shooter, (CPed *)shooter, 1000);

	CountShotOfPlayer(shooter, fireSource, target);

	switch ( m_eWeaponType )
	{
		case WEAPONTYPE_AK47:
		{
			static uint8 counter = 0;

			if ( !(++counter & 1) )
			{
				ShowShotOfAK47(this, shooter, fireSource, ahead);
			}

			break;
		}

		case WEAPONTYPE_M16:
		{
			static uint8 counter = 0;

			if ( !(++counter & 1) )
			{
				ShowShotOfM16(this, shooter, fireSource, ahead);
			}

			break;
		}

		case WEAPONTYPE_UZI:
		{
			ShowUziShot(this, shooter, fireSource, ahead, vel, shooterMoving);

			break;
		}

		case WEAPONTYPE_COLT45:
		{
			ShowColtShot(this, shooter, fireSource, ahead, vel, shooterMoving);

			break;
		}
		default: break;
	}

	DoBulletImpact(shooter, victim, fireSource, &target, &point, ahead);

	return true;
}

void
CWeapon::AddGunshell(CEntity *shooter, CVector const &source, CVector2D const &direction, float size)
{
	ASSERT(shooter!=nil);

	if ( shooter == nil)
		return;

	CVector dir(direction.x*0.05f, direction.y*0.05f, CGeneral::GetRandomNumberInRange(0.02f, 0.08f));

	static CVector prevEntityPosition(0.0f, 0.0f, 0.0f);
	CVector entityPosition = shooter->GetPosition();

	CVector diff = entityPosition - prevEntityPosition;

	if ( Abs(diff.x)+Abs(diff.y)+Abs(diff.z) > 1.5f )
	{
		prevEntityPosition = entityPosition;

		CParticle::AddParticle(PARTICLE_GUNSHELL_FIRST,
			source, dir, nil, size, CGeneral::GetRandomNumberInRange(-20.0f, 20.0f));
	}
	else
	{
		CParticle::AddParticle(PARTICLE_GUNSHELL,
			source, dir, nil, size, CGeneral::GetRandomNumberInRange(-20.0f, 20.0f));
	}
}
