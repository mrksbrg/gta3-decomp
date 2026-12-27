#include "common.h"
#include "ParticleObject.h"
#include "General.h"
#include "Particle.h"
#include "ParticleObjectSplash.h"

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

void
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

#ifdef PC_PARTICLE
static void
SplashHighAtCar(CParticleObject *object, const CVector &pos, const CVector &vel)
{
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
		CParticle::AddParticle(PARTICLE_CAR_SPLASH, splashpos, splashvel, NULL, 0.0f, object->m_Color);
				
		splashpos = pos + CVector(1.25f*fCos, 1.25f*-fSin, 0.0f);						
		splashvel = vel;
		splashvel.x += CGeneral::GetRandomNumberInRange(-0.1f, 0.1f) * fCos;
		splashvel.y += CGeneral::GetRandomNumberInRange(-0.1f, 0.1f) * -fSin;
		splashvel.z += CGeneral::GetRandomNumberInRange(0.26f, 0.53f);
		CParticle::AddParticle(PARTICLE_CAR_SPLASH, splashpos, splashvel, NULL, 0.0f, object->m_Color);
				
		splashpos = pos + CVector(1.25f*-fCos, 1.25f*fSin, 0.0f);						
		splashvel = vel;
		splashvel.x += CGeneral::GetRandomNumberInRange(-0.1f, 0.1f) * -fCos;
		splashvel.y += CGeneral::GetRandomNumberInRange(-0.1f, 0.1f) * fSin;
		splashvel.z += CGeneral::GetRandomNumberInRange(0.26f, 0.53f);
		CParticle::AddParticle(PARTICLE_CAR_SPLASH, splashpos, splashvel, NULL, 0.0f, object->m_Color);

		splashpos = pos + CVector(1.25f*-fCos, 1.25f*-fSin, 0.0f);						
		splashvel = vel;
		splashvel.x += CGeneral::GetRandomNumberInRange(-0.1f, 0.1f) * -fCos;
		splashvel.y += CGeneral::GetRandomNumberInRange(-0.1f, 0.1f) * -fSin;
		splashvel.z += CGeneral::GetRandomNumberInRange(0.26f, 0.53f);
		CParticle::AddParticle(PARTICLE_CAR_SPLASH, splashpos, splashvel, NULL, 0.0f, object->m_Color);
	}
}
#endif

void
EmitCarSplash(CParticleObject *object)
{
#ifdef PC_PARTICLE
	CRGBA colorsmoke(255, 255, 255, 196);
			
	CVector pos = object->GetPosition();
	CVector vel = object->m_vecTarget;
			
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
		CParticle::AddParticle(PARTICLE_CAR_SPLASH, splashpos, splashvel, NULL, 0.0f, object->m_Color);
				

		splashpos = pos + CVector(2.0f*fCos, 2.0f*-fSin, 0.0f);						
		splashvel = vel;
		splashvel.x += CGeneral::GetRandomNumberInRange(-0.5f, 0.5f) * fCos;
		splashvel.y += CGeneral::GetRandomNumberInRange(-0.5f, 0.5f) * -fSin;
		splashvel.z += CGeneral::GetRandomNumberInRange(0.01f, 0.03f);
				
		CParticle::AddParticle(PARTICLE_RUBBER_SMOKE, splashpos, splashvel, NULL, size, colorsmoke);
		CParticle::AddParticle(PARTICLE_CAR_SPLASH, splashpos, splashvel, NULL, 0.0f, object->m_Color);
				
		splashpos = pos + CVector(2.0f*-fCos, 2.0f*fSin, 0.0f);
		splashvel = vel;
		splashvel.x += CGeneral::GetRandomNumberInRange(-0.5f, 0.5f) * -fCos;
		splashvel.y += CGeneral::GetRandomNumberInRange(-0.5f, 0.5f) * fSin;
		splashvel.z += CGeneral::GetRandomNumberInRange(0.01f, 0.03f);
				
		CParticle::AddParticle(PARTICLE_RUBBER_SMOKE, splashpos, splashvel, NULL, size, colorsmoke);
		CParticle::AddParticle(PARTICLE_CAR_SPLASH, splashpos, splashvel, NULL, 0.0f, object->m_Color);
				
		splashpos = pos + CVector(2.0f*-fCos, 2.0f*-fSin, 0.0f);
		splashvel = vel;
		splashvel.x += CGeneral::GetRandomNumberInRange(-0.5f, 0.5f) * -fCos;
		splashvel.y += CGeneral::GetRandomNumberInRange(-0.5f, 0.5f) * -fSin;
		splashvel.z += CGeneral::GetRandomNumberInRange(0.01f, 0.03f);
				
		CParticle::AddParticle(PARTICLE_RUBBER_SMOKE, splashpos, splashvel, NULL, size, colorsmoke);
		CParticle::AddParticle(PARTICLE_CAR_SPLASH, splashpos, splashvel, NULL, 0.0f, object->m_Color);
	}
			
	SplashHighAtCar(object, pos, vel);
#else
	CVector pos;
	CVector vel;
				
	SplashToAllSidesOfCar(object);
			
	SplashAroundCar(object);
#endif				
}

void
EmitPedSplash(CParticleObject *object)
{
#ifdef PC_PARTICLE
	CRGBA colorsmoke(255, 255, 255, 196);
			
	CVector pos = object->GetPosition();
	CVector vel = object->m_vecTarget;
			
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
			CGeneral::GetRandomNumberInRange(0.1f, 0.5f), object->m_Color);
				

		splashpos = pos + CVector(0.75f*fCos, 0.75f*-fSin, 0.0f);
		splashvel = vel + CVector(0.05f*fCos, 0.05f*-fSin, CGeneral::GetRandomNumberInRange(0.04f, 0.08f));
				
				
		CParticle::AddParticle(PARTICLE_RUBBER_SMOKE, splashpos, splashvel, NULL,
			CGeneral::GetRandomNumberInRange(0.1f, 0.8f), colorsmoke);
		CParticle::AddParticle(PARTICLE_CAR_SPLASH, splashpos, splashvel, NULL,
			CGeneral::GetRandomNumberInRange(0.1f, 0.5f), object->m_Color);
				
				
		splashpos = pos + CVector(0.75f*-fCos, 0.75f*fSin, 0.0f);
		splashvel = vel + CVector(0.05f*-fCos, 0.05f*fSin, CGeneral::GetRandomNumberInRange(0.04f, 0.08f));
				
				
		CParticle::AddParticle(PARTICLE_RUBBER_SMOKE, splashpos, splashvel, NULL,
			CGeneral::GetRandomNumberInRange(0.1f, 0.8f), colorsmoke);
		CParticle::AddParticle(PARTICLE_CAR_SPLASH, splashpos, splashvel, NULL,
			CGeneral::GetRandomNumberInRange(0.1f, 0.5f), object->m_Color);
				
				
		splashpos = pos + CVector(0.75f*-fCos, 0.75f*-fSin, 0.0f);
		splashvel = vel + CVector(0.05f*-fCos, 0.05f*-fSin, CGeneral::GetRandomNumberInRange(0.04f, 0.08f));
				
		CParticle::AddParticle(PARTICLE_RUBBER_SMOKE, splashpos, splashvel, NULL,
			CGeneral::GetRandomNumberInRange(0.1f, 0.8f), colorsmoke);
		CParticle::AddParticle(PARTICLE_CAR_SPLASH, splashpos, splashvel, NULL,
			CGeneral::GetRandomNumberInRange(0.1f, 0.5f), object->m_Color);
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
			CGeneral::GetRandomNumberInRange(0.4f, 1.0f), object->m_Color);
				
				
		splashpos = pos + CVector(0.5f*fCos, 0.5f*-fSin, 0.0f);
		splashvel = vel;
		splashvel.x += CGeneral::GetRandomNumberInRange(-0.25f, 0.25f) *  fCos;
		splashvel.y += CGeneral::GetRandomNumberInRange(-0.25f, 0.25f) * -fSin;
		splashvel.z += CGeneral::GetRandomNumberInRange(0.05f, 0.25f);

		CParticle::AddParticle(PARTICLE_CAR_SPLASH, splashpos, splashvel, NULL,
			CGeneral::GetRandomNumberInRange(0.4f, 1.0f), object->m_Color);
				
				
		splashpos = pos + CVector(0.5f*-fCos, 0.5f*fSin, 0.0f);
		splashvel = vel;
		splashvel.x += CGeneral::GetRandomNumberInRange(-0.25f, 0.25f) * -fCos;
		splashvel.y += CGeneral::GetRandomNumberInRange(-0.25f, 0.25f) *  fSin;
		splashvel.z += CGeneral::GetRandomNumberInRange(0.05f, 0.25f);

		CParticle::AddParticle(PARTICLE_CAR_SPLASH, splashpos, splashvel, NULL,
			CGeneral::GetRandomNumberInRange(0.4f, 1.0f), object->m_Color);
				
				
		splashpos = pos + CVector(0.5f*-fCos, 0.5f*-fSin, 0.0f);
		splashvel = vel;
		splashvel.x += CGeneral::GetRandomNumberInRange(-0.25f, 0.25f) * -fCos;
		splashvel.y += CGeneral::GetRandomNumberInRange(-0.25f, 0.25f) * -fSin;
		splashvel.z += CGeneral::GetRandomNumberInRange(0.05f, 0.25f);

		CParticle::AddParticle(PARTICLE_CAR_SPLASH, splashpos, splashvel, NULL,
			CGeneral::GetRandomNumberInRange(0.4f, 1.0f), object->m_Color);
	}
#else
	SplashAroundPed(object);
#endif
}
