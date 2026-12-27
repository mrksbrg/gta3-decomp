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

CExplosion gaExplosion[NUM_EXPLOSIONS];

// these two were not initialised in original code, I'm really not sure what were they meant to be
RwRGBA colMedExpl = { 0, 0, 0, 0 };
RwRGBA colUpdate = { 0, 0, 0, 0 };

int AudioHandle = AEHANDLE_NONE;

void
CExplosion::Initialise()
{
	debug("Initialising CExplosion...\n");
	for (int i = 0; i < ARRAY_SIZE(gaExplosion); i++) {
		gaExplosion[i].m_ExplosionType = EXPLOSION_GRENADE;
		gaExplosion[i].m_vecPosition = CVector(0.0f, 0.0f, 0.0f);
		gaExplosion[i].m_fRadius = 1.0f;
		gaExplosion[i].m_fPropagationRate = 0.0f;
		gaExplosion[i].m_fZshift = 0.0f;
		gaExplosion[i].m_pCreatorEntity = nil;
		gaExplosion[i].m_pVictimEntity = nil;
		gaExplosion[i].m_fStopTime = 0.0f;
		gaExplosion[i].m_nIteration = 0;
		gaExplosion[i].m_fStartTime = 0.0f;
		gaExplosion[i].m_bIsBoat = false;
	}
	AudioHandle = DMAudio.CreateEntity(AUDIOTYPE_EXPLOSION, (void*)1);
	if (AudioHandle >= 0)
		DMAudio.SetEntityStatus(AudioHandle, TRUE);
	debug("CExplosion ready\n");
}

void
CExplosion::Shutdown()
{
	debug("Shutting down CExplosion...\n");
	if (AudioHandle >= 0) {
		DMAudio.DestroyEntity(AudioHandle);
		AudioHandle = AEHANDLE_NONE;
	}
	debug("CExplosion shut down\n");
}

int8
CExplosion::GetExplosionActiveCounter(uint8 id)
{
	return gaExplosion[id].m_nActiveCounter;
}

void
CExplosion::ResetExplosionActiveCounter(uint8 id)
{
	gaExplosion[id].m_nActiveCounter = 0;
}

uint8
CExplosion::GetExplosionType(uint8 id)
{
	return gaExplosion[id].m_ExplosionType;
}

CVector *
CExplosion::GetExplosionPosition(uint8 id)
{
	return &gaExplosion[id].m_vecPosition;
}

static bool
IsOutsideOfMapArea(const CVector &pos, const ExplosionArea &area)
{
	if (!(pos.x >= area.x1 && pos.x <= area.x2))
		return true;

	if (!(pos.y >= area.y1 && pos.y <= area.y2))
		return true;
	return false;
}

static bool
IsAtHeightOfArea(const CVector &pos, const ExplosionArea &area)
{
	return pos.z >= area.z1 && pos.z <= area.z2;
}

bool
CExplosion::IsOverOrOfOtherType(const CExplosion &explosion, eExplosionType type)
{
	if (explosion.m_nIteration == 0)
		return true;
	if (type != explosion.m_ExplosionType)
		return true;
	return false;
}

bool
CExplosion::TestForExplosionInArea(eExplosionType type, const ExplosionArea &area)
{
	for (int i = 0; i < ARRAY_SIZE(gaExplosion); i++) {
		if (IsOverOrOfOtherType(gaExplosion[i], type))
			continue;
		if (IsOutsideOfMapArea(gaExplosion[i].m_vecPosition, area))
			continue;

		if (IsAtHeightOfArea(gaExplosion[i].m_vecPosition, area))
			return true;
	}
	return false;
}

void
CExplosion::RemoveAllExplosionsInArea(CVector pos, float radius)
{
	for (int i = 0; i < ARRAY_SIZE(gaExplosion); i++) {
		if (gaExplosion[i].m_nIteration != 0) {
			if ((pos - gaExplosion[i].m_vecPosition).MagnitudeSqr() < SQR(radius))
				gaExplosion[i].m_nIteration = 0;
		}
	}
}
