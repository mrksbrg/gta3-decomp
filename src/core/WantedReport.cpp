#include "common.h"

#include "Pools.h"
#include "ModelIndices.h"
#include "Timer.h"
#include "World.h"
#include "ZoneCull.h"
#include "Darkel.h"
#include "DMAudio.h"
#include "CopPed.h"
#include "Wanted.h"
#include "General.h"

static float
GetCrimeSensitivity(CWanted *wanted)
{
	float sensitivity;

	if(CDarkel::FrenzyOnGoing())
		sensitivity = wanted->m_fCrimeSensitivity*0.3f;
	else
		sensitivity = wanted->m_fCrimeSensitivity;
	return sensitivity;
}

static float
GetChaosOfCrime(CWanted *wanted, bool policeDoesntCare)
{
	float sensitivity, chaos;
	int wantedLevelDrop;

	sensitivity = GetCrimeSensitivity(wanted);

	wantedLevelDrop = Min(CCullZones::GetWantedLevelDrop(), 100);

	chaos = (1.0f - wantedLevelDrop/100.0f) * sensitivity;
	if (policeDoesntCare)
		chaos *= 0.333f;
	return chaos;
}

struct tChaosOfCrime
{
	eCrimeType type;
	float chaos;
};

static const tChaosOfCrime aChaosOfCrimes[] = {
	{ CRIME_HIT_PED, 5.0f },
	{ CRIME_HIT_COP, 45.0f },
	{ CRIME_SHOOT_PED, 30.0f },
	{ CRIME_SHOOT_COP, 80.0f },
	{ CRIME_STEAL_CAR, 15.0f },
	{ CRIME_RUN_REDLIGHT, 10.0f },
	{ CRIME_RECKLESS_DRIVING, 5.0f },
	{ CRIME_SPEEDING, 5.0f },
	{ CRIME_RUNOVER_PED, 18.0f },
	{ CRIME_RUNOVER_COP, 80.0f },
	{ CRIME_SHOOT_HELI, 400.0f },
	{ CRIME_PED_BURNED, 20.0f },
	{ CRIME_COP_BURNED, 80.0f },
	{ CRIME_VEHICLE_BURNED, 20.0f },
	{ CRIME_DESTROYED_CESSNA, 500.0f },
};

static void
AddChaosOfCrime(CWanted *wanted, eCrimeType type, float chaos)
{
	for(const tChaosOfCrime &row : aChaosOfCrimes)
		if(row.type == type){
			wanted->m_nChaos += row.chaos*chaos;
			return;
		}

//	Error("Undefined crime type, RegisterCrime, Crime.cpp");	// different file for some reason
	Error("Undefined crime type, RegisterCrime, Wanted.cpp");
}

void
CWanted::ReportCrimeNow(eCrimeType type, const CVector &coors, bool policeDoesntCare)
{
	float chaos = GetChaosOfCrime(this, policeDoesntCare);
	switch(type){
	case CRIME_POSSESSION_GUN:
#ifdef PEDS_REPORT_CRIMES_ON_PHONE
		m_nChaos += 5.0f*chaos;
#endif
		break;
	default:
		AddChaosOfCrime(this, type, chaos);
		break;
	}
	DMAudio.ReportCrime(type, coors);
	UpdateWantedLevel();
}
