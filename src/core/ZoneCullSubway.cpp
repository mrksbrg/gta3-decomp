#include "common.h"

#include "General.h"
#include "Building.h"
#include "Treadable.h"
#include "Train.h"
#include "Pools.h"
#include "Timer.h"
#include "Camera.h"
#include "World.h"
#include "FileMgr.h"
#include "ZoneCull.h"
#include "Zones.h"

#include "Debug.h"
#include "Renderer.h"

static bool
IsSubwayTrain(CVehicle *v)
{
	return v && v->IsTrain() && ((CTrain*)v)->m_nTrackId != TRACK_ELTRAIN;
}

static bool
IsSubwayEntity(CEntity *e)
{
	return e && e->bIsSubway;
}

static void
MarkSubwayBuildings(bool visible)
{
	int i, n;
	CEntity *e;

	n = CPools::GetBuildingPool()->GetSize()-1;
	for(i = n; i >= 0; i--){
		e = CPools::GetBuildingPool()->GetSlot(i);
		if(IsSubwayEntity(e))
			e->bIsVisible = visible;
	}
}

static void
MarkSubwayTreadables(bool visible)
{
	int i, n;
	CEntity *e;

	n = CPools::GetTreadablePool()->GetSize()-1;
	for(i = n; i >= 0; i--){
		e = CPools::GetTreadablePool()->GetSlot(i);
		if(e && e->bIsSubway)
			e->bIsVisible = visible;
	}
}

void
CCullZones::MarkSubwayAsInvisible(bool visible)
{
	int i, n;
	CVehicle *v;

	MarkSubwayBuildings(visible);

	MarkSubwayTreadables(visible);

	n = CPools::GetVehiclePool()->GetSize()-1;
	for(i = n; i >= 0; i--){
		v = CPools::GetVehiclePool()->GetSlot(i);
		if(IsSubwayTrain(v))
			v->bIsVisible = visible;
	}
}
