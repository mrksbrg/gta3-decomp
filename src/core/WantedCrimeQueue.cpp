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
