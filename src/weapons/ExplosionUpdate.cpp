#include "common.h"
#include "Automobile.h"
#include "Bike.h"
#include "Camera.h"
#include "Coronas.h"
#include "DMAudio.h"
#include "Entity.h"
#include "EventList.h"
#include "Explosion.h"
#include "General.h"
#include "Fire.h"
#include "Pad.h"
#include "Particle.h"
#include "PointLights.h"
#include "Shadows.h"
#include "Timer.h"
#include "Vehicle.h"
#include "WaterLevel.h"
#include "World.h"

extern CExplosion gaExplosion[NUM_EXPLOSIONS];
extern RwRGBA colUpdate;

static void
SpreadGrenadeBlast(uint8 iteration, const CVector &position, RwRGBA &color)
{
	float ff = ((float)iteration * 0.65f);
	for (int i = 0; i < 10 * ff; i++) {
		uint8 x = CGeneral::GetRandomNumber(), y = CGeneral::GetRandomNumber(), z = CGeneral::GetRandomNumber();
		CVector pos(x - 128, y - 128, (z % 128) + 1);

		pos.Normalise();
		pos *= ff / 5.0f;
		pos += position;
		pos.z += 0.5f;
		CParticle::AddParticle(PARTICLE_EXPLOSION_LARGE, pos, CVector(0.0f, 0.0f, 0.0f), nil, 0.0f, color, CGeneral::GetRandomNumberInRange(-3.0f, 3.0f), CGeneral::GetRandomNumberInRange(-180.0f, 180.0f));
	}
}

static void
AddJetFlame(CEntity *victim)
{
	CVehicle *veh = (CVehicle*)victim;
	uint8 component = CAR_WING_LR;

	// miami leftover
	if (veh->IsBike())
		component = BIKE_FORKS_REAR;

	if (veh->IsComponentPresent(component)) {
		CVector componentPos;
		veh->GetComponentWorldPosition(component, componentPos);
		CParticle::AddJetExplosion(componentPos, 1.5f, 0.0f);
	}
}

static bool
HasBurningCar(CEntity *victim, bool isBoat)
{
	return victim != nil && !isBoat;
}

static void
AddFlamesToCar(CEntity *victim, RwRGBA &color)
{
	CVector pos = victim->GetPosition();
	for (int i = 0; i < (CGeneral::GetRandomNumber() & 1) + 1; i++) {
		CParticle::AddParticle(PARTICLE_EXPLOSION_MEDIUM, pos, CVector(0.0f, 0.0f, 0.0f), nil, 3.5f, color);
		CParticle::AddParticle(PARTICLE_EXPLOSION_LARGE, pos, CVector(0.0f, 0.0f, 0.0f), nil, 5.5f, color);
	}
}

void
CExplosion::HurtSurroundings()
{
	m_nParticlesExpireTime = 0;
	if (m_fPower != 0.0f)
		CWorld::TriggerExplosion(m_vecPosition, { m_fRadius, m_fPower, m_pCreatorEntity, (m_ExplosionType == EXPLOSION_ROCKET || m_ExplosionType == EXPLOSION_CAR_QUICK || m_ExplosionType == EXPLOSION_MINE || m_ExplosionType == EXPLOSION_BARREL || m_ExplosionType == EXPLOSION_TANK_GRENADE || m_ExplosionType == EXPLOSION_HELI_BOMB) });
}

static void
FindGroundForMolotov(uint8 iteration, const CVector &position, float &zShift)
{
	if (iteration == 1) {
		CVector point1 = position;
		point1.z += 5.0f;
		CColPoint colPoint;
		CEntity *pEntity;
		CWorld::ProcessVerticalLine(point1, -1000.0f, { &colPoint, &pEntity, true, false, false, false, true, false }, nil);
		zShift = colPoint.point.z;
	}
}

static void
SpreadMolotovFlames(uint8 iteration, const CVector &position, const float &zShift, RwRGBA &color)
{
	float ff = ((float)iteration * 0.55f);
	for (int i = 0; i < 5 * ff; i++) {
		float angle = CGeneral::GetRandomNumber() / 256.0f * 6.28f;

		CVector pos = position;
		pos.x += ff * Sin(angle);
		pos.y += ff * Cos(angle);
		pos.z += 5.0f; // what is the point of this?

		pos.z = zShift + 0.5f;
		CParticle::AddParticle(PARTICLE_EXPLOSION_MEDIUM, pos, CVector(0.0f, 0.0f, 0.0f), nil, 0.0f, color, CGeneral::GetRandomNumberInRange(-3.0f, 3.0f), CGeneral::GetRandomNumberInRange(-180.0f, 180.0f));
	}
}

static void
SmokeAfterCarExplosion(CEntity *const &victim, const CVector &position, RwRGBA &color)
{
	if (victim != nil)
		CParticle::AddParticle(PARTICLE_ENGINE_SMOKE2, victim->GetPosition(), CVector(0.0f, 0.0f, 0.0f), nil, CGeneral::GetRandomNumberInRange(0.5f, 0.8f), color);
	CVector pos = position;
	pos.z += 1.0f;
	CParticle::AddParticle(PARTICLE_ENGINE_SMOKE2, pos, CVector(0.0f, 0.0f, 0.11f), nil, CGeneral::GetRandomNumberInRange(0.5f, 2.0f), color);
}

static void
LightUpBlast(uintptr id, const CVector &position, const float &radius)
{
	if (CTimer::GetFrameCounter() & 1) {
		CPointLights::AddLight(CPointLights::LIGHT_POINT, position, CVector(0.0f, 0.0f, 0.0f), 20.0f, 1.0f, 1.0f, 0.5f, CPointLights::FOG_NONE, true);
		CCoronas::RegisterCorona(id, 255, 255, 200, 255, position, 8.0f, 120.0f, gpCoronaTexture[0], CCoronas::TYPE_NORMAL, CCoronas::REFLECTION_ON, CCoronas::LOSCHECK_OFF, CCoronas::STREAK_OFF, 0.0f);
	} else
		CCoronas::RegisterCorona(id, 128, 128, 100, 255, position, 8.0f, 120.0f, gpCoronaTexture[0], CCoronas::TYPE_NORMAL, CCoronas::REFLECTION_ON, CCoronas::LOSCHECK_OFF, CCoronas::STREAK_OFF, 0.0f);
	CCoronas::RegisterCorona(id + 1, 30, 30, 25, 255, position, radius, 120.0f, gpCoronaTexture[7], CCoronas::TYPE_STAR, CCoronas::REFLECTION_OFF, CCoronas::LOSCHECK_OFF, CCoronas::STREAK_OFF, 0.0f);
}

static void
BurnCar(CEntity *const &victim, const bool &isBoat, float &startTime, RwRGBA &color)
{
	if (HasBurningCar(victim, isBoat)) {
		if ((CGeneral::GetRandomNumber() & 0xF) == 0) {
			AddJetFlame(victim);
		}
		if (CTimer::GetTimeInMilliseconds() > startTime) {
			startTime = CTimer::GetTimeInMilliseconds() + 125 + (CGeneral::GetRandomNumber() & 0x7F);
			AddFlamesToCar(victim, color);
		}
	}
}

static void
SetSurroundingsOnFire(const CVector &position, CEntity *const &creator)
{
	CWorld::SetPedsOnFire({ position.x, position.y, position.z, 6.0f }, creator);
	CWorld::SetCarsOnFire({ position.x, position.y, position.z, 6.0f }, creator);
}

static void
FeedMolotovFire(const uint8 &iteration, const CVector &position, float &zShift, RwRGBA &color)
{
	if (iteration < 10) {
		FindGroundForMolotov(iteration, position, zShift);
		SpreadMolotovFlames(iteration, position, zShift, color);
	}
}

void
CExplosion::BurnExplodedCar(CExplosion &explosion, int32 someTime, RwRGBA &color)
{
	if (someTime >= 3500) {
		BurnCar(explosion.m_pVictimEntity, explosion.m_bIsBoat, explosion.m_fStartTime, color);
		if (CTimer::GetFrameCounter() & 1) {
			CPointLights::AddLight(CPointLights::LIGHT_POINT, explosion.m_vecPosition, CVector(0.0f, 0.0f, 0.0f), 15.0f, 1.0f, 0.0f, 0.0f, CPointLights::FOG_NONE, true);
			CCoronas::RegisterCorona((uintptr)&explosion, 200, 100, 0, 255, explosion.m_vecPosition, 6.0f, 80.0f, gpCoronaTexture[0], CCoronas::TYPE_NORMAL, CCoronas::REFLECTION_ON, CCoronas::LOSCHECK_OFF, CCoronas::STREAK_OFF, 0.0f);
		} else
			CCoronas::RegisterCorona((uintptr)&explosion, 128, 0, 0, 255, explosion.m_vecPosition, 8.0f, 80.0f, gpCoronaTexture[0], CCoronas::TYPE_NORMAL, CCoronas::REFLECTION_ON, CCoronas::LOSCHECK_OFF, CCoronas::STREAK_OFF, 0.0f);

		CCoronas::RegisterCorona((uintptr)&explosion + 1, 30, 15, 0, 255, explosion.m_vecPosition, explosion.m_fRadius, 80.0f, gpCoronaTexture[7], CCoronas::TYPE_STAR, CCoronas::REFLECTION_OFF, CCoronas::LOSCHECK_OFF, CCoronas::STREAK_OFF, 0.0f);
	} else if (explosion.m_nIteration & 1) {
		SmokeAfterCarExplosion(explosion.m_pVictimEntity, explosion.m_vecPosition, color);
	}
}

void
CExplosion::SpreadBlastAtFirst(CExplosion &explosion, RwRGBA &color)
{
	if (explosion.m_nIteration < 5) {
		SpreadGrenadeBlast(explosion.m_nIteration, explosion.m_vecPosition, color);
	}
}

void
CExplosion::DoEffectsOfVehicleBlast(CExplosion &explosion, int32 someTime, RwRGBA &color)
{
	switch (explosion.m_ExplosionType)
	{
	case EXPLOSION_CAR:
	case EXPLOSION_CAR_QUICK:
		BurnExplodedCar(explosion, someTime, color);
		break;
	case EXPLOSION_TANK_GRENADE:
	case EXPLOSION_HELI_BOMB:
		SpreadBlastAtFirst(explosion, color);
		break;
	default:
		break;
	}
}

void
CExplosion::DoEffectsOfType(CExplosion &explosion, int32 someTime, RwRGBA &color)
{
	switch (explosion.m_ExplosionType)
	{
	case EXPLOSION_GRENADE:
	case EXPLOSION_ROCKET:
	case EXPLOSION_HELI:
	case EXPLOSION_MINE:
	case EXPLOSION_BARREL:
		LightUpBlast((uintptr)&explosion, explosion.m_vecPosition, explosion.m_fRadius);
		break;
	case EXPLOSION_MOLOTOV:
		SetSurroundingsOnFire(explosion.m_vecPosition, explosion.m_pCreatorEntity);
		FeedMolotovFire(explosion.m_nIteration, explosion.m_vecPosition, explosion.m_fZshift, color);
		break;
	default:
		DoEffectsOfVehicleBlast(explosion, someTime, color);
		break;
	}
}

void
CExplosion::SpreadAndFade(RwRGBA &color)
{
	m_fRadius += m_fPropagationRate * CTimer::GetTimeStep();
	int32 someTime = m_fStopTime - CTimer::GetTimeInMilliseconds();
	DoEffectsOfType(*this, someTime, color);
	if (someTime > 0)
		m_nIteration++;
	else
		m_nIteration = 0;
}

void
CExplosion::HurtAfterDelay()
{
	if (CTimer::GetTimeInMilliseconds() > m_nParticlesExpireTime) {
		HurtSurroundings();
	}
}

void
CExplosion::Update()
{
	RwRGBA color = colUpdate;
	for (int i = 0; i < ARRAY_SIZE(gaExplosion); i++) {
		CExplosion &explosion = gaExplosion[i];
		if (explosion.m_nIteration == 0) continue;

		if (explosion.m_nParticlesExpireTime != 0) {
			explosion.HurtAfterDelay();
		} else {
			explosion.SpreadAndFade(color);
		}
	}
}
