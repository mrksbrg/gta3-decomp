#include "common.h"

#include "main.h"
#include "General.h"
#include "Timer.h"
#include "Entity.h"
#include "Camera.h"
#include "World.h"
#include "ParticleObject.h"
#include "Particle.h"

extern int32 nParticleCreationInterval;

static void
AddSteamOfEffect(C2dEffect *effect, CVector &pos)
{
	switch(effect->particle.particleType){
	case 0:
		CParticleObject::AddObject(POBJECT_PAVEMENT_STEAM, pos, effect->particle.dir, effect->particle.scale, false);
		break;
	case 1:
		CParticleObject::AddObject(POBJECT_WALL_STEAM, pos, effect->particle.dir, effect->particle.scale, false);
		break;
	case 2:
		CParticleObject::AddObject(POBJECT_DRY_ICE, pos, effect->particle.scale, false);
		break;
	case 3:
		CParticleObject::AddObject(POBJECT_SMALL_FIRE, pos, effect->particle.dir, effect->particle.scale, false);
		break;
	case 4:
		CParticleObject::AddObject(POBJECT_DARK_SMOKE, pos, effect->particle.dir, effect->particle.scale, false);
		break;
	}
}

void
CEntity::AddSteamsFromGround(CVector *unused)
{
	int i, n;
	C2dEffect *effect;
	CVector pos;

	n = CModelInfo::GetModelInfo(GetModelIndex())->GetNum2dEffects();
	for(i = 0; i < n; i++){
		effect = CModelInfo::GetModelInfo(GetModelIndex())->Get2dEffect(i);
		if(effect->type != EFFECT_PARTICLE)
			continue;

		pos = GetMatrix() * effect->pos;
		AddSteamOfEffect(effect, pos);
	}
}

CParticle *CParticle::AddParticle(tParticleType type, CVector const &vecPos, CVector const &vecDir, CEntity *pEntity, float fSize, int32 nRotationSpeed, int32 nRotation, int32 nCurFrame, int32 nLifeSpan)
{
	CRGBA color(0, 0, 0, 0);
	return AddParticle(type, vecPos, vecDir, pEntity, fSize, color, nRotationSpeed, nRotation, nCurFrame, nLifeSpan);
}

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

static bool
MustSkipSmokeOrDust(tParticleType type)
{
	return IsSmokeOrDustParticle(type)
		&& nParticleCreationInterval & CTimer::GetFrameCounter();
}
#endif

static bool
IsAtLastTestCoors(CVector const &vecPos, CVector const &LastTestCoors)
{
	return vecPos.x == LastTestCoors.x
	       && vecPos.y == LastTestCoors.y
	       && vecPos.z == LastTestCoors.z;
}

static void
VaryParticleByType(tParticleType type, CParticle *pParticle, tParticleSystemData *psystem)
{
	switch ( type )
	{
		case PARTICLE_DEBRIS:
			pParticle->m_vecVelocity.z *= CGeneral::GetRandomNumberInRange(0.5f, 3.0f);
			break;
		
		case PARTICLE_EXPLOSION_MEDIUM:
			pParticle->m_nColorIntensity -= 30 * (CGeneral::GetRandomNumber() & 1); // mb "+= -30 * rand" here ?
			pParticle->m_nAnimationSpeedTimer = CGeneral::GetRandomNumber() & 7;
			pParticle->m_fSize = CGeneral::GetRandomNumberInRange(0.3f, 0.8f);
			pParticle->m_vecPosition.z -= CGeneral::GetRandomNumberInRange(-0.1f, 0.1f);
			break;
		
		case PARTICLE_EXPLOSION_LARGE:
			pParticle->m_nColorIntensity -= 30 * (CGeneral::GetRandomNumber() & 1); // mb "+= -30 * rand" here ?
			pParticle->m_nAnimationSpeedTimer = CGeneral::GetRandomNumber() & 7;
			pParticle->m_fSize = CGeneral::GetRandomNumberInRange(0.8f, 1.4f);
			pParticle->m_vecPosition.z -= CGeneral::GetRandomNumberInRange(-0.3f, 0.3f);
			break;
		
		case PARTICLE_WATER_HYDRANT:
			pParticle->m_vecPosition.z += 20.0f * psystem->m_fPositionRandomError * CParticle::ms_afRandTable[CGeneral::GetRandomNumber() % CParticle::RAND_TABLE_SIZE];
			break;
		default: break;
	}
}

static void
WrapParticleRotation(CParticle *pParticle)
{
	if ( pParticle->m_nRotation >= 360 )
		pParticle->m_nRotation -= 360;
	else if ( pParticle->m_nRotation < 0 )
		pParticle->m_nRotation += 360;
}

static void
VaryParticleColor(CParticle *pParticle, tParticleSystemData *psystem)
{
	int32 ColorVariation = CGeneral::GetRandomNumberInRange(-psystem->m_InitialColorVariation, psystem->m_InitialColorVariation);
	//Float ColorVariation = CGeneral::GetRandomNumberInRange((float)-psystem->m_InitialColorVariation, (float)psystem->m_InitialColorVariation);
  
	pParticle->m_Color.red   = Clamp(pParticle->m_Color.red +
		PERCENT(pParticle->m_Color.red, ColorVariation),
		0, 255);
	
	pParticle->m_Color.green = Clamp(pParticle->m_Color.green +
		PERCENT(pParticle->m_Color.green, ColorVariation),
		0, 255);
	
	pParticle->m_Color.blue  = Clamp(pParticle->m_Color.blue +
		PERCENT(pParticle->m_Color.blue, ColorVariation),
		0, 255);
}

static void
AddParticleVelocityError(CParticle *pParticle, tParticleSystemData *psystem)
{
	pParticle->m_vecVelocity.x += psystem->m_fVelocityRandomError * CParticle::ms_afRandTable[CGeneral::GetRandomNumber() % CParticle::RAND_TABLE_SIZE];
	pParticle->m_vecVelocity.y += psystem->m_fVelocityRandomError * CParticle::ms_afRandTable[CGeneral::GetRandomNumber() % CParticle::RAND_TABLE_SIZE];
    
	if ( psystem->Flags & RAND_VERT_V )
		pParticle->m_vecVelocity.z += psystem->m_fVelocityRandomError * CParticle::ms_afRandTable[CGeneral::GetRandomNumber() % CParticle::RAND_TABLE_SIZE];
}

static void
AddParticleLifeSpanError(CParticle *pParticle, tParticleSystemData *psystem)
{
	float randVal = CParticle::ms_afRandTable[CGeneral::GetRandomNumber() % CParticle::RAND_TABLE_SIZE];
	if ( randVal > 0.0f )
		pParticle->m_nTimeWhenWillBeDestroyed += int32(float(psystem->m_nLifeSpan) * randVal * float(psystem->m_nLifeSpanErrorShape));
	else
		pParticle->m_nTimeWhenWillBeDestroyed += int32(float(psystem->m_nLifeSpan) * randVal / float(psystem->m_nLifeSpanErrorShape));
}

static void
AddParticlePositionError(CParticle *pParticle, tParticleSystemData *psystem)
{
	pParticle->m_vecPosition.x += psystem->m_fPositionRandomError * CParticle::ms_afRandTable[CGeneral::GetRandomNumber() % CParticle::RAND_TABLE_SIZE];
	pParticle->m_vecPosition.y += psystem->m_fPositionRandomError * CParticle::ms_afRandTable[CGeneral::GetRandomNumber() % CParticle::RAND_TABLE_SIZE];
	
	if ( psystem->Flags & RAND_VERT_V )
		pParticle->m_vecPosition.z += psystem->m_fPositionRandomError * CParticle::ms_afRandTable[CGeneral::GetRandomNumber() % CParticle::RAND_TABLE_SIZE];
}

static bool
IsTooFarToCreate(tParticleSystemData *psystem, CVector const &vecPos)
{
	return psystem->m_fCreateRange != 0.0f && psystem->m_fCreateRange < ( TheCamera.GetPosition() - vecPos ).MagnitudeSqr();
}

static void
SetParticleFrame(CParticle *pParticle, tParticleSystemData *psystem, int32 nCurFrame)
{
	if ( nCurFrame != 0 )
		pParticle->m_nCurrentFrame = nCurFrame;
	else
		pParticle->m_nCurrentFrame = psystem->m_nStartAnimationFrame;
}

static void
ClearParticleTimers(CParticle *pParticle)
{
	pParticle->m_nFadeToBlackTimer = 0;
	pParticle->m_nFadeAlphaTimer = 0;
	pParticle->m_nZRotationTimer = 0;
	pParticle->m_nZRadiusTimer = 0;
	pParticle->m_nAnimationSpeedTimer = 0;
}

static void
SetParticleColor(CParticle *pParticle, tParticleSystemData *psystem, RwRGBA const &color)
{
	if ( color.alpha != 0 )
		RwRGBAAssign(&pParticle->m_Color, &color);
	else
	{
		RwRGBAAssign(&pParticle->m_Color, &psystem->m_RenderColouring);

		if ( psystem->m_ColorFadeTime != 0 )
			pParticle->m_nTimeWhenColorWillBeChanged = CTimer::GetTimeInMilliseconds() + psystem->m_ColorFadeTime;

		if ( psystem->m_InitialColorVariation != 0 )
		{
			VaryParticleColor(pParticle, psystem);
		}
	}
}

static void
SetParticleLifeSpan(CParticle *pParticle, tParticleSystemData *psystem, int32 nLifeSpan)
{
	if ( nLifeSpan != 0 )
		pParticle->m_nTimeWhenWillBeDestroyed = CTimer::GetTimeInMilliseconds() + nLifeSpan;
	else
		pParticle->m_nTimeWhenWillBeDestroyed = CTimer::GetTimeInMilliseconds() + psystem->m_nLifeSpan;
}

static void
SetParticleRotationStep(CParticle *pParticle, tParticleSystemData *psystem, int32 nRotationSpeed)
{
	if ( nRotationSpeed != 0 )
		pParticle->m_nRotationStep = nRotationSpeed;
	else
		pParticle->m_nRotationStep = psystem->m_nRotationSpeed;
	
	if ( CGeneral::GetRandomNumber() & 1 )
		pParticle->m_nRotationStep = -pParticle->m_nRotationStep;
}

static void
SetInitialLook(CParticle *pParticle, tParticleSystemData *psystem, int32 nLifeSpan, int32 nCurFrame)
{
	pParticle->m_fSize = psystem->m_fDefaultInitialRadius;
	pParticle->m_fExpansionRate = psystem->m_fExpansionRate;
	
	SetParticleLifeSpan(pParticle, psystem, nLifeSpan);

	pParticle->m_nColorIntensity = psystem->m_nFadeToBlackInitialIntensity;
	pParticle->m_nAlpha = psystem->m_nFadeAlphaInitialIntensity;
	pParticle->m_nCurrentZRotation = psystem->m_nZRotationInitialAngle;
	pParticle->m_fCurrentZRadius = psystem->m_fInitialZRadius;
	
	SetParticleFrame(pParticle, psystem, nCurFrame);
}

static void
SetInitialMotion(CParticle *pParticle, const CVector &vecPos, const CVector &vecDir)
{
	ClearParticleTimers(pParticle);
	pParticle->m_fZGround = 0.0f;
	pParticle->m_vecPosition = vecPos;
	pParticle->m_vecVelocity = vecDir;
	pParticle->m_vecParticleMovementOffset = CVector(0.0f, 0.0f, 0.0f);
	pParticle->m_nTimeWhenColorWillBeChanged = 0;
}

static void
FinishParticle(tParticleType type, CParticle *pParticle, tParticleSystemData *psystem, float fSize)
{
	VaryParticleByType(type, pParticle, psystem);
	
	if ( fSize != 0.0f )
		pParticle->m_fSize = fSize;
	
	CParticle::m_pUnusedListHead = pParticle->m_pNext;

	pParticle->m_pNext = psystem->m_pParticles;

	psystem->m_pParticles = pParticle;
}

static bool
CanReuseLastGround(bool bValidGroundFound, const CVector &vecPos, CVector &LastTestCoors)
{
	return bValidGroundFound && IsAtLastTestCoors(vecPos, LastTestCoors);
}

static void
AddParticleErrors(tParticleSystemData *psystem, CParticle *pParticle)
{
	if ( psystem->m_fPositionRandomError != 0.0f )
	{
		AddParticlePositionError(pParticle, psystem);
	}
	
	if ( psystem->m_fVelocityRandomError != 0.0f )
	{
		AddParticleVelocityError(pParticle, psystem);
	}
	
	if ( psystem->m_fExpansionRateError != 0.0f )
		pParticle->m_fExpansionRate += psystem->m_fExpansionRateError * CParticle::ms_afRandTable[CGeneral::GetRandomNumber() % CParticle::RAND_TABLE_SIZE] + psystem->m_fExpansionRateError;
	
	if ( psystem->m_nRotationRateError != 0 )
		pParticle->m_nRotationStep += CGeneral::GetRandomNumberInRange(-psystem->m_nRotationRateError, psystem->m_nRotationRateError);

	if ( psystem->m_nLifeSpanErrorShape != 0 )
	{
		AddParticleLifeSpanError(pParticle, psystem);
	}
}

static bool
FindGroundForBump(CParticle *pParticle, tParticleSystemData *psystem, const CVector &vecPos)
{
	static float Z_Ground = 0.0f;
	
	if ( psystem->Flags & ZCHECK_BUMP_FIRST )
	{
		bool bZFound = false;

		Z_Ground = CWorld::FindGroundZFor3DCoord(vecPos.x, vecPos.y, vecPos.z, (bool *)&bZFound);

		if ( bZFound == false )
			return false;

		pParticle->m_fZGround = Z_Ground;
	}
	
	pParticle->m_fZGround = Z_Ground;
	return true;
}

static bool
FindFirstGround(CParticle *pParticle, CVector const &vecPos)
{
	static bool bValidGroundFound = false;
	static CVector LastTestCoors;
	static float LastTestGroundZ;
	
	if ( CanReuseLastGround(bValidGroundFound, vecPos, LastTestCoors) )
	{
		pParticle->m_fZGround = LastTestGroundZ;
	}
	else
	{
		bValidGroundFound = false;
		
		CColPoint point;
		CEntity *entity;
		
		if ( !CWorld::ProcessVerticalLine(
					pParticle->m_vecPosition + CVector(0.0f, 0.0f, 0.5f),
					-100.0f, point, entity, true, true, false, false, true, false, nil) )
		{
			return false;
		}
		
		if ( point.point.z >= pParticle->m_vecPosition.z )
			return false;
		
		pParticle->m_fZGround = point.point.z;
		bValidGroundFound = true;
		LastTestCoors = vecPos;
		LastTestGroundZ = point.point.z;
	}
	return true;
}

static bool
FindGroundOfParticle(CParticle *pParticle, tParticleSystemData *psystem, CVector const &vecPos)
{
	if ( psystem->Flags & ZCHECK_FIRST )
	{
		if ( !FindFirstGround(pParticle, vecPos) )
			return false;
	}
	
	if ( psystem->Flags & ZCHECK_BUMP )
	{
		if ( !FindGroundForBump(pParticle, psystem, vecPos) )
			return false;
	}
	
	return true;
}

CParticle *CParticle::AddParticle(tParticleType type, CVector const &vecPos, CVector const &vecDir, CEntity *pEntity, float fSize, RwRGBA const &color, int32 nRotationSpeed, int32 nRotation, int32 nCurFrame, int32 nLifeSpan)
{
	if ( CTimer::GetIsPaused() )
		return NULL;

#ifdef PC_PARTICLE
	if ( MustSkipSmokeOrDust(type) )
	{
		return nil;
	}
#endif

	CParticle *pParticle = m_pUnusedListHead;
	
	if ( pParticle == nil )
		return nil;
	
	tParticleSystemData *psystem = &mod_ParticleSystemManager.m_aParticles[type];
	
	if ( IsTooFarToCreate(psystem, vecPos) )
		return nil;
	
	
	SetInitialLook(pParticle, psystem, nLifeSpan, nCurFrame);
	
	SetInitialMotion(pParticle, vecPos, vecDir);
	
	SetParticleColor(pParticle, psystem, color);

	pParticle->m_nRotation = nRotation;
	
// PC only
	WrapParticleRotation(pParticle);
	
	SetParticleRotationStep(pParticle, psystem, nRotationSpeed);
	
	pParticle->m_vecScreenPosition.x = 0.0f; // bug ?
	
	AddParticleErrors(psystem, pParticle);
	
	if ( !FindGroundOfParticle(pParticle, psystem, vecPos) )
		return nil;
	
	FinishParticle(type, pParticle, psystem, fSize);
	
	return pParticle;
}

void CParticle::AddJetExplosion(CVector const &vecPos, float fPower, float fSize)
{
	CRGBA color(240, 240, 240, 255);

	if ( fPower < 1.0f )
		fPower = 1.0f;
	
	CVector vecRandOffset
	(
		CGeneral::GetRandomNumberInRange(-0.4f, 0.4f),
		CGeneral::GetRandomNumberInRange(-0.4f, 0.4f),
		CGeneral::GetRandomNumberInRange(0.1f, 0.3f)
	);
	
	vecRandOffset *= 2.0f;

	CVector vecStepPos = vecPos;

	for ( int32 i = 0; i < int32(fPower * 4.0f); i++ )
	{
		AddParticle(PARTICLE_EXPLOSION_MFAST,
					vecStepPos,
					CVector
					(
						CGeneral::GetRandomNumberInRange(-0.02f, 0.02f),
						CGeneral::GetRandomNumberInRange(-0.02f, 0.02f),
						CGeneral::GetRandomNumberInRange(-0.02f, 0.0f)
					),
					nil,
					fSize, color, 0, 0, 0, 0);

		AddParticle(PARTICLE_EXPLOSION_MFAST,
					vecStepPos,
					CVector
					(
						CGeneral::GetRandomNumberInRange(-0.04f, 0.04f),
						CGeneral::GetRandomNumberInRange(-0.04f, 0.04f),
						CGeneral::GetRandomNumberInRange(0.0f, 0.07f)
					),
					nil,
					fSize, color, 0, 0, 0, 0);

		AddParticle(PARTICLE_EXPLOSION_MFAST,
					vecStepPos,
					CVector
					(
						CGeneral::GetRandomNumberInRange(-0.04f, 0.04f),
						CGeneral::GetRandomNumberInRange(-0.04f, 0.04f),
						CGeneral::GetRandomNumberInRange(0.0f, 0.07f)
					),
					nil,
					fSize, color, 0, 0, 0, 0);
		
		vecStepPos += vecRandOffset;
	}
}

void CParticle::AddYardieDoorSmoke(CVector const &vecPos, CMatrix const &matMatrix)
{
	CRGBA color(0, 0, 0, 0);
	
	CMatrix invMat(Invert(matMatrix));
	
	CVector vecBasePos = matMatrix * (invMat * vecPos + CVector(0.0f, -1.0f, 0.5f));
	
	for ( int32 i = 0; i < 5; i++ )
	{
		CVector pos = vecBasePos;

		pos.x += CGeneral::GetRandomNumberInRange(-0.5f, 0.5f);
		pos.y += CGeneral::GetRandomNumberInRange(-0.5f, 0.5f);
		
		AddParticle(PARTICLE_CARCOLLISION_DUST,
					pos,
					CVector(0.0f, 0.0f, 0.0f),
					nil,
					0.3f, color, 0, 0, 0, 0);
	}
}
