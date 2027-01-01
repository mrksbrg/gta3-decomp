#include "common.h"
#include "Camera.h"
#include "CarCtrl.h"
#include "CopPed.h"
#include "CutsceneMgr.h"
#include "DMAudio.h"
#include "EventList.h"
#include "Explosion.h"
#include "Fire.h"
#include "Garages.h"
#include "Glass.h"
#include "Messages.h"
#include "ModelIndices.h"
#include "ParticleObject.h"
#include "Population.h"
#include "ProjectileInfo.h"
#include "Record.h"
#include "References.h"
#include "Replay.h"
#include "RpAnimBlend.h"
#include "Shadows.h"
#include "TempColModels.h"
#include "WaterLevel.h"
#include "World.h"

static bool
IsSectorClear(int x, int y, const CColLine &line, const CSightChecks &checks)
{
	return CWorld::GetIsLineOfSightSectorClear(*CWorld::GetSector(x, y), line, checks);
}

struct CSectorColumn
{
	int x;
	int y1;
	int y2;
};

static bool
IsColumnClearUpwards(const CSectorColumn &column, const CColLine &line, const CSightChecks &checks)
{
	int y;

	for(y = column.y1; y <= column.y2; y++)
		if(!IsSectorClear(column.x, y, line, checks))
			return false;

	return true;
}

static bool
IsColumnClearDownwards(const CSectorColumn &column, const CColLine &line, const CSightChecks &checks)
{
	int y;

	for(y = column.y1; y >= column.y2; y--)
		if(!IsSectorClear(column.x, y, line, checks))
			return false;

	return true;
}

static bool
IsColumnClear(const CSectorColumn &column, const CColLine &line, const CSightChecks &checks)
{
	if(column.y1 < column.y2)
		return IsColumnClearUpwards(column, line, checks);
	return IsColumnClearDownwards(column, line, checks);
}

struct CSectorRow
{
	int y;
	int x1;
	int x2;
};

static bool
IsRowClearRightwards(const CSectorRow &row, const CVector &point1, const CVector &point2, const CSightChecks &checks)
{
	int x;

	for(x = row.x1; x <= row.x2; x++)
		if(!CWorld::GetIsLineOfSightSectorClear(*CWorld::GetSector(x, row.y), CColLine(point1, point2), checks)) return false;

	return true;
}

static bool
IsRowClearLeftwards(const CSectorRow &row, const CVector &point1, const CVector &point2, const CSightChecks &checks)
{
	int x;

	for(x = row.x1; x >= row.x2; x--)
		if(!CWorld::GetIsLineOfSightSectorClear(*CWorld::GetSector(x, row.y), CColLine(point1, point2), checks)) return false;

	return true;
}

static bool
IsRowClear(const CSectorRow &row, const CVector &point1, const CVector &point2, const CSightChecks &checks)
{
	if(row.x1 < row.x2) {
		return IsRowClearRightwards(row, point1, point2, checks);
	} else {
		return IsRowClearLeftwards(row, point1, point2, checks);
	}
}

struct CSectorWay
{
	int xstart;
	int xend;
	int ystart;
	int yend;
};

static bool
IsLastColumnClear(const CSectorWay &way, int y2, const CColLine &line, const CSightChecks &checks)
{
	int y1;

	y1 = y2;
	y2 = way.yend;
	if(!IsColumnClear({ way.xend, y1, y2 }, line, checks))
		return false;

	return true;
}

static bool
IsDiagonalWayClear(const CSectorWay &way, const CVector &point1, const CVector &point2, const CSightChecks &checks)
{
	int x;
	int y1, y2;

	if(point1.x < point2.x) {
		// Step from left to right
		float m = (point2.y - point1.y) / (point2.x - point1.x);

		y1 = way.ystart;
		y2 = CWorld::GetSectorIndexY((CWorld::GetWorldX(way.xstart + 1) - point1.x) * m + point1.y);
		if(!IsColumnClear({ way.xstart, y1, y2 }, CColLine(point1, point2), checks))
			return false;

		for(x = way.xstart + 1; x < way.xend; x++) {
			y1 = y2;
			y2 = CWorld::GetSectorIndexY((CWorld::GetWorldX(x + 1) - point1.x) * m + point1.y);
			if(!IsColumnClear({ x, y1, y2 }, CColLine(point1, point2), checks))
				return false;
		}
	} else {
		// Step from right to left
		float m = (point2.y - point1.y) / (point2.x - point1.x);

		y1 = way.ystart;
		y2 = CWorld::GetSectorIndexY((CWorld::GetWorldX(way.xstart) - point1.x) * m + point1.y);
		if(!IsColumnClear({ way.xstart, y1, y2 }, CColLine(point1, point2), checks))
			return false;

		for(x = way.xstart - 1; x > way.xend; x--) {
			y1 = y2;
			y2 = CWorld::GetSectorIndexY((CWorld::GetWorldX(x) - point1.x) * m + point1.y);
			if(!IsColumnClear({ x, y1, y2 }, CColLine(point1, point2), checks))
				return false;
		}
	}

	return IsLastColumnClear(way, y2, CColLine(point1, point2), checks);
}

bool
CWorld::GetIsLineOfSightClear(const CVector &point1, const CVector &point2, const CSightChecks &checks)
{
	int xstart, xend;
	int ystart, yend;

	AdvanceCurrentScanCode();

	xstart = GetSectorIndexX(point1.x);
	ystart = GetSectorIndexY(point1.y);
	xend = GetSectorIndexX(point2.x);
	yend = GetSectorIndexY(point2.y);

#define LOSARGS                                                                                                        \
	CColLine(point1, point2), checkBuildings, checkVehicles, checkPeds, checkObjects, checkDummies,                \
	    ignoreSeeThrough, ignoreSomeObjects

	if(xstart == xend && ystart == yend) {
		// Only one sector
		return GetIsLineOfSightSectorClear(*GetSector(xstart, ystart), CColLine(point1, point2), { checks.checkBuildings, checks.checkVehicles, checks.checkPeds, checks.checkObjects, checks.checkDummies, checks.ignoreSeeThrough, checks.ignoreSomeObjects });
	} else if(xstart == xend) {
		// Only step in y
		if(!IsColumnClear({ xstart, ystart, yend }, CColLine(point1, point2), { checks.checkBuildings, checks.checkVehicles, checks.checkPeds, checks.checkObjects, checks.checkDummies, checks.ignoreSeeThrough, checks.ignoreSomeObjects }))
			return false;
	} else if(ystart == yend) {
		// Only step in x
		if(!IsRowClear({ ystart, xstart, xend }, point1, point2, { checks.checkBuildings, checks.checkVehicles, checks.checkPeds, checks.checkObjects, checks.checkDummies, checks.ignoreSeeThrough, checks.ignoreSomeObjects }))
			return false;
	} else {
		if(!IsDiagonalWayClear({ xstart, xend, ystart, yend }, point1, point2, { checks.checkBuildings, checks.checkVehicles, checks.checkPeds, checks.checkObjects, checks.checkDummies, checks.ignoreSeeThrough, checks.ignoreSomeObjects }))
			return false;
	}

	return true;

#undef LOSARGS
}

