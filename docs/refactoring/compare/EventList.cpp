// The old and the new RegisterEvent side by side: long rows of events in a small list, and the whole list and every call compared
// settings: SQUEEZE_PERFORMANCE
// drawn: src/core/EventList.cpp c4e241ee7 7f8576277
// missed: EventList.cpp:463 `<` -> `<=` for(i = 0; i < NUMEVENTS; i++), the caller only asks if the number is below NUMEVENTS
// missed: CEventList::TakeFreeEventSlot: ` <= ` for ` < ` in `for(i = ms_nFirstFreeSlotIndex; i < NUMEVENTS; i++)`, a slot behind the list counts as none, and only Update frees one, which sets the number back first
// missed: FindSameEvent: ` <= ` for ` < ` in `for(i = 0; i < NUMEVENTS; i++)`, every answer behind the list counts as no event
// missed: CEventList::Update: ` <= ` for ` < ` in `for(i = 0; i < NUMEVENTS; i++){`, the slot behind the list is not in it, and nothing that the program knows stands there
// missed: CEventList::RegisterEvent: `+` for `*` in `gAccidentManager.ReportAccident((CPed*)source.entity);`, it does not build with SQUEEZE_PERFORMANCE, and without it nobody compiles this line
#include <cstdio>
#include <cstdint>
#include <cstring>
#include <cmath>
#include <vector>
typedef uint8_t uint8; typedef uint32_t uint32; typedef int32_t int32; typedef int8_t int8; typedef uint16_t uint16; typedef int16_t int16; typedef uint16_t wchar; typedef uint8 bool8;
#define nil nullptr
#define ARRAY_SIZE(a) (sizeof(a)/sizeof(*(a)))
#define Min(a,b) ((a) < (b) ? (a) : (b))
#define Max(a,b) ((a) > (b) ? (a) : (b))
std::vector<uint32>*lg; void L(uint32 v){lg->push_back(v);} void F(float f){uint32 u;memcpy(&u,&f,4);L(u);} void S(const char*s){uint32 h=5;for(;*s;s++)h=h*33+*s;L(h);}
uint32 sd=1; uint32 R(uint32 n){sd^=sd<<13;sd^=sd>>17;sd^=sd<<5;return (sd*2654435769u>>7)%n;}
typedef intptr_t intptr;
enum{NUMEVENTS=16,MI_GANG01=10,MI_CRIMINAL02=20};int wrote;struct Num{float f;Num(float v=0):f(v){}Num&operator=(float v){f=v;wrote++;return*this;}operator float()const{return f;}}; // counts every write
struct CVector{Num x,y,z;};struct CEntity{int id,model;CVector p;int GetModelIndex(){return model;}const CVector&GetPosition(){L(1);L(id);return p;}void RegisterReference(CEntity**p){L(2);L(id);L(p!=nil);}};struct CPed:CEntity{};struct CVehicle:CEntity{};struct CObject:CEntity{};CPed things[12];CPed*FindPlayerPed(){return&things[0];}uint32 now;struct CTimer{static uint32 GetTimeInMilliseconds(){return now;}};struct CPools{static int GetPedRef(CPed*p){L(3);return p->id;}static int GetVehicleRef(CVehicle*p){L(4);return p->id+50;}static int GetObjectRef(CObject*p){L(5);return p->id+90;}};struct Acc{void ReportAccident(CPed*p){L(6);L(p->id);}}gAccidentManager;
#define debug(x)
#define Error(x) L(7)
namespace Old {


enum eEventType
{
	EVENT_NULL,
	EVENT_ASSAULT,
	EVENT_RUN_REDLIGHT,
	EVENT_ASSAULT_POLICE,
	EVENT_GUNSHOT,
	EVENT_INJURED_PED,
	EVENT_DEAD_PED,
	EVENT_FIRE,
	EVENT_STEAL_CAR,
	EVENT_HIT_AND_RUN,
	EVENT_HIT_AND_RUN_COP,
	EVENT_SHOOT_PED,
	EVENT_SHOOT_COP,
	EVENT_EXPLOSION,
	EVENT_PED_SET_ON_FIRE,
	EVENT_COP_SET_ON_FIRE,
	EVENT_CAR_SET_ON_FIRE,
	EVENT_ASSAULT_NASTYWEAPON, // not sure
	EVENT_ICECREAM,
	EVENT_ATM,
	EVENT_SHOPSTALL, // used on graffitis
	EVENT_LAST_EVENT
};

enum eEventEntity
{
	EVENT_ENTITY_NONE,
	EVENT_ENTITY_PED,
	EVENT_ENTITY_VEHICLE,
	EVENT_ENTITY_OBJECT
};

struct CEvent
{
	eEventType type;
	eEventEntity entityType;
	int32 entityRef;
	CPed *criminal;
	CVector posn;
	uint32 timeout;
	int32 state;
};

class CEventList
{
	static int32 ms_nFirstFreeSlotIndex;
public:
	static void Initialise(void);
	static void Update(void);
	static void RegisterEvent(eEventType type, eEventEntity entityType, CEntity *ent, CPed *criminal, int32 timeout);
	static void RegisterEvent(eEventType type, CVector posn, int32 timeout);
	static int TakeFreeEventSlot(void);
	static bool GetEvent(eEventType type, int32 *event);
	static void ClearEvent(int32 event);
	static bool FindClosestEvent(eEventType type, CVector posn, int32 *event);
	static void ReportCrimeForEvent(eEventType type, intptr, bool);
};

extern CEvent gaEvent[NUMEVENTS];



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

static bool
ProlongSameEvent(eEventType type, eEventEntity entityType, int ref, int32 timeout, int &i)
{
	for(i = 0; i < NUMEVENTS; i++)
		if(IsSameEvent(i, type, entityType, ref)){
			gaEvent[i].timeout = CTimer::GetTimeInMilliseconds() + timeout;
			return true;
		}
	return false;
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
CEventList::RegisterEvent(eEventType type, eEventEntity entityType, CEntity *ent, CPed *criminal, int32 timeout)
{
	int i;
	int ref;
	bool copsDontCare;

#ifdef SQUEEZE_PERFORMANCE
	if (type == EVENT_INJURED_PED) {
		gAccidentManager.ReportAccident((CPed*)ent);
		return;
	}
#endif

	ref = FindEntityRef(ent, entityType, copsDontCare);

	// only update time if event exists already
	if(ProlongSameEvent(type, entityType, ref, timeout, i))
		return;

	i = TakeFreeEventSlot();
	if(i < NUMEVENTS){
		gaEvent[i].type = type;
		gaEvent[i].entityType = entityType;
		gaEvent[i].timeout = CTimer::GetTimeInMilliseconds() + timeout;
		gaEvent[i].entityRef = ref;
		gaEvent[i].posn = ent->GetPosition();
		gaEvent[i].criminal = criminal;
		RegisterCriminal(i);
		SetFirstState(i, type);
	}

	if(criminal == FindPlayerPed())
		ReportCrimeForEvent(type, (intptr)ent, copsDontCare);
}

}
namespace New {
// NEW CODE: above stand the stand-ins, below the words of the draft


enum eEventType
{
	EVENT_NULL,
	EVENT_ASSAULT,
	EVENT_RUN_REDLIGHT,
	EVENT_ASSAULT_POLICE,
	EVENT_GUNSHOT,
	EVENT_INJURED_PED,
	EVENT_DEAD_PED,
	EVENT_FIRE,
	EVENT_STEAL_CAR,
	EVENT_HIT_AND_RUN,
	EVENT_HIT_AND_RUN_COP,
	EVENT_SHOOT_PED,
	EVENT_SHOOT_COP,
	EVENT_EXPLOSION,
	EVENT_PED_SET_ON_FIRE,
	EVENT_COP_SET_ON_FIRE,
	EVENT_CAR_SET_ON_FIRE,
	EVENT_ASSAULT_NASTYWEAPON, // not sure
	EVENT_ICECREAM,
	EVENT_ATM,
	EVENT_SHOPSTALL, // used on graffitis
	EVENT_LAST_EVENT
};

enum eEventEntity
{
	EVENT_ENTITY_NONE,
	EVENT_ENTITY_PED,
	EVENT_ENTITY_VEHICLE,
	EVENT_ENTITY_OBJECT
};

struct CEvent
{
	eEventType type;
	eEventEntity entityType;
	int32 entityRef;
	CPed *criminal;
	CVector posn;
	uint32 timeout;
	int32 state;
};

// Who or what the event is about
struct EventSource
{
	eEventEntity entityType;
	CEntity *entity;
};

class CEventList
{
	static int32 ms_nFirstFreeSlotIndex;
public:
	static void Initialise(void);
	static void Update(void);
	static void RegisterEvent(eEventType type, const EventSource &source, CPed *criminal, int32 timeout);
	static void RegisterEvent(eEventType type, CVector posn, int32 timeout);
	static int TakeFreeEventSlot(void);
	static bool GetEvent(eEventType type, int32 *event);
	static void ClearEvent(int32 event);
	static bool FindClosestEvent(eEventType type, CVector posn, int32 *event);
	static void ReportCrimeForEvent(eEventType type, intptr, bool);
};

extern CEvent gaEvent[NUMEVENTS];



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

}
// END OF NEW
void Old::CEventList::ReportCrimeForEvent(eEventType t,intptr_t e,bool c){L(8);L(t);L(((CEntity*)e)->id);L(c);}void New::CEventList::ReportCrimeForEvent(eEventType t,intptr_t e,bool c){L(8);L(t);L(((CEntity*)e)->id);L(c);}
int main(){const int n=1000000;std::vector<uint32>a,b;for(int i=0;i<12;i++){things[i].id=i;static const int edge[]={10,20,9,21};things[i].model=i<4?edge[i]:R(30);things[i].p={(float)i,2,3};}lg=&a;Old::CEventList::Initialise();New::CEventList::Initialise();for(int k=0;k<n;k++){a.clear();b.clear();now+=R(300);int t=1+R(20),e=R(4);CPed*s=&things[R(12)],*c=R(4)?&things[R(3)]:nil;int d=R(5000);bool u=R(6)==0,start=R(900)==0;
 lg=&a;Old::CEventList::RegisterEvent((Old::eEventType)t,(Old::eEventEntity)e,s,c,d);if(u)Old::CEventList::Update();wrote=0;if(start)Old::CEventList::Initialise();L(wrote);for(auto&q:Old::gaEvent){L(q.type);L(q.entityType);L(q.entityRef);L(q.criminal?q.criminal->id:-1);F(q.posn.x);F(q.posn.y);F(q.posn.z);L(q.timeout);L(q.state);}
 lg=&b;New::CEventList::RegisterEvent((New::eEventType)t,{(New::eEventEntity)e,s},c,d);if(u)New::CEventList::Update();wrote=0;if(start)New::CEventList::Initialise();L(wrote);for(auto&q:New::gaEvent){L(q.type);L(q.entityType);L(q.entityRef);L(q.criminal?q.criminal->id:-1);F(q.posn.x);F(q.posn.y);F(q.posn.z);L(q.timeout);L(q.state);}
 if(a!=b){printf("differs at event %d\n",k);return 1;}}printf("same: %d events\n",n);}
