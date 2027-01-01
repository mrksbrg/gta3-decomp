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

// point1 may be part of point, so the line is made again for every sector
static void
ScanColumnUpwards(int x, int y1, int y2, const CVector &point1, const CVector &point2, CColPoint &point, float &dist,
           CEntity *&entity, bool checkBuildings, bool checkVehicles, bool checkPeds, bool checkObjects, bool checkDummies,
           bool ignoreSeeThrough, bool ignoreSomeObjects)
{
	int y;

	for(y = y1; y <= y2; y++) CWorld::ProcessLineOfSightSector(*CWorld::GetSector(x, y), CColLine(point1, point2), point, dist, entity, checkBuildings, checkVehicles, checkPeds, checkObjects, checkDummies, ignoreSeeThrough, ignoreSomeObjects);
}

static void
ScanColumnDownwards(int x, int y1, int y2, const CVector &point1, const CVector &point2, CColPoint &point, float &dist,
           CEntity *&entity, bool checkBuildings, bool checkVehicles, bool checkPeds, bool checkObjects, bool checkDummies,
           bool ignoreSeeThrough, bool ignoreSomeObjects)
{
	int y;

	for(y = y1; y >= y2; y--) CWorld::ProcessLineOfSightSector(*CWorld::GetSector(x, y), CColLine(point1, point2), point, dist, entity, checkBuildings, checkVehicles, checkPeds, checkObjects, checkDummies, ignoreSeeThrough, ignoreSomeObjects);
}

static void
ScanColumn(int x, int y1, int y2, const CVector &point1, const CVector &point2, CColPoint &point, float &dist,
           CEntity *&entity, bool checkBuildings, bool checkVehicles, bool checkPeds, bool checkObjects, bool checkDummies,
           bool ignoreSeeThrough, bool ignoreSomeObjects)
{
	if(y1 < y2)
		ScanColumnUpwards(x, y1, y2, point1, point2, point, dist, entity, checkBuildings, checkVehicles, checkPeds, checkObjects, checkDummies, ignoreSeeThrough, ignoreSomeObjects);
	else
		ScanColumnDownwards(x, y1, y2, point1, point2, point, dist, entity, checkBuildings, checkVehicles, checkPeds, checkObjects, checkDummies, ignoreSeeThrough, ignoreSomeObjects);
}

static void
ScanRowRightwards(int x1, int x2, int y, const CVector &point1, const CVector &point2, CColPoint &point, float &dist,
        CEntity *&entity, bool checkBuildings, bool checkVehicles, bool checkPeds, bool checkObjects, bool checkDummies,
        bool ignoreSeeThrough, bool ignoreSomeObjects)
{
	int x;

	for(x = x1; x <= x2; x++) CWorld::ProcessLineOfSightSector(*CWorld::GetSector(x, y), CColLine(point1, point2), point, dist, entity, checkBuildings, checkVehicles, checkPeds, checkObjects, checkDummies, ignoreSeeThrough, ignoreSomeObjects);
}

static void
ScanRowLeftwards(int x1, int x2, int y, const CVector &point1, const CVector &point2, CColPoint &point, float &dist,
        CEntity *&entity, bool checkBuildings, bool checkVehicles, bool checkPeds, bool checkObjects, bool checkDummies,
        bool ignoreSeeThrough, bool ignoreSomeObjects)
{
	int x;

	for(x = x1; x >= x2; x--) CWorld::ProcessLineOfSightSector(*CWorld::GetSector(x, y), CColLine(point1, point2), point, dist, entity, checkBuildings, checkVehicles, checkPeds, checkObjects, checkDummies, ignoreSeeThrough, ignoreSomeObjects);
}

static void
ScanRow(int x1, int x2, int y, const CVector &point1, const CVector &point2, CColPoint &point, float &dist,
        CEntity *&entity, bool checkBuildings, bool checkVehicles, bool checkPeds, bool checkObjects, bool checkDummies,
        bool ignoreSeeThrough, bool ignoreSomeObjects)
{
	if(x1 < x2)
		ScanRowRightwards(x1, x2, y, point1, point2, point, dist, entity, checkBuildings, checkVehicles, checkPeds, checkObjects, checkDummies, ignoreSeeThrough, ignoreSomeObjects);
	else
		ScanRowLeftwards(x1, x2, y, point1, point2, point, dist, entity, checkBuildings, checkVehicles, checkPeds, checkObjects, checkDummies, ignoreSeeThrough, ignoreSomeObjects);
}

bool
CWorld::ProcessLineOfSight(const CVector &point1, const CVector &point2, CColPoint &point, CEntity *&entity,
                           bool checkBuildings, bool checkVehicles, bool checkPeds, bool checkObjects,
                           bool checkDummies, bool ignoreSeeThrough, bool ignoreSomeObjects)
{
	int x, xstart, xend;
	int ystart, yend;
	int y1, y2;
	float dist;

	AdvanceCurrentScanCode();

	entity = nil;
	dist = 1.0f;

	xstart = GetSectorIndexX(point1.x);
	ystart = GetSectorIndexY(point1.y);
	xend = GetSectorIndexX(point2.x);
	yend = GetSectorIndexY(point2.y);

#define LOSARGS                                                                                                        \
	CColLine(point1, point2), point, dist, entity, checkBuildings, checkVehicles, checkPeds, checkObjects,         \
	    checkDummies, ignoreSeeThrough, ignoreSomeObjects

	if(xstart == xend && ystart == yend) {
		// Only one sector
		return ProcessLineOfSightSector(*GetSector(xstart, ystart), LOSARGS);
	} else if(xstart == xend) {
		// Only step in y
		ScanColumn(xstart, ystart, yend, point1, point2, point, dist, entity, checkBuildings, checkVehicles, checkPeds, checkObjects, checkDummies, ignoreSeeThrough, ignoreSomeObjects);
		return dist < 1.0f;
	} else if(ystart == yend) {
		// Only step in x
		ScanRow(xstart, xend, ystart, point1, point2, point, dist, entity, checkBuildings, checkVehicles, checkPeds, checkObjects, checkDummies, ignoreSeeThrough, ignoreSomeObjects);
		return dist < 1.0f;
	} else {
		if(point1.x < point2.x) {
			// Step from left to right
			float m = (point2.y - point1.y) / (point2.x - point1.x);

			y1 = ystart;
			y2 = GetSectorIndexY((GetWorldX(xstart + 1) - point1.x) * m + point1.y);
			ScanColumn(xstart, y1, y2, point1, point2, point, dist, entity, checkBuildings, checkVehicles, checkPeds, checkObjects, checkDummies, ignoreSeeThrough, ignoreSomeObjects);

			for(x = xstart + 1; x < xend; x++) {
				y1 = y2;
				y2 = GetSectorIndexY((GetWorldX(x + 1) - point1.x) * m + point1.y);
				ScanColumn(x, y1, y2, point1, point2, point, dist, entity, checkBuildings, checkVehicles, checkPeds, checkObjects, checkDummies, ignoreSeeThrough, ignoreSomeObjects);
			}
		} else {
			// Step from right to left
			float m = (point2.y - point1.y) / (point2.x - point1.x);

			y1 = ystart;
			y2 = GetSectorIndexY((GetWorldX(xstart) - point1.x) * m + point1.y);
			ScanColumn(xstart, y1, y2, point1, point2, point, dist, entity, checkBuildings, checkVehicles, checkPeds, checkObjects, checkDummies, ignoreSeeThrough, ignoreSomeObjects);

			for(x = xstart - 1; x > xend; x--) {
				y1 = y2;
				y2 = GetSectorIndexY((GetWorldX(x) - point1.x) * m + point1.y);
				ScanColumn(x, y1, y2, point1, point2, point, dist, entity, checkBuildings, checkVehicles, checkPeds, checkObjects, checkDummies, ignoreSeeThrough, ignoreSomeObjects);
			}
		}

		y1 = y2;
		y2 = yend;
		ScanColumn(xend, y1, y2, point1, point2, point, dist, entity, checkBuildings, checkVehicles, checkPeds, checkObjects, checkDummies, ignoreSeeThrough, ignoreSomeObjects);
		return dist < 1.0f;
	}

#undef LOSARGS
}

