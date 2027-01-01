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

bool
CPed::OurPedCanSeeThisOne(CEntity *target)
{
	CColPoint colpoint;
	CEntity *ent;

	CVector2D dist = CVector2D(target->GetPosition()) - CVector2D(GetPosition());

	// Check if target is behind ped
	if (DotProduct2D(dist, CVector2D(GetForward())) < 0.0f)
		return false;

	// Check if target is too far away
	if (dist.Magnitude() >= 40.0f)
		return false;

	// Check line of sight from head
	CVector headPos = this->GetPosition();
	headPos.z += 1.0f;
	return !CWorld::ProcessLineOfSight(headPos, target->GetPosition(), { &colpoint, &ent, true, false, false, false, false, false });
}

struct ThreatPlaces
{
	CVector ourPos;
	CVector2D explosionPos;
};

struct ClosestThreat
{
	float dist;
	uint32 flags;
	CPed *ped;
};

static void
FearIfCloser(ClosestThreat &threat, CPed *feared, float distSqr)
{
	if (sq(threat.dist) > distSqr) {
		threat.dist = Sqrt(distSqr);
		threat.ped = feared;
	}
}

static bool
IsNoThreatTo(CPed *ped, CPed *nearPed)
{
	return ped->CharCreatedBy == RANDOM_CHAR && nearPed->CharCreatedBy == MISSION_CHAR && !nearPed->IsPlayer();
}

#ifndef VC_PED_PORTS
static void
LookForPedToFear(CPed *ped, int fearFlags, const ThreatPlaces &places, ClosestThreat &threat)
{
	for (int i = 0; i < ped->m_numNearPeds; i++) {
		if (IsNoThreatTo(ped, ped->m_nearPeds[i]))
			continue;

		CPed *nearPed = ped->m_nearPeds[i];

		// BUG: WTF Rockstar?! Putting this here will result in returning the flags of farthest ped to us, since m_nearPeds is sorted by distance.
		// Fixed at the bottom of the function.
		threat.flags = CPedType::GetFlag(nearPed->m_nPedType);

		if (!(threat.flags & fearFlags))
			continue;

		if (nearPed->m_fHealth > 0.0f && ped->OurPedCanSeeThisOne(ped->m_nearPeds[i])) {
			// FIX: Taken from VC
#ifdef FIX_BUGS
			float nearPedDistSqr = (nearPed->GetPosition() - places.ourPos).MagnitudeSqr2D();
#else
			float nearPedDistSqr = (CVector2D(places.ourPos) - places.explosionPos).MagnitudeSqr();
#endif
			FearIfCloser(threat, ped->m_nearPeds[i], nearPedDistSqr);
		}
	}
}
#endif

#ifdef VC_PED_PORTS
static bool
IsAliveAndFeared(CPed *nearPed, uint32 flags, int fearFlags)
{
	return (flags & fearFlags) && nearPed->m_fHealth > 0.0f;
}
#endif

#ifdef VC_PED_PORTS
static bool
IsTimeToLookForEnemies(CPed *ped)
{
	return (CTimer::GetFrameCounter() + (uint8)ped->m_randomSeed + 16) & 4;
}
#endif

#ifdef VC_PED_PORTS
static bool
IsNextToFear(const ClosestThreat &threat, float nearPedDistSqr, bool weSawOurEnemy)
{
	return sq(threat.dist) > nearPedDistSqr && !weSawOurEnemy;
}

static bool
IsInLineOfSight(const CVector &ourPos, CPed *nearPed)
{
	CColPoint foundCol;
	CEntity *foundEnt;

	// We don't see him yet but he's behind a ped, vehicle or object
	// VC also has ability to include objects to line of sight check here (via last bit of flagsL)
	return !CWorld::ProcessLineOfSight(ourPos, nearPed->GetPosition(), { &foundCol, &foundEnt,
		true, false, false, false, false, false }, false);
}

// What a ped knows of its enemies while it looks for them
struct EnemySearch
{
	bool weSawOurEnemy;
	bool weMaySeeOurEnemy;
	float closestEnemyDist;
};

// A ped near another one, by its number in the list of that ped
struct NearPed
{
	CPed *ped;
	int i;
};

static void
FearAttackerInSight(const NearPed &other, const CVector &ourPos, ClosestThreat &threat, EnemySearch &search)
{
	float enemyDistSqr = (other.ped->m_nearPeds[other.i]->GetPosition() - ourPos).MagnitudeSqr2D();
	if (sq(search.closestEnemyDist) > enemyDistSqr) {
		float enemyDist = Sqrt(enemyDistSqr);
		search.weSawOurEnemy = true;
		threat.dist = enemyDist;
		search.closestEnemyDist = enemyDist;
		threat.ped = other.ped->m_nearPeds[other.i];
	}
}

static void
FearPedInSight(const NearPed &other, const CVector &ourPos, ClosestThreat &threat, EnemySearch &search)
{
	float nearPedDistSqr = (other.ped->m_nearPeds[other.i]->GetPosition() - ourPos).MagnitudeSqr2D();
	if (IsNextToFear(threat, nearPedDistSqr, search.weSawOurEnemy)) {
		threat.dist = Sqrt(nearPedDistSqr);
		threat.ped = other.ped->m_nearPeds[other.i];
	}
}

static void
WatchPedInSight(const NearPed &other, const CVector &ourPos, ClosestThreat &threat, EnemySearch &search)
{
	if (other.ped->m_nearPeds[other.i]->m_nPedState == PED_ATTACK) {
		if (other.ped->m_nearPeds[other.i]->m_pedInObjective == other.ped) {
			FearAttackerInSight(other, ourPos, threat, search);
		}
	} else {
		FearPedInSight(other, ourPos, threat, search);
	}
}

static void
FearHiddenAttacker(const NearPed &other, const CVector &ourPos, ClosestThreat &threat, EnemySearch &search)
{
	float enemyDistSqr = (other.ped->m_nearPeds[other.i]->GetPosition() - ourPos).MagnitudeSqr2D();
	if (sq(search.closestEnemyDist) > enemyDistSqr) {
		float enemyDist = Sqrt(enemyDistSqr);
		search.weMaySeeOurEnemy = true;
		threat.dist = enemyDist;
		search.closestEnemyDist = enemyDist;
		threat.ped = other.ped->m_nearPeds[other.i];
	}
}

static void
WatchHiddenPed(const NearPed &other, const CVector &ourPos, ClosestThreat &threat, EnemySearch &search)
{
	CPed *nearPed = other.ped->m_nearPeds[other.i];
	if (nearPed->m_nPedState != PED_ATTACK || !IsInLineOfSight(ourPos, nearPed))
		return;

	if (nearPed->m_pedInObjective == other.ped) {
		FearHiddenAttacker(other, ourPos, threat, search);
	} else if (!nearPed->GetWeapon()->IsTypeMelee() && !search.weMaySeeOurEnemy) {
		float nearPedDistSqr = (other.ped->m_nearPeds[other.i]->GetPosition() - ourPos).MagnitudeSqr2D();
		if (sq(threat.dist) > nearPedDistSqr) {
			search.weMaySeeOurEnemy = true;
			threat.dist = Sqrt(nearPedDistSqr);
			threat.ped = other.ped->m_nearPeds[other.i];
		}
	}
}

static void
WatchNearPed(const NearPed &other, const CVector &ourPos, ClosestThreat &threat, EnemySearch &search)
{
	if (other.ped->OurPedCanSeeThisOne(other.ped->m_nearPeds[other.i])) {
		WatchPedInSight(other, ourPos, threat, search);
	} else if (!search.weSawOurEnemy) {
		WatchHiddenPed(other, ourPos, threat, search);
	}
}

static void
LookForEnemy(CPed *ped, int fearFlags, const CVector &ourPos, ClosestThreat &threat)
{
	if (!IsTimeToLookForEnemies(ped))
		return;

	EnemySearch search = { false, false, 60.0f };
	for (int i = 0; i < ped->m_numNearPeds; ++i) {
		if (IsNoThreatTo(ped, ped->m_nearPeds[i]))
			continue;

		// BUG: Explained at the same occurence of this bug above. Fixed at the bottom of the function.
		threat.flags = CPedType::GetFlag(ped->m_nearPeds[i]->m_nPedType);

		if (!IsAliveAndFeared(ped->m_nearPeds[i], threat.flags, fearFlags))
			continue;

		// VC also has ability to include objects to line of sight check here (via last bit of flagsL)
		WatchNearPed({ ped, i }, ourPos, threat, search);
	}
}
#endif

static bool
SeesLivingDriver(CPed *ped, CPed *driver, CVehicle *nearVeh)
{
	return driver->m_fHealth > 0.0f && ped->OurPedCanSeeThisOne(nearVeh->pDriver);
}

static void
LookForDriverToFear(CPed *ped, int fearFlags, const ThreatPlaces &places, ClosestThreat &threat)
{
	int16 lastVehicle;
	CEntity* vehicles[8];
	CWorld::FindObjectsInRange(places.ourPos, { 20.0f, true, &lastVehicle, 6, vehicles }, { false, true, false, false, false });
	CVehicle* foundVeh = nil;
	for (int i = 0; i < lastVehicle; i++) {
		CVehicle* nearVeh = (CVehicle*)vehicles[i];

		CPed *driver = nearVeh->pDriver;
		if (!driver)
			continue;

		// BUG: Same bug as above. Fixed at the bottom of function.
		threat.flags = CPedType::GetFlag(driver->m_nPedType);
		if (!(threat.flags & fearFlags))
			continue;

		if (SeesLivingDriver(ped, driver, nearVeh)) {
			// FIX: Taken from VC
#ifdef FIX_BUGS
			float driverDistSqr = (driver->GetPosition() - places.ourPos).MagnitudeSqr2D();
#else
			float driverDistSqr = (CVector2D(places.ourPos) - places.explosionPos).MagnitudeSqr();
#endif
			FearIfCloser(threat, nearVeh->pDriver, driverDistSqr);
		}
	}
}

static uint32
FindClosestThreat(CPed *ped, int fearFlags, const CVector &ourPos, const CVector2D &explosionPos)
{
	ClosestThreat threat = { 60.0f, 0, nil };
#ifndef VC_PED_PORTS
	LookForPedToFear(ped, fearFlags, { ourPos, explosionPos }, threat);
#else
	LookForEnemy(ped, fearFlags, ourPos, threat);
#endif
	LookForDriverToFear(ped, fearFlags, { ourPos, explosionPos }, threat);
	ped->m_threatEntity = threat.ped;
	if (ped->m_threatEntity)
		ped->m_threatEntity->RegisterReference((CEntity **) &ped->m_threatEntity);

#ifdef FIX_BUGS
	if (threat.ped)
		threat.flags = CPedType::GetFlag(((CPed*)ped->m_threatEntity)->m_nPedType);
	else
		threat.flags = 0;
#endif

	return threat.flags;
}

static bool
IsFrightenedBy(CPed *ped, CPed *shooter)
{
	return ped->m_nPedType != shooter->m_nPedType || ped->m_nPedType == PEDTYPE_CIVMALE || ped->m_nPedType == PEDTYPE_CIVFEMALE;
}

static void
SetThreat(CPed *ped, CPed *threat)
{
	ped->m_threatEntity = threat;
	ped->m_threatEntity->RegisterReference((CEntity **) &ped->m_threatEntity);
}

static bool
IsDeadPedInReach(CPed *deadPed, const CVector &ourPos)
{
	return (deadPed->GetPosition() - ourPos).MagnitudeSqr() < sq(20.0f)
#ifdef FIX_BUGS
		&& !deadPed->bIsInWater
#endif
		;
}

static bool
IsFrightenedByShot(CPed *ped, int fearFlags, CPed *&shooter)
{
	return (fearFlags & PED_FLAG_GUN) && (shooter = ped->CheckForGunShots()) && IsFrightenedBy(ped, shooter);
}

static bool
NoticesDeadPed(CPed *ped, int fearFlags, const CVector &ourPos, CPed *&deadPed)
{
	return fearFlags & PED_FLAG_DEADPEDS && ped->CharCreatedBy != MISSION_CHAR
		&& (deadPed = ped->CheckForDeadPeds()) != nil && IsDeadPedInReach(deadPed, ourPos);
}

static bool
IsFrightenedByExplosion(CPed *ped, int fearFlags, CVector2D &explosionPos)
{
	return fearFlags & PED_FLAG_EXPLOSION && ped->CheckForExplosions(explosionPos);
}

uint32
CPed::ScanForThreats(void)
{
	int fearFlags = m_fearFlags;
	CVector ourPos = GetPosition();
	CVector2D explosionPos = GetPosition();
	if (IsFrightenedByExplosion(this, fearFlags, explosionPos)) {
		m_eventOrThreat = explosionPos;
		return PED_FLAG_EXPLOSION;
	}
	
	CPed *shooter = nil;
	if (IsFrightenedByShot(this, fearFlags, shooter)) {
		if (!IsGangMember()) {
			SetThreat(this, shooter);
			return PED_FLAG_GUN;
		}

		if (CPedType::GetFlag(shooter->m_nPedType) & fearFlags) {
			SetThreat(this, shooter);
			return CPedType::GetFlag(shooter->m_nPedType);
		}
	}

	CPed *deadPed;
	if (NoticesDeadPed(this, fearFlags, ourPos, deadPed)) {
		m_pEventEntity = deadPed;
		m_pEventEntity->RegisterReference((CEntity **) &m_pEventEntity);
		return PED_FLAG_DEADPEDS;
	}

	return FindClosestThreat(this, fearFlags, ourPos, explosionPos);
}

static CEntity*
FindEntityOfEvent(int event)
{
	CEntity *actualEntity = nil;

	switch (gaEvent[event].entityType) {
		case EVENT_ENTITY_PED:
			actualEntity = CPools::GetPed(gaEvent[event].entityRef);
			break;
		case EVENT_ENTITY_VEHICLE:
			actualEntity = CPools::GetVehicle(gaEvent[event].entityRef);
			break;
		case EVENT_ENTITY_OBJECT:
			actualEntity = CPools::GetObject(gaEvent[event].entityRef);
			break;
		default:
			break;
	}
	return actualEntity;
}

static void
RememberEntityOfExplosion(CPed *ped, CEntity *actualEntity)
{
	if (actualEntity) {
		ped->m_pEventEntity = actualEntity;
		ped->m_pEventEntity->RegisterReference((CEntity **) &ped->m_pEventEntity);
		ped->bGonnaInvestigateEvent = true;
	} else
		ped->bGonnaInvestigateEvent = false;
}

bool
CPed::CheckForExplosions(CVector2D &area)
{
	int event = 0;
	if (CEventList::FindClosestEvent(EVENT_EXPLOSION, GetPosition(), &event)) {
		area.x = gaEvent[event].posn.x;
		area.y = gaEvent[event].posn.y;
		CEntity *actualEntity = FindEntityOfEvent(event);

		RememberEntityOfExplosion(this, actualEntity);

		CEventList::ClearEvent(event);
		return true;
	} else if (CEventList::FindClosestEvent(EVENT_FIRE, GetPosition(), &event)) {
		area.x = gaEvent[event].posn.x;
		area.y = gaEvent[event].posn.y;
		CEventList::ClearEvent(event);
		bGonnaInvestigateEvent = false;
		return true;
	}

	bGonnaInvestigateEvent = false;
	return false;
}

CPed *
CPed::CheckForGunShots(void)
{
	int event;
	if (CEventList::FindClosestEvent(EVENT_GUNSHOT, GetPosition(), &event)) {
		if (gaEvent[event].entityType == EVENT_ENTITY_PED) {
			// Probably due to we don't want peds to go gunshot area? (same on VC)
			bGonnaInvestigateEvent = false;
			return CPools::GetPed(gaEvent[event].entityRef);
		}
	}
	bGonnaInvestigateEvent = false;
	return nil;
}

static bool
IsEventOfPed(int pedHandle, int event)
{
	return pedHandle && gaEvent[event].entityType == EVENT_ENTITY_PED;
}

CPed *
CPed::CheckForDeadPeds(void)
{
	int event;
	if (CEventList::FindClosestEvent(EVENT_DEAD_PED, GetPosition(), &event)) {
		int pedHandle = gaEvent[event].entityRef;
		if (IsEventOfPed(pedHandle, event)) {
			bGonnaInvestigateEvent = true;
			return CPools::GetPed(pedHandle);
		}
	}
	bGonnaInvestigateEvent = false;
	return nil;
}

#ifdef PEDS_REPORT_CRIMES_ON_PHONE
static bool
IsHandledInGame(eEventType type)
{
	return type == EVENT_DEAD_PED || type == EVENT_GUNSHOT || type == EVENT_EXPLOSION;
}

static bool
IsCrimeToReport(const CEvent &event, CPed *victim, int32 victimRef, CPlayerPed *player)
{
	if (event.type == EVENT_NULL || event.type > EVENT_CAR_SET_ON_FIRE)
		return false;

	// those are already handled in game, also DEAD_PED isn't registered alone, most of the time there is SHOOT_PED etc.
	if (IsHandledInGame(event.type))
		return false;

	if (victim && event.entityRef != victimRef)
		return false;

	if (event.criminal != player)
		return false;

	return true;
}

// returns event id, parameter is optional
static int
FindClosestCrime(CPed *ped, CPed *victim)
{
	int i;
	float dist;
	float mindist = 60.0f;
	CPlayerPed *player = FindPlayerPed();
	int32 victimRef = (victim ? CPools::GetPedRef(victim) : 0);
	int event = -1;

	for (i = 0; i < NUMEVENTS; i++) {
		if (!IsCrimeToReport(gaEvent[i], victim, victimRef, player))
			continue;

		dist = (ped->GetPosition() - gaEvent[i].posn).Magnitude();
		if (dist < mindist) {
			mindist = dist;
			event = i;
		}
	}
	return event;
}

static void
SetVictimOfCrime(CPed *ped, int event)
{
	switch (gaEvent[event].entityType) {
	case EVENT_ENTITY_PED:
		ped->m_victimOfPlayerCrime = CPools::GetPed(gaEvent[event].entityRef);
		break;
	case EVENT_ENTITY_VEHICLE:
		ped->m_victimOfPlayerCrime = CPools::GetVehicle(gaEvent[event].entityRef);
		break;
	case EVENT_ENTITY_OBJECT:
		ped->m_victimOfPlayerCrime = CPools::GetObject(gaEvent[event].entityRef);
		break;
	default:
		break;
	}
}

int32
CPed::CheckForPlayerCrimes(CPed *victim)
{
	int event = FindClosestCrime(this, victim);

	if (event != -1) {
		if (victim) {
			m_victimOfPlayerCrime = victim;
		} else {
			SetVictimOfCrime(this, event);
		}
	}

	return event;
}
#endif
