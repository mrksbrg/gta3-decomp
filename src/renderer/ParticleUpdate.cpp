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

extern int32 Randomizer;

static void
WrapParticleRotation(CParticle *pParticle)
{
	if ( pParticle->m_nRotation >= 360 )
		pParticle->m_nRotation -= 360;
	else if ( pParticle->m_nRotation < 0 )
		pParticle->m_nRotation += 360;
}

static bool
IsParticleOffScreen(CParticle *particle)
{
	return particle->m_vecPosition.x < -10.0f || particle->m_vecPosition.x > SCREEN_WIDTH + 10.0f
	       || particle->m_vecPosition.y < -10.0f || particle->m_vecPosition.y > SCREEN_HEIGHT + 10.0f;
}

static void
FadeParticleColor(CParticle *particle, tParticleSystemData *psystem)
{
	if ( particle->m_nTimeWhenColorWillBeChanged > CTimer::GetTimeInMilliseconds() )
	{
		float colorMul = 1.0f - float(particle->m_nTimeWhenColorWillBeChanged - CTimer::GetTimeInMilliseconds()) / float(psystem->m_ColorFadeTime);
	
		particle->m_Color.red = Clamp(
			psystem->m_RenderColouring.red + int32(float(psystem->m_FadeDestinationColor.red - psystem->m_RenderColouring.red) * colorMul),
			0, 255);
		
		particle->m_Color.green = Clamp(
			psystem->m_RenderColouring.green + int32(float(psystem->m_FadeDestinationColor.green - psystem->m_RenderColouring.green) * colorMul),
			0, 255);
			
		particle->m_Color.blue = Clamp(
			psystem->m_RenderColouring.blue + int32(float(psystem->m_FadeDestinationColor.blue - psystem->m_RenderColouring.blue) * colorMul),
			0, 255);
	}
	else
		RwRGBAAssign(&particle->m_Color, &psystem->m_FadeDestinationColor);
}

static void
FadeParticleToBlack(CParticle *particle, tParticleSystemData *psystem)
{
	if ( psystem->m_nFadeToBlackAmount != 0 )
	{
		if ( particle->m_nFadeToBlackTimer >= psystem->m_nFadeToBlackTime )
		{
			particle->m_nFadeToBlackTimer = 0;
			
			particle->m_nColorIntensity = Clamp(particle->m_nColorIntensity - psystem->m_nFadeToBlackAmount,
												0, 255);
		}
		else
			++particle->m_nFadeToBlackTimer;
	}
}

static void
UpdateParticleZRotation(CParticle *particle, tParticleSystemData *psystem)
{
	if ( psystem->m_nZRotationAngleChangeAmount != 0 )
	{
		if ( particle->m_nZRotationTimer >= psystem->m_nZRotationChangeTime )
		{
			particle->m_nZRotationTimer = 0;
			particle->m_nCurrentZRotation += psystem->m_nZRotationAngleChangeAmount;
		}
		else
			++particle->m_nZRotationTimer;
	}
}

static void
AddBloodPoolShadow(CParticle *particle)
{
	CVector vecPosn = particle->m_vecPosition;
	vecPosn.z += 1.0f;
	
	Randomizer++;
	int32 randVal = int32(Randomizer & 7);
	
	if ( randVal == 5 )
	{
		CShadows::AddPermanentShadow(1, gpBloodPoolTex, &vecPosn,
				0.1f, 0.0f, 0.0f, -0.1f,
				255,
				255, 0, 0,
				4.0f, (CGeneral::GetRandomNumber() & 4095) + 2000, 1.0f);
	}
	else if ( randVal == 2 )
	{
		CShadows::AddPermanentShadow(1, gpBloodPoolTex, &vecPosn,
				0.2f, 0.0f, 0.0f, -0.2f,
				255,
				255, 0, 0,
				4.0f, (CGeneral::GetRandomNumber() & 4095) + 8000, 1.0f);
	}
}

static void
UpdateParticleZRadius(CParticle *particle, tParticleSystemData *psystem)
{
	if ( psystem->m_fZRadiusChangeAmount != 0.0f )
	{
		if ( particle->m_nZRadiusTimer >= psystem->m_nZRadiusChangeTime )
		{
			particle->m_nZRadiusTimer = 0;
			particle->m_fCurrentZRadius += psystem->m_fZRadiusChangeAmount;
		}
		else
			++particle->m_nZRadiusTimer;
	}
}

static void
AddRainSplash(CParticle *particle, tParticleType type)
{
	CParticle::AddParticle(type,
		CVector
		(
			particle->m_vecPosition.x,
			particle->m_vecPosition.y,
			0.05f + particle->m_fZGround
		),
		CVector(0.0f, 0.0f, 0.0f), nil, 0.0f, 0, 0, 0, 0);
}

static void
SplashWheelWater(CParticle *particle)
{
	int32 randVal = CGeneral::GetRandomNumber();

	if ( randVal & 1 )
	{
		if ( (randVal % 5) == 0 )
		{
			AddRainSplash(particle, PARTICLE_RAIN_SPLASH);
		}
		else
		{
			AddRainSplash(particle, PARTICLE_RAIN_SPLASHUP);
		}

	}
}

static void
ShowNextFrame(CParticle *particle, tParticleSystemData *psystem)
{
	particle->m_nAnimationSpeedTimer = 0;

	if ( ++particle->m_nCurrentFrame > psystem->m_nFinalAnimationFrame )
	{
		if ( psystem->Flags & CYCLE_ANIM )
			particle->m_nCurrentFrame = psystem->m_nStartAnimationFrame;
		else
			--particle->m_nCurrentFrame;
	}	
}

static void
AnimateParticle(CParticle *particle, tParticleSystemData *psystem)
{
	UpdateParticleZRotation(particle, psystem);

	UpdateParticleZRadius(particle, psystem);

	if ( psystem->m_nAnimationSpeed != 0 )
	{
		if ( particle->m_nAnimationSpeedTimer > psystem->m_nAnimationSpeed )
		{
			ShowNextFrame(particle, psystem);
		}
		else
			++particle->m_nAnimationSpeedTimer;
	}

	if ( particle->m_nRotationStep != 0 )
	{
		particle->m_nRotation += particle->m_nRotationStep;

		WrapParticleRotation(particle);
	}
}

static void
PullParticleDown(CParticle *particle, tParticleSystemData *psystem)
{
	if ( -50.0f * psystem->m_fGravitationalAcceleration < particle->m_vecVelocity.z )
		particle->m_vecVelocity.z -= psystem->m_fGravitationalAcceleration * CTimer::GetTimeStep();
}

static void
BounceIfDebris(CParticle *particle, tParticleSystemData *psystem)
{
	if ( psystem->m_Type == PARTICLE_DEBRIS2 )
	{
		particle->m_vecVelocity.x *= 0.8f;
		particle->m_vecVelocity.y *= 0.8f;
		particle->m_vecVelocity.z *= -0.4f;
		if ( particle->m_vecVelocity.z < 0.005f )
			particle->m_vecVelocity.z = 0.0f;
	}
}

static void
KeepParticleAboveGround(CParticle *particle, tParticleSystemData *psystem, CVector &moveStep)
{
	CColPoint point;
	CEntity *entity;

	if ( CWorld::ProcessVerticalLine(particle->m_vecPosition, moveStep.z, point, entity, 
										true, true, false, false, true, false, nil) )
	{
		if ( moveStep.z <= point.point.z )
		{
			moveStep.z = point.point.z;
			BounceIfDebris(particle, psystem);
		}
	}
}

static void
MoveAroundCentre(CParticle *particle, CVector &moveStep)
{
	if ( particle->m_fCurrentZRadius != 0.0f )
	{
		int32 nRot = particle->m_nCurrentZRotation % (CParticle::SIN_COS_TABLE_SIZE - 1);

		float fX = (CParticle::Cos(nRot) - CParticle::Sin(nRot)) * particle->m_fCurrentZRadius;

		float fY = (CParticle::Sin(nRot) + CParticle::Cos(nRot)) * particle->m_fCurrentZRadius;

		moveStep -= particle->m_vecParticleMovementOffset;

		moveStep += CVector(fX, fY, 0.0f);

		particle->m_vecParticleMovementOffset = CVector(fX, fY, 0.0f);
	}
}

static void
PushParticleUp(CParticle *particle, tParticleSystemData *psystem)
{
	if ( -5.0f * psystem->m_fGravitationalAcceleration > particle->m_vecVelocity.z )
		particle->m_vecVelocity.z -= psystem->m_fGravitationalAcceleration * CTimer::GetTimeStep();
}

static void
SplashRaindrop(CParticle *particle)
{
	if ( CGeneral::GetRandomNumber() & 1 )
	{
		AddRainSplash(particle, PARTICLE_RAIN_SPLASH);
	}
	else
	{
		AddRainSplash(particle, PARTICLE_RAIN_SPLASHUP);
	}
}

// What is left of a speed after this time step, for each friction that a kind of particles can have
struct FrictionOverTime
{
	float fFricDeccel50;
	float fFricDeccel80;
	float fFricDeccel90;
	float fFricDeccel95;
	float fFricDeccel96;
	float fFricDeccel99;
};

static void
SlowParticleDown(CParticle *particle, tParticleSystemData *psystem, const FrictionOverTime &friction)
{
	switch ( psystem->m_nFrictionDecceleration )
	{
		case 50:
			particle->m_vecVelocity *= friction.fFricDeccel50;
			break;
		
		case 80:
			particle->m_vecVelocity *= friction.fFricDeccel80;
			break;
		
		case 90:
			particle->m_vecVelocity *= friction.fFricDeccel90;
			break;
		
		case 95:
			particle->m_vecVelocity *= friction.fFricDeccel95;
			break;
		
		case 96:
			particle->m_vecVelocity *= friction.fFricDeccel96;
			break;
		
		case 99:
			particle->m_vecVelocity *= friction.fFricDeccel99;
			break;				
	}
			
}

static bool
EndsOnGround(CParticle *particle, tParticleSystemData *psystem, bool &bRemoveParticle)
{
	if ( particle->m_vecPosition.z < particle->m_fZGround )
	{
		switch ( psystem->m_Type )
		{
			case PARTICLE_RAINDROP:
			case PARTICLE_RAINDROP_SMALL:
				{
					bRemoveParticle = true;
									
					SplashRaindrop(particle);
									
					return true;
				}
				break;

			case PARTICLE_WHEEL_WATER:
				{
					bRemoveParticle = true;
									
					SplashWheelWater(particle);
					return true;
				}
				break;

			case PARTICLE_BLOOD:
			case PARTICLE_BLOOD_SMALL:
				{
					bRemoveParticle = true;
									
					AddBloodPoolShadow(particle);
					return true;
				}
				break;
			default: break;
		}
	}

	return false;
}

static bool
IsParticleGone(CParticle *particle, tParticleSystemData *psystem, bool &bRemoveParticle)
{
	if (  CTimer::GetTimeInMilliseconds() > particle->m_nTimeWhenWillBeDestroyed || particle->m_nAlpha == 0 )
	{
		bRemoveParticle = true;
		return true;
	}

	if ( particle->m_nTimeWhenColorWillBeChanged != 0 )
	{
		FadeParticleColor(particle, psystem);
	}
			
	if ( psystem->Flags & CLIPOUT2D )
	{
		if ( IsParticleOffScreen(particle) )
		{
			bRemoveParticle = true;
			return true;
		}
	}
			
	float size = particle->m_fSize + particle->m_fExpansionRate;
			
	if ( size < 0.0f )
	{
		bRemoveParticle = true;
		return true;
	}
			
	particle->m_fSize = size;
			

	return false;
}

static bool
BecomesSteam(tParticleSystemData *psystem, const CVector &moveStep, bool &bRemoveParticle)
{
	if ( psystem->m_Type == PARTICLE_HELI_ATTACK )
	{
		bRemoveParticle = true;
		CParticle::AddParticle(PARTICLE_STEAM, moveStep, CVector(0.0f, 0.0f, 0.05f), nil, 0.2f, 0, 0, 0, 0);
		return true;
	}

	return false;
}

static bool
FadesAway(CParticle *particle, tParticleSystemData *psystem, bool &bRemoveParticle)
{
	if ( psystem->m_nFadeAlphaAmount != 0 )
	{
		if ( particle->m_nFadeAlphaTimer >= psystem->m_nFadeAlphaTime )
		{
			particle->m_nFadeAlphaTimer = 0;
					
			particle->m_nAlpha = Clamp(particle->m_nAlpha - psystem->m_nFadeAlphaAmount,
												0, 255);
#ifdef PC_PARTICLE
			if ( particle->m_nAlpha == 0 )
			{
				bRemoveParticle = true;
				return true;
			}
#endif
		}
		else
			++particle->m_nFadeAlphaTimer;
	}
			

	return false;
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

			CVector moveStep = particle->m_vecPosition + ( particle->m_vecVelocity * CTimer::GetTimeStep() );
			
			if ( IsParticleGone(particle, psystem, bRemoveParticle) )
				continue;
			SlowParticleDown(particle, psystem, { fFricDeccel50, fFricDeccel80, fFricDeccel90, fFricDeccel95, fFricDeccel96, fFricDeccel99 });
			if ( psystem->m_fGravitationalAcceleration > 0.0f )
			{
				PullParticleDown(particle, psystem);

				if ( psystem->Flags & ZCHECK_FIRST )
				{
					if ( EndsOnGround(particle, psystem, bRemoveParticle) )
						continue;
				}
				else if ( psystem->Flags & ZCHECK_STEP )
				{
					KeepParticleAboveGround(particle, psystem, moveStep);
				}
				else if ( psystem->Flags & ZCHECK_BUMP )
				{
					if ( particle->m_vecPosition.z < particle->m_fZGround )
					{
						switch ( psystem->m_Type )
						{
							case PARTICLE_GUNSHELL_FIRST:
							case PARTICLE_GUNSHELL:
								{
									bRemoveParticle = true;

									AddParticle(PARTICLE_GUNSHELL_BUMP1,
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
									
									AddParticle(PARTICLE_GUNSHELL_BUMP2,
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
								break;
								
							case PARTICLE_GUNSHELL_BUMP2:
								{
									bRemoveParticle = true;
									continue;
								}
								break;
							default: break;
						}
					}
				}
			}
			else
			{
				if ( psystem->m_fGravitationalAcceleration < 0.0f )
				{
					PushParticleUp(particle, psystem);
				}
				else
				{
					if ( psystem->Flags & ZCHECK_STEP )
					{
						CColPoint point;
						CEntity *entity;
			
						if ( CWorld::ProcessVerticalLine(particle->m_vecPosition, moveStep.z, point, entity,
														true, false, false, false, true, false, nil) )
						{
							if ( moveStep.z <= point.point.z )
							{
								moveStep.z = point.point.z;
								if ( BecomesSteam(psystem, moveStep, bRemoveParticle) )
									continue;
							}
						}
					}
				}
			}

			FadeParticleToBlack(particle, psystem);

			if ( FadesAway(particle, psystem, bRemoveParticle) )
				continue;
			AnimateParticle(particle, psystem);
			
			MoveAroundCentre(particle, moveStep);
			
			particle->m_vecPosition = moveStep;
		}
	}
}
