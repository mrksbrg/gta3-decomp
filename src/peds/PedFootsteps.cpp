#include "common.h"

#include "main.h"
#include "Pools.h"
#include "Particle.h"
#include "RpAnimBlend.h"
#include "Bones.h"
#include "Ped.h"
#include "AnimBlendAssociation.h"
#include "Fire.h"
#include "DMAudio.h"
#include "General.h"
#include "VisibilityPlugins.h"
#include "HandlingMgr.h"
#include "Replay.h"
#include "Radar.h"
#include "PedPlacement.h"
#include "Shadows.h"
#include "Weather.h"
#include "ZoneCull.h"
#include "Population.h"
#include "Pad.h"
#include "Phones.h"
#include "TrafficLights.h"
#include "CopPed.h"
#include "Script.h"
#include "CarCtrl.h"
#include "Garages.h"
#include "WaterLevel.h"
#include "Timecycle.h"
#include "ParticleObject.h"
#include "Floater.h"
#include "Range2D.h"
#include "Wanted.h"
#include "SaveBuf.h"

static void
particleProduceFootSplash(CPed *ped, CVector const &pos, float size, int times)
{
#ifdef PC_PARTICLE
	for (int i = 0; i < times; i++) {
		CVector adjustedPos = pos;
		adjustedPos.x += CGeneral::GetRandomNumberInRange(-0.1f, 0.1f);
		adjustedPos.y += CGeneral::GetRandomNumberInRange(-0.1f, 0.1f);

		CVector direction = ped->GetForward() * -0.05f;
		CParticle::AddParticle(PARTICLE_RAIN_SPLASHUP, adjustedPos, direction, nil, size, CRGBA(32, 32, 32, 32), 0, 0, CGeneral::GetRandomNumber() & 1, 200);
	}
#else
	for ( int32 i = 0; i < times; i++ )
	{
		CVector adjustedPos = pos;
		adjustedPos.x += CGeneral::GetRandomNumberInRange(-0.2f, 0.2f);
		adjustedPos.y += CGeneral::GetRandomNumberInRange(-0.2f, 0.2f);
	
		CParticle::AddParticle(PARTICLE_RAIN_SPLASHUP, adjustedPos, CVector(0.0f, 0.0f, 0.0f), nil, size, CRGBA(0, 0, 0, 0), 0, 0, CGeneral::GetRandomNumber() & 1, 200);
	}
#endif
}

static void
particleProduceFootDust(CPed *ped, CVector const &pos, float size, int times)
{
	switch (ped->m_nSurfaceTouched)
	{
		case SURFACE_TARMAC:
		case SURFACE_GRAVEL:
		case SURFACE_PAVEMENT:
		case SURFACE_SAND:
			for (int i = 0; i < times; ++i) {
				CVector adjustedPos = pos;
				adjustedPos.x += CGeneral::GetRandomNumberInRange(-0.1f, 0.1f);
				adjustedPos.y += CGeneral::GetRandomNumberInRange(-0.1f, 0.1f);
				CParticle::AddParticle(PARTICLE_PEDFOOT_DUST, adjustedPos, CVector(0.0f, 0.0f, 0.0f), nil, size, CRGBA(0, 0, 0, 0), 0, 0, 0, 0);
			}
			break;
		default:
			break;
	}
}

static bool
IsMostlyWalking(CAnimBlendAssociation *walkRunAssoc, float walkRunAssocBlend, float idleAssocBlend)
{
	return walkRunAssoc && walkRunAssocBlend > 0.5f && idleAssocBlend < 1.0f;
}

static bool
IsGroundDry()
{
	return CWeather::Rain <= 0.1f || CCullZones::CamNoRain() || CCullZones::PlayerNoRain();
}

static bool
IsSplashingNow(float pedSpeed)
{
	return pedSpeed > 0.03f && CTimer::GetFrameCounter() % 2 == 0 && pedSpeed > 0.13f;
}

static void
CountBloodyFootprints(CPed *ped)
{
	if (ped->bDoBloodyFootprints) {
		if (ped->m_bloodyFootprintCountOrDeathTime > 0 && ped->m_bloodyFootprintCountOrDeathTime < 300) {
			ped->m_bloodyFootprintCountOrDeathTime--;

			if (ped->m_bloodyFootprintCountOrDeathTime == 0)
				ped->bDoBloodyFootprints = false;
		}
	}
}

static void
UseUpBlood(CPed *ped)
{
	if (ped->m_bloodyFootprintCountOrDeathTime <= 20) {
		ped->m_bloodyFootprintCountOrDeathTime = 0;
		ped->bDoBloodyFootprints = false;
	} else {
		ped->m_bloodyFootprintCountOrDeathTime -= 20;
	}
}

static void
LeaveBloodyFootprint(CPed *ped, CVector &footPos, const CVector &forward)
{
	CVector2D top(forward * 0.26f);
	CVector2D right(ped->GetRight() * 0.14f);

	CShadows::AddPermanentShadow(SHADOWTYPE_DARK, gpBloodPoolTex, &footPos,
		top.x, top.y,
		right.x, right.y,
		255, 255, 0, 0, 4.0f, 3000.0f, 1.0f);

	UseUpBlood(ped);
}

static void
StirUpGround(CPed *ped, int stepPart, CVector &footPos)
{
	if (IsGroundDry()) {
		if(ped->IsPlayer())
			particleProduceFootDust(ped, footPos, 0.0f, 4);
	}
#ifdef PC_PARTICLE
	else if(stepPart == 2)
#else
	else
#endif
	{
		particleProduceFootSplash(ped, footPos, 0.15f, 4);
	}
}

static void
MakeFootstep(CPed *ped, int stepPart)
{
	DMAudio.PlayOneShot(ped->m_audioEntityId, stepPart == 1 ? SOUND_STEP_START : SOUND_STEP_END, 1.0f);
	CVector footPos(0.0f, 0.0f, 0.0f);
	ped->TransformToNode(footPos, stepPart == 1 ? PED_FOOTL : PED_FOOTR);

	CVector forward = ped->GetForward();

	footPos.z -= 0.1f;
	footPos += 0.2f * forward;

	if (ped->bDoBloodyFootprints) {
		LeaveBloodyFootprint(ped, footPos, forward);
	}
	StirUpGround(ped, stepPart, footPos);
}

static void
SplashInWater(CPed *ped, float pedSpeed)
{
#ifdef PC_PARTICLE
	float particleSize = pedSpeed * 2.0f;

	if (particleSize < 0.25f)
		particleSize = 0.25f;

	if (particleSize > 0.75f)
		particleSize = 0.75f;

	CVector particlePos = ped->GetPosition() + ped->GetForward() * 0.3f;
	particlePos.z -= 1.2f;

	CVector particleDir = ped->m_vecMoveSpeed * -0.75f;

	particleDir.z = CGeneral::GetRandomNumberInRange(0.01f, 0.03f);
	CParticle::AddParticle(PARTICLE_PED_SPLASH, particlePos, particleDir, nil, 0.8f * particleSize, CRGBA(155,155,185,128), 0, 0, 0, 0);

	particleDir.z = CGeneral::GetRandomNumberInRange(0.03f, 0.05f);
	CParticle::AddParticle(PARTICLE_RUBBER_SMOKE, particlePos, particleDir, nil, particleSize, CRGBA(255,255,255,255), 0, 0, 0, 0);
#else
	CVector particlePos = (ped->GetPosition() - 0.3f * ped->GetUp()) + ped->GetForward()*0.3f;
	CVector particleDir = ped->m_vecMoveSpeed * 0.45f;
	particleDir.z = CGeneral::GetRandomNumberInRange(0.03f, 0.05f);
	CParticle::AddParticle(PARTICLE_PED_SPLASH, particlePos-CVector(0.0f, 0.0f, 1.2f), particleDir, nil, 0.0f, CRGBA(155, 185, 155, 255));
#endif
}

static void
WadeInWater(CPed *ped)
{
	if (ped->m_nSurfaceTouched == SURFACE_WATER) {
		float pedSpeed = CVector2D(ped->m_vecMoveSpeed).Magnitude();
		if (IsSplashingNow(pedSpeed)) {
			SplashInWater(ped, pedSpeed);
		}
	}
}

#ifdef GTA_PS2_STUFF
static void
KickUpDustWhenStopping(CPed *ped)
{
	CAnimBlendAssociation *runStopAsoc = NULL;
	
	if ( ped->IsPlayer() )
	{	
		runStopAsoc = RpAnimBlendClumpGetAssociation(ped->GetClump(), ANIM_STD_RUNSTOP2);
		
		if ( runStopAsoc == NULL )
			runStopAsoc = RpAnimBlendClumpGetAssociation(ped->GetClump(), ANIM_STD_RUNSTOP2);
	}
	
	if ( runStopAsoc != NULL && runStopAsoc->blendAmount > 0.1f )
	{
		{
			CVector pos(0.0f, 0.0f, 0.0f);
			ped->TransformToNode(pos, PED_FOOTL);
				
			pos.z -= 0.1f;
			pos += ped->GetForward()*0.2f;
			particleProduceFootDust(ped, pos, 0.02f, 1);
		}

		{
			CVector pos(0.0f, 0.0f, 0.0f);
			ped->TransformToNode(pos, PED_FOOTR);
				
			pos.z -= 0.1f;
			pos += ped->GetForward()*0.2f;
			particleProduceFootDust(ped, pos, 0.02f, 1);
		}
	}
}
#endif

static void
StepWithAnim(CPed *ped, CAnimBlendAssociation *walkRunAssoc)
{
	float stepStart = 1 / 15.0f;
	float stepEnd = walkRunAssoc->hierarchy->totalLength / 2.0f + stepStart;
	float currentTime = walkRunAssoc->currentTime;
	int stepPart = 0;

	if (currentTime >= stepStart && currentTime - walkRunAssoc->timeStep < stepStart)
		stepPart = 1;
	else if (currentTime >= stepEnd && currentTime - walkRunAssoc->timeStep < stepEnd)
		stepPart = 2;

	if (stepPart != 0) {
		MakeFootstep(ped, stepPart);
	}
}

void
CPed::PlayFootSteps(void)
{
	CountBloodyFootprints(this);

	if (!bIsStanding)
		return;

	CAnimBlendAssociation *assoc = RpAnimBlendClumpGetFirstAssociation(GetClump());
	CAnimBlendAssociation *walkRunAssoc = nil;
	float walkRunAssocBlend = 0.0f, idleAssocBlend = 0.0f;

	for (; assoc; assoc = RpAnimBlendGetNextAssociation(assoc)) {
		if (assoc->flags & ASSOC_WALK) {
			walkRunAssoc = assoc;
			walkRunAssocBlend += assoc->blendAmount;
		} else if ((assoc->flags & ASSOC_NOWALK) == 0) {
			idleAssocBlend += assoc->blendAmount;
		}
	}

#ifdef GTA_PS2_STUFF
	KickUpDustWhenStopping(this);
#endif
	

	if (IsMostlyWalking(walkRunAssoc, walkRunAssocBlend, idleAssocBlend)) {
		StepWithAnim(this, walkRunAssoc);
	}

	WadeInWater(this);
}
