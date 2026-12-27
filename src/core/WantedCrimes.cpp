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

void
CWanted::RegisterCrime(eCrimeType type, const CVector &coors, uint32 id, bool policeDoesntCare)
{
	AddCrimeToQ(type, id, coors, { false, policeDoesntCare });
}

void
CWanted::RegisterCrime_Immediately(eCrimeType type, const CVector &coors, uint32 id, bool policeDoesntCare)
{
#if defined FIX_SIGNIFICANT_BUGS || defined PEDS_REPORT_CRIMES_ON_PHONE
	if (!AddCrimeToQ(type, id, coors, { true, policeDoesntCare }))
#else
	if (!AddCrimeToQ(type, id, coors, { false, policeDoesntCare }))
#endif
		ReportCrimeNow(type, coors, policeDoesntCare);
}

void
CWanted::ClearQdCrimes()
{
	for (int i = 0; i < 16; i++)
		m_aCrimes[i].m_nType = CRIME_NONE;
}

static bool
IsSameCrime(const CCrimeBeingQd &crime, eCrimeType type, int32 id)
{
	return crime.m_nType == type && crime.m_nId == id;
}

static int
FindFreeCrime(CWanted *wanted)
{
	int i;
	for(i = 0; i < 16; i++)
		if(wanted->m_aCrimes[i].m_nType == CRIME_NONE)
			break;
	return i;
}

// returns whether the crime had been reported already
bool
CWanted::AddCrimeToQ(eCrimeType type, int32 id, const CVector &coors, const CCrimeFlags &flags)
{
	int i;

	for(i = 0; i < 16; i++)
		if(IsSameCrime(m_aCrimes[i], type, id)){
			if(m_aCrimes[i].m_bReported)
				return true;
			if(flags.reported)
				m_aCrimes[i].m_bReported = flags.reported;
			return false;
		}

	i = FindFreeCrime(this);
	if(i < 16){
		m_aCrimes[i].m_nType = type;
		m_aCrimes[i].m_nId = id;
		m_aCrimes[i].m_vecPosn = coors;
		m_aCrimes[i].m_nTime = CTimer::GetTimeInMilliseconds();
		m_aCrimes[i].m_bReported = flags.reported;
		m_aCrimes[i].m_bPoliceDoesntCare = flags.policeDoesntCare;
	}
	return false;
}

#ifdef PEDS_REPORT_CRIMES_ON_PHONE
bool
CrimeShouldBeReportedOnPhone(eCrimeType crime)
{
	switch (crime) {
		case CRIME_POSSESSION_GUN:
		case CRIME_HIT_PED:
		case CRIME_HIT_COP:
		case CRIME_SHOOT_PED:
		case CRIME_SHOOT_COP:
		case CRIME_STEAL_CAR:
		case CRIME_RECKLESS_DRIVING:
		case CRIME_RUNOVER_PED:
		case CRIME_RUNOVER_COP:
		case CRIME_PED_BURNED:
		case CRIME_COP_BURNED:
		case CRIME_VEHICLE_BURNED:
			return true;
		default:
			return false;
	}
}
#endif

void
CWanted::UpdateCrimesQ(void)
{
	for(int i = 0; i < ARRAY_SIZE(m_aCrimes); i++) {

		CCrimeBeingQd &crime = m_aCrimes[i];
		if (crime.m_nType != CRIME_NONE) {
#ifdef PEDS_REPORT_CRIMES_ON_PHONE
			if (!CrimeShouldBeReportedOnPhone(crime.m_nType))
#endif
			if (CTimer::GetTimeInMilliseconds() > crime.m_nTime + 500 && !crime.m_bReported) {
				ReportCrimeNow(crime.m_nType, crime.m_vecPosn, crime.m_bPoliceDoesntCare);
				crime.m_bReported = true;
			}
			if (CTimer::GetTimeInMilliseconds() > crime.m_nTime + 10000)
				crime.m_nType = CRIME_NONE;
		}
	}
}
