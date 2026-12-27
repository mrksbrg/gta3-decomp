#include "common.h"

#include "Pools.h"
#include "ModelIndices.h"
#include "World.h"
#include "Wanted.h"
#include "EventList.h"
#include "Messages.h"
#include "Text.h"
#include "main.h"
#include "Accident.h"

struct CCrimeOfEvent
{
	eEventType event;
	eCrimeType crime;
};

static const CCrimeOfEvent crimesOfEvents[] = {
	{ EVENT_ASSAULT, CRIME_HIT_PED },
	{ EVENT_RUN_REDLIGHT, CRIME_RUN_REDLIGHT },
	{ EVENT_ASSAULT_POLICE, CRIME_HIT_COP },
	{ EVENT_GUNSHOT, CRIME_POSSESSION_GUN },
	{ EVENT_STEAL_CAR, CRIME_STEAL_CAR },
	{ EVENT_HIT_AND_RUN, CRIME_RUNOVER_PED },
	{ EVENT_HIT_AND_RUN_COP, CRIME_RUNOVER_COP },
	{ EVENT_SHOOT_PED, CRIME_SHOOT_PED },
	{ EVENT_SHOOT_COP, CRIME_SHOOT_COP },
	{ EVENT_PED_SET_ON_FIRE, CRIME_PED_BURNED },
	{ EVENT_COP_SET_ON_FIRE, CRIME_COP_BURNED },
	{ EVENT_CAR_SET_ON_FIRE, CRIME_VEHICLE_BURNED },
};

static eCrimeType
GetCrimeForEvent(eEventType type)
{
	for(const CCrimeOfEvent &row : crimesOfEvents)
		if(row.event == type)
			return row.crime;
	return CRIME_NONE;
}

void
CEventList::ReportCrimeForEvent(eEventType type, intptr crimeId, bool copsDontCare)
{
	eCrimeType crime = GetCrimeForEvent(type);
	
	if(crime == CRIME_NONE)
		return;

	CVector playerPedCoors = FindPlayerPed()->GetPosition();
	CVector playerCoors = FindPlayerCoors();

	if(CWanted::WorkOutPolicePresence(playerCoors, 14.0f) != 0){
		FindPlayerPed()->m_pWanted->RegisterCrime_Immediately(crime, playerPedCoors, crimeId, copsDontCare);
		FindPlayerPed()->m_pWanted->SetWantedLevelNoDrop(1);
	}else
		FindPlayerPed()->m_pWanted->RegisterCrime(crime, playerPedCoors, crimeId, copsDontCare);

	if(type == EVENT_ASSAULT_POLICE)
		FindPlayerPed()->SetWantedLevelNoDrop(1);
	if(type == EVENT_SHOOT_COP)
		FindPlayerPed()->SetWantedLevelNoDrop(2);

}
