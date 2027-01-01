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
MakeRaindrops(CPed *ped, uint32 &nGenerateRaindrops)
{
	if (nGenerateRaindrops && CTimer::GetTimeInMilliseconds() >= nGenerateRaindrops) {
		CVector pos = ped->GetPosition();
		float level = 0.0f;
		if (CWaterLevel::GetWaterLevel(pos, &level, false))
			pos.z = level;

		if (pos.z >= 0.0f) {
#ifdef PC_PARTICLE
			pos.z += 0.25f;
#else
			pos.z += 0.5f;
#endif
			nGenerateRaindrops = 0;
#ifdef PC_PARTICLE
			CParticleObject::AddObject(POBJECT_SPLASHES_AROUND, pos, CVector(0.0f, 0.0f, 0.0f), 4.5f, 1500, CRGBA(0,0,0,0), true);
#else
			CParticleObject::AddObject(POBJECT_SPLASHES_AROUND, pos, CVector(0.0f, 0.0f, 0.0f), 4.5f, 2500, CRGBA(0,0,0,0), true);
#endif
		}
	}
}

static void
DropWaterCircles(CVector &pos, const CRGBA &color)
{
	for(int i = 0; i < 4; i++) {
#ifdef PC_PARTICLE
		pos.x += CGeneral::GetRandomNumberInRange(-0.75f, 0.75f);
		pos.y += CGeneral::GetRandomNumberInRange(-0.75f, 0.75f);
		CParticle::AddParticle(PARTICLE_RAIN_SPLASH_BIGGROW, pos, CVector(0.0f, 0.0f, 0.0f), nil, 0.0f, color, 0, 0, 0, 0);
#else
		pos.x += CGeneral::GetRandomNumberInRange(-2.5f, 2.5f);
		pos.y += CGeneral::GetRandomNumberInRange(-2.5f, 2.5f);
		CParticle::AddParticle(PARTICLE_RAIN_SPLASH_BIGGROW, pos+CVector(0.0f, 0.0f, 1.0f), CVector(0.0f, 0.0f, 0.0f));
#endif
	}
}

static void
MakeWaterCircles(CPed *ped, uint32 &nGenerateWaterCircles, const CRGBA &color)
{
	if (nGenerateWaterCircles && CTimer::GetTimeInMilliseconds() >= nGenerateWaterCircles) {
		CVector pos = ped->GetPosition();
		float level = 0.0f;
		if (CWaterLevel::GetWaterLevel(pos, &level, false))
			pos.z = level;

		if (pos.z != 0.0f) {
			nGenerateWaterCircles = 0;
			DropWaterCircles(pos, color);
		}
	}
}

static void
SplashIntoWater(CPed *ped, const CRGBA &color, uint32 &nGenerateRaindrops, uint32 &nGenerateWaterCircles)
{
	ped->m_vecMoveSpeed.z = -0.01f;
	DMAudio.PlayOneShot(ped->m_audioEntityId, SOUND_SPLASH, 0.0f);
#ifdef PC_PARTICLE
	CVector aBitForward = 2.2f * ped->m_vecMoveSpeed + ped->GetPosition();
	float level = 0.0f;
	if (CWaterLevel::GetWaterLevel(aBitForward, &level, false))
		aBitForward.z = level;

	CParticleObject::AddObject(POBJECT_PED_WATER_SPLASH, aBitForward, CVector(0.0f, 0.0f, 0.1f), 0.0f, 200, color, true);
	nGenerateRaindrops = CTimer::GetTimeInMilliseconds() + 80;
	nGenerateWaterCircles = CTimer::GetTimeInMilliseconds() + 100;
#else
	CVector aBitForward = 1.6f * ped->m_vecMoveSpeed + ped->GetPosition();
	float level = 0.0f;
	if (CWaterLevel::GetWaterLevel(aBitForward, &level, false))
		aBitForward.z = level + 0.5f;
	
	CVector vel = ped->m_vecMoveSpeed * 0.1f;
	vel.z = 0.18f;
	CParticleObject::AddObject(POBJECT_PED_WATER_SPLASH, aBitForward, vel, 0.0f, 350, CRGBA(0, 0, 0, 0), true);
	nGenerateRaindrops = CTimer::GetTimeInMilliseconds() + 300;
	nGenerateWaterCircles = CTimer::GetTimeInMilliseconds() + 60;
#endif
}

static void
SlowDownUnderWater(CPed *ped, const CVector &buoyancyImpulse, float &speedMult)
{
	if (buoyancyImpulse.z / ped->m_fMass > GRAVITY * 0.75f * CTimer::GetTimeStep()
		|| mod_Buoyancy.m_waterlevel > ped->GetPosition().z) {
		speedMult = pow(0.9f, CTimer::GetTimeStep());
		ped->m_vecMoveSpeed.x *= speedMult;
		ped->m_vecMoveSpeed.y *= speedMult;
		ped->m_vecMoveSpeed.z *= speedMult;
		ped->bIsStanding = false;
		ped->InflictDamage(nil, WEAPONTYPE_DROWNING, 3.0f * CTimer::GetTimeStep(), { PEDPIECE_TORSO, 0 });
	}
}

static void
StepOntoDryLand(CPed *ped, CVector &pos, const CRGBA &color)
{
	if (ped->m_fHealth > 20.0f)
		ped->InflictDamage(nil, WEAPONTYPE_DROWNING, 15.0f, { PEDPIECE_TORSO, false });

	if (ped->bIsInTheAir) {
		RpAnimBlendClumpSetBlendDeltas(ped->GetClump(), ASSOC_PARTIAL, -1000.0f);
		ped->bIsInTheAir = false;
	}
	pos.z = pos.z - 0.8f;
#ifdef PC_PARTICLE
	CParticleObject::AddObject(POBJECT_PED_WATER_SPLASH, pos, CVector(0.0f, 0.0f, 0.0f), 0.0f, 50, color, true);
#else
	CParticleObject::AddObject(POBJECT_PED_WATER_SPLASH, pos, CVector(0.0f, 0.0f, 0.0f), 0.0f, 50, CRGBA(0, 0, 0, 0), true);
#endif
	ped->m_vecMoveSpeed = CVector(0.0f, 0.0f, 0.0f);
	ped->SetPedState(PED_IDLE);
}

static bool
ReachDryLand(CPed *ped, const CVector &buoyancyImpulse, const CRGBA &color)
{
	if (ped->bTryingToReachDryLand) {
		if (buoyancyImpulse.z / ped->m_fMass > GRAVITY * 0.4f * CTimer::GetTimeStep()) {
			ped->bTryingToReachDryLand = false;
			CVector pos = ped->GetPosition();
			if (ped->PlacePedOnDryLand()) {
				StepOntoDryLand(ped, pos, color);
				return true;
			}
		}
	}
	return false;
}

static bool
IsAboveBoat(CPed *ped)
{
	CEntity *entity;
	CColPoint point;
	return CWorld::ProcessVerticalLine(ped->GetPosition(), ped->GetPosition().z - 3.0f, { &point, &entity, false, true, false, false, false, false }, nil)
		&& entity->IsVehicle() && ((CVehicle*)entity)->IsBoat();
}

static void
SinkOrSplash(CPed *ped, const CRGBA &color, uint32 &nGenerateRaindrops, uint32 &nGenerateWaterCircles)
{
	if (ped->m_vecMoveSpeed.z >= -0.1f) {
		if (ped->m_vecMoveSpeed.z < -0.04f)
			ped->m_vecMoveSpeed.z = -0.02f;
	} else {
		SplashIntoWater(ped, color, nGenerateRaindrops, nGenerateWaterCircles);
	}
}

static void
SlowDownSideways(CPed *ped, float speedMult)
{
	if (speedMult == 0.0f) {
		speedMult = pow(0.9f, CTimer::GetTimeStep());
	}
	ped->m_vecMoveSpeed.x *= speedMult;
	ped->m_vecMoveSpeed.y *= speedMult;
}

static float
GetBuoyancyLevel(CPed *ped)
{
#ifndef VC_PED_PORTS
	return (ped->m_nPedState == PED_DEAD ? 1.5f : 1.3f);
#else
	return (ped->m_nPedState == PED_DEAD ? 1.8f : 1.1f);
#endif
}

void
CPed::ProcessBuoyancy(void)
{
	static uint32 nGenerateRaindrops = 0;
	static uint32 nGenerateWaterCircles = 0;
	CRGBA color(((0.5f * CTimeCycle::GetDirectionalRed() + CTimeCycle::GetAmbientRed()) * 127.5f),
		((0.5f * CTimeCycle::GetDirectionalBlue() + CTimeCycle::GetAmbientBlue()) * 127.5f),
		((0.5f * CTimeCycle::GetDirectionalGreen() + CTimeCycle::GetAmbientGreen()) * 127.5f),
		CGeneral::GetRandomNumberInRange(48.0f, 96.0f));

	if (bInVehicle)
		return;

	CVector buoyancyPoint;
	CVector buoyancyImpulse;

	float buoyancyLevel = GetBuoyancyLevel(this);

	if (mod_Buoyancy.ProcessBuoyancy(this, GRAVITY * m_fMass * buoyancyLevel, &buoyancyPoint, &buoyancyImpulse)) {
		bTouchingWater = true;
		if (IsAboveBoat(this)) {
			bIsInWater = false;
			return;
		}
		bIsInWater = true;
		ApplyMoveForce(buoyancyImpulse);
		if (DyingOrDead())
			return;

		if (ReachDryLand(this, buoyancyImpulse, color))
			return;
		float speedMult = 0.0f;
		SlowDownUnderWater(this, buoyancyImpulse, speedMult);
		if (buoyancyImpulse.z / m_fMass > GRAVITY * 0.25f * CTimer::GetTimeStep()) {
			SlowDownSideways(this, speedMult);
			SinkOrSplash(this, color, nGenerateRaindrops, nGenerateWaterCircles);
		}
	} else
		bTouchingWater = false;

	MakeWaterCircles(this, nGenerateWaterCircles, color);

	MakeRaindrops(this, nGenerateRaindrops);
}

static void
ForgetStoredGround(CPed *ped)
{
	ped->m_collPoly.valid = false;
	ped->m_fCollisionSpeed = 0.0f;
	ped->bHitSteepSlope = false;
}

static bool
ShouldCheckGroundAgain(CPed *ped)
{
	return ped->IsPlayer() || ped->m_fCollisionSpeed >= 1.0f
		&& (ped->m_fCollisionSpeed >= 2.0f || ped->m_nPedState != PED_WANDER_PATH);
}

static bool
IsGroundAboveFeet(CPed *ped, float groundZ, bool onBoat)
{
	return !ped->bIsStanding
		|| FEET_OFFSET + groundZ > ped->GetPosition().z
		|| onBoat && 3.12f + groundZ > ped->GetPosition().z;
}

static bool
IsEntityBoat(CEntity *collidingEnt)
{
	return collidingEnt->IsVehicle() && ((CVehicle*)collidingEnt)->IsBoat();
}

static void
StandOnEntity(CPed *ped, CEntity *collidingEnt, const CColPoint &intersectionPoint)
{
	if (!collidingEnt->IsVehicle() && !collidingEnt->IsObject()) {
		ped->m_pCurSurface = collidingEnt;
		collidingEnt->RegisterReference((CEntity**)&ped->m_pCurSurface);
		ped->bTryingToReachDryLand = false;
		ped->bOnBoat = false;
	} else {
		ped->m_pCurrentPhysSurface = (CPhysical*)collidingEnt;
		collidingEnt->RegisterReference((CEntity**)&ped->m_pCurrentPhysSurface);
		ped->m_vecOffsetFromPhysSurface = intersectionPoint.point - collidingEnt->GetPosition();
		ped->m_pCurSurface = collidingEnt;
		collidingEnt->RegisterReference((CEntity**)&ped->m_pCurSurface);
		ped->m_collPoly.valid = false;
		if (IsEntityBoat(collidingEnt)) {
			ped->bOnBoat = true;
		} else {
			ped->bOnBoat = false;
		}
	}
}

#ifndef VC_PED_PORTS
static bool
IsMovingSideways(CPed *ped)
{
	return ped->m_vecMoveSpeed.x > 0.01f || ped->m_vecMoveSpeed.x < -0.01f || ped->m_vecMoveSpeed.y > 0.01f || ped->m_vecMoveSpeed.y < -0.01f;
}
#endif

#ifdef VC_PED_PORTS
static bool
IsSlidingOnLanding(CPed *ped)
{
	return ped->m_vecMoveSpeed.x > 0.01f || ped->m_vecMoveSpeed.x < -0.01f || ped->m_vecMoveSpeed.y > 0.01f || ped->m_vecMoveSpeed.y < -0.01f;
}
#endif

#ifdef VC_PED_PORTS
static void
HurtByHardLanding(CPed *ped, CEntity *collidingEnt, float speed)
{
	float damage = 100.0f * Max(speed - 0.25f, 0.0f);
	float damage2 = damage;
	if (ped->m_vecMoveSpeed.z < -0.25f)
		damage += (-0.25f - ped->m_vecMoveSpeed.z) * 150.0f;

	uint8 dir = 2; // from backward
	if (IsSlidingOnLanding(ped)) {
		CVector2D offset = -ped->m_vecMoveSpeed;
		dir = ped->GetLocalDirection(offset);
	}

	ped->InflictDamage(collidingEnt, WEAPONTYPE_FALL, damage, { PEDPIECE_TORSO, dir });
	if (ped->IsPlayer() && damage2 > 5.0f)
		ped->Say(SOUND_PED_LAND);
}
#endif

#ifndef VC_PED_PORTS
static bool
IsFallingInAnim(CPed *ped, CAnimBlendAssociation *fallAnim)
{
	return !ped->bWasStanding && fallAnim && -0.016f * CTimer::GetTimeStep() > ped->m_vecMoveSpeed.z;
}
#endif

#ifdef VC_PED_PORTS
static bool
IsFallingWithAnim(CPed *ped, CAnimBlendAssociation *fallAnim)
{
	return !ped->bWasStanding && fallAnim && -0.016f * CTimer::GetTimeStep() > ped->m_vecMoveSpeed.z;
}
#endif

#ifdef VC_PED_PORTS
static bool
IsLandingTooFast(CPed *ped, float speed, float upperSpeedLimit, float lowerSpeedLimit)
{
	return !ped->bWasStanding && ((speed > upperSpeedLimit /* ||!ped->bPushedAlongByCar*/) || (ped->m_vecMoveSpeed.z < lowerSpeedLimit));
}
#endif

#ifndef VC_PED_PORTS
static void
HurtByFastLanding(CPed *ped, CEntity *collidingEnt, float speedSqr)
{
	if (speedSqr == 0.0f)
		speedSqr = sq(ped->m_vecMoveSpeed.z);

	uint8 dir = 2; // from backward
	if (IsMovingSideways(ped)) {
		CVector2D offset = -ped->m_vecMoveSpeed;
		dir = ped->GetLocalDirection(offset);
	}
	ped->InflictDamage(collidingEnt, WEAPONTYPE_FALL, 350.0f * sq(speedSqr), { PEDPIECE_TORSO, dir });
}
#endif

#ifndef VC_PED_PORTS
static bool
IsLandingFast(CPed *ped, float &speedSqr)
{
	return !ped->bWasStanding && (ped->m_vecMoveSpeed.z < -0.25f || (speedSqr = ped->m_vecMoveSpeed.MagnitudeSqr()) > sq(0.5f));
}
#endif

static void
HurtByLanding(CPed *ped, CEntity *collidingEnt)
{
#ifdef VC_PED_PORTS
	float upperSpeedLimit = 0.33f;
	float lowerSpeedLimit = -0.25f;
	float speed = ped->m_vecMoveSpeed.Magnitude2D();
	if (ped->m_nPedState == PED_IDLE) {
		upperSpeedLimit *= 2.0f;
		lowerSpeedLimit *= 1.5f;
	}
	CAnimBlendAssociation *fallAnim = RpAnimBlendClumpGetAssociation(ped->GetClump(), ANIM_STD_FALL);
	if (IsLandingTooFast(ped, speed, upperSpeedLimit, lowerSpeedLimit)
		&& ped->m_pCollidingEntity != collidingEnt) {

		HurtByHardLanding(ped, collidingEnt, speed);

	} else if (IsFallingWithAnim(ped, fallAnim)) {
		ped->InflictDamage(collidingEnt, WEAPONTYPE_FALL, 15.0f, { PEDPIECE_TORSO, 2 });
	}
#else
	float speedSqr = 0.0f;
	CAnimBlendAssociation *fallAnim = RpAnimBlendClumpGetAssociation(ped->GetClump(), ANIM_STD_FALL);
	if (IsLandingFast(ped, speedSqr)) {
		HurtByFastLanding(ped, collidingEnt, speedSqr);

	} else if (IsFallingInAnim(ped, fallAnim)) {
		ped->InflictDamage(collidingEnt, WEAPONTYPE_FALL, 15.0f, { PEDPIECE_TORSO, 2 });
	}
#endif
}

static void
StandOnGround(CPed *ped, CEntity *collidingEnt, const CColPoint &intersectionPoint, bool collidedWithBoat)
{
	if (IsGroundAboveFeet(ped, intersectionPoint.point.z, collidedWithBoat)) {

		StandOnEntity(ped, collidingEnt, intersectionPoint);
#ifdef VC_PED_PORTS
		if (!ped->bSomeVCflag1 || FEET_OFFSET + intersectionPoint.point.z < ped->GetPosition().z) {
			ped->GetMatrix().GetPosition().z = FEET_OFFSET + intersectionPoint.point.z;
			if (ped->bSomeVCflag1)
				ped->bSomeVCflag1 = false;
		}
#else
	    ped->GetMatrix().GetPosition().z = FEET_OFFSET + intersectionPoint.point.z;
#endif
		ped->m_nSurfaceTouched = intersectionPoint.surfaceB;
		if (ped->m_nSurfaceTouched == SURFACE_STEEP_CLIFF) {
			ped->bHitSteepSlope = true;
			ped->m_vecDamageNormal = intersectionPoint.normal;
		}
	}
}

static void
StandOnValidPoly(CPed *ped, float gravityEffect, CColPoint &intersectionPoint)
{
	CVector pos = ped->GetPosition();
	float potentialGroundZ = ped->GetPosition().z - FEET_OFFSET;
	if (ped->bWasStanding) {
		pos.z += -0.25f;
		potentialGroundZ += gravityEffect;
	}
	if (CCollision::IsStoredPolyStillValidVerticalLine(pos, potentialGroundZ, intersectionPoint, &ped->m_collPoly)) {
		ped->bStillOnValidPoly = true;
#ifdef VC_PED_PORTS
		if(!ped->bSomeVCflag1 || FEET_OFFSET + intersectionPoint.point.z < ped->GetPosition().z) {
			ped->GetMatrix().GetPosition().z = FEET_OFFSET + intersectionPoint.point.z;
			if (ped->bSomeVCflag1)
				ped->bSomeVCflag1 = false;
		}
#else
		ped->GetMatrix().GetPosition().z = FEET_OFFSET + intersectionPoint.point.z;
#endif

		ped->m_vecMoveSpeed.z = 0.0f;
		ped->bIsStanding = true;
	} else {
		ForgetStoredGround(ped);
	}
}

static void
StandOnStoredGround(CPed *ped, float gravityEffect, CColPoint &intersectionPoint)
{
	if (!ped->bCollisionProcessed) {
#ifdef VC_PED_PORTS
		ped->m_pCurrentPhysSurface = nil;
#endif
		if (ped->bIsStanding) {
			ped->bIsStanding = false;
			ped->bWasStanding = true;
		}
		ped->bCollisionProcessed = true;
		ped->m_fCollisionSpeed += ped->m_vecMoveSpeed.Magnitude2D() * CTimer::GetTimeStep();
		ped->bStillOnValidPoly = false;
		if (ShouldCheckGroundAgain(ped)) {
			ForgetStoredGround(ped);
		} else {
			StandOnValidPoly(ped, gravityEffect, intersectionPoint);
		}
	}
}

static void
FlattenNormal(CVector &sphereNormal)
{
	float normalLength;
	normalLength = sphereNormal.Magnitude2D();
	if (normalLength != 0.0f) {
		sphereNormal.x = sphereNormal.x / normalLength;
		sphereNormal.y = sphereNormal.y / normalLength;
	}
}

static void
FlattenNormals(CPed *ped, CColPoint *collidingPoints, int ourCollidedSpheres)
{
	if (ped->bWasStanding) {
		CVector sphereNormal;
		for(int sphere = 0; sphere < ourCollidedSpheres; sphere++) {
			sphereNormal = collidingPoints[sphere].normal;
#ifdef VC_PED_PORTS
			if (sphereNormal.z >= -1.0f || !ped->IsPlayer()) {
#endif
				FlattenNormal(sphereNormal);
#ifdef VC_PED_PORTS
			} else {
				float speed = ped->m_vecMoveSpeed.Magnitude2D();
				sphereNormal.x = -ped->m_vecMoveSpeed.x / Max(0.001f, speed);
				sphereNormal.y = -ped->m_vecMoveSpeed.y / Max(0.001f, speed);
				ped->GetMatrix().GetPosition().z -= 0.05f;
				ped->bSomeVCflag1 = true;
			}
#endif
			sphereNormal.Normalise();
			collidingPoints[sphere].normal = sphereNormal;
			if (collidingPoints[sphere].surfaceB == SURFACE_STEEP_CLIFF)
				ped->bHitSteepSlope = true;
		}
	}
}

static bool
HitsStandingThing(CEntity *collidingEnt)
{
	return collidingEnt->IsBuilding() || collidingEnt->GetIsStatic();
}

static void
RecordCollision(CPed *ped, CEntity *collidingEnt, int ourCollidedSpheres, bool belowTorsoCollided)
{
	if (ourCollidedSpheres > 0 || belowTorsoCollided) {
		ped->AddCollisionRecord(collidingEnt);
		if (!collidingEnt->IsBuilding())
			((CPhysical*)collidingEnt)->AddCollisionRecord(ped);

		if (ourCollidedSpheres > 0 && HitsStandingThing(collidingEnt)) {
			ped->bHasHitWall = true;
		}
	}
}

static void
LandOnEntity(CPed *ped, CEntity *collidingEnt, const CColPoint &intersectionPoint, bool collidedWithBoat)
{
#ifndef VC_PED_PORTS
	if (!collidingEnt->IsPed()) {
#endif
		StandOnGround(ped, collidingEnt, intersectionPoint, collidedWithBoat);
		HurtByLanding(ped, collidingEnt);
		ped->m_vecMoveSpeed.z = 0.0f;
		ped->bIsStanding = true;
#ifndef VC_PED_PORTS
	} else {
		ped->bOnBoat = false;
	}
#endif
}

static void
SetLineToGround(CPed *ped, CColLine &ourLine, float gravityEffect)
{
	ourLine.p0 = ped->GetPosition();
	ourLine.p1 = ped->GetPosition();
	ourLine.p1.z = ped->GetPosition().z - FEET_OFFSET;
	if (ped->bWasStanding) {
		ourLine.p1.z = ourLine.p1.z + gravityEffect;
		ourLine.p0.z = ourLine.p0.z + -0.25f;
	}
}

static void
LowerPotentialCenter(CVector &potentialCenter, float &totalRadiusWhenCollided, float gravityEffect, bool collidedWithBoat)
{
	if (collidedWithBoat) {
		potentialCenter.z += 2.0f * gravityEffect;
		totalRadiusWhenCollided += Abs(gravityEffect);
	} else {
		potentialCenter.z += gravityEffect;
	}
}

static bool
IsGroundOfPed(CPed *ped, CEntity *collidingEnt)
{
	return !ped->m_bIsVehicleBeingShifted && !ped->bSkipLineCol
#ifdef VC_PED_PORTS
		&& !collidingEnt->IsPed()
#endif
		;
}

static bool
HasLostDeck(CPed *ped, bool collidedWithBoat, bool belowTorsoCollided)
{
	return collidedWithBoat && ped->bWasStanding && !belowTorsoCollided;
}

// What a ped looks for ground on another thing with
struct GroundSearch
{
	CPed *ped;
	CEntity *collidingEnt;
	CColModel *hisCol;
	bool collidedWithBoat;
};

static void
FindGroundOnEntity(const GroundSearch &search, float gravityEffect, CColPoint &intersectionPoint, bool &belowTorsoCollided)
{
	CColLine ourLine;
	CVector potentialCenter = search.ped->GetPosition();
	potentialCenter.z = search.ped->GetPosition().z - 0.52f;

	// 0.52f should be a ped's approx. radius
	float totalRadiusWhenCollided = search.collidingEnt->GetBoundRadius() + 0.52f - gravityEffect;
	if (search.ped->bWasStanding) {
		LowerPotentialCenter(potentialCenter, totalRadiusWhenCollided, gravityEffect, search.collidedWithBoat);
	}
	if (sq(totalRadiusWhenCollided) > (potentialCenter - search.collidingEnt->GetBoundCentre()).MagnitudeSqr()) {
		SetLineToGround(search.ped, ourLine, gravityEffect);
		float minDist = 1.0f;
		belowTorsoCollided = CCollision::ProcessVerticalLine(ourLine, search.collidingEnt->GetMatrix(), *search.hisCol,
			intersectionPoint, minDist, false, &search.ped->m_collPoly);

		if (HasLostDeck(search.ped, search.collidedWithBoat, belowTorsoCollided)) {
			ourLine.p0.z = ourLine.p1.z;
			ourLine.p1.z = ourLine.p1.z + gravityEffect;
			belowTorsoCollided = CCollision::ProcessVerticalLine(ourLine, search.collidingEnt->GetMatrix(), *search.hisCol,
				intersectionPoint, minDist, false, &search.ped->m_collPoly);
		}
		if (belowTorsoCollided) {
			LandOnEntity(search.ped, search.collidingEnt, intersectionPoint, search.collidedWithBoat);
		} else {
			search.ped->bOnBoat = false;
		}
	}
}

int32
CPed::ProcessEntityCollision(CEntity *collidingEnt, CColPoint *collidingPoints)
{
	bool collidedWithBoat = false;
	bool belowTorsoCollided = false;
	float gravityEffect = -0.15f * CTimer::GetTimeStep();
	CColPoint intersectionPoint;

	CColModel *ourCol = CModelInfo::GetColModel(GetModelIndex());
	CColModel *hisCol = CModelInfo::GetColModel(collidingEnt->GetModelIndex());

	if (!bUsesCollision)
		return 0;

	if (IsEntityBoat(collidingEnt))
		collidedWithBoat = true;

	// ofc we're not vehicle
	if (IsGroundOfPed(this, collidingEnt)) {
		StandOnStoredGround(this, gravityEffect, intersectionPoint);

		if (!bStillOnValidPoly) {
			FindGroundOnEntity({ this, collidingEnt, hisCol, collidedWithBoat }, gravityEffect, intersectionPoint, belowTorsoCollided);
		}
	}

	int ourCollidedSpheres = CCollision::ProcessColModels(GetMatrix(), *ourCol, collidingEnt->GetMatrix(), *hisCol, collidingPoints, nil, nil);
	RecordCollision(this, collidingEnt, ourCollidedSpheres, belowTorsoCollided);
	if (HitsStandingThing(collidingEnt)) {

		FlattenNormals(this, collidingPoints, ourCollidedSpheres);
	}
	return ourCollidedSpheres;
}

bool
CPed::UseGroundColModel(void)
{
	return m_nPedState == PED_FALL ||
		m_nPedState == PED_DIVE_AWAY ||
		m_nPedState == PED_DIE ||
		m_nPedState == PED_DEAD;
}
