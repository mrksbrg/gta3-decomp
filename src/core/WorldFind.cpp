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

CColPoint gaTempSphereColPoints[MAX_COLLISION_POINTS];

static int
LimitMinSector(const CVector &centre, float radius, int &minX)
{
	if(minX <= 0) minX = 0;

	int minY = CWorld::GetSectorIndexY(centre.y - radius);
	if(minY <= 0) minY = 0;
	return minY;
}

static int
GetLastSectorX(Const CVector &centre, float radius)
{
	int maxX = CWorld::GetSectorIndexX(centre.x + radius);
#ifdef FIX_BUGS
	if(maxX >= NUMSECTORS_X) maxX = NUMSECTORS_X - 1;
#else
	if(maxX >= NUMSECTORS_X) maxX = NUMSECTORS_X;
#endif
	return maxX;
}

static int
GetLastSectorY(Const CVector &centre, float radius)
{
	int maxY = CWorld::GetSectorIndexY(centre.y + radius);
#ifdef FIX_BUGS
	if(maxY >= NUMSECTORS_Y) maxY = NUMSECTORS_Y - 1;
#else
	if(maxY >= NUMSECTORS_Y) maxY = NUMSECTORS_Y;
#endif
	return maxY;
}

void
CWorld::FindObjectsInRange(Const CVector &centre, const CSearchInRange &search, const CThingsToFind &things)
{
	int minX = GetSectorIndexX(centre.x - search.radius);
	int minY = LimitMinSector(centre, search.radius, minX);

	int maxX = GetLastSectorX(centre, search.radius);

	int maxY = GetLastSectorY(centre, search.radius);

	AdvanceCurrentScanCode();

	*search.count = 0;
	for(int curY = minY; curY <= maxY; curY++) {
		for(int curX = minX; curX <= maxX; curX++) {
			CSector *sector = GetSector(curX, curY);
			if(things.buildings) {
				FindObjectsInRangeSectorList(sector->m_lists[ENTITYLIST_BUILDINGS], centre, { search.radius, search.only2D, search.count, search.max, search.entities });
				FindObjectsInRangeSectorList(sector->m_lists[ENTITYLIST_BUILDINGS_OVERLAP], centre, { search.radius, search.only2D, search.count, search.max, search.entities });
			}
			if(things.vehicles) {
				FindObjectsInRangeSectorList(sector->m_lists[ENTITYLIST_VEHICLES], centre, { search.radius, search.only2D, search.count, search.max, search.entities });
				FindObjectsInRangeSectorList(sector->m_lists[ENTITYLIST_VEHICLES_OVERLAP], centre, { search.radius, search.only2D, search.count, search.max, search.entities });
			}
			if(things.peds) {
				FindObjectsInRangeSectorList(sector->m_lists[ENTITYLIST_PEDS], centre, { search.radius, search.only2D, search.count, search.max, search.entities });
				FindObjectsInRangeSectorList(sector->m_lists[ENTITYLIST_PEDS_OVERLAP], centre, { search.radius, search.only2D, search.count, search.max, search.entities });
			}
			if(things.objects) {
				FindObjectsInRangeSectorList(sector->m_lists[ENTITYLIST_OBJECTS], centre, { search.radius, search.only2D, search.count, search.max, search.entities });
				FindObjectsInRangeSectorList(sector->m_lists[ENTITYLIST_OBJECTS_OVERLAP], centre, { search.radius, search.only2D, search.count, search.max, search.entities });
			}
			if(things.dummies) {
				FindObjectsInRangeSectorList(sector->m_lists[ENTITYLIST_DUMMIES], centre, { search.radius, search.only2D, search.count, search.max, search.entities });
				FindObjectsInRangeSectorList(sector->m_lists[ENTITYLIST_DUMMIES_OVERLAP], centre, { search.radius, search.only2D, search.count, search.max, search.entities });
			}
		}
	}
}

void
CWorld::FindObjectsOfTypeInRange(uint32 modelId, const CVector &position, const CSearchInRange &search, const CThingsToFind &things)
{
	AdvanceCurrentScanCode();
	*search.count = 0;
	const CVector2D vecSectorStartPos(position.x - search.radius, position.y - search.radius);
	const CVector2D vecSectorEndPos(position.x + search.radius, position.y + search.radius);
	const int32 nStartX = Max(GetSectorIndexX(vecSectorStartPos.x), 0);
	const int32 nStartY = Max(GetSectorIndexY(vecSectorStartPos.y), 0);
	const int32 nEndX = Min(GetSectorIndexX(vecSectorEndPos.x), NUMSECTORS_X - 1);
	const int32 nEndY = Min(GetSectorIndexY(vecSectorEndPos.y), NUMSECTORS_Y - 1);
	for(int32 y = nStartY; y <= nEndY; y++) {
		for(int32 x = nStartX; x <= nEndX; x++) {
			CSector *pSector = GetSector(x, y);
			if(things.buildings) {
				FindObjectsOfTypeInRangeSectorList(modelId, pSector->m_lists[ENTITYLIST_BUILDINGS], position, { search.radius, search.only2D, search.count, search.max, search.entities });
				FindObjectsOfTypeInRangeSectorList(modelId, pSector->m_lists[ENTITYLIST_BUILDINGS_OVERLAP], position, { search.radius, search.only2D, search.count, search.max, search.entities });
			}
			if(things.vehicles) {
				FindObjectsOfTypeInRangeSectorList(modelId, pSector->m_lists[ENTITYLIST_VEHICLES], position, { search.radius, search.only2D, search.count, search.max, search.entities });
				FindObjectsOfTypeInRangeSectorList(modelId, pSector->m_lists[ENTITYLIST_VEHICLES_OVERLAP], position, { search.radius, search.only2D, search.count, search.max, search.entities });
			}
			if(things.peds) {
				FindObjectsOfTypeInRangeSectorList(modelId, pSector->m_lists[ENTITYLIST_PEDS], position, { search.radius, search.only2D, search.count, search.max, search.entities });
				FindObjectsOfTypeInRangeSectorList(modelId, pSector->m_lists[ENTITYLIST_PEDS_OVERLAP], position, { search.radius, search.only2D, search.count, search.max, search.entities });
			}
			if(things.objects) {
				FindObjectsOfTypeInRangeSectorList(modelId, pSector->m_lists[ENTITYLIST_OBJECTS], position, { search.radius, search.only2D, search.count, search.max, search.entities });
				FindObjectsOfTypeInRangeSectorList(modelId, pSector->m_lists[ENTITYLIST_OBJECTS_OVERLAP], position, { search.radius, search.only2D, search.count, search.max, search.entities });
			}
			if(things.dummies) {
				FindObjectsOfTypeInRangeSectorList(modelId, pSector->m_lists[ENTITYLIST_DUMMIES], position, { search.radius, search.only2D, search.count, search.max, search.entities });
				FindObjectsOfTypeInRangeSectorList(modelId, pSector->m_lists[ENTITYLIST_DUMMIES_OVERLAP], position, { search.radius, search.only2D, search.count, search.max, search.entities });
			}
		}
	}
}

