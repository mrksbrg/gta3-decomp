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
IsJustUnderWater(const CVector &posGround, float &waterLevel)
{
	return CWaterLevel::GetWaterLevelNoWaves(posGround.x, posGround.y, posGround.z, &waterLevel)
		&& posGround.z < waterLevel
		&& waterLevel - 6.0f < posGround.z;
}

static void
StartFireOnGround(bool found, const CVector &posGround, bool &bDontExplode)
{
	if (found) {
		float waterLevel;
		if (IsJustUnderWater(posGround, waterLevel)) // some subway/tunnels check?
			bDontExplode = true;
		else
			gFireManager.StartFire(posGround, 1.8f, false);
	}
	else
		bDontExplode = true;
}

static void
AddCarJetExplosions(CEntity *victim)
{
	CVehicle *veh = (CVehicle*)victim;
	int32 component = CAR_WING_LR;

	// miami leftover
	if (veh->IsBike())
		component = BIKE_FORKS_REAR;

	if (veh->IsComponentPresent(component)) {
		CVector componentPos;
		veh->GetComponentWorldPosition(component, componentPos);
		int rn = (CGeneral::GetRandomNumber() & 1) + 1;
		for (int i = 0; i < rn; i++)
			CParticle::AddJetExplosion(componentPos, 1.4f, 0.0f);
	}
}

static void
AddHeliExplosionParticles(const CVector &pos, const RwRGBA &color)
{
	for (int i = 0; i < 10; i++) {
		CVector randpos;
		uint8 x, y, z;

		x = CGeneral::GetRandomNumber();
		y = CGeneral::GetRandomNumber();
		z = CGeneral::GetRandomNumber();
		randpos = pos + CVector(x - 128, y - 128, z - 128) / 20.0f;

		CParticle::AddParticle(PARTICLE_EXPLOSION_MFAST, randpos, CVector(0.0f, 0.0f, 0.0f), nil, 2.5f, color);

		x = CGeneral::GetRandomNumber();
		y = CGeneral::GetRandomNumber();
		z = CGeneral::GetRandomNumber();
		randpos = pos + CVector(x - 128, y - 128, z - 128) / 20.0f;

		CParticle::AddParticle(PARTICLE_EXPLOSION_LFAST, randpos, CVector(0.0f, 0.0f, 0.0f), nil, 5.0f, color);

		x = CGeneral::GetRandomNumber();
		y = CGeneral::GetRandomNumber();
		z = CGeneral::GetRandomNumber();
		randpos = pos + CVector(x - 128, y - 128, z - 128) / 20.0f;

		CParticle::AddJetExplosion(randpos, 1.4f, 3.0f);
	}
}

static void
AddBarrelExplosionParticles(const CVector &pos, const RwRGBA &color)
{
	for (int i = 0; i < 6; i++) {
		CVector randpos;
		uint8 x, y, z;

		x = CGeneral::GetRandomNumber();
		y = CGeneral::GetRandomNumber();
		z = CGeneral::GetRandomNumber();
		randpos = CVector(x - 128, y - 128, z - 128);

		randpos.x /= 50.0f;
		randpos.y /= 50.0f;
		randpos.z /= 25.0f;
		randpos += pos;
		CParticle::AddParticle(PARTICLE_EXPLOSION_MEDIUM, randpos, CVector(0.0f, 0.0f, 0.0f), nil, 0.0f, color);
	}
}

static bool
IsBoat(CEntity *entity)
{
	return entity->IsVehicle() && ((CVehicle*)entity)->IsBoat();
}

bool
CExplosion::AddExplosion(CEntity *explodingEntity, CEntity *culprit, eExplosionType type, const CVector &pos, uint32 lifetime)
{
	CVector pPosn;
	CVector posGround;

	RwRGBA colorMedium = colMedExpl;
	bool bDontExplode = false;
	const RwRGBA color = { 160, 160, 160, 255 };
	pPosn = pos;
	pPosn.z += 5.0f;
#ifdef FIX_BUGS
	CShadows::AddPermanentShadow(SHADOWTEX_CAR, gpShadowHeliTex, &pPosn, 8.0f, 0.0f, 0.0f, -8.0f, 200, 0, 0, 0, 10.0f, 30000, 1.0f);
#else
	// last two arguments are swapped resulting in no shadow
	CShadows::AddPermanentShadow(SHADOWTEX_CAR, gpShadowHeliTex, &pPosn, 8.0f, 0.0f, 0.0f, -8.0f, 200, 0, 0, 0, 10.0f, 1, 30000.0f);
#endif

	int n = 0;
#ifdef FIX_BUGS
	while (n < ARRAY_SIZE(gaExplosion) && gaExplosion[n].m_nIteration != 0)
#else
	// array overrun is UB
	while (gaExplosion[n].m_nIteration != 0 && n < ARRAY_SIZE(gaExplosion))
#endif
		n++;
	if (n == ARRAY_SIZE(gaExplosion))
		return false;

	CExplosion &explosion = gaExplosion[n];
	explosion.m_ExplosionType = type;
	explosion.m_vecPosition = pos;
	explosion.m_fRadius = 1.0f;
	explosion.m_fZshift = 0.0f;
	explosion.m_pCreatorEntity = culprit;
	if (culprit != nil)
		culprit->RegisterReference(&explosion.m_pCreatorEntity);
	explosion.m_pVictimEntity = explodingEntity;
	if (explodingEntity != nil)
		explodingEntity->RegisterReference(&explosion.m_pVictimEntity);
	explosion.m_nIteration = 1;
	explosion.m_nActiveCounter = 1;
	explosion.m_bIsBoat = false;
	explosion.m_nParticlesExpireTime = lifetime != 0 ? CTimer::GetTimeInMilliseconds() + lifetime : 0;
	switch (type)
	{
	case EXPLOSION_GRENADE:
		explosion.m_fRadius = 9.0f;
		explosion.m_fPower = 300.0f;
		explosion.m_fStopTime = lifetime + CTimer::GetTimeInMilliseconds() + 750;
		explosion.m_fPropagationRate = 0.5f;
		posGround = pos;
		posGround.z = CWorld::FindGroundZFor3DCoord(posGround.x, posGround.y, posGround.z + 3.0f, nil);
		CEventList::RegisterEvent(EVENT_EXPLOSION, posGround, 250);
		if (Distance(explosion.m_vecPosition, TheCamera.GetPosition()) < 40.0f)
			CParticle::AddParticle(PARTICLE_EXPLOSION_LFAST, explosion.m_vecPosition, CVector(0.0f, 0.0f, 0.0f), nil, 5.5f, color);
		break;
	case EXPLOSION_MOLOTOV:
	{
		explosion.m_fRadius = 6.0f;
		explosion.m_fPower = 0.0f;
		explosion.m_fStopTime = lifetime + CTimer::GetTimeInMilliseconds() + 3000;
		explosion.m_fPropagationRate = 0.5f;
		posGround = pos;
		bool found;
		posGround.z = CWorld::FindGroundZFor3DCoord(posGround.x, posGround.y, posGround.z + 3.0f, &found);
		StartFireOnGround(found, posGround, bDontExplode);
		break;
	}
	case EXPLOSION_ROCKET:
		explosion.m_fRadius = 10.0f;
		explosion.m_fPower = 300.0f;
		explosion.m_fStopTime = lifetime + CTimer::GetTimeInMilliseconds() + 750;
		explosion.m_fPropagationRate = 0.5f;
		CEventList::RegisterEvent(EVENT_EXPLOSION, pos, 250);
		if (Distance(explosion.m_vecPosition, TheCamera.GetPosition()) < 40.0f)
			CParticle::AddParticle(PARTICLE_EXPLOSION_LFAST, explosion.m_vecPosition, CVector(0.0f, 0.0f, 0.0f), nil, 5.5f, color);
		break;
	case EXPLOSION_CAR:
	case EXPLOSION_CAR_QUICK:
		explosion.m_fRadius = 9.0f;
		explosion.m_fPower = 300.0f;
		explosion.m_fStopTime = lifetime + CTimer::GetTimeInMilliseconds() + 4250;
		explosion.m_fPropagationRate = 0.5f;
		explosion.m_fStartTime = CTimer::GetTimeInMilliseconds();
		if (explosion.m_pVictimEntity != nil) {
			if (IsBoat(explosion.m_pVictimEntity))
				explosion.m_bIsBoat = true;
			CEventList::RegisterEvent(EVENT_EXPLOSION, EVENT_ENTITY_VEHICLE, explosion.m_pVictimEntity, nil, 1000);
		} else 
			CEventList::RegisterEvent(EVENT_EXPLOSION, pos, 1000);

		if (explosion.m_pVictimEntity != nil && !explosion.m_bIsBoat) {
			int rn = (CGeneral::GetRandomNumber() & 1) + 2;
			for (int i = 0; i < rn; i++) {
				CParticle::AddParticle(PARTICLE_EXPLOSION_MEDIUM, explosion.m_pVictimEntity->GetPosition(), CVector(0.0f, 0.0f, 0.0f), nil, 3.5f, colMedExpl);
				CParticle::AddParticle(PARTICLE_EXPLOSION_LFAST, explosion.m_pVictimEntity->GetPosition(), CVector(0.0f, 0.0f, 0.0f), nil, 5.5f, color);
			}
			AddCarJetExplosions(explosion.m_pVictimEntity);
		}
		break;
	case EXPLOSION_HELI:
		explosion.m_fRadius = 6.0f;
		explosion.m_fPower = 300.0f;
		explosion.m_fStopTime = lifetime + CTimer::GetTimeInMilliseconds() + 750;
		explosion.m_fPropagationRate = 0.5f;
		explosion.m_fStartTime = CTimer::GetTimeInMilliseconds();
		AddHeliExplosionParticles(pos, color);
		CEventList::RegisterEvent(EVENT_EXPLOSION, pos, 1000);
		break;
	case EXPLOSION_MINE:
		explosion.m_fRadius = 10.0f;
		explosion.m_fPower = 150.0f;
		explosion.m_fStopTime = lifetime + CTimer::GetTimeInMilliseconds() + 750;
		explosion.m_fPropagationRate = 0.5f;
		posGround = pos;
		//posGround.z = 
			CWorld::FindGroundZFor3DCoord(pos.x, pos.y, pos.z + 4.0f, nil); // BUG? result is unused
		CEventList::RegisterEvent(EVENT_EXPLOSION, posGround, 250);
		break;
	case EXPLOSION_BARREL:
		explosion.m_fRadius = 7.0f;
		explosion.m_fPower = 150.0f;
		explosion.m_fStopTime = lifetime + CTimer::GetTimeInMilliseconds() + 750;
		explosion.m_fPropagationRate = 0.5f;
		AddBarrelExplosionParticles(pos, colorMedium);
		posGround = pos;
		//posGround.z = 
			CWorld::FindGroundZFor3DCoord(pos.x, pos.y, pos.z + 4.0f, nil); // BUG? result is unused
		CEventList::RegisterEvent(EVENT_EXPLOSION, posGround, 250);
		break;
	case EXPLOSION_TANK_GRENADE:
		explosion.m_fRadius = 10.0f;
		explosion.m_fPower = 150.0f;
		explosion.m_fStopTime = lifetime + CTimer::GetTimeInMilliseconds() + 750;
		explosion.m_fPropagationRate = 0.5f;
		posGround = pos;
		//posGround.z = 
			CWorld::FindGroundZFor3DCoord(pos.x, pos.y, pos.z + 4.0f, nil); // BUG? result is unused
		CEventList::RegisterEvent(EVENT_EXPLOSION, posGround, 250);
		break;
	case EXPLOSION_HELI_BOMB:
		explosion.m_fRadius = 8.0f;
		explosion.m_fPower = 50.0f;
		explosion.m_fStopTime = lifetime + CTimer::GetTimeInMilliseconds() + 750;
		explosion.m_fPropagationRate = 0.5f;
		posGround = pos;
		//posGround.z = 
			CWorld::FindGroundZFor3DCoord(pos.x, pos.y, pos.z + 4.0f, nil); // BUG? result is unused
		CEventList::RegisterEvent(EVENT_EXPLOSION, posGround, 250);
		break;
	}
	if (bDontExplode) {
		explosion.m_nIteration = 0;
		return false;
	}

	if (explosion.m_fPower != 0.0f && explosion.m_nParticlesExpireTime == 0)
		CWorld::TriggerExplosion(pos, explosion.m_fRadius, explosion.m_fPower, culprit, (type == EXPLOSION_ROCKET || type == EXPLOSION_CAR_QUICK || type == EXPLOSION_MINE || type == EXPLOSION_BARREL || type == EXPLOSION_TANK_GRENADE || type == EXPLOSION_HELI_BOMB));

	TheCamera.CamShake(0.6f, pos.x, pos.y, pos.z);
	CPad::GetPad(0)->StartShake_Distance(300, 128, pos.x, pos.y, pos.z);
	return true;
}

bool
CExplosion::TestForExplosionInArea(eExplosionType type, float x1, float x2, float y1, float y2, float z1, float z2)
{
	for (int i = 0; i < ARRAY_SIZE(gaExplosion); i++) {
		if (gaExplosion[i].m_nIteration == 0)
			continue;
		if (type != gaExplosion[i].m_ExplosionType)
			continue;
		if (gaExplosion[i].m_vecPosition.x >= x1 && gaExplosion[i].m_vecPosition.x <= x2) {
			if (gaExplosion[i].m_vecPosition.y >= y1 && gaExplosion[i].m_vecPosition.y <= y2) {
				if (gaExplosion[i].m_vecPosition.z >= z1 && gaExplosion[i].m_vecPosition.z <= z2)
					return true;
			}
		}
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
