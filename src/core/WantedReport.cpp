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

static void
AddChaosOfCrime(CWanted *wanted, eCrimeType type, float chaos)
{
	switch(type){
	case CRIME_HIT_PED:
		wanted->m_nChaos += 5.0f*chaos;
		break;
	case CRIME_HIT_COP:
		wanted->m_nChaos += 45.0f*chaos;
		break;
	case CRIME_SHOOT_PED:
		wanted->m_nChaos += 30.0f*chaos;
		break;
	case CRIME_SHOOT_COP:
		wanted->m_nChaos += 80.0f*chaos;
		break;
	case CRIME_STEAL_CAR:
		wanted->m_nChaos += 15.0f*chaos;
		break;
	case CRIME_RUN_REDLIGHT:
		wanted->m_nChaos += 10.0f*chaos;
		break;
	case CRIME_RECKLESS_DRIVING:
		wanted->m_nChaos += 5.0f*chaos;
		break;
	case CRIME_SPEEDING:
		wanted->m_nChaos += 5.0f*chaos;
		break;
	case CRIME_RUNOVER_PED:
		wanted->m_nChaos += 18.0f*chaos;
		break;
	case CRIME_RUNOVER_COP:
		wanted->m_nChaos += 80.0f*chaos;
		break;
	case CRIME_SHOOT_HELI:
		wanted->m_nChaos += 400.0f*chaos;
		break;
	case CRIME_PED_BURNED:
		wanted->m_nChaos += 20.0f*chaos;
		break;
	case CRIME_COP_BURNED:
		wanted->m_nChaos += 80.0f*chaos;
		break;
	case CRIME_VEHICLE_BURNED:
		wanted->m_nChaos += 20.0f*chaos;
		break;
	case CRIME_DESTROYED_CESSNA:
		wanted->m_nChaos += 500.0f*chaos;
		break;
	default:
	//	Error("Undefined crime type, RegisterCrime, Crime.cpp");	// different file for some reason
		Error("Undefined crime type, RegisterCrime, Wanted.cpp");
	}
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
