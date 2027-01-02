#include "common.h"

#include "main.h"
#include "General.h"
#include "Timer.h"
#include "Entity.h"
#include "World.h"
#include "Shadows.h"
#include "AudioScriptObject.h"
#include "ParticleObject.h"
#include "Particle.h"
#include "soundlist.h"
#include "ParticleMotion.h"

static void
BounceGunshellAgain(CParticle *particle, const CRGBA &color)
{
	CParticle::AddParticle(PARTICLE_GUNSHELL_BUMP2,
				CVector
				(
					particle->m_vecPosition.x,
					particle->m_vecPosition.y,
					0.05f + particle->m_fZGround
				),
				CVector(0.0f, 0.0f, CGeneral::GetRandomNumberInRange(0.03f, 0.06f)),
				nil,
				particle->m_fSize, color, 0, 0, 0, 0);

	PlayOneShotScriptObject(SCRIPT_SOUND_GUNSHELL_DROP_SOFT, particle->m_vecPosition);
}

static bool
FallsToGround(CParticle *particle, CVector &moveStep)
{
	CColPoint point;
	CEntity *entity;

	if ( CWorld::ProcessVerticalLine(particle->m_vecPosition, moveStep.z, point, entity,
									true, false, false, false, true, false, nil) )
	{
		if ( moveStep.z <= point.point.z )
		{
			moveStep.z = point.point.z;
			return true;
		}
	}

	return false;
}

static bool
TurnsToSteam(CParticle *particle, tParticleSystemData *psystem, CVector &moveStep, bool &bRemoveParticle)
{
	if ( psystem->Flags & ZCHECK_STEP )
	{
		if ( FallsToGround(particle, moveStep) )
		{
			if ( BecomesSteam(psystem, moveStep, bRemoveParticle) )
				return true;
		}
	}

	return false;
}

static bool
RisesAsSteam(CParticle *particle, tParticleSystemData *psystem, CVector &moveStep, bool &bRemoveParticle)
{
	if ( psystem->m_fGravitationalAcceleration < 0.0f )
	{
		PushParticleUp(particle, psystem);
	}
	else
	{
		if ( TurnsToSteam(particle, psystem, moveStep, bRemoveParticle) )
			return true;
	}

	return false;
}

static bool
BumpOnGround(CParticle *particle, tParticleSystemData *psystem, CRGBA &color, bool &bRemoveParticle)
{
	if ( particle->m_vecPosition.z < particle->m_fZGround )
	{
		switch ( psystem->m_Type )
		{
			case PARTICLE_GUNSHELL_FIRST:
			case PARTICLE_GUNSHELL:
				{
					bRemoveParticle = true;

					CParticle::AddParticle(PARTICLE_GUNSHELL_BUMP1,
								CVector
								(
									particle->m_vecPosition.x,
									particle->m_vecPosition.y,
									0.05f + particle->m_fZGround
								),
								CVector
								(
									CGeneral::GetRandomNumberInRange(-0.02f, 0.02f),
									CGeneral::GetRandomNumberInRange(-0.02f, 0.02f),
									CGeneral::GetRandomNumberInRange(0.05f, 0.1f)
								),
								nil,
								particle->m_fSize, color, particle->m_nRotationStep, 0, 0, 0);
					
					PlayOneShotScriptObject(SCRIPT_SOUND_GUNSHELL_DROP, particle->m_vecPosition);
				}
				break;
			
			case PARTICLE_GUNSHELL_BUMP1:
				{
					bRemoveParticle = true;
					
					BounceGunshellAgain(particle, color);
				}
				break;
				
			case PARTICLE_GUNSHELL_BUMP2:
				{
					bRemoveParticle = true;
					return true;
				}
				break;
			default: break;
		}
	}
	return false;
}

struct FallOfParticle
{
	CVector *moveStep;
	CRGBA *color;
};

static bool
StopsAtGround(CParticle *particle, tParticleSystemData *psystem, const FallOfParticle &fall, bool &bRemoveParticle)
{
	if ( psystem->Flags & ZCHECK_FIRST )
	{
		if ( EndsOnGround(particle, psystem, bRemoveParticle) )
			return true;
	}
	else if ( psystem->Flags & ZCHECK_STEP )
	{
		KeepParticleAboveGround(particle, psystem, *fall.moveStep);
	}
	else if ( psystem->Flags & ZCHECK_BUMP )
	{
		if ( BumpOnGround(particle, psystem, *fall.color, bRemoveParticle) )
			return true;
	}
	return false;
}

static bool
LosesColor(CParticle *particle, tParticleSystemData *psystem, bool &bRemoveParticle)
{
	FadeParticleToBlack(particle, psystem);

	if ( FadesAway(particle, psystem, bRemoveParticle) )
		return true;

	return false;
}

// How much slower things get in this frame, and the color of what a shell leaves behind
struct FrameOfParticles
{
	float fFricDeccel50;
	float fFricDeccel80;
	float fFricDeccel90;
	float fFricDeccel95;
	float fFricDeccel96;
	float fFricDeccel99;
	CRGBA *color;
};

static void
UpdateParticle(CParticle *particle, tParticleSystemData *psystem, const FrameOfParticles &frame, bool &bRemoveParticle)
{
	CVector moveStep = particle->m_vecPosition + ( particle->m_vecVelocity * CTimer::GetTimeStep() );
	
	if ( IsParticleGone(particle, psystem, bRemoveParticle) )
		return;
	SlowParticleDown(particle, psystem, { frame.fFricDeccel50, frame.fFricDeccel80, frame.fFricDeccel90, frame.fFricDeccel95, frame.fFricDeccel96, frame.fFricDeccel99 });
	if ( psystem->m_fGravitationalAcceleration > 0.0f )
	{
		PullParticleDown(particle, psystem);

		if ( StopsAtGround(particle, psystem, { &moveStep, frame.color }, bRemoveParticle) )
			return;
	}
	else
	{
		if ( RisesAsSteam(particle, psystem, moveStep, bRemoveParticle) )
			return;
	}

	if ( LosesColor(particle, psystem, bRemoveParticle) )
		return;
	AnimateParticle(particle, psystem);
	
	MoveAroundCentre(particle, moveStep);
	
	particle->m_vecPosition = moveStep;
}

void CParticle::Update()
{
	if ( CTimer::GetIsPaused() )
		return;

	CRGBA color(0, 0, 0, 0);
	
	float fFricDeccel50 = pow(0.50f, CTimer::GetTimeStep());
	float fFricDeccel80 = pow(0.80f, CTimer::GetTimeStep());
	float fFricDeccel90 = pow(0.90f, CTimer::GetTimeStep());
	float fFricDeccel95 = pow(0.95f, CTimer::GetTimeStep());
	float fFricDeccel96 = pow(0.96f, CTimer::GetTimeStep());
	float fFricDeccel99 = pow(0.99f, CTimer::GetTimeStep());
	
	CParticleObject::UpdateAll();

	for ( int32 i = 0; i < MAX_PARTICLES; i++ )
	{
		tParticleSystemData *psystem = &mod_ParticleSystemManager.m_aParticles[i];
		CParticle *particle = psystem->m_pParticles;
		CParticle *prevParticle = nil;
		bool bRemoveParticle;
		
		if ( particle == nil )
			continue;
				
		for ( ; particle != nil; _Next(particle, prevParticle, psystem, bRemoveParticle) )
		{
			bRemoveParticle = false;

			UpdateParticle(particle, psystem, { fFricDeccel50, fFricDeccel80, fFricDeccel90, fFricDeccel95, fFricDeccel96, fFricDeccel99, &color }, bRemoveParticle);
		}
	}
}
