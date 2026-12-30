#include "common.h"
#include "ParticleObject.h"
#include "Timer.h"
#include "General.h"
#include "ParticleMgr.h"
#include "Particle.h"
#include "Camera.h"
#include "Game.h"
#include "DMAudio.h"
#include "screendroplets.h"
#include "ParticleObjectSplash.h"

static void
LeaveCloseList(CParticleObject *pobj)
{
	if ( pobj->m_bRemove )
	{
		if ( pobj->m_Type == POBJECT_FIRE_HYDRANT )
			CAudioHydrant::Remove(pobj);
		
		CParticleObject::MoveToList(&CParticleObject::pCloseListHead, &CParticleObject::pUnusedListHead, pobj);
		pobj->m_nState = POBJECTSTATE_FREE;
	}
	else
	{
		CParticleObject::MoveToList(&CParticleObject::pCloseListHead, &CParticleObject::pFarListHead, pobj);
		pobj->m_nState = POBJECTSTATE_UPDATE_FAR;
	}
}

static void
AddFireballSmoke(CParticleObject *pobj)
{
	CVector pos = pobj->GetPosition(); // pobj->m_pParticle->m_vecPosition ?
	CVector vel = pobj->m_vecTarget;
	float size  = pobj->m_fSize;
		
	CVector veloffset   = 0.35f*vel;
	CVector fireballvel = vel;
		
	for ( int32 i = 0; i < pobj->m_nNumEffectCycles; i++ )
	{
		fireballvel.x += CGeneral::GetRandomNumberInRange(-veloffset.x, veloffset.x);
		fireballvel.y += CGeneral::GetRandomNumberInRange(-veloffset.y, veloffset.y);
		fireballvel.z += CGeneral::GetRandomNumberInRange(-veloffset.z, veloffset.z);

		CParticle::AddParticle(PARTICLE_FIREBALL_SMOKE, pos, fireballvel, NULL, size);
	}
}

static void
EmitFireballAndSmoke(CParticleObject *pobj)
{
	if ( pobj->m_pParticle == NULL )
	{
		CVector pos = pobj->GetPosition();
		CVector vel = pobj->m_vecTarget;
		float size  = pobj->m_fSize;
		
		CVector expvel = 1.2f*vel;
		float expsize  = 1.2f*size;
		pobj->m_pParticle = CParticle::AddParticle(PARTICLE_EXPLOSION_MEDIUM, pos, expvel, NULL, expsize);
	}
	else
	{
		AddFireballSmoke(pobj);
	}
}

static void
EmitRocketTrail(CParticleObject *pobj)
{
	if ( pobj->m_pParticle == NULL )
	{
		CVector pos = pobj->GetPosition();
		CVector vel = pobj->m_vecTarget;
		float size  = pobj->m_fSize;
		
		pobj->m_pParticle = CParticle::AddParticle(PARTICLE_EXPLOSION_MEDIUM, pos, vel, NULL, size);
	}
	else
	{
		CVector pos = pobj->m_pParticle->m_vecPosition;
		CVector vel = pobj->m_vecTarget;
		float size  = pobj->m_fSize;
		
		float fireballsize  = size * 1.5f;
		CVector fireballvel = vel * -0.8f;
		
		for ( int32 i = 0; i < pobj->m_nNumEffectCycles; i++ )
		{
			CParticle::AddParticle(PARTICLE_FIREBALL_SMOKE, pos, fireballvel, NULL, fireballsize);
		}
	}
}

static void
EmitFireTrail(CParticleObject *pobj)
{
	for ( int32 i = 0; i < pobj->m_nNumEffectCycles; i++ )
	{
		CVector vel = pobj->m_vecTarget;

		if ( vel.x != 0.0f )
			vel.x += CGeneral::GetRandomNumberInRange(-pobj->m_fRandVal, pobj->m_fRandVal);
		
		if ( vel.y != 0.0f )
			vel.y += CGeneral::GetRandomNumberInRange(-pobj->m_fRandVal, pobj->m_fRandVal);
		
		if ( vel.z != 0.0f )
			vel.z += CGeneral::GetRandomNumberInRange(-pobj->m_fRandVal, pobj->m_fRandVal);
		
		CParticle::AddParticle(pobj->m_ParticleType, pobj->GetPosition(), vel, NULL, pobj->m_fSize,
			CGeneral::GetRandomNumberInRange(-6.0f, 6.0f));
	}
}

static bool
IsParticleCreated(int8 creationChance, const int32 &randVal)
{
	return creationChance == 0
		|| randVal == 0 && creationChance < 0
		|| randVal != 0 && creationChance > 0;
}

static void
FreeWhenTimeIsUp(CParticleObject *self)
{
	if ( self->m_nRemoveTimer != 0 && self->m_nRemoveTimer < CTimer::GetTimeInMilliseconds() )
	{
		CParticleObject::MoveToList(&CParticleObject::pCloseListHead, &CParticleObject::pUnusedListHead, self);
		self->m_nState = POBJECTSTATE_FREE;

		if ( self->m_Type == POBJECT_FIRE_HYDRANT )
			CAudioHydrant::Remove(self);
	}
}

static void
AddParticleWithRandomVelocity(CParticleObject *self, CVector &vel)
{
	if ( vel.x != 0.0f )
		vel.x += CGeneral::GetRandomNumberInRange(-self->m_fRandVal, self->m_fRandVal);

	if ( vel.y != 0.0f )
		vel.y += CGeneral::GetRandomNumberInRange(-self->m_fRandVal, self->m_fRandVal);

	if ( vel.z != 0.0f )
		vel.z += CGeneral::GetRandomNumberInRange(-self->m_fRandVal, self->m_fRandVal);

	CParticle::AddParticle(self->m_ParticleType, self->GetPosition(), vel, NULL,
		self->m_fSize, self->m_Color);
}

static void
AddSmokeAroundFlame(const CVector &pos, const CVector &vel, float size)
{
	CVector smokepos = pos;
	
	smokepos.x += CGeneral::GetRandomNumberInRange(0.625f*-size, 0.625f*size);
	smokepos.y += CGeneral::GetRandomNumberInRange(0.625f*-size, 0.625f*size);
	smokepos.z += CGeneral::GetRandomNumberInRange(0.625f* size, 3.5f  *size);
	
	CParticle::AddParticle(PARTICLE_CARFLAME_SMOKE, smokepos, vel);
}

static void
AddFlameAndSmoke(const CVector &pos, const CVector &vel, float size, const CVector &flamevel)
{
	float flamesize = 0.8f*size;

	CParticle::AddParticle(PARTICLE_FLAME, pos, flamevel, NULL, flamesize);


	for ( int32 i = 0; i < 4; i++ )
	{
		AddSmokeAroundFlame(pos, vel, size);
	}
}

static void
EmitBigFire(CParticleObject *pobj)
{
	CVector pos = pobj->GetPosition();
	CVector vel = pobj->m_vecTarget;
	float size  = pobj->m_fSize;
	
	
	float s = 0.7f*size;
	
	CVector flamevel;
	
	flamevel.x = vel.x;
	flamevel.y = vel.y;
	flamevel.z = CGeneral::GetRandomNumberInRange(0.0125f*s, 0.1f*s);
	
	AddFlameAndSmoke(pos, vel, size, flamevel);
}

static void
PickRandomValue(CParticleObject *self, int32 &randVal)
{
	if ( self->m_nCreationChance != 0 )
		randVal = CGeneral::GetRandomNumber() % self->m_nCreationChance;
}

static void
EmitGunflash(CParticleObject *object)
{
	CRGBA flashcolor(120, 120, 120, 255);
	
	CVector vel = object->m_vecTarget;
	CVector pos = object->GetPosition();

	float size = 1.0f;
	if ( object->m_fSize != 0.0f )
		size = object->m_fSize;
	
	CParticle::AddParticle(PARTICLE_GUNFLASH, pos, CVector(0.0f, 0.0f, 0.0f), NULL, 0.12f*size, flashcolor);
	
	pos += size * (0.06f * vel);
	CParticle::AddParticle(PARTICLE_GUNFLASH, pos, CVector(0.0f, 0.0f, 0.0f), NULL, 0.08f*size, flashcolor);
	
	pos += size * (0.04f * vel);
	CParticle::AddParticle(PARTICLE_GUNFLASH, pos, CVector(0.0f, 0.0f, 0.0f), NULL, 0.04f*size, flashcolor);
	
	CVector smokepos = object->GetPosition();
	CVector smokevel = 0.1f * vel;
	CParticle::AddParticle(PARTICLE_GUNSMOKE2, smokepos, smokevel, NULL, 0.005f*size);
}

static void
AddSmokeAboveFire(const CVector &pos, const CVector &vel, float size)
{
	CVector possmoke = pos;

	possmoke.x += CGeneral::GetRandomNumberInRange(0.625f*-size, size*0.625f);
	possmoke.y += CGeneral::GetRandomNumberInRange(0.625f*-size, size*0.625f);
	possmoke.z += CGeneral::GetRandomNumberInRange(0.625f* size, size*2.5f);

	CParticle::AddParticle(PARTICLE_CARFLAME_SMOKE, possmoke, vel);
}

static void
AddFireWithSmoke(CParticleObject *self)
{
	CVector pos = self->GetPosition();
	CVector vel = self->m_vecTarget;
	float size  = self->m_fSize;

	CVector flamevel;

	flamevel.x = vel.x;
	flamevel.y = vel.y;
	flamevel.z = CGeneral::GetRandomNumberInRange(0.0125f*size, 0.1f*size);
	
	CParticle::AddParticle(PARTICLE_FLAME, pos, flamevel, NULL, size);


	AddSmokeAboveFire(pos, vel, size);
}

static bool
HasLeftCloseRange(CParticleObject *self)
{
	if ( !CGame::playingIntro )
	{
		if ( (self->GetPosition() - TheCamera.GetPosition()).MagnitudeSqr2D() > SQR(100.0f) )
		{
			LeaveCloseList(self);
			
			return true;
		}
	}
	return false;
}

static void
EmitShotgunFlash(CParticleObject *pobj)
{
	CRGBA flashcolor(120, 120, 120, 255);
	
	CVector vel = pobj->m_vecTarget;
	
	float size = 1.0f;
	if ( pobj->m_fSize != 0.0f )
		size = pobj->m_fSize;
	
	CVector pos = pobj->GetPosition();
											
	CVector velstep  = size * (0.1f * vel);
	CVector flashpos = pos;
	
	flashpos += velstep;
	CParticle::AddParticle(PARTICLE_GUNFLASH, flashpos, CVector(0.0f, 0.0f, 0.0f), NULL, 0.0f, flashcolor);
	
	flashpos += velstep;
	CParticle::AddParticle(PARTICLE_GUNFLASH, flashpos, CVector(0.0f, 0.0f, 0.0f), NULL, 0.15f*size, flashcolor);
	
	flashpos += velstep;
	CParticle::AddParticle(PARTICLE_GUNFLASH, flashpos, CVector(0.0f, 0.0f, 0.0f), NULL, 0.2f*size, flashcolor);
	
	
	CParticle::AddParticle(PARTICLE_GUNFLASH, pos, CVector(0.0f, 0.0f, 0.0f), NULL, 0.0f, flashcolor);
	
	CVector smokepos = pobj->GetPosition();
	CVector smokevel = 0.1f*vel;
	CParticle::AddParticle(PARTICLE_GUNSMOKE2, smokepos, smokevel, NULL, 0.1f*size);
}

static void
EmitAtSameVelocity(CParticleObject *object)
{
	for ( int32 i = 0; i < object->m_nNumEffectCycles; i++ )
	{
		CParticle::AddParticle(object->m_ParticleType, object->GetPosition(), object->m_vecTarget, NULL,
			object->m_fSize, object->m_Color);
	}
}

static void
EmitAtRandomVelocity(CParticleObject *object)
{
	for ( int32 i = 0; i < object->m_nNumEffectCycles; i++ )
	{
		CVector vel = object->m_vecTarget;
		
		AddParticleWithRandomVelocity(object, vel);
	}
}

static void
EmitFlash(CParticleObject *object)
{
	switch ( object->m_Type )
	{
		case POBJECT_CATALINAS_GUNFLASH:
		{
			EmitGunflash(object);
			
			break;
		}
		
		case POBJECT_CATALINAS_SHOTGUNFLASH:
		{
			EmitShotgunFlash(object);
			break;
		}
		
		default:
		{
			if (object->m_fRandVal == 0.0f) {
				EmitAtSameVelocity(object);
				break;
			}

			EmitAtRandomVelocity(object);
			
			break;
		}
	}
}

static void
EmitSplash(CParticleObject *object)
{
	switch ( object->m_Type )
	{
		case POBJECT_PED_WATER_SPLASH:
		{
			EmitPedSplash(object);
			break;
		}
		
		case POBJECT_CAR_WATER_SPLASH:
		{
			EmitCarSplash(object);
			break;
		}
		
		case POBJECT_SPLASHES_AROUND:
		{
			EmitSplashesAround(object);
			break;
		}
		
		default:
			EmitFlash(object);
			break;
	}
}

static void
EmitParticles(CParticleObject *object)
{
	switch ( object->m_Type )
	{
		case POBJECT_SMALL_FIRE:
		{
			AddFireWithSmoke(object);
            
			break;
		}
		
		case POBJECT_BIG_FIRE:
		{
			EmitBigFire(object);
			break;
		}
		
		case POBJECT_FIREBALL_AND_SMOKE:
		{
			EmitFireballAndSmoke(object);
			break;
		}
		
		case POBJECT_ROCKET_TRAIL:
		{
			EmitRocketTrail(object);
			break;
		}
		
		case POBJECT_FIRE_TRAIL:
		{
			EmitFireTrail(object);
			break;
		}
		
		default:
			EmitSplash(object);
			break;
	}
}

void CParticleObject::UpdateClose(void)
{
	if ( HasLeftCloseRange(this) )
		return;
	
	if ( ++this->m_nFrameCounter >= this->m_nSkipFrames )
    {
		this->m_nFrameCounter = 0;
		
		int32 randVal;
		PickRandomValue(this, randVal);
		
		if (   IsParticleCreated(this->m_nCreationChance, randVal))
		{
			EmitParticles(this);
		}
	}
	
	FreeWhenTimeIsUp(this);
}

void
CParticleObject::UpdateFar(void)
{
	if ( this->m_nRemoveTimer != 0 && this->m_nRemoveTimer < CTimer::GetTimeInMilliseconds() )
	{
		MoveToList(&pFarListHead, &pUnusedListHead, this);
		this->m_nState = POBJECTSTATE_FREE;
		
		if ( this->m_Type == POBJECT_FIRE_HYDRANT )
			CAudioHydrant::Remove(this);
	}
	
	CVector2D dist = this->GetPosition() - TheCamera.GetPosition();
	if ( dist.MagnitudeSqr() < SQR(100.0f)/*10000.0f*/ )
	{
		MoveToList(&pFarListHead, &pCloseListHead, this);
		this->m_nState = POBJECTSTATE_UPDATE_CLOSE;
	}
}
