#include "common.h"

#include "main.h"
#include "Timer.h"
#include "Sprite.h"
#include "Particle.h"

extern float fParticleScaleLimit;

#ifdef PC_PARTICLE
static bool
IsSmokeOrDustParticle(tParticleType type)
{
	return type == PARTICLE_ENGINE_SMOKE
		|| type == PARTICLE_ENGINE_SMOKE2
		|| type == PARTICLE_ENGINE_STEAM
		|| type == PARTICLE_CARFLAME_SMOKE
		|| type == PARTICLE_RUBBER_SMOKE
		|| type == PARTICLE_BURNINGRUBBER_SMOKE
		|| type == PARTICLE_EXHAUST_FUMES
		|| type == PARTICLE_CARCOLLISION_DUST;
}
#endif

static float
FindTrailRotation(CVector2D const &vecDist, float fDist)
{
	float fRot = Asin(vecDist.x / fDist);

	float fRotation = fRot;

	if ( vecDist.y < 0.0f )
		fRotation = -1.0f * fRot + DEGTORAD(180.0f);

	fRotation = RADTODEG(fRotation);

	if ( fRotation < 0.0f )
		fRotation += 360.0f;

	return fRotation;
}

static void
RenderParticleScreenTrail(CParticle *particle, tParticleSystemData *psystem, CVector const &coors, const CVector2D &size)
{
	float fRotation;
	float fTrailLength;
	
	if ( particle->m_vecScreenPosition.x == 0.0f )
	{
		fTrailLength = 0.0f;
		fRotation = 0.0f;
	}
	else
	{
		CVector2D vecDist
		(
			coors.x - particle->m_vecScreenPosition.x,
			coors.y - particle->m_vecScreenPosition.y
		);

		float fDist = vecDist.Magnitude();

		fTrailLength = fDist;
		
		fRotation = FindTrailRotation(vecDist, fDist);
		
		float fSpeed = particle->m_vecVelocity.Magnitude();
		
		float fNewTrailLength = fSpeed * CTimer::GetTimeStep() * size.x * 2.0f;
		
		if ( fDist > fNewTrailLength )
			fTrailLength = fNewTrailLength;
	}
	
	CSprite::RenderBufferedOneXLUSprite_Rotate_Dimension({ coors.x, coors.y, coors.z,
			particle->m_fSize * size.x,
			particle->m_fSize * size.y + fTrailLength * psystem->m_fTrailLengthMultiplier },
			{ particle->m_Color.red,
			particle->m_Color.green,
			particle->m_Color.blue,
			particle->m_nColorIntensity,
			particle->m_nAlpha },
			{ 1.0f / coors.z, fRotation });

	particle->m_vecScreenPosition = coors;
}

static void
RenderParticleSpeedTrail(CParticle *particle, tParticleSystemData *psystem, CVector const &coors, const CVector2D &size)
{
	CVector vecPrevPos = particle->m_vecPosition - particle->m_vecVelocity;
	float fRotation;
	float fTrailLength;
	
	if ( CSprite::CalcScreenCoors(vecPrevPos, &particle->m_vecScreenPosition, { &fTrailLength, &fRotation }, true) )
	{
		CVector2D vecDist
		(
			coors.x - particle->m_vecScreenPosition.x,
			coors.y - particle->m_vecScreenPosition.y
		);
		
		float fDist = vecDist.Magnitude();
		
		fTrailLength = fDist;
		
		fRotation = FindTrailRotation(vecDist, fDist);
	}
	else
	{
		fRotation = 0.0f;
		fTrailLength = 0.0f;
	}
	
	CSprite::RenderBufferedOneXLUSprite_Rotate_Dimension({ coors.x, coors.y, coors.z,
			particle->m_fSize * size.x,
			particle->m_fSize * size.y + fTrailLength * psystem->m_fTrailLengthMultiplier },
			{ particle->m_Color.red,
			particle->m_Color.green,
			particle->m_Color.blue,
			particle->m_nColorIntensity,
			particle->m_nAlpha },
			{ 1.0f / coors.z, fRotation });
}

static void
RenderParticleVerticalTrail(CParticle *particle, tParticleSystemData *psystem, CVector const &coors, const CVector2D &size)
{
	float fTrailLength = fabsf(particle->m_vecVelocity.z * 10.0f);

	CSprite::RenderBufferedOneXLUSprite({ coors.x, coors.y, coors.z,
			particle->m_fSize * size.x,
			(particle->m_fSize + fTrailLength * psystem->m_fTrailLengthMultiplier) * size.y },
			{ particle->m_Color.red,
			particle->m_Color.green,
			particle->m_Color.blue,
			particle->m_nColorIntensity,
			particle->m_nAlpha },
			1.0f / coors.z);
}

struct CParticleInSystem
{
	CParticle *particle;
	tParticleSystemData *psystem;
};

static void
RenderParticle(int32 i, const CParticleInSystem &drawn, CVector const &coors, const CVector2D &size)
{
	if ( drawn.particle->m_nRotation != 0 )
	{					
		CSprite::RenderBufferedOneXLUSprite_Rotate_Dimension({ coors.x, coors.y, coors.z,
				drawn.particle->m_fSize * size.x, drawn.particle->m_fSize * size.y },
				{ drawn.particle->m_Color.red,
				drawn.particle->m_Color.green,
				drawn.particle->m_Color.blue,
				drawn.particle->m_nColorIntensity,
				drawn.particle->m_nAlpha },
				{ 1.0f / coors.z, float(drawn.particle->m_nRotation) }); // DEGTORAD((float)drawn.particle->m_nRotation) ps2
	}
	else if ( drawn.psystem->Flags & SCREEN_TRAIL )
	{
		RenderParticleScreenTrail(drawn.particle, drawn.psystem, coors, CVector2D(size.x, size.y));
	}
	else if ( drawn.psystem->Flags & SPEED_TRAIL )
	{
		RenderParticleSpeedTrail(drawn.particle, drawn.psystem, coors, CVector2D(size.x, size.y));
	}
	else if ( drawn.psystem->Flags & VERT_TRAIL )
	{
		RenderParticleVerticalTrail(drawn.particle, drawn.psystem, coors, CVector2D(size.x, size.y));
	}
	else if ( i == PARTICLE_RAINDROP_SMALL )
	{
		CSprite::RenderBufferedOneXLUSprite({ coors.x, coors.y, coors.z,
				drawn.particle->m_fSize * size.x * 0.05f,
				drawn.particle->m_fSize * size.y },
				{ drawn.particle->m_Color.red,
				drawn.particle->m_Color.green,
				drawn.particle->m_Color.blue,
				drawn.particle->m_nColorIntensity,
				drawn.particle->m_nAlpha },
				1.0f / coors.z);
	}
	else if ( i == PARTICLE_BOAT_WAKE )
	{
		CSprite::RenderBufferedOneXLUSprite({ coors.x, coors.y, coors.z,
				drawn.particle->m_fSize * size.x,
				drawn.psystem->m_fDefaultInitialRadius * size.y },
				{ drawn.particle->m_Color.red,
				drawn.particle->m_Color.green,
				drawn.particle->m_Color.blue,
				drawn.particle->m_nColorIntensity,
				drawn.particle->m_nAlpha },
				1.0f / coors.z);
	}
	else
	{							
		CSprite::RenderBufferedOneXLUSprite({ coors.x, coors.y, coors.z,
				drawn.particle->m_fSize * size.x,
				drawn.particle->m_fSize * size.y },
				{ drawn.particle->m_Color.red,
				drawn.particle->m_Color.green,
				drawn.particle->m_Color.blue,
				drawn.particle->m_nColorIntensity,
				drawn.particle->m_nAlpha },
				1.0f / coors.z);
	}
}

static void
RenderParticle2D(CParticle *particle)
{
	if ( particle->m_nRotation != 0 )
	{
		 CSprite::RenderBufferedOneXLUSprite2D_Rotate_Dimension(
				{ particle->m_vecPosition.x,
				particle->m_vecPosition.y,
				particle->m_fSize * 63.0f,
				particle->m_fSize * 63.0f },
				{ &particle->m_Color,
				particle->m_nColorIntensity,
				particle->m_nAlpha },
				(float)particle->m_nRotation); //DEGTORAD((float)particle->m_nRotation) ps2
	}
	else
	{
		CSprite::RenderBufferedOneXLUSprite2D(
				{ particle->m_vecPosition.x,
				particle->m_vecPosition.y,
				particle->m_fSize * 63.0f,
				particle->m_fSize * 63.0f },
				particle->m_Color,
				particle->m_nColorIntensity,
				particle->m_nAlpha);
	}
}

static void
SetParticleBlendState(tParticleSystemData *psystem)
{
	if ( psystem->Flags & DRAW_OPAQUE )
	{
		RwRenderStateSet(rwRENDERSTATESRCBLEND, (void *)rwBLENDSRCALPHA);
		RwRenderStateSet(rwRENDERSTATEDESTBLEND, (void *)rwBLENDINVSRCALPHA);
	}
	else
	{
		if ( psystem->Flags & DRAW_DARK )
			RwRenderStateSet(rwRENDERSTATESRCBLEND, (void *)rwBLENDSRCALPHA);
		else
			RwRenderStateSet(rwRENDERSTATESRCBLEND, (void *)rwBLENDONE);

		RwRenderStateSet(rwRENDERSTATEDESTBLEND, (void *)rwBLENDONE);
	}
}

static bool
NeedsOtherBlendState(tParticleSystemData *psystem, uint32 flags)
{
	return (flags & DRAW_OPAQUE) != (psystem->Flags & DRAW_OPAQUE)
		|| (flags & DRAW_DARK) != (psystem->Flags & DRAW_DARK);
}

static void
SwitchTexture(RwRaster *curFrame, RwRaster *&prevFrame)
{
	CSprite::FlushSpriteBuffer();
	RwRenderStateSet(rwRENDERSTATETEXTURERASTER, (void *)curFrame);
	prevFrame = curFrame;
}

static void
SwitchBlendStateAndTexture(tParticleSystemData *psystem, RwRaster **frames, uint32 &flags, RwRaster *&prevFrame)
{
	if ( NeedsOtherBlendState(psystem, flags) )
	{
		CSprite::FlushSpriteBuffer();
		
		SetParticleBlendState(psystem);

		flags = psystem->Flags;
	}
	
	if ( frames != nil )
	{
		RwRaster *curFrame = *frames;
		if ( curFrame != prevFrame )
		{
			SwitchTexture(curFrame, prevFrame);
		}
	}
}

static bool
DrawIfTop2D(tParticleSystemData *psystem, CParticle *particle, bool canDraw)
{
	if ( canDraw && psystem->Flags & DRAWTOP2D )
	{
		RenderParticle2D(particle);
		
		canDraw = false;
	}
	return canDraw;
}

static void
RestoreRenderStates(void)
{
	RwRenderStateSet(rwRENDERSTATEVERTEXALPHAENABLE, (void *)FALSE);
	RwRenderStateSet(rwRENDERSTATEZWRITEENABLE, (void *)TRUE);
	RwRenderStateSet(rwRENDERSTATEZTESTENABLE, (void *)TRUE);
	RwRenderStateSet(rwRENDERSTATESRCBLEND, (void *)rwBLENDSRCALPHA);
	RwRenderStateSet(rwRENDERSTATEDESTBLEND, (void *)rwBLENDINVSRCALPHA);
}

static void
SetParticleRenderStates(void)
{
	RwRenderStateSet(rwRENDERSTATETEXTUREADDRESS, (void *)rwTEXTUREADDRESSWRAP);
	RwRenderStateSet(rwRENDERSTATETEXTUREPERSPECTIVE, (void *)TRUE);
	RwRenderStateSet(rwRENDERSTATEFOGENABLE, (void *)FALSE);
	RwRenderStateSet(rwRENDERSTATEZWRITEENABLE, (void *)FALSE);
	RwRenderStateSet(rwRENDERSTATEVERTEXALPHAENABLE, (void *)TRUE);
	RwRenderStateSet(rwRENDERSTATESRCBLEND, (void *)rwBLENDSRCALPHA);
	RwRenderStateSet(rwRENDERSTATEDESTBLEND, (void *)rwBLENDINVSRCALPHA);
}

static bool
IsDrawnAnimated(bool canDraw, tParticleSystemData *psystem)
{
	return canDraw && psystem->m_nFinalAnimationFrame != 0;
}

static void
SwitchToCurrentFrame(RwRaster **frames, CParticle *particle, RwRaster *&prevFrame)
{
	RwRaster *curFrame = frames[particle->m_nCurrentFrame];
	if ( prevFrame != curFrame )
	{
		SwitchTexture(curFrame, prevFrame);
	}
}

struct CParticleFrames
{
	tParticleSystemData *psystem;
	RwRaster **frames;
};

static void
ShowCurrentFrame(bool canDraw, const CParticleFrames &shown, CParticle *particle, RwRaster *&prevFrame)
{
	if ( IsDrawnAnimated(canDraw, shown.psystem) && shown.frames != nil )
	{
		SwitchToCurrentFrame(shown.frames, particle, prevFrame);
	}
}

#ifdef PC_PARTICLE
static bool
IsParticleSmallEnough(bool particleBanned, float w, float h)
{
	return (!particleBanned || SCREEN_WIDTH * fParticleScaleLimit >= w)
		&& SCREEN_HEIGHT * fParticleScaleLimit >= h;
}
#endif

static bool
IsParticleVisible(CParticle *particle)
{
	bool canDraw = true;
#ifdef PC_PARTICLE

	if ( particle->m_nAlpha == 0 )
		canDraw = false;
#endif
	return canDraw;
}

static void
RenderParticleSystem(int32 i, uint32 &flags, RwRaster *&prevFrame)
{
	tParticleSystemData *psystem = &mod_ParticleSystemManager.m_aParticles[i];
#ifdef PC_PARTICLE
	bool particleBanned = false;
#endif
	CParticle *particle = psystem->m_pParticles;
	
	RwRaster **frames = psystem->m_ppRaster;
#ifdef PC_PARTICLE
	tParticleType type = psystem->m_Type;

	if ( IsSmokeOrDustParticle(type) )
	{
		particleBanned = true;
	}
#endif

	if ( particle )
	{
		SwitchBlendStateAndTexture(psystem, frames, flags, prevFrame);
	}
	
	while ( particle != nil )
	{
		bool canDraw = IsParticleVisible(particle);
		ShowCurrentFrame(canDraw, { psystem, frames }, particle, prevFrame);
		
		canDraw = DrawIfTop2D(psystem, particle, canDraw);
		
		if ( canDraw )
		{
			CVector coors;
			float w;
			float h;

			if ( CSprite::CalcScreenCoors(particle->m_vecPosition, &coors, { &w, &h }, true) )
			{
#ifdef PC_PARTICLE
				if ( IsParticleSmallEnough(particleBanned, w, h) )
#endif
				{
					RenderParticle(i, { particle, psystem }, coors, CVector2D(w, h));
				}
			}
		}
		
		particle = particle->m_pNext;
	}

	CSprite::FlushSpriteBuffer();
}

void CParticle::Render()
{
	PUSH_RENDERGROUP("CParticle::Render");

	SetParticleRenderStates();
	
	CSprite::InitSpriteBuffer2D();
	
	uint32 flags = DRAW_OPAQUE;
	
	RwRaster *prevFrame = nil;
	
	for ( int32 i = 0; i < MAX_PARTICLES; i++ )
	{
		RenderParticleSystem(i, flags, prevFrame);
	}
	
	RestoreRenderStates();

	POP_RENDERGROUP();
}
