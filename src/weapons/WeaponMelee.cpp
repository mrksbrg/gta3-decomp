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
CanBeHitByMelee(CPed *victimPed)
{
	return victimPed->bUsesCollision || victimPed->Dead() || victimPed->Driving();
}

static bool
IsKnockedDown(float victimPedHealth, bool isBat, CPed *victimPed)
{
	return victimPed->m_fHealth > 0.0f
		&& (victimPed->m_fHealth < 20.0f && victimPedHealth > 20.0f || isBat && !victimPed->IsPlayer());
}

static bool
IsSecondBatSwing(bool isBat, bool anim2Playing)
{
	return isBat && anim2Playing;
}

static void
AddSprayedBlood(const CVector &bloodPos, CVector &dir)
{
	dir.x += CGeneral::GetRandomNumberInRange(-0.05f, 0.05f);
	dir.y += CGeneral::GetRandomNumberInRange(-0.05f, 0.05f);
	CParticle::AddParticle(PARTICLE_BLOOD, bloodPos, dir);
}

static void
AddBloodOfHit(const CVector &bloodPos, bool isBat, const CVector &collisionDist, CPed *victimPed)
{
	if ( CGame::nastyGame )
	{
		if ( victimPed->GetIsOnScreen() )
		{
			CVector dir = collisionDist * RecipSqrt(1.0f, 10.0f*collisionDist.MagnitudeSqr());

			CParticle::AddParticle(PARTICLE_BLOOD, bloodPos, dir);
			CParticle::AddParticle(PARTICLE_BLOOD, bloodPos, dir);
			CParticle::AddParticle(PARTICLE_BLOOD, bloodPos, dir);

			if ( isBat )
			{
				AddSprayedBlood(bloodPos, dir);

				AddSprayedBlood(bloodPos, dir);
			}
		}
	}
}

static bool
IsLyingLow(CPed *victimPed)
{
	return victimPed->OnGround() || !victimPed->IsPedHeadAbovePos(-0.3f);
}

static bool
IsTargetOfMelee(CPed *shooterPed, CPed *victimPed)
{
	return (victimPed->m_nPedType != shooterPed->m_nPedType || victimPed == shooterPed->m_pSeekTarget) && victimPed != shooterPed->m_leader || !(CGeneral::GetRandomNumber() & 31);
}

static bool
IsPlayerGettingUp(CPed *victimPed)
{
	return victimPed->IsPlayer() && victimPed->GetPedState() == PED_GETUP;
}

static bool
IsHitByBat(CPed *victimPed, bool isBat)
{
	return victimPed->IsPlayer() && isBat;
}

static bool
DiesOnGround(CPed *victimPed, bool anim2Playing)
{
	return victimPed->Dying() && !anim2Playing;
}

static void
ReportAssault(CPed *shooterPed, CPed *victimPed)
{
	if ( victimPed->m_nPedType == PEDTYPE_COP )
		CEventList::RegisterEvent(EVENT_ASSAULT_POLICE, { EVENT_ENTITY_PED, victimPed }, shooterPed, 2000);
	else
		CEventList::RegisterEvent(EVENT_ASSAULT,        { EVENT_ENTITY_PED, victimPed }, shooterPed, 2000);
}

static bool
IsOnAdrenaline(CPed *shooterPed)
{
	return shooterPed->IsPlayer() && ((CPlayerPed*)shooterPed)->m_bAdrenalineActive;
}

static void
FallFromHit(CPed *victimPed, bool isBat, int32 localDir)
{
	if ( isBat && victimPed->IsPlayer() )
		victimPed->SetFall(3000, AnimationId(ANIM_STD_HIGHIMPACT_FRONT + localDir), false);
	else
		victimPed->SetFall(1500, AnimationId(ANIM_STD_HIGHIMPACT_FRONT + localDir), false);
}

static void
SeekVictim(CPed *shooterPed, CPed *victimPed)
{
	shooterPed->m_pSeekTarget = victimPed;
	shooterPed->m_pSeekTarget->RegisterReference(&shooterPed->m_pSeekTarget);
}

// What a ped is hit with, and from where
struct MeleeBlow
{
	CWeaponInfo *info;
	bool isBat;
	bool anim2Playing;
	int32 localDir;
};

static void
InflictMeleeDamage(CWeapon *weapon, CPed *shooterPed, CPed *victimPed, const MeleeBlow &blow)
{
	if ( shooterPed->IsPlayer() && IsSecondBatSwing(blow.isBat, blow.anim2Playing) )
		victimPed->InflictDamage(shooterPed, weapon->m_eWeaponType, 100.0f, { PEDPIECE_TORSO, (uint8)blow.localDir });
	else if ( IsOnAdrenaline(shooterPed) )
		victimPed->InflictDamage(shooterPed, weapon->m_eWeaponType, 3.5f*blow.info->m_nDamage, { PEDPIECE_TORSO, (uint8)blow.localDir });
	else
	{
		if ( IsHitByBat(victimPed, blow.isBat) ) // wtf, it's not fair
			victimPed->InflictDamage(shooterPed, weapon->m_eWeaponType, 2.0f*blow.info->m_nDamage, { PEDPIECE_TORSO, (uint8)blow.localDir });
		else
			victimPed->InflictDamage(shooterPed, weapon->m_eWeaponType,      blow.info->m_nDamage, { PEDPIECE_TORSO, (uint8)blow.localDir });
	}
}

static void
DefendFromMelee(CPed *victimPed, int32 localDir, bool isBat)
{
	uint8 hitLevel = HITLEVEL_HIGH;
	if ( isBat && victimPed->OnGround() )
		hitLevel = HITLEVEL_GROUND;

	victimPed->StartFightDefend(localDir, hitLevel, 10);
}

// Where a melee weapon reaches from, and where the ped is
struct MeleeReach
{
	CVector victimPedPos;
	CVector fireSource;
	CWeaponInfo *info;
};

static void
FindSphereHit(CColModel *victimPedCol, const MeleeReach &reach, CVector &collisionDist, bool &collided)
{
	int32 s = 0;
	while ( s < victimPedCol->numSpheres )
	{
		CColSphere *sphere = &victimPedCol->spheres[s];
		collisionDist = reach.victimPedPos+sphere->center-reach.fireSource;

		if ( SQR(sphere->radius + reach.info->m_fRadius) > collisionDist.MagnitudeSqr() )
		{
			collided = true;
			break;
		}
		s++;
	}
}

static void
AimLowAtLyingPed(CPed *victimPed, CColModel *&victimPedCol)
{
	if ( IsLyingLow(victimPed) )
		victimPedCol = &CTempColModels::ms_colModelPedGroundHit;
}

static bool
IsPlayingSecondAttack(CEntity *shooter, CWeaponInfo *info)
{
	bool anim2Playing = false;
	if ( RpAnimBlendClumpGetAssociation(shooter->GetClump(), info->m_Anim2ToPlay) )
		anim2Playing = true;
	return anim2Playing;
}

static void
HurtVictim(CWeapon *weapon, CPed *shooterPed, CPed *victimPed, const MeleeBlow &blow)
{
	if ( !victimPed->DyingOrDead() )
		victimPed->ReactToAttack(shooterPed);

	DefendFromMelee(victimPed, blow.localDir, blow.isBat);

	if ( !victimPed->DyingOrDead() )
	{
		InflictMeleeDamage(weapon, shooterPed, victimPed, { blow.info, blow.isBat, blow.anim2Playing, blow.localDir });
	}
}

// How a ped is hit
struct MeleeHit
{
	bool isBat;
	bool anim2Playing;
	int32 localDir;
	float victimPedHealth;
};

static void
KnockDownVictim(CPed *shooterPed, CPed *victimPed, CVector2D &posOffset, const MeleeHit &hit)
{
	if ( !victimPed->OnGround() )
	{
		if ( IsKnockedDown(hit.victimPedHealth, hit.isBat, victimPed) )
		{
			posOffset.Normalise();
			victimPed->bIsStanding = false;
			victimPed->ApplyMoveForce(posOffset.x*-5.0f, posOffset.y*-5.0f, 3.0f);

			FallFromHit(victimPed, hit.isBat, hit.localDir);

			SeekVictim(shooterPed, victimPed);
		}
	}
	else if (DiesOnGround(victimPed, hit.anim2Playing))
	{
		posOffset.Normalise();
		victimPed->bIsStanding = false;
		victimPed->ApplyMoveForce(posOffset.x*-5.0f, posOffset.y*-5.0f, 3.0f);
	}
}

static bool
IsMissed(CPed *victimPed, bool collided)
{
	return IsPlayerGettingUp(victimPed) || !collided;
}

struct MeleeSwing
{
	CWeaponInfo *info;
	bool anim2Playing;
	CVector *fireSource;
};

static void
HitIfInReach(CWeapon *weapon, CPed *shooterPed, CPed *victimPed, const MeleeSwing &swing)
{
	if (!IsTargetOfMelee(shooterPed, victimPed))
		return;

	bool collided = false;

	CColModel *victimPedCol = &CTempColModels::ms_colModelPed1;
	AimLowAtLyingPed(victimPed, victimPedCol);


	float victimPedRadius = victimPed->GetBoundRadius() + swing.info->m_fRadius;
	if (!CanBeHitByMelee(victimPed))
		return;

	CVector victimPedPos = victimPed->GetPosition();
	if ( !(SQR(victimPedRadius) > (victimPedPos-*swing.fireSource).MagnitudeSqr()) )
		return;

	CVector collisionDist;

	FindSphereHit(victimPedCol, { victimPedPos, *swing.fireSource, swing.info }, collisionDist, collided);

	if ( IsMissed(victimPed, collided) )
		return;

	float victimPedHealth = victimPed->m_fHealth;
	CVector bloodPos = *swing.fireSource + (collisionDist*0.7f);

	CVector2D posOffset(shooterPed->GetPosition().x-victimPedPos.x, shooterPed->GetPosition().y-victimPedPos.y);

	int32 localDir = victimPed->GetLocalDirection(posOffset);

	bool isBat = weapon->m_eWeaponType == WEAPONTYPE_BASEBALLBAT;

	HurtVictim(weapon, shooterPed, victimPed, { swing.info, isBat, swing.anim2Playing, localDir });


	AddBloodOfHit(bloodPos, isBat, collisionDist, victimPed);

	KnockDownVictim(shooterPed, victimPed, posOffset, { isBat, swing.anim2Playing, localDir, victimPedHealth });


	weapon->m_eWeaponState = WEAPONSTATE_MELEE_MADECONTACT;

	ReportAssault(shooterPed, victimPed);
}

bool
CWeapon::FireMelee(CEntity *shooter, CVector &fireSource)
{
	ASSERT(shooter!=nil);

	CWeaponInfo *info = GetInfo();

	bool anim2Playing = IsPlayingSecondAttack(shooter, info);

	ASSERT(shooter->IsPed());

	CPed *shooterPed = (CPed*)shooter;

	for ( int32 i = 0; i < shooterPed->m_numNearPeds; i++ )
	{
		CPed *victimPed = shooterPed->m_nearPeds[i];
		ASSERT(victimPed!=nil);

		HitIfInReach(this, shooterPed, victimPed, { info, anim2Playing, &fireSource });
	}

	return true;
}
