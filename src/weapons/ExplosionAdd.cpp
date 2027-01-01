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
extern RwRGBA colMedExpl;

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

static void
ReportExplosion(const CVector &pos)
{
	CVector posGround = pos;
	//posGround.z = 
		CWorld::FindGroundZFor3DCoord(pos.x, pos.y, pos.z + 4.0f, nil); // BUG? result is unused
	CEventList::RegisterEvent(EVENT_EXPLOSION, posGround, 250);
}

static void
AddCarExplosionParticles(CEntity *victim, const RwRGBA &color)
{
	int rn = (CGeneral::GetRandomNumber() & 1) + 2;
	for (int i = 0; i < rn; i++) {
		CParticle::AddParticle(PARTICLE_EXPLOSION_MEDIUM, victim->GetPosition(), CVector(0.0f, 0.0f, 0.0f), nil, 3.5f, colMedExpl);
		CParticle::AddParticle(PARTICLE_EXPLOSION_LFAST, victim->GetPosition(), CVector(0.0f, 0.0f, 0.0f), nil, 5.5f, color);
	}
	AddCarJetExplosions(victim);
}

static bool
IsCarOnLand(CEntity *victim, bool isBoat)
{
	return victim != nil && !isBoat;
}

static void
ShakeCameraAndPad(const CVector &pos)
{
	TheCamera.CamShake(0.6f, pos.x, pos.y, pos.z);
	CPad::GetPad(0)->StartShake_Distance(300, 128, { pos.x, pos.y, pos.z });
}

static void
ReportCarExplosion(CEntity *victim, const CVector &pos, bool &isBoat)
{
	if (victim != nil) {
		if (IsBoat(victim))
			isBoat = true;
		CEventList::RegisterEvent(EVENT_EXPLOSION, { EVENT_ENTITY_VEHICLE, victim }, nil, 1000);
	} else 
		CEventList::RegisterEvent(EVENT_EXPLOSION, pos, 1000);
}

static void
ReportGrenade(const CVector &pos)
{
	CVector posGround = pos;
	posGround.z = CWorld::FindGroundZFor3DCoord(posGround.x, posGround.y, posGround.z + 3.0f, nil);
	CEventList::RegisterEvent(EVENT_EXPLOSION, posGround, 250);
}

static void
LightMolotov(const CVector &pos, bool &bDontExplode)
{
	CVector posGround = pos;
	bool found;
	posGround.z = CWorld::FindGroundZFor3DCoord(posGround.x, posGround.y, posGround.z + 3.0f, &found);
	StartFireOnGround(found, posGround, bDontExplode);
}

static void
BurnCarOnLand(CEntity *victim, bool isBoat, const RwRGBA &color)
{
	if (IsCarOnLand(victim, isBoat)) {
		AddCarExplosionParticles(victim, color);
	}
}

static uint32
GetParticlesExpireTime(uint32 lifetime)
{
	return lifetime != 0 ? CTimer::GetTimeInMilliseconds() + lifetime : 0;
}

static bool
IsNearCamera(const CVector &pos)
{
	return Distance(pos, TheCamera.GetPosition()) < 40.0f;
}

static bool
HurtsNow(float power, uint32 particlesExpireTime)
{
	return power != 0.0f && particlesExpireTime == 0;
}

static void
AddFlashNearCamera(const CVector &pos, const RwRGBA &color)
{
	if (IsNearCamera(pos))
		CParticle::AddParticle(PARTICLE_EXPLOSION_LFAST, pos, CVector(0.0f, 0.0f, 0.0f), nil, 5.5f, color);
}

static void
RememberEntity(CEntity *&reference, CEntity *entity)
{
	reference = entity;
	if (entity != nil)
		entity->RegisterReference(&reference);
}

int
CExplosion::FindFreeExplosion(void)
{
	int n = 0;
#ifdef FIX_BUGS
	while (n < ARRAY_SIZE(gaExplosion) && gaExplosion[n].m_nIteration != 0)
#else
	// array overrun is UB
	while (gaExplosion[n].m_nIteration != 0 && n < ARRAY_SIZE(gaExplosion))
#endif
		n++;
	return n;
}

void
CExplosion::SetStrength(CExplosion &explosion, float radius, float power, float stopTime)
{
	explosion.m_fRadius = radius;
	explosion.m_fPower = power;
	explosion.m_fStopTime = stopTime;
	explosion.m_fPropagationRate = 0.5f;
}

static bool
MayBreakIntoPieces(eExplosionType type)
{
	return type == EXPLOSION_ROCKET || type == EXPLOSION_CAR_QUICK || type == EXPLOSION_MINE ||
		type == EXPLOSION_BARREL || type == EXPLOSION_TANK_GRENADE || type == EXPLOSION_HELI_BOMB;
}

struct ExplosionSetting
{
	eExplosionType type;
	uint32 lifetime;
	RwRGBA color;
	RwRGBA colorMedium;
};

void
CExplosion::ExplodeHeliOrDevice(CExplosion &explosion, const CVector &pos, const ExplosionSetting &setting)
{
	switch (setting.type)
	{
	case EXPLOSION_HELI:
		SetStrength(explosion, 6.0f, 300.0f, setting.lifetime + CTimer::GetTimeInMilliseconds() + 750);
		explosion.m_fStartTime = CTimer::GetTimeInMilliseconds();
		AddHeliExplosionParticles(pos, setting.color);
		CEventList::RegisterEvent(EVENT_EXPLOSION, pos, 1000);
		break;
	case EXPLOSION_MINE:
		SetStrength(explosion, 10.0f, 150.0f, setting.lifetime + CTimer::GetTimeInMilliseconds() + 750);
		ReportExplosion(pos);
		break;
	case EXPLOSION_BARREL:
		SetStrength(explosion, 7.0f, 150.0f, setting.lifetime + CTimer::GetTimeInMilliseconds() + 750);
		AddBarrelExplosionParticles(pos, setting.colorMedium);
		ReportExplosion(pos);
		break;
	case EXPLOSION_TANK_GRENADE:
		SetStrength(explosion, 10.0f, 150.0f, setting.lifetime + CTimer::GetTimeInMilliseconds() + 750);
		ReportExplosion(pos);
		break;
	case EXPLOSION_HELI_BOMB:
		SetStrength(explosion, 8.0f, 50.0f, setting.lifetime + CTimer::GetTimeInMilliseconds() + 750);
		ReportExplosion(pos);
		break;
	default:
		break;
	}
}

void
CExplosion::ExplodeByType(CExplosion &explosion, const CVector &pos, const ExplosionSetting &setting, bool &bDontExplode)
{
	switch (setting.type)
	{
	case EXPLOSION_GRENADE:
		SetStrength(explosion, 9.0f, 300.0f, setting.lifetime + CTimer::GetTimeInMilliseconds() + 750);
		ReportGrenade(pos);
		AddFlashNearCamera(explosion.m_vecPosition, setting.color);
		break;
	case EXPLOSION_MOLOTOV:
	{
		SetStrength(explosion, 6.0f, 0.0f, setting.lifetime + CTimer::GetTimeInMilliseconds() + 3000);
		LightMolotov(pos, bDontExplode);
		break;
	}
	case EXPLOSION_ROCKET:
		SetStrength(explosion, 10.0f, 300.0f, setting.lifetime + CTimer::GetTimeInMilliseconds() + 750);
		CEventList::RegisterEvent(EVENT_EXPLOSION, pos, 250);
		AddFlashNearCamera(explosion.m_vecPosition, setting.color);
		break;
	case EXPLOSION_CAR:
	case EXPLOSION_CAR_QUICK:
		SetStrength(explosion, 9.0f, 300.0f, setting.lifetime + CTimer::GetTimeInMilliseconds() + 4250);
		explosion.m_fStartTime = CTimer::GetTimeInMilliseconds();
		ReportCarExplosion(explosion.m_pVictimEntity, pos, explosion.m_bIsBoat);

		BurnCarOnLand(explosion.m_pVictimEntity, explosion.m_bIsBoat, setting.color);
		break;
	default:
		ExplodeHeliOrDevice(explosion, pos, setting);
		break;
	}
}

bool
CExplosion::AddExplosion(const ExplosionParties &parties, eExplosionType type, const CVector &pos, uint32 lifetime)
{
	CVector pPosn;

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

	int n = FindFreeExplosion();
	if (n == ARRAY_SIZE(gaExplosion))
		return false;

	CExplosion &explosion = gaExplosion[n];
	explosion.m_ExplosionType = type;
	explosion.m_vecPosition = pos;
	explosion.m_fRadius = 1.0f;
	explosion.m_fZshift = 0.0f;
	RememberEntity(explosion.m_pCreatorEntity, parties.culprit);
	RememberEntity(explosion.m_pVictimEntity, parties.explodingEntity);
	explosion.m_nIteration = 1;
	explosion.m_nActiveCounter = 1;
	explosion.m_bIsBoat = false;
	explosion.m_nParticlesExpireTime = GetParticlesExpireTime(lifetime);
	ExplodeByType(explosion, pos, { type, lifetime, color, colorMedium }, bDontExplode);
	if (bDontExplode) {
		explosion.m_nIteration = 0;
		return false;
	}

	if (HurtsNow(explosion.m_fPower, explosion.m_nParticlesExpireTime))
		CWorld::TriggerExplosion(pos, { explosion.m_fRadius, explosion.m_fPower, parties.culprit, MayBreakIntoPieces(type) });

	ShakeCameraAndPad(pos);
	return true;
}
