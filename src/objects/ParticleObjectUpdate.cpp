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

static void
AddSmallOrLargeSplash(CParticleObject *pobj, const CVector &splashpos)
{
	if ( CGeneral::GetRandomNumber() & 1 )
	{
		CParticle::AddParticle(PARTICLE_RAIN_SPLASH,   splashpos, CVector(0.0f, 0.0f, 0.0f),
			NULL, 0.1f,  pobj->m_Color);
	}
	else
	{
		CParticle::AddParticle(PARTICLE_RAIN_SPLASHUP, splashpos, CVector(0.0f, 0.0f, 0.0f),
			NULL, 0.12f, pobj->m_Color);
	}
}

static void
EmitSplashesAround(CParticleObject *pobj)
{
	CVector pos = pobj->GetPosition();
	float size  = pobj->m_fSize;
	
	for ( int32 i = 0; i < pobj->m_nNumEffectCycles; i++ )
	{
		CVector splashpos = pos;
		
		splashpos.x += CGeneral::GetRandomNumberInRange(-size, size);
		splashpos.y += CGeneral::GetRandomNumberInRange(-size, size);

		AddSmallOrLargeSplash(pobj, splashpos);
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

#ifndef PC_PARTICLE
static void
SplashToAllSidesOfCar(CParticleObject *object)
{
	CVector pos;
	CVector vel;

	for ( int32 i = -3; i < 4; i++ )
	{
		pos = object->GetPosition();
		pos += CVector(-1.5f, 0.5f * float(i), 0.0f);
		

		vel = object->m_vecTarget;
		vel.x += -3.0f * CGeneral::GetRandomNumberInRange(0.001f, 0.006f);
		vel.y += float(i) * CGeneral::GetRandomNumberInRange(0.001f, 0.006f);
		vel.z += CGeneral::GetRandomNumberInRange(0.03f, 0.06f);
		CParticle::AddParticle(PARTICLE_CAR_SPLASH, pos, vel, NULL, 0.0f, object->m_Color);
	
	
		pos = object->GetPosition();
		pos += CVector(1.5f, 0.5f * float(i), 0.0f);
		
		vel = object->m_vecTarget;
		vel.x += 3.0f * CGeneral::GetRandomNumberInRange(0.001f, 0.006f);
		vel.y += float(i) * CGeneral::GetRandomNumberInRange(0.001f, 0.006f);
		vel.z += CGeneral::GetRandomNumberInRange(0.03f, 0.06f);
		CParticle::AddParticle(PARTICLE_CAR_SPLASH, pos, vel, NULL, 0.0f, object->m_Color);
	
	
		pos = object->GetPosition();
		pos += CVector(0.5f * float(i), -1.5f, 0.0f);

		vel = object->m_vecTarget;
		vel.x += float(i) * CGeneral::GetRandomNumberInRange(0.001f, 0.006f);
		vel.y += -3.0f * CGeneral::GetRandomNumberInRange(0.001f, 0.006f);
		vel.z += CGeneral::GetRandomNumberInRange(0.03f, 0.06f);
		CParticle::AddParticle(PARTICLE_CAR_SPLASH, pos, vel, NULL, 0.0f, object->m_Color);
	
	
		pos = object->GetPosition();
		pos += CVector(0.5f * float(i), 1.5f, 0.0f);


		vel = object->m_vecTarget;
		vel.x += float(i) * CGeneral::GetRandomNumberInRange(0.001f, 0.006f);
		vel.y += 3.0f * CGeneral::GetRandomNumberInRange(0.001f, 0.006f);
		vel.z += CGeneral::GetRandomNumberInRange(0.03f, 0.06f);						
		CParticle::AddParticle(PARTICLE_CAR_SPLASH, pos, vel, NULL, 0.0f, object->m_Color);
	}
}
#endif

#ifndef PC_PARTICLE
static void
SplashAroundCar(CParticleObject *object)
{
	CVector pos;
	CVector vel;

	for ( int32 i = 0; i < 8; i++ )
	{	
		pos = object->GetPosition();
		pos.x += CGeneral::GetRandomNumberInRange(-3.0f, 3.0f);
		pos.y += CGeneral::GetRandomNumberInRange(-3.0f, 3.0f);

		vel = object->m_vecTarget;			
		vel.z += CGeneral::GetRandomNumberInRange(0.03f, 0.06f);
		CParticle::AddParticle(PARTICLE_CAR_SPLASH, pos, vel, NULL, 0.0f, object->m_Color);
	}
}
#endif

#ifndef PC_PARTICLE
static void
SplashToAllSidesOfPed(CParticleObject *object)
{
	CVector pos;
	CVector vel;

	for ( int32 i = -2; i < 2; i++ )
	{
		pos = object->GetPosition();
		pos += CVector(-0.75f, 0.5f * float(i), 0.0f);
	
		vel = object->m_vecTarget;					
		vel.x += -1.5     * CGeneral::GetRandomNumberInRange(0.001f, 0.006f);
		vel.y += float(i) * CGeneral::GetRandomNumberInRange(0.001f, 0.006f);
		vel.z += CGeneral::GetRandomNumberInRange(0.03f, 0.06f);
		CParticle::AddParticle(PARTICLE_PED_SPLASH, pos, vel, NULL, 0.8f, object->m_Color);
	
		pos = object->GetPosition();
		pos += CVector(0.75f, 0.5f * float(i), 0.0f);
	
		vel = object->m_vecTarget;
		vel.x += 1.5f     * CGeneral::GetRandomNumberInRange(0.001f, 0.006f);
		vel.y += float(i) * CGeneral::GetRandomNumberInRange(0.001f, 0.006f);
		vel.z += CGeneral::GetRandomNumberInRange(0.03f, 0.06f);
		CParticle::AddParticle(PARTICLE_PED_SPLASH, pos, vel, NULL, 0.8f, object->m_Color);
	
		pos = object->GetPosition();
		pos += CVector(0.5f * float(i), -0.75, 0.0f);
	
		vel = object->m_vecTarget;
		vel.x += float(i) * CGeneral::GetRandomNumberInRange(0.001f, 0.006f);
		vel.y += -1.5f    * CGeneral::GetRandomNumberInRange(0.001f, 0.006f);
		vel.z += CGeneral::GetRandomNumberInRange(0.03f, 0.06f);					
		CParticle::AddParticle(PARTICLE_PED_SPLASH, pos, vel, NULL, 0.8f, object->m_Color);
	
		
		pos = object->GetPosition();
		pos += CVector(0.5f * float(i), 0.75, 0.0f);
		
		vel = object->m_vecTarget;
		vel.x += float(i) * CGeneral::GetRandomNumberInRange(0.001f, 0.006f);
		vel.y += 1.5f     * CGeneral::GetRandomNumberInRange(0.001f, 0.006f);
		vel.z += CGeneral::GetRandomNumberInRange(0.03f, 0.06f);
		CParticle::AddParticle(PARTICLE_PED_SPLASH, pos, vel, NULL, 0.8f, object->m_Color);
	}
}
#endif

#ifndef PC_PARTICLE
static void
SplashAroundPed(CParticleObject *pobj)
{
	CVector pos;
	CVector vel;
		
	SplashToAllSidesOfPed(pobj);
					
	
	for ( int32 i = 0; i < 4; i++ )	
	{
		pos = pobj->GetPosition();
		
		pos.x += CGeneral::GetRandomNumberInRange(-1.5f, 1.5f);
		pos.y += CGeneral::GetRandomNumberInRange(-1.5f, 1.5f);
		pos.z += CGeneral::GetRandomNumberInRange(0.03f, 0.06f);

		vel = pobj->m_vecTarget;
		CParticle::AddParticle(PARTICLE_PED_SPLASH, pos, vel, NULL, 0.8f, pobj->m_Color);
	}
}
#endif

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
			switch ( this->m_Type )
			{
				case POBJECT_SMALL_FIRE:
				{
					AddFireWithSmoke(this);
            
					break;
				}
				
				case POBJECT_BIG_FIRE:
				{
					EmitBigFire(this);
					break;
				}
				
				case POBJECT_FIREBALL_AND_SMOKE:
				{
					EmitFireballAndSmoke(this);
					break;
				}
				
				case POBJECT_ROCKET_TRAIL:
				{
					EmitRocketTrail(this);
					break;
				}
				
				case POBJECT_FIRE_TRAIL:
				{
					EmitFireTrail(this);
					break;
				}
				
				case POBJECT_PED_WATER_SPLASH:
				{
#ifdef PC_PARTICLE
					CRGBA colorsmoke(255, 255, 255, 196);
					
					CVector pos = this->GetPosition();
					CVector vel = this->m_vecTarget;
					
					for ( int32 i = 0; i < 3; i++ )
					{
						int32 angle = 90 * i;
						float fCos = CParticle::Cos(angle);
						float fSin = CParticle::Sin(angle);
						
						CVector splashpos;
						CVector splashvel;
												
						splashpos = pos + CVector(0.75f*fCos, 0.75f*fSin, 0.0f);
						splashvel = vel + CVector(0.05f*fCos, 0.05f*fSin, CGeneral::GetRandomNumberInRange(0.04f, 0.08f));
						
						CParticle::AddParticle(PARTICLE_RUBBER_SMOKE, splashpos, splashvel, NULL,
							CGeneral::GetRandomNumberInRange(0.1f, 0.8f), colorsmoke);
						CParticle::AddParticle(PARTICLE_CAR_SPLASH, splashpos, splashvel, NULL,
							CGeneral::GetRandomNumberInRange(0.1f, 0.5f), this->m_Color);
						

						splashpos = pos + CVector(0.75f*fCos, 0.75f*-fSin, 0.0f);
						splashvel = vel + CVector(0.05f*fCos, 0.05f*-fSin, CGeneral::GetRandomNumberInRange(0.04f, 0.08f));
						
						
						CParticle::AddParticle(PARTICLE_RUBBER_SMOKE, splashpos, splashvel, NULL,
							CGeneral::GetRandomNumberInRange(0.1f, 0.8f), colorsmoke);
						CParticle::AddParticle(PARTICLE_CAR_SPLASH, splashpos, splashvel, NULL,
							CGeneral::GetRandomNumberInRange(0.1f, 0.5f), this->m_Color);
						
						
						splashpos = pos + CVector(0.75f*-fCos, 0.75f*fSin, 0.0f);
						splashvel = vel + CVector(0.05f*-fCos, 0.05f*fSin, CGeneral::GetRandomNumberInRange(0.04f, 0.08f));
						
						
						CParticle::AddParticle(PARTICLE_RUBBER_SMOKE, splashpos, splashvel, NULL,
							CGeneral::GetRandomNumberInRange(0.1f, 0.8f), colorsmoke);
						CParticle::AddParticle(PARTICLE_CAR_SPLASH, splashpos, splashvel, NULL,
							CGeneral::GetRandomNumberInRange(0.1f, 0.5f), this->m_Color);
						
						
						splashpos = pos + CVector(0.75f*-fCos, 0.75f*-fSin, 0.0f);
						splashvel = vel + CVector(0.05f*-fCos, 0.05f*-fSin, CGeneral::GetRandomNumberInRange(0.04f, 0.08f));
						
						CParticle::AddParticle(PARTICLE_RUBBER_SMOKE, splashpos, splashvel, NULL,
							CGeneral::GetRandomNumberInRange(0.1f, 0.8f), colorsmoke);
						CParticle::AddParticle(PARTICLE_CAR_SPLASH, splashpos, splashvel, NULL,
							CGeneral::GetRandomNumberInRange(0.1f, 0.5f), this->m_Color);
					}
					
					for ( int32 i = 0; i < 1; i++ )
					{
						int32 angle = 180 * (i + 1);
						
						float fCos = CParticle::Cos(angle);
						float fSin = CParticle::Sin(angle);
						
						CVector splashpos;
						CVector splashvel;
						
						splashpos = pos + CVector(0.5f*fCos, 0.5f*fSin, 0.0f);
						splashvel = vel;
						splashvel.x += CGeneral::GetRandomNumberInRange(-0.25f, 0.25f) * fCos;
						splashvel.y += CGeneral::GetRandomNumberInRange(-0.25f, 0.25f) * fSin;
						splashvel.z += CGeneral::GetRandomNumberInRange(0.05f, 0.25f);
						
						CParticle::AddParticle(PARTICLE_CAR_SPLASH, splashpos, splashvel, NULL,
							CGeneral::GetRandomNumberInRange(0.4f, 1.0f), this->m_Color);
						
						
						splashpos = pos + CVector(0.5f*fCos, 0.5f*-fSin, 0.0f);
						splashvel = vel;
						splashvel.x += CGeneral::GetRandomNumberInRange(-0.25f, 0.25f) *  fCos;
						splashvel.y += CGeneral::GetRandomNumberInRange(-0.25f, 0.25f) * -fSin;
						splashvel.z += CGeneral::GetRandomNumberInRange(0.05f, 0.25f);

						CParticle::AddParticle(PARTICLE_CAR_SPLASH, splashpos, splashvel, NULL,
							CGeneral::GetRandomNumberInRange(0.4f, 1.0f), this->m_Color);
						
						
						splashpos = pos + CVector(0.5f*-fCos, 0.5f*fSin, 0.0f);
						splashvel = vel;
						splashvel.x += CGeneral::GetRandomNumberInRange(-0.25f, 0.25f) * -fCos;
						splashvel.y += CGeneral::GetRandomNumberInRange(-0.25f, 0.25f) *  fSin;
						splashvel.z += CGeneral::GetRandomNumberInRange(0.05f, 0.25f);

						CParticle::AddParticle(PARTICLE_CAR_SPLASH, splashpos, splashvel, NULL,
							CGeneral::GetRandomNumberInRange(0.4f, 1.0f), this->m_Color);
						
						
						splashpos = pos + CVector(0.5f*-fCos, 0.5f*-fSin, 0.0f);
						splashvel = vel;
						splashvel.x += CGeneral::GetRandomNumberInRange(-0.25f, 0.25f) * -fCos;
						splashvel.y += CGeneral::GetRandomNumberInRange(-0.25f, 0.25f) * -fSin;
						splashvel.z += CGeneral::GetRandomNumberInRange(0.05f, 0.25f);

						CParticle::AddParticle(PARTICLE_CAR_SPLASH, splashpos, splashvel, NULL,
							CGeneral::GetRandomNumberInRange(0.4f, 1.0f), this->m_Color);
					}
#else
					SplashAroundPed(this);
#endif
					break;
				}
				
				case POBJECT_CAR_WATER_SPLASH:
				{
#ifdef PC_PARTICLE
					CRGBA colorsmoke(255, 255, 255, 196);
					
					CVector pos = this->GetPosition();
					CVector vel = this->m_vecTarget;
					
					float size = CGeneral::GetRandomNumberInRange(1.0f, 2.5f);
					
					for ( int32 i = 0; i < 3; i++ )
					{
						int32 angle = 90 * i;
						
						float fCos = CParticle::Cos(angle);
						float fSin = CParticle::Sin(angle);
						
						CVector splashpos;
						CVector splashvel;
						
						splashpos = pos + CVector(2.0f*fCos, 2.0f*fSin, 0.0f);
						splashvel = vel;
						splashvel.x += CGeneral::GetRandomNumberInRange(-0.5f, 0.5f) * fCos;
						splashvel.y += CGeneral::GetRandomNumberInRange(-0.5f, 0.5f) * fSin;
						splashvel.z += CGeneral::GetRandomNumberInRange(0.01f, 0.03f);
						
						CParticle::AddParticle(PARTICLE_RUBBER_SMOKE, splashpos, splashvel, NULL, size, colorsmoke);
						CParticle::AddParticle(PARTICLE_CAR_SPLASH, splashpos, splashvel, NULL, 0.0f, this->m_Color);
						

						splashpos = pos + CVector(2.0f*fCos, 2.0f*-fSin, 0.0f);						
						splashvel = vel;
						splashvel.x += CGeneral::GetRandomNumberInRange(-0.5f, 0.5f) * fCos;
						splashvel.y += CGeneral::GetRandomNumberInRange(-0.5f, 0.5f) * -fSin;
						splashvel.z += CGeneral::GetRandomNumberInRange(0.01f, 0.03f);
						
						CParticle::AddParticle(PARTICLE_RUBBER_SMOKE, splashpos, splashvel, NULL, size, colorsmoke);
						CParticle::AddParticle(PARTICLE_CAR_SPLASH, splashpos, splashvel, NULL, 0.0f, this->m_Color);
						
						splashpos = pos + CVector(2.0f*-fCos, 2.0f*fSin, 0.0f);
						splashvel = vel;
						splashvel.x += CGeneral::GetRandomNumberInRange(-0.5f, 0.5f) * -fCos;
						splashvel.y += CGeneral::GetRandomNumberInRange(-0.5f, 0.5f) * fSin;
						splashvel.z += CGeneral::GetRandomNumberInRange(0.01f, 0.03f);
						
						CParticle::AddParticle(PARTICLE_RUBBER_SMOKE, splashpos, splashvel, NULL, size, colorsmoke);
						CParticle::AddParticle(PARTICLE_CAR_SPLASH, splashpos, splashvel, NULL, 0.0f, this->m_Color);
						
						splashpos = pos + CVector(2.0f*-fCos, 2.0f*-fSin, 0.0f);
						splashvel = vel;
						splashvel.x += CGeneral::GetRandomNumberInRange(-0.5f, 0.5f) * -fCos;
						splashvel.y += CGeneral::GetRandomNumberInRange(-0.5f, 0.5f) * -fSin;
						splashvel.z += CGeneral::GetRandomNumberInRange(0.01f, 0.03f);
						
						CParticle::AddParticle(PARTICLE_RUBBER_SMOKE, splashpos, splashvel, NULL, size, colorsmoke);
						CParticle::AddParticle(PARTICLE_CAR_SPLASH, splashpos, splashvel, NULL, 0.0f, this->m_Color);
					}
					
					for ( int32 i = 0; i < 1; i++ )
					{
						int32 angle = 180 * (i + 1);
						
						float fCos = CParticle::Cos(angle);
						float fSin = CParticle::Sin(angle);
						
						CVector splashpos;
						CVector splashvel;
						
						
						splashpos = pos + CVector(1.25f*fCos, 1.25f*fSin, 0.0f);
						splashvel = vel;
						splashvel.x += CGeneral::GetRandomNumberInRange(-0.1f, 0.1f) * fCos;
						splashvel.y += CGeneral::GetRandomNumberInRange(-0.1f, 0.1f) * fSin;
						splashvel.z += CGeneral::GetRandomNumberInRange(0.26f, 0.53f);
						CParticle::AddParticle(PARTICLE_CAR_SPLASH, splashpos, splashvel, NULL, 0.0f, this->m_Color);
						
						splashpos = pos + CVector(1.25f*fCos, 1.25f*-fSin, 0.0f);						
						splashvel = vel;
						splashvel.x += CGeneral::GetRandomNumberInRange(-0.1f, 0.1f) * fCos;
						splashvel.y += CGeneral::GetRandomNumberInRange(-0.1f, 0.1f) * -fSin;
						splashvel.z += CGeneral::GetRandomNumberInRange(0.26f, 0.53f);
						CParticle::AddParticle(PARTICLE_CAR_SPLASH, splashpos, splashvel, NULL, 0.0f, this->m_Color);
						
						splashpos = pos + CVector(1.25f*-fCos, 1.25f*fSin, 0.0f);						
						splashvel = vel;
						splashvel.x += CGeneral::GetRandomNumberInRange(-0.1f, 0.1f) * -fCos;
						splashvel.y += CGeneral::GetRandomNumberInRange(-0.1f, 0.1f) * fSin;
						splashvel.z += CGeneral::GetRandomNumberInRange(0.26f, 0.53f);
						CParticle::AddParticle(PARTICLE_CAR_SPLASH, splashpos, splashvel, NULL, 0.0f, this->m_Color);

						splashpos = pos + CVector(1.25f*-fCos, 1.25f*-fSin, 0.0f);						
						splashvel = vel;
						splashvel.x += CGeneral::GetRandomNumberInRange(-0.1f, 0.1f) * -fCos;
						splashvel.y += CGeneral::GetRandomNumberInRange(-0.1f, 0.1f) * -fSin;
						splashvel.z += CGeneral::GetRandomNumberInRange(0.26f, 0.53f);
						CParticle::AddParticle(PARTICLE_CAR_SPLASH, splashpos, splashvel, NULL, 0.0f, this->m_Color);
					}
#else
					CVector pos;
					CVector vel;
						
					SplashToAllSidesOfCar(this);
					
					SplashAroundCar(this);
#endif				
					break;
				}
				
				case POBJECT_SPLASHES_AROUND:
				{
					EmitSplashesAround(this);
					break;
				}
				
				case POBJECT_CATALINAS_GUNFLASH:
				{
					EmitGunflash(this);
					
					break;
				}
				
				case POBJECT_CATALINAS_SHOTGUNFLASH:
				{
					EmitShotgunFlash(this);
					break;
				}
				
				default:
				{
					if (this->m_fRandVal == 0.0f) {
						EmitAtSameVelocity(this);
						break;
					}

					EmitAtRandomVelocity(this);
					
					break;
				}
			}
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
