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

int32 CEventList::ms_nFirstFreeSlotIndex;
CEvent gaEvent[NUMEVENTS];

enum
{
	EVENT_STATE_0,
	EVENT_STATE_CANDELETE,
	EVENT_STATE_CLEAR,
};

static void
ClearSlot(int i)
{
	gaEvent[i].type = EVENT_NULL;
	gaEvent[i].entityType = EVENT_ENTITY_NONE;
	gaEvent[i].entityRef = 0;
	gaEvent[i].posn.x = 0.0f;
	gaEvent[i].posn.y = 0.0f;
	gaEvent[i].posn.z = 0.0f;
	gaEvent[i].timeout = 0;
	gaEvent[i].state = EVENT_STATE_0;
}

void
CEventList::Initialise(void)
{
	int i;

	debug("Initialising CEventList...");
	for(i = 0; i < NUMEVENTS; i++)
		ClearSlot(i);
	ms_nFirstFreeSlotIndex = 0;
}

static void
DeleteWhenOver(int i)
{
	if(CTimer::GetTimeInMilliseconds() > gaEvent[i].timeout || gaEvent[i].state == EVENT_STATE_CANDELETE){
		gaEvent[i].type = EVENT_NULL;
		gaEvent[i].state = EVENT_STATE_0;
	}
	if(gaEvent[i].state == EVENT_STATE_CLEAR)
		gaEvent[i].state = EVENT_STATE_CANDELETE;
}

void
CEventList::Update(void)
{
	int i;

	ms_nFirstFreeSlotIndex = 0;
	for(i = 0; i < NUMEVENTS; i++){
		if(gaEvent[i].type == EVENT_NULL)
			continue;
		DeleteWhenOver(i);
	}
}

static bool
IsSameEvent(int i, eEventType type, eEventEntity entityType, int ref)
{
	return gaEvent[i].type == type &&
	       gaEvent[i].entityType == entityType &&
	       gaEvent[i].entityRef == ref;
}

static void
SetFirstState(int i, eEventType type)
{
	if(type == EVENT_GUNSHOT)
		gaEvent[i].state = EVENT_STATE_CLEAR;
	else
		gaEvent[i].state = EVENT_STATE_0;
}

static bool
IsGangOrCriminal(CEntity *ent)
{
	return ent->GetModelIndex() >= MI_GANG01 && ent->GetModelIndex() <= MI_CRIMINAL02;
}

static int
FindEntityRef(CEntity *ent, eEventEntity entityType, bool &copsDontCare)
{
	int ref;

	copsDontCare = false;
	switch(entityType){
	case EVENT_ENTITY_PED:
		ref = CPools::GetPedRef((CPed*)ent);
		if(IsGangOrCriminal(ent))
			copsDontCare = true;
		break;
	case EVENT_ENTITY_VEHICLE:
		ref = CPools::GetVehicleRef((CVehicle*)ent);
		break;
	case EVENT_ENTITY_OBJECT:
		ref = CPools::GetObjectRef((CObject*)ent);
		break;
	default:
		Error("Undefined entity type, RegisterEvent, EventList.cpp");
		ref = 0;
		break;
	}
	return ref;
}

static void
RegisterCriminal(int i)
{
	if(gaEvent[i].criminal)
		gaEvent[i].criminal->RegisterReference((CEntity**)&gaEvent[i].criminal);
}

// NUMEVENTS if there is none
static int
FindSameEvent(eEventType type, eEventEntity entityType, int ref)
{
	int i;

	for(i = 0; i < NUMEVENTS; i++)
		if(IsSameEvent(i, type, entityType, ref))
			break;
	return i;
}

int
CEventList::TakeFreeEventSlot(void)
{
	int i;

	for(i = ms_nFirstFreeSlotIndex; i < NUMEVENTS; i++)
		if(gaEvent[i].type == EVENT_NULL){
			ms_nFirstFreeSlotIndex = i;
			break;
		}
	return i;
}

void
CEventList::RegisterEvent(eEventType type, const EventSource &source, CPed *criminal, int32 timeout)
{
	int i;
	int ref;
	bool copsDontCare;

#ifdef SQUEEZE_PERFORMANCE
	if (type == EVENT_INJURED_PED) {
		gAccidentManager.ReportAccident((CPed*)source.entity);
		return;
	}
#endif

	ref = FindEntityRef(source.entity, source.entityType, copsDontCare);

	// only update time if event exists already
	i = FindSameEvent(type, source.entityType, ref);
	if(i < NUMEVENTS){
		gaEvent[i].timeout = CTimer::GetTimeInMilliseconds() + timeout;
		return;
	}

	i = TakeFreeEventSlot();
	if(i < NUMEVENTS){
		gaEvent[i].type = type;
		gaEvent[i].entityType = source.entityType;
		gaEvent[i].timeout = CTimer::GetTimeInMilliseconds() + timeout;
		gaEvent[i].entityRef = ref;
		gaEvent[i].posn = source.entity->GetPosition();
		gaEvent[i].criminal = criminal;
		RegisterCriminal(i);
		SetFirstState(i, type);
	}

	if(criminal == FindPlayerPed())
		ReportCrimeForEvent(type, (intptr)source.entity, copsDontCare);
}

static bool
IsSameEventAt(int i, eEventType type, const CVector &posn)
{
	return gaEvent[i].type == type &&
	       gaEvent[i].posn.x == posn.x &&
	       gaEvent[i].posn.y == posn.y &&
	       gaEvent[i].posn.z == posn.z &&
	       gaEvent[i].entityType == EVENT_ENTITY_NONE;
}

void
CEventList::RegisterEvent(eEventType type, CVector posn, int32 timeout)
{
	int i;

	// only update time if event exists already
	for(i = 0; i < NUMEVENTS; i++)
		if(IsSameEventAt(i, type, posn)){
			gaEvent[i].timeout = CTimer::GetTimeInMilliseconds() + timeout;
			return;
		}

	i = TakeFreeEventSlot();
	if(i < NUMEVENTS){
		gaEvent[i].type = type;
		gaEvent[i].entityType = EVENT_ENTITY_NONE;
		gaEvent[i].timeout = CTimer::GetTimeInMilliseconds() + timeout;
		gaEvent[i].posn = posn;
		gaEvent[i].entityRef = 0;
		SetFirstState(i, type);
	}
}

bool
CEventList::GetEvent(eEventType type, int32 *event)
{
	int i;
	for(i = 0; i < NUMEVENTS; i++)
		if(gaEvent[i].type == type){
			*event = i;
			return true;
		}
	return false;
}

void
CEventList::ClearEvent(int32 event)
{
	if(gaEvent[event].state != EVENT_STATE_CANDELETE)
		gaEvent[event].state = EVENT_STATE_CLEAR;
}

bool
CEventList::FindClosestEvent(eEventType type, CVector posn, int32 *event)
{
	int i;
	float dist;
	bool found = false;
	float mindist = 60.0f;

	for(i = 0; i < NUMEVENTS; i++){
		if(gaEvent[i].type != type)
			continue;
		dist = (posn - gaEvent[i].posn).Magnitude();
		if(dist < mindist){
			mindist = dist;
			found = true;
			*event = i;
		}
	}
	return found;
}

