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
#include "ValueTable.h"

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

#ifdef PEDS_REPORT_CRIMES_ON_PHONE
static const ValueRow<eCrimeType, bool> CrimesToReportOnPhone[] = {
	{ CRIME_POSSESSION_GUN, true },
	{ CRIME_HIT_PED, true },
	{ CRIME_HIT_COP, true },
	{ CRIME_SHOOT_PED, true },
	{ CRIME_SHOOT_COP, true },
	{ CRIME_STEAL_CAR, true },
	{ CRIME_RECKLESS_DRIVING, true },
	{ CRIME_RUNOVER_PED, true },
	{ CRIME_RUNOVER_COP, true },
	{ CRIME_PED_BURNED, true },
	{ CRIME_COP_BURNED, true },
	{ CRIME_VEHICLE_BURNED, true },
};

bool
CrimeShouldBeReportedOnPhone(eCrimeType crime)
{
	return FindValue<eCrimeType, bool>(CrimesToReportOnPhone, crime, false);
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
