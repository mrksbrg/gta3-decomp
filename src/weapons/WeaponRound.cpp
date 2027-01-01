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
SplashRoundOnWater(CVector *target, const CColPoint &point)
{
	float waterLevel;
	if ( CWaterLevel::GetWaterLevel((*target).x, (*target).y, (*target).z + 10.0f, &waterLevel, false) )
	{
		CParticle::AddParticle(PARTICLE_BOAT_SPLASH, CVector((*target).x, (*target).y, waterLevel), CVector(0.0f, 0.0f, 0.01f));
		PlayOneShotScriptObject(SCRIPT_SOUND_BULLET_HIT_WATER, point.point); // no sound(empty)
	}
}

static void
AddFlashOfRound(CVector *source)
{
	CParticle::AddParticle(PARTICLE_GUNFLASH, *source, CVector(0.0f, 0.0f, 0.0f));

	CPointLights::AddLight(CPointLights::LIGHT_POINT,
		*source, CVector(0.0f, 0.0f, 0.0f), 5.0f,
		1.0f, 0.8f, 0.0f, CPointLights::FOG_NONE, false);
}

static void
SprayBlood(const CVector &pos)
{
	CVector dir;
	dir.x = CGeneral::GetRandomNumberInRange(-0.1f, 0.1f);
	dir.y = CGeneral::GetRandomNumberInRange(-0.1f, 0.1f);
	dir.z = CGeneral::GetRandomNumberInRange(-0.1f, 0.1f);

	CParticle::AddParticle(PARTICLE_BLOOD, pos, dir);
}

static void
ReportHitOfRound(CEntity *const &victim, const CColPoint &point)
{
	switch ( victim->GetType() )
	{
		case ENTITY_TYPE_BUILDING:
		{
			PlayOneShotScriptObject(SCRIPT_SOUND_BULLET_HIT_GROUND_1, point.point);
			CParticle::AddParticle(PARTICLE_SMOKE, point.point, CVector(0.0f, 0.0f, 0.01f));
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
BleedIfSeen(CPed *victimPed, const CVector &pos)
{
	if ( victimPed->GetIsOnScreen() )
	{
		if ( CGame::nastyGame )
		{
			for ( int32 i = 0; i < 4; i++ )
			{
				SprayBlood(pos);
			}
		}
	}
}

void
FireOneInstantHitRound(CVector *source, CVector *target, int32 damage)
{
	ASSERT(source!=nil);
	ASSERT(target!=nil);

	AddFlashOfRound(source);

	CColPoint point;
	CEntity *victim;
	CWorld::ProcessLineOfSight(*source, *target, { &point, &victim, true, true, true, true, true, true }, false);

	CParticle::AddParticle(PARTICLE_HELI_ATTACK, *source, ((*target) - (*source)) * 0.15f);

	if ( victim )
	{
		if ( victim->IsPed() )
		{
			CPed *victimPed = (CPed *)victim;
			if ( !victimPed->DyingOrDead() )
			{
				CVector pos = victimPed->GetPosition();

				CVector2D posOffset((*source).x-pos.x, (*source).y-pos.y);
				int32 localDir = victimPed->GetLocalDirection(posOffset);

				victimPed->ClearAttackByRemovingAnim();

				CAnimBlendAssociation *asoc = CAnimManager::AddAnimation(victimPed->GetClump(), ASSOCGRP_STD, AnimationId(ANIM_STD_HITBYGUN_FRONT + localDir));
				ASSERT(asoc!=nil);
				asoc->blendAmount = 0.0f;
				asoc->blendDelta  = 8.0f;

				victimPed->InflictDamage(nil, WEAPONTYPE_UZI, damage, { (ePedPieceTypes)point.pieceB, (uint8)localDir });

				pos.z += 0.8f;

				BleedIfSeen(victimPed, pos);
			}
		}
		else if ( victim->IsVehicle() )
			((CVehicle *)victim)->InflictDamage(nil, WEAPONTYPE_UZI, damage);
		//BUG ? no CGlass::WasGlassHitByBullet

		ReportHitOfRound(victim, point);
	}
	else
	{
		SplashRoundOnWater(target, point);
	}
}
