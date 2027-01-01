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
UseRoundFromCar(CWeapon *weapon)
{
	if ( weapon->m_nAmmoInClip > 0 ) weapon->m_nAmmoInClip--;
	if ( weapon->m_nAmmoTotal < 25000 && weapon->m_nAmmoTotal > 0 ) weapon->m_nAmmoTotal--;
}

static bool
CannotFire(CWeapon *weapon)
{
	return weapon->m_eWeaponState != WEAPONSTATE_READY && weapon->m_eWeaponState != WEAPONSTATE_FIRING;
}

static void
CountShotOfPlayer(CWeapon *weapon, CAutomobile *shooter)
{
	weapon->m_nTimer = CTimer::GetTimeInMilliseconds() + 1000;
	if ( shooter == FindPlayerVehicle() )
		CStats::RoundsFiredByPlayer++;
}

static void
StartReload(CWeapon *weapon)
{
	weapon->m_eWeaponState = WEAPONSTATE_RELOADING;
	weapon->m_nTimer = CTimer::GetTimeInMilliseconds() + weapon->GetInfo()->m_nReload;
}

bool
CWeapon::FireFromCar(CAutomobile *shooter, bool left)
{
	ASSERT(shooter!=nil);

	if ( CannotFire(this) )
		return false;

	if ( m_nAmmoInClip <= 0 )
		return false;

	if ( FireInstantHitFromCar(shooter, left) )
	{
		DMAudio.PlayOneShot(shooter->m_audioEntityId, SOUND_WEAPON_SHOT_FIRED, 0.0f);

		UseRoundFromCar(this);

		m_eWeaponState = WEAPONSTATE_FIRING;

		if ( m_nAmmoInClip == 0 )
		{
			if ( m_nAmmoTotal == 0 )
				return true;

			StartReload(this);

			return true;
		}

		CountShotOfPlayer(this, shooter);
	}

	return true;
}

static void
ReportShotPed(CPed *victimPed)
{
	if ( victimPed->m_nPedType == PEDTYPE_COP )
		CEventList::RegisterEvent(EVENT_SHOOT_COP, { EVENT_ENTITY_PED, victimPed }, FindPlayerPed(), 10000);
	else
		CEventList::RegisterEvent(EVENT_SHOOT_PED, { EVENT_ENTITY_PED, victimPed }, FindPlayerPed(), 10000);
}

static void
MoveShotBack(CAutomobile *shooter, CVector &source, CVector &target)
{
	source -= 0.3f * shooter->GetForward();
	target -= 0.3f * shooter->GetForward();
}

static bool
CanBeHurt(CPed *victimPed, CEntity *victim, CAutomobile *shooter)
{
	return !victimPed->DyingOrDead() && victim != (CEntity *)shooter;
}

static void
FlashOrShake(const CVector &source)
{
	if ( !TheCamera.GetLookingLRBFirstPerson() )
		CParticle::AddParticle(PARTICLE_GUNFLASH, source, CVector(0.0f, 0.0f, 0.0f));
	else
		CamShakeNoPos(&TheCamera, 0.01f);
}

static void
ShowShotFromCar(CVehicle *shooter, const CVector &source)
{
	CEventList::RegisterEvent(EVENT_GUNSHOT, { EVENT_ENTITY_PED, FindPlayerPed() }, FindPlayerPed(), 1000);

	FlashOrShake(source);

	CEventList::RegisterEvent(EVENT_GUNSHOT, { EVENT_ENTITY_VEHICLE, shooter }, FindPlayerPed(), 1000);

	CPointLights::AddLight(CPointLights::LIGHT_POINT, source, CVector(0.0f, 0.0f, 0.0f), 5.0f,
		1.0f, 0.8f, 0.0f, CPointLights::FOG_NONE, false);
}

static void
FlinchFromShot(CPed *victimPed, int32 localDir)
{
	victimPed->ClearAttackByRemovingAnim();

	CAnimBlendAssociation *asoc = CAnimManager::AddAnimation(victimPed->GetClump(), ASSOCGRP_STD, AnimationId(ANIM_STD_HITBYGUN_FRONT + localDir));
	ASSERT(asoc!=nil);
	asoc->blendAmount = 0.0f;
	asoc->blendDelta  = 8.0f;
}

static void
TraceMiss(CWeaponInfo *info, CVector &source, const CVector &target)
{
	float norm = 30.0f/info->m_fRange;
	CVector traceTarget = (target-source)*norm + source;
	CBulletTraces::AddTrace(&source, &traceTarget);
}

static void
ScatterShot(CVector &target)
{
	target += CVector(float(CGeneral::GetRandomNumber()&255)*0.01f-1.28f,
						float(CGeneral::GetRandomNumber()&255)*0.01f-1.28f,
						float(CGeneral::GetRandomNumber()&255)*0.01f-1.28f);
}

static void
BleedFromShot(CPed *victimPed, CVector pos)
{
	pos.z += 0.8f;

	if ( victimPed->GetIsOnScreen() )
	{
		if ( CGame::nastyGame )
		{
			for ( int32 i = 0; i < 4; i++ )
			{
				CVector dir;
				dir.x = CGeneral::GetRandomNumberInRange(-0.1f, 0.1f);
				dir.y = CGeneral::GetRandomNumberInRange(-0.1f, 0.1f);
				dir.z = CGeneral::GetRandomNumberInRange(-0.1f, 0.1f);

				CParticle::AddParticle(PARTICLE_BLOOD, pos, dir);
			}
		}
	}
}

static void
StartShotAtLeftWindow(CAutomobile *shooter, CVehicleModelInfo *modelInfo, CVector &source)
{
	source = shooter->GetMatrix() * CVector(-shooter->GetColModel()->boundingBox.max.x + -0.2f,
											float(CGeneral::GetRandomNumber() & 255) * 0.001f + modelInfo->GetFrontSeatPosn().y,
											modelInfo->GetFrontSeatPosn().z + 0.5f);
	source += CTimer::GetTimeStep() * shooter->m_vecMoveSpeed;
}

static void
AimToLeft(CAutomobile *shooter, CVehicleModelInfo *modelInfo, CWeaponInfo *info, CVector &target)
{
	target = shooter->GetMatrix() * CVector(-info->m_fRange,
												modelInfo->GetFrontSeatPosn().y,
												modelInfo->GetFrontSeatPosn().z + 0.5f);
}

static void
StartShotAtRightWindow(CAutomobile *shooter, CVehicleModelInfo *modelInfo, CVector &source)
{
	source = shooter->GetMatrix() * CVector(shooter->GetColModel()->boundingBox.max.x + 0.2f,
											float(CGeneral::GetRandomNumber() & 255) * 0.001f + modelInfo->GetFrontSeatPosn().y,
											modelInfo->GetFrontSeatPosn().z + 0.5f);
	source += CTimer::GetTimeStep() * shooter->m_vecMoveSpeed;
}

static void
AimToRight(CAutomobile *shooter, CVehicleModelInfo *modelInfo, CWeaponInfo *info, CVector &target)
{
	target = shooter->GetMatrix() * CVector(info->m_fRange,
												modelInfo->GetFrontSeatPosn().y,
												modelInfo->GetFrontSeatPosn().z + 0.5f);
}

static void
ShakePadOfPlayer(CAutomobile *shooter)
{
	if ( shooter == FindPlayerVehicle() )
		CPad::GetPad(0)->StartShake_Distance(240,
			128,
			{
				FindPlayerVehicle()->GetPosition().x, FindPlayerVehicle()->GetPosition().y,
				FindPlayerVehicle()->GetPosition().z
			});
}

// Where a shot from a car starts, and which part of the ped it hits
struct ShotFromCar
{
	CVector source;
	uint8 pieceB;
};

static void
HitPedFromCar(CAutomobile *shooter, CEntity *victim, CWeaponInfo *info, const ShotFromCar &shot)
{
	CPed *victimPed = (CPed*)victim;

	if ( CanBeHurt(victimPed, victim, shooter) )
	{
		CVector pos = victimPed->GetPosition();

		CVector2D posOffset(shot.source.x-pos.x, shot.source.y-pos.y);
		int32 localDir = victimPed->GetLocalDirection(posOffset);

		victimPed->ReactToAttack(FindPlayerPed());
		FlinchFromShot(victimPed, localDir);

		victimPed->InflictDamage(shooter, WEAPONTYPE_UZI_DRIVEBY, 3*info->m_nDamage, { (ePedPieceTypes)shot.pieceB, (uint8)localDir });

		BleedFromShot(victimPed, pos);

		ReportShotPed(victimPed);
	}
}

static void
PlaySoundOfHit(CEntity *victim, const CColPoint &point)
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

bool
CWeapon::FireInstantHitFromCar(CAutomobile *shooter, bool left)
{
	CWeaponInfo *info = GetInfo();

	CVehicleModelInfo *modelInfo = shooter->GetModelInfo();

	CVector source, target;
	if ( left )
	{
		StartShotAtLeftWindow(shooter, modelInfo, source);


		AimToLeft(shooter, modelInfo, info, target);
	}
	else
	{
		StartShotAtRightWindow(shooter, modelInfo, source);

		AimToRight(shooter, modelInfo, info, target);
	}
	#undef FRONTSEATPOS

	if ( TheCamera.GetLookingLRBFirstPerson() && !left )
	{
		MoveShotBack(shooter, source, target);
	}

	ScatterShot(target);

	DoDriveByAutoAiming(FindPlayerPed(), &source, &target);

	ShowShotFromCar(shooter, source);

	CColPoint point;
	CEntity *victim;
	ProcessLineOfSight(source, target, point, victim, m_eWeaponType, shooter, true, true, true, true, true, true, false);

	if ( !(CTimer::GetFrameCounter() & 3) )
		MakePedsJumpAtShot(shooter, &source, &target);

	if ( victim )
	{
		CVector traceTarget = point.point;
		CBulletTraces::AddTrace(&source, &traceTarget);

		if ( victim->IsPed() )
		{
			HitPedFromCar(shooter, victim, info, { source, point.pieceB });
		}
		else if ( victim->IsVehicle() )
			((CVehicle *)victim)->InflictDamage(FindPlayerPed(), WEAPONTYPE_UZI_DRIVEBY, info->m_nDamage);
		else
			CGlass::WasGlassHitByBullet(victim, point.point);

		PlaySoundOfHit(victim, point);
	}
	else
	{
		TraceMiss(info, source, target);
	}

	ShakePadOfPlayer(shooter);

	return true;
}

bool
CPed::IsPedDoingDriveByShooting(void)
{
	if (FindPlayerPed() == this && GetWeapon()->m_eWeaponType == WEAPONTYPE_UZI) {
		if (TheCamera.Cams[TheCamera.ActiveCam].LookingLeft || TheCamera.Cams[TheCamera.ActiveCam].LookingRight)
			return true;
	}
	return false;
}
