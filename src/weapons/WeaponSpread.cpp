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
struct CachedAimOfSpread
{
	float dist;
	CVector pos;
	CVector camSource;
	CVector camFront;
	CVector camUp;
};

static bool
Find3rdPersonCamTargetVectorFromCachedVectors(const CachedAimOfSpread &aim, CVector& source, CVector& target)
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

static void
PushObjectWithShot(CEntity *victim, CColPoint &point)
{
	CObject *victimObject = (CObject *)victim;

	if ( !victimObject->bInfiniteMass )
	{
		if ( victimObject->GetIsStatic() && victimObject->m_fUprootLimit <= 0.0f )
		{
			victimObject->SetIsStatic(false);
			victimObject->AddToMovingList();
		}

		if ( !victimObject->GetIsStatic())
		{
			CVector moveForce = point.normal*-5.0f;
			victimObject->ApplyMoveForce(moveForce.x, moveForce.y, moveForce.z);
		}
	}
}

static bool
IsHitByShotgun(CEntity *shooter, CPed *victimPed, CColPoint &point, CEntity *victim)
{
	return !victimPed->OnGround() && victim != shooter && victimPed->DoesLOSBulletHitPed(point);
}

static void
AddShotgunFlashAndSmoke(CVector *fireSource, const CVector2D &rotOffset)
{
	CVector gunflashPos = *fireSource;
	gunflashPos += CVector(rotOffset.x*0.1f, rotOffset.y*0.1f, 0.0f);
	CParticle::AddParticle(PARTICLE_GUNFLASH, gunflashPos, CVector(0.0f, 0.0f, 0.0f), nil, 0.0f);
	gunflashPos += CVector(rotOffset.x*0.1f, rotOffset.y*0.1f, 0.0f);
	CParticle::AddParticle(PARTICLE_GUNFLASH, gunflashPos, CVector(0.0f, 0.0f, 0.0f), nil, 0.15f);
	gunflashPos += CVector(rotOffset.x*0.1f, rotOffset.y*0.1f, 0.0f);
	CParticle::AddParticle(PARTICLE_GUNFLASH, gunflashPos, CVector(0.0f, 0.0f, 0.0f), nil, 0.2f);
	CParticle::AddParticle(PARTICLE_GUNFLASH, *fireSource, CVector(0.0f, 0.0f, 0.0f), nil, 0.0f);

	CVector gunsmokePos = *fireSource;
	CParticle::AddParticle(PARTICLE_GUNSMOKE2, gunsmokePos, CVector(rotOffset.x*0.10f, rotOffset.y*0.10f, 0.0f), nil, 0.1f);
	CParticle::AddParticle(PARTICLE_GUNSMOKE2, gunsmokePos, CVector(rotOffset.x*0.15f, rotOffset.y*0.15f, 0.0f), nil, 0.1f);
	CParticle::AddParticle(PARTICLE_GUNSMOKE2, gunsmokePos, CVector(rotOffset.x*0.20f, rotOffset.y*0.20f, 0.0f), nil, 0.1f);
	CParticle::AddParticle(PARTICLE_GUNSMOKE2, gunsmokePos, CVector(rotOffset.x*0.25f, rotOffset.y*0.25f, 0.0f), nil, 0.1f);
}

static void
ShowShot(CEntity *shooter, CVector *fireSource)
{
	float heading = RADTODEG(shooter->GetForward().Heading());
	float angle   = DEGTORAD(heading);

	CVector2D rotOffset(-Sin(angle), Cos(angle));
	rotOffset.Normalise();

	AddShotgunFlashAndSmoke(fireSource, rotOffset);

	CEventList::RegisterEvent(EVENT_GUNSHOT, { EVENT_ENTITY_PED, shooter }, (CPed*)shooter, 1000);

	CPointLights::AddLight(CPointLights::LIGHT_POINT, *fireSource, CVector(0.0, 0.0, 0.0), 5.0f,
							1.0f, 0.8f, 0.0f, CPointLights::FOG_NONE, false);
}

static float
FindShooterAngle(CEntity *shooter, CVector *fireSource)
{
	float shooterAngle;

	if ( shooter->IsPed() && ((CPed*)shooter)->m_pPointGunAt != nil )
	{
		CEntity *threatAttack = ((CPed*)shooter)->m_pPointGunAt;
		shooterAngle = CGeneral::GetAngleBetweenPoints(threatAttack->GetPosition().x, threatAttack->GetPosition().y,
														(*fireSource).x, (*fireSource).y);
	}
	else
		shooterAngle = RADTODEG(shooter->GetForward().Heading());
	return shooterAngle;
}

struct AimedShot
{
	CVector *fireSource;
	CWeaponInfo *info;
};

static void
AimUpOrDown(CWeapon *weapon, CEntity *shooter, const AimedShot &shot, CVector &target)
{
	CPed *shooterPed = (CPed *)shooter;

	if ( shooterPed->m_pPointGunAt == nil )
		weapon->DoDoomAiming(shooter, shot.fireSource, &target);
	else
	{
		float distToTarget = (shooterPed->m_pPointGunAt->GetPosition() - (*shot.fireSource)).Magnitude2D();
		target.z += shot.info->m_fRange / distToTarget * (shooterPed->m_pPointGunAt->GetPosition().z - target.z);
	}
}

static void
ReportShotAtPed(CPed *victimPed, CEntity *victim, CEntity *shooter)
{
	if ( victimPed->m_nPedType == PEDTYPE_COP )
		CEventList::RegisterEvent(EVENT_SHOOT_COP, { EVENT_ENTITY_PED, victim }, (CPed*)shooter, 10000);
	else
		CEventList::RegisterEvent(EVENT_SHOOT_PED, { EVENT_ENTITY_PED, victim }, (CPed*)shooter, 10000);
}

static void
TraceMissedShot(CVector *fireSource, const CVector &target, CWeaponInfo *info)
{
	CVector traceTarget = *fireSource;
	traceTarget += (target - (*fireSource)) * Min(info->m_fRange, 30.0f) / info->m_fRange;
	CBulletTraces::AddTrace(fireSource, &traceTarget);
}

static bool
IsAimedWithMouse(CEntity *shooter)
{
	return shooter == FindPlayerPed() && TheCamera.Cams[0].Using3rdPersonMouseCam();
}

static bool
GotUpJustNow(CPed *ped)
{
	return ped->m_getUpTimer > (CTimer::GetTimeInMilliseconds() - 3000);
}

static void
ShakePadOfShooter(CEntity *shooter)
{
	if ( shooter == FindPlayerPed() )
		CPad::GetPad(0)->StartShake_Distance(240,
			128,
			{ FindPlayerPed()->GetPosition().x, FindPlayerPed()->GetPosition().y, FindPlayerPed()->GetPosition().z });
}

struct PelletOfShot
{
	int32 i;
	CWeaponInfo *info;
};

static void
SpreadShot(const PelletOfShot &pellet, const CVector &Left, const CVector &source, CVector &target)
{
	float f = float(pellet.i - 2) * (DEGTORAD(7.5f) / 2);
	target  = f * Left + target - source;
	target *= pellet.info->m_fRange;
	target += source;
}

struct ShotAhead
{
	CVector *fireSource;
	CVector2D shootRot;
	CWeaponInfo *info;
};

static void
AimShotAhead(CWeapon *weapon, CEntity *shooter, const ShotAhead &shot, CVector &target)
{
	target = *shot.fireSource;
	target.x += shot.shootRot.x * shot.info->m_fRange;
	target.y += shot.shootRot.y * shot.info->m_fRange;

	if ( shooter->IsPed() )
	{
		AimUpOrDown(weapon, shooter, { shot.fireSource, shot.info }, target);
	}
}

static void
PlaySoundOfPedHit(CEntity *victim)
{
	DMAudio.PlayOneShot(((CPhysical*)victim)->m_audioEntityId, SOUND_WEAPON_HIT_PED, 1.0f);
	((CPed*)victim)->Say(SOUND_PED_BULLET_HIT);
}

static void
MoveSmokeABit(CVector &smokePos)
{
	smokePos.x += CGeneral::GetRandomNumberInRange(-0.2f, 0.2f);
	smokePos.y += CGeneral::GetRandomNumberInRange(-0.2f, 0.2f);
	smokePos.z += CGeneral::GetRandomNumberInRange(-0.2f, 0.2f);
}

static void
AddSparks(CColPoint &point)
{
	for ( int32 i = 0; i < 16; i++ )
		CParticle::AddParticle(PARTICLE_SPARK, point.point, point.normal*0.05f);
}

static void
SplatterBlood(CPed *victimPed, CEntity *victim, CColPoint &point, eWeaponType weaponType)
{
	uint8 bloodAmount = 8;
	if ( weaponType == WEAPONTYPE_SHOTGUN )
		bloodAmount = 32;

	CVector dir = (point.point - victim->GetPosition()) * 0.01f;
	dir.z = 0.01f;

	if ( victimPed->GetIsOnScreen() )
	{
		for ( uint8 i = 0; i < bloodAmount; i++ )
			CParticle::AddParticle(PARTICLE_BLOOD_SMALL, point.point, dir);
	}
}

static void
ThrowOffFeet(CPed *victimPed, const CVector2D &posOffset)
{
	victimPed->bIsStanding = false;

	victimPed->ApplyMoveForce(posOffset.x*-6.0f, posOffset.y*-6.0f, 5.0f);
}

static void
PlaySoundOfHit(CEntity *victim, CColPoint &point)
{
	switch ( victim->GetType() )
	{
		case ENTITY_TYPE_BUILDING:
		{
			PlayOneShotScriptObject(SCRIPT_SOUND_BULLET_HIT_GROUND_1, point.point);
			break;
		}
		case ENTITY_TYPE_VEHICLE:
		{
			DMAudio.PlayOneShot(((CPhysical*)victim)->m_audioEntityId, SOUND_WEAPON_HIT_VEHICLE, 1.0f);
			break;
		}
		case ENTITY_TYPE_PED:
		{
			PlaySoundOfPedHit(victim);
			break;
		}
		case ENTITY_TYPE_OBJECT:
		{
			PlayOneShotScriptObject(SCRIPT_SOUND_BULLET_HIT_GROUND_2, point.point);
			break;
		}
		case ENTITY_TYPE_DUMMY:
		{
			PlayOneShotScriptObject(SCRIPT_SOUND_BULLET_HIT_GROUND_3, point.point);
			break;
		}
		default: break;
	}
}

static void
PushBack(CPed *victimPed, const CVector2D &posOffset, bool cantStandup)
{
	if ( victimPed->bIsStanding && cantStandup )
	{
		ThrowOffFeet(victimPed, posOffset);
	}
	else
		victimPed->ApplyMoveForce(posOffset.x*-2.0f, posOffset.y*-2.0f, 0.0f);
}

static void
PushShotPed(CPed *victimPed, CVector2D &posOffset, int32 localDir)
{
	bool cantStandup = true;

	posOffset.Normalise();

	if ( GotUpJustNow(victimPed) )
		cantStandup = false;

	PushBack(victimPed, posOffset, cantStandup);

	if ( cantStandup )
		victimPed->SetFall(1500, AnimationId(ANIM_STD_HIGHIMPACT_FRONT + localDir), false);
}

static CVector
FindSmokePosition(const CColPoint &point, const CVector *fireSource, const CVector2D &shootRot)
{
#ifndef FIX_BUGS
	CVector dist = point.point - (*fireSource);
	CVector offset = dist - Max(0.2f*dist.Magnitude(), 2.0f) * CVector(shootRot.x, shootRot.y, 0.0f);
	CVector smokePos = *fireSource + offset;
#else
	CVector smokePos = point.point;
#endif
	return smokePos;
}

static void
HitBuildingOrObject(CEntity *victim, CColPoint &point, const CVector *fireSource, const CVector2D &shootRot)
{
	AddSparks(point);

	CVector smokePos = FindSmokePosition(point, fireSource, shootRot);

	MoveSmokeABit(smokePos);

	CParticle::AddParticle(PARTICLE_BULLETHIT_SMOKE, smokePos, CVector(0.0f, 0.0f, 0.0f));

	if ( victim->IsObject() )
	{
		PushObjectWithShot(victim, point);
	}
}

// Who fired from where, and what the shot hit
struct ShotgunHit
{
	CEntity *shooter;
	CVector *fireSource;
	CEntity *victim;
	CColPoint *point;
};

static void
HurtPedWithShotgun(CWeapon *weapon, CPed *victimPed, CWeaponInfo *info, const ShotgunHit &hit)
{
	bool cantStandup = true;

	CVector pos = victimPed->GetPosition();

	CVector2D posOffset((*hit.fireSource).x-pos.x, (*hit.fireSource).y-pos.y);
	int32 localDir = victimPed->GetLocalDirection(posOffset);

	victimPed->ReactToAttack(FindPlayerPed());

	PushShotPed(victimPed, posOffset, localDir);

	victimPed->InflictDamage(hit.shooter, weapon->m_eWeaponType, info->m_nDamage, { (ePedPieceTypes)hit.point->pieceB, (uint8)localDir });

	ReportShotAtPed(victimPed, hit.victim, hit.shooter);

	if ( CGame::nastyGame )
	{
		SplatterBlood(victimPed, hit.victim, *hit.point, weapon->m_eWeaponType);
	}
}

static void
HitOtherWithShotgun(CWeapon *weapon, CWeaponInfo *info, const ShotgunHit &hit, const CVector2D &shootRot)
{
	switch ( hit.victim->GetType() )
	{
		case ENTITY_TYPE_VEHICLE:
		{
			((CVehicle *)hit.victim)->InflictDamage(hit.shooter, weapon->m_eWeaponType, info->m_nDamage);

			AddSparks(*hit.point);

			CVector smokePos = FindSmokePosition(*hit.point, hit.fireSource, shootRot);

			CParticle::AddParticle(PARTICLE_BULLETHIT_SMOKE, smokePos, CVector(0.0f, 0.0f, 0.0f));

			break;
		}

		case ENTITY_TYPE_BUILDING:
		case ENTITY_TYPE_OBJECT:
		{
			HitBuildingOrObject(hit.victim, *hit.point, hit.fireSource, shootRot);

			break;
		}
		default: break;
	}
}

static void
HitWithShotgun(CWeapon *weapon, CWeaponInfo *info, const ShotgunHit &hit, const CVector2D &shootRot)
{
	if ( hit.victim->IsPed() )
	{
		CPed *victimPed = (CPed *)hit.victim;
		if ( IsHitByShotgun(hit.shooter, victimPed, *hit.point, hit.victim) )
		{
			HurtPedWithShotgun(weapon, victimPed, info, hit);
		}
	}
	else
	{
		HitOtherWithShotgun(weapon, info, hit, shootRot);
	}
}

bool
CWeapon::FireShotgun(CEntity *shooter, CVector *fireSource)
{
	ASSERT(shooter!=nil);
	ASSERT(fireSource!=nil);

	CWeaponInfo *info = GetInfo();

	ShowShot(shooter, fireSource);

	float shooterAngle;

	shooterAngle = FindShooterAngle(shooter, fireSource);


	for ( int32 i = 0; i < 5; i++ ) // five shoots at once
	{
		float shootAngle = DEGTORAD(7.5f*i + shooterAngle - 15.0f);
		CVector2D shootRot(-Sin(shootAngle), Cos(shootAngle));
		shootRot.Normalise();

		CVector source, target;
		CColPoint point;
		CEntity *victim;

		if ( IsAimedWithMouse(shooter) )
		{
			CVector Left;
#ifdef FREE_CAM
			if (CCamera::bFreeCam) {
				CPlayerPed* shooterPed = (CPlayerPed*)shooter;
				Find3rdPersonCamTargetVectorFromCachedVectors({ 1.0f, *fireSource, shooterPed->m_cachedCamSource, shooterPed->m_cachedCamFront, shooterPed->m_cachedCamUp }, source, target);
				Left = CrossProduct(shooterPed->m_cachedCamFront, shooterPed->m_cachedCamUp);
			}
			else
#endif
			{
				TheCamera.Find3rdPersonCamTargetVector(1.0f, *fireSource, source, target);
				Left = CrossProduct(TheCamera.Cams[TheCamera.ActiveCam].Front, TheCamera.Cams[TheCamera.ActiveCam].Up);
			}

			SpreadShot({ i, info }, Left, source, target);

			ProcessLineOfSight(source, target, point, victim, m_eWeaponType, shooter, true, true, true, true, true, true, false);
		}
		else
		{
			AimShotAhead(this, shooter, { fireSource, shootRot, info }, target);

			ProcessLineOfSight(*fireSource, target, point, victim, m_eWeaponType, shooter, true, true, true, true, true, true, false);
		}

		if (!victim) {
			TraceMissedShot(fireSource, target, info);
			continue;
		}

		CGlass::WasGlassHitByBullet(victim, point.point);

		CBulletTraces::AddTrace(fireSource, &point.point);

		HitWithShotgun(this, info, { shooter, fireSource, victim, &point }, shootRot);

		PlaySoundOfHit(victim, point);
	}

	ShakePadOfShooter(shooter);

	return true;
}
