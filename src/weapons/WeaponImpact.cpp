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

static void
PlayHitSound(CEntity *victim, CColPoint *point)
{
	switch ( victim->GetType() )
	{
		case ENTITY_TYPE_BUILDING:
		{
			PlayOneShotScriptObject(SCRIPT_SOUND_BULLET_HIT_GROUND_1, point->point);
			break;
		}
		case ENTITY_TYPE_VEHICLE:
		{
			DMAudio.PlayOneShot(((CPhysical*)victim)->m_audioEntityId, SOUND_WEAPON_HIT_VEHICLE, 1.0f);
			break;
		}
		case ENTITY_TYPE_PED:
		{
			DMAudio.PlayOneShot(((CPhysical*)victim)->m_audioEntityId, SOUND_WEAPON_HIT_PED, 1.0f);
			((CPed*)victim)->Say(SOUND_PED_BULLET_HIT);
			break;
		}
		case ENTITY_TYPE_OBJECT:
		{
			PlayOneShotScriptObject(SCRIPT_SOUND_BULLET_HIT_GROUND_2, point->point);
			break;
		}
		case ENTITY_TYPE_DUMMY:
		{
			PlayOneShotScriptObject(SCRIPT_SOUND_BULLET_HIT_GROUND_3, point->point);
			break;
		}
		default: break;
	}
}

static bool
CountsAsHit(CEntity *victim)
{
	return victim->IsPed() || victim->IsVehicle();
}

static void
CountHitOfPlayer(CEntity *shooter, CEntity *victim)
{
	if ( shooter != nil )
	{
		if ( shooter == FindPlayerPed() )
		{
			if ( CountsAsHit(victim) )
				CStats::InstantHitsHitByPlayer++;
		}
	}
}

static bool
IsStuckAtCover(CPed *shooterPed, CEntity *victim)
{
	return shooterPed->bKindaStayInSamePlace && victim != shooterPed->m_pPointGunAt;
}

static void
LeaveCoverSpot(CEntity *shooter, CEntity *victim)
{
	if ( shooter->IsPed() )
	{
		CPed *shooterPed = (CPed *)shooter;

		if ( shooterPed->bNotAllowedToDuck )
		{
			if ( IsStuckAtCover(shooterPed, victim) )
			{
				shooterPed->bKindaStayInSamePlace = false;
				shooterPed->m_duckAndCoverTimer   = CTimer::GetTimeInMilliseconds() + 15000;
			}
		}
	}
}

static bool
CanBeUprooted(CObject *victimObject)
{
	return victimObject->GetIsStatic() && victimObject->m_fUprootLimit <= 0.0f;
}

static void
PushHitObject(CColPoint *point, CObject *victimObject)
{
	if ( !victimObject->bInfiniteMass )
	{
		if ( CanBeUprooted(victimObject) )
		{
			victimObject->SetIsStatic(false);
			victimObject->AddToMovingList();
		}

		if ( !victimObject->GetIsStatic())
		{
			CVector moveForce = point->normal*-4.0f;
			victimObject->ApplyMoveForce(moveForce.x, moveForce.y, moveForce.z);
		}
	}
}

static void
AddSparks(CColPoint *point, int32 count)
{
	for ( int32 i = 0; i < count; i++ )
		CParticle::AddParticle(PARTICLE_SPARK, point->point, point->normal*0.05f);
}

static bool
KnocksOver(CWeapon *weapon)
{
	return weapon->m_eWeaponType == WEAPONTYPE_SHOTGUN || weapon->m_eWeaponType == WEAPONTYPE_HELICANNON;
}

static bool
CanBeHurtBy(CPed *victimPed, CEntity *victim, CEntity *shooter)
{
	return !victimPed->DyingOrDead() && victim != shooter;
}

static void
SprayBlood(CColPoint *point, uint8 bloodAmount, CVector &dir, CPed *victimPed)
{
	dir.z = 0.01f;

	if ( victimPed->GetIsOnScreen() )
	{
		for ( uint8 i = 0; i < bloodAmount; i++ )
			CParticle::AddParticle(PARTICLE_BLOOD_SMALL, point->point, dir);
	}
}

static bool
IsOfOtherType(CEntity *victim, CEntity *shooter)
{
	return victim->IsPed() && ((CPed*)shooter)->m_nPedType != ((CPed*)victim)->m_nPedType || ((CPed*)shooter)->m_nPedType == PEDTYPE_PLAYER2;
}

static void
ShakePad()
{
	CPad::GetPad(0)->StartShake_Distance(240,
		128,
		{ FindPlayerPed()->GetPosition().x, FindPlayerPed()->GetPosition().y, FindPlayerPed()->GetPosition().z });
}

static bool
CannotFlinch(CPed *victimPed)
{
	return !victimPed->IsPedInControl() || victimPed->bIsDucking;
}

static void
ReportShotPed(CPed *victimPed, CEntity *victim, CEntity *shooter)
{
	if ( victimPed->m_nPedType == PEDTYPE_COP )
		CEventList::RegisterEvent(EVENT_SHOOT_COP, EVENT_ENTITY_PED, victim, (CPed*)shooter, 10000);
	else
		CEventList::RegisterEvent(EVENT_SHOOT_PED, EVENT_ENTITY_PED, victim, (CPed*)shooter, 10000);
}

static void
DelayNextFlinch(CWeapon *weapon, CPlayerPed *victimPlayer)
{
	if ( weapon->m_eWeaponType == WEAPONTYPE_AK47 || weapon->m_eWeaponType == WEAPONTYPE_M16 )
		victimPlayer->m_nHitAnimDelayTimer = CTimer::GetTimeInMilliseconds() + 2500;
	else
		victimPlayer->m_nHitAnimDelayTimer = CTimer::GetTimeInMilliseconds() + 1000;
}

static void
FlinchWhenShot(CPed *victimPed, int32 localDir, CWeapon *weapon)
{
	if ( victimPed->IsPlayer() )
	{
		CPlayerPed *victimPlayer = (CPlayerPed *)victimPed;
		if ( victimPlayer->m_nHitAnimDelayTimer < CTimer::GetTimeInMilliseconds() )
		{
			victimPed->ClearAttackByRemovingAnim();

			CAnimBlendAssociation *asoc = CAnimManager::AddAnimation(victimPed->GetClump(), ASSOCGRP_STD, AnimationId(ANIM_STD_HITBYGUN_FRONT + localDir));
			ASSERT(asoc!=nil);

			asoc->blendAmount = 0.0f;
			asoc->blendDelta  = 8.0f;

			DelayNextFlinch(weapon, victimPlayer);
		}
	}
	else
	{
		victimPed->ClearAttackByRemovingAnim();

		CAnimBlendAssociation *asoc = CAnimManager::AddAnimation(victimPed->GetClump(), ASSOCGRP_STD, AnimationId(ANIM_STD_HITBYGUN_FRONT + localDir));
		ASSERT(asoc!=nil);

		asoc->blendAmount = 0.0f;
		asoc->blendDelta  = 8.0f;
	}
}

static void
RaiseSmokeFromVehicle(CVector *source, CColPoint *point, const CVector2D &ahead)
{
#ifndef FIX_BUGS
		CVector dist = point->point - (*source);
		CVector offset = dist - Max(0.2f*dist.Magnitude(), 0.5f) * CVector(ahead.x, ahead.y, 0.0f);
	    CVector smokePos = *source + offset;
#else
	    CVector smokePos = point->point;
#endif // !FIX_BUGS

		CParticle::AddParticle(PARTICLE_BULLETHIT_SMOKE, smokePos, CVector(0.0f, 0.0f, 0.0f));
}

// Who shot from where in which direction, and what the bullet hit
struct BulletHit
{
	CEntity *shooter;
	CVector *source;
	CColPoint *point;
	CVector2D ahead;
};

static void
HitVehicle(CWeapon *weapon, CEntity *victim, CWeaponInfo *info, const BulletHit &hit)
{
		((CVehicle *)victim)->InflictDamage(hit.shooter, weapon->m_eWeaponType, info->m_nDamage);

		AddSparks(hit.point, 16);

	RaiseSmokeFromVehicle(hit.source, hit.point, hit.ahead);


		LeaveCoverSpot(hit.shooter, victim);
}

static void
HitObject(CEntity *victim, CColPoint *point)
{
	AddSparks(point, 8);

	CObject *victimObject = (CObject *)victim;

	PushHitObject(point, victimObject);
}

static void
BleedWhenShot(CWeapon *weapon, CEntity *victim, CPed *victimPed, CColPoint *point)
{
	uint8 bloodAmount = 8;
	if ( KnocksOver(weapon) )
		bloodAmount = 32;

	CVector dir = (point->point - victim->GetPosition()) * 0.01f;
	SprayBlood(point, bloodAmount, dir, victimPed);
}

static void
TwitchFromStart(CAnimBlendAssociation *asoc)
{
	asoc->SetCurrentTime(0.0f);
	asoc->flags |= ASSOC_RUNNING;
	asoc->flags &= ~ASSOC_FADEOUTWHENDONE;
}

static void
SprayBloodOfPedOnGround(CPed *victimPed, CEntity *victim, CColPoint *point)
{
	CVector dir = (point->point - victim->GetPosition()) * 0.01f;
	dir.z = 0.01f;

	if ( victim->GetIsOnScreen() )
	{
		for ( int32 i = 0; i < 8; i++ )
			CParticle::AddParticle(PARTICLE_BLOOD_SMALL, point->point + CVector(0.0f, 0.0f, 0.15f), dir);
	}
}

static void
ShootPedOnGround(CPed *victimPed, CEntity *victim, CColPoint *point)
{
	if ( CGame::nastyGame )
	{
		SprayBloodOfPedOnGround(victimPed, victim, point);

		if ( victimPed->Dead() )
		{
			CAnimBlendAssociation *asoc;
			if ( RpAnimBlendClumpGetFirstAssociation(victimPed->GetClump(), ASSOC_FRONTAL) )
				asoc = CAnimManager::BlendAnimation(victimPed->GetClump(), ASSOCGRP_STD, ANIM_STD_HIT_FLOOR_FRONT, 8.0f);
			else
				asoc = CAnimManager::BlendAnimation(victimPed->GetClump(), ASSOCGRP_STD, ANIM_STD_HIT_FLOOR,   8.0f);

			if ( asoc )
			{
				TwitchFromStart(asoc);
			}
		}
	}
}

static void
KnockOverWhenShot(CPed *victimPed, const CVector2D &posOffset, int32 localDir)
{
	victimPed->ApplyMoveForce(posOffset.x*-5.0f, posOffset.y*-5.0f, 5.0f);
	victimPed->SetFall(1500, AnimationId(ANIM_STD_HIGHIMPACT_FRONT + localDir), false);
}

static void
RaiseSmokeNear(CVector smokePos)
{
	smokePos.x += CGeneral::GetRandomNumberInRange(-0.2f, 0.2f);
	smokePos.y += CGeneral::GetRandomNumberInRange(-0.2f, 0.2f);
	smokePos.z += CGeneral::GetRandomNumberInRange(-0.2f, 0.2f);

	CParticle::AddParticle(PARTICLE_BULLETHIT_SMOKE, smokePos, CVector(0.0f, 0.0f, 0.0f));
}

static void
PushOver(CPed *victimPed, CVector2D &posOffset, int32 localDir)
{
	posOffset.Normalise();
	victimPed->bIsStanding = false;

	KnockOverWhenShot(victimPed, posOffset, localDir);
}

static CVector
FindSmokePosition(const CColPoint *point, const CVector *source, const CVector2D &ahead)
{
#ifndef FIX_BUGS
	CVector dist = point->point - (*source);
	CVector offset = dist - Max(0.2f * dist.Magnitude(), 2.0f) * CVector(ahead.x, ahead.y, 0.0f);
	CVector smokePos = *source + offset;
#else
	CVector smokePos = point->point;
#endif // !FIX_BUGS
	return smokePos;
}

static void
HurtPed(CWeapon *weapon, CPed *victimPed, CWeaponInfo *info, const BulletHit &hit)
{
	CVector pos = victimPed->GetPosition();

	CVector2D posOffset(hit.source->x-pos.x, hit.source->y-pos.y);
	int32 localDir = victimPed->GetLocalDirection(posOffset);

	victimPed->ReactToAttack(hit.shooter);

	if ( CannotFlinch(victimPed) )
	{
		victimPed->InflictDamage(hit.shooter, weapon->m_eWeaponType, info->m_nDamage, { (ePedPieceTypes)hit.point->pieceB, (uint8)localDir });
	}
	else
	{
		if ( KnocksOver(weapon) )
		{
			PushOver(victimPed, posOffset, localDir);


			victimPed->InflictDamage(hit.shooter, weapon->m_eWeaponType, info->m_nDamage, { (ePedPieceTypes)hit.point->pieceB, (uint8)localDir });
		}
		else
		{
			FlinchWhenShot(victimPed, localDir, weapon);

			victimPed->InflictDamage(hit.shooter, weapon->m_eWeaponType, info->m_nDamage, { (ePedPieceTypes)hit.point->pieceB, (uint8)localDir });
		}
	}
}

static void
ShootPed(CWeapon *weapon, CEntity *victim, CWeaponInfo *info, const BulletHit &hit)
{
	CPed *victimPed = (CPed *)victim;
	if ( CanBeHurtBy(victimPed, victim, hit.shooter) )
	{
		if ( victimPed->DoesLOSBulletHitPed(*hit.point) )
		{
			HurtPed(weapon, victimPed, info, hit);


			ReportShotPed(victimPed, victim, hit.shooter);

			if ( CGame::nastyGame )
			{
				BleedWhenShot(weapon, victim, victimPed, hit.point);
			}
		}
	}
	else
	{
		ShootPedOnGround(victimPed, victim, hit.point);
	}
}

static void
HitWall(CColPoint *point, CVector *source, const CVector2D &ahead)
{
	AddSparks(point, 16);

	CVector smokePos = FindSmokePosition(point, source, ahead);

	RaiseSmokeNear(smokePos);
}

static void
HitVictim(CWeapon *weapon, CEntity *victim, CWeaponInfo *info, const BulletHit &hit)
{
	if ( IsOfOtherType(victim, hit.shooter) )
	{
		ShootPed(weapon, victim, info, { hit.shooter, hit.source, hit.point, hit.ahead });
	}
	else
	{
		switch ( victim->GetType() )
		{
			case ENTITY_TYPE_BUILDING:
			{
				HitWall(hit.point, hit.source, hit.ahead);


				break;
			}
			case ENTITY_TYPE_VEHICLE:
			{
			HitVehicle(weapon, victim, info, { hit.shooter, hit.source, hit.point, hit.ahead });

				break;
			}
			case ENTITY_TYPE_OBJECT:
			{
				HitObject(victim, hit.point);

				break;
			}
			default: break;
		}
	}
}

void
CWeapon::DoBulletImpact(CEntity *victim, const BulletShot &shot)
{
	ASSERT(shot.shooter!=nil);
	ASSERT(shot.source!=nil);
	ASSERT(shot.target!=nil);
	ASSERT(shot.point!=nil);

	CWeaponInfo *info = GetInfo();

	if ( victim )
	{
		CGlass::WasGlassHitByBullet(victim, shot.point->point);

		CVector traceTarget = shot.point->point;
		CBulletTraces::AddTrace(shot.source, &traceTarget);

		CountHitOfPlayer(shot.shooter, victim);

		HitVictim(this, victim, info, { shot.shooter, shot.source, shot.point, shot.ahead });


		PlayHitSound(victim, shot.point);
	}
	else
		CBulletTraces::AddTrace(shot.source, shot.target);

	if ( shot.shooter == FindPlayerPed() )
		ShakePad();

	BlowUpExplosiveThings(victim);
}
