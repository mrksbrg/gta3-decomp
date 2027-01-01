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
IsBlockedByOther(const CVector &start, const CVector &end, CEntity *testEntity)
{
	CColPoint colPoint;
	CEntity *entity;

	return CWorld::ProcessLineOfSight(start, end, { &colPoint, &entity, true, false, false, false, false, true }, false) &&
	   testEntity != entity;
}

static void
FindSidesOfLine(const CVector &start, const CVector &end, CVector &side, CVector &up)
{
#ifdef FIX_BUGS
	if(start.x != end.x || start.y != end.y)
#else
	if(start.x != end.x && start.y != end.y)
#endif
		side = CVector(0.0f, 0.0f, 1.0f);
	else
		side = CVector(1.0f, 0.0f, 0.0f);
	up = CrossProduct(side, end - start);
	side = CrossProduct(up, end - start);
	side.Normalise();
	up.Normalise();
	side *= 0.1f;
	up *= 0.1f;
}

bool
CCullZone::DoThoroughLineTest(CVector start, CVector end, CEntity *testEntity)
{
	if(IsBlockedByOther(start, end, testEntity))
		return false;

	CVector side;
	CVector up;
	FindSidesOfLine(start, end, side, up);

	if(IsBlockedByOther(start+side, end+side, testEntity))
		return false;
	if(IsBlockedByOther(start-side, end-side, testEntity))
		return false;
	if(IsBlockedByOther(start+up, end+up, testEntity))
		return false;
	if(IsBlockedByOther(start-up, end-up, testEntity))
		return false;
	return true;
}

