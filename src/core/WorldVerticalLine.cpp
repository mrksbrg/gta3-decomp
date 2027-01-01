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

bool
CWorld::ProcessVerticalLine(const CVector &point1, float z2, const CSightSearch &search, CStoredCollPoly *poly)
{
	AdvanceCurrentScanCode();
	CVector point2(point1.x, point1.y, z2);
	return ProcessVerticalLineSector(*GetSector(GetSectorIndexX(point1.x), GetSectorIndexY(point1.y)),
	                                 CColLine(point1, point2), { &*search.point, &*search.entity, search.checkBuildings,
	                                 search.checkVehicles, search.checkPeds, search.checkObjects,
	                                 search.checkDummies, search.ignoreSeeThrough }, poly);
}

bool
CWorld::ProcessVerticalLineSector(CSector &sector, const CColLine &line, const CSightSearch &search, CStoredCollPoly *poly)
{
	float mindist = 1.0f;

	if(search.checkBuildings) {
		ProcessVerticalLineSectorList(sector.m_lists[ENTITYLIST_BUILDINGS], { &line, &*search.point, &mindist, &*search.entity },
		                              search.ignoreSeeThrough, poly);
		ProcessVerticalLineSectorList(sector.m_lists[ENTITYLIST_BUILDINGS_OVERLAP], { &line, &*search.point, &mindist,
		                              &*search.entity }, search.ignoreSeeThrough, poly);
	}

	if(search.checkVehicles) {
		ProcessVerticalLineSectorList(sector.m_lists[ENTITYLIST_VEHICLES], { &line, &*search.point, &mindist, &*search.entity },
		                              search.ignoreSeeThrough, poly);
		ProcessVerticalLineSectorList(sector.m_lists[ENTITYLIST_VEHICLES_OVERLAP], { &line, &*search.point, &mindist, &*search.entity },
		                              search.ignoreSeeThrough, poly);
	}

	if(search.checkPeds) {
		ProcessVerticalLineSectorList(sector.m_lists[ENTITYLIST_PEDS], { &line, &*search.point, &mindist, &*search.entity },
		                              search.ignoreSeeThrough, poly);
		ProcessVerticalLineSectorList(sector.m_lists[ENTITYLIST_PEDS_OVERLAP], { &line, &*search.point, &mindist, &*search.entity },
		                              search.ignoreSeeThrough, poly);
	}

	if(search.checkObjects) {
		ProcessVerticalLineSectorList(sector.m_lists[ENTITYLIST_OBJECTS], { &line, &*search.point, &mindist, &*search.entity },
		                              search.ignoreSeeThrough, poly);
		ProcessVerticalLineSectorList(sector.m_lists[ENTITYLIST_OBJECTS_OVERLAP], { &line, &*search.point, &mindist, &*search.entity },
		                              search.ignoreSeeThrough, poly);
	}

	if(search.checkDummies) {
		ProcessVerticalLineSectorList(sector.m_lists[ENTITYLIST_DUMMIES], { &line, &*search.point, &mindist, &*search.entity },
		                              search.ignoreSeeThrough, poly);
		ProcessVerticalLineSectorList(sector.m_lists[ENTITYLIST_DUMMIES_OVERLAP], { &line, &*search.point, &mindist, &*search.entity },
		                              search.ignoreSeeThrough, poly);
	}

	return mindist < 1.0f;
}

bool
CWorld::ProcessVerticalLineSectorList(CPtrList &list, const CLineHit &hit, bool ignoreSeeThrough, CStoredCollPoly *poly)
{
	float mindist = *hit.dist;
	CPtrNode *node;
	CEntity *e;
	CColModel *colmodel;

	for(node = list.first; node; node = node->next) {
		e = (CEntity *)node->item;
		if(e->m_scanCode != GetCurrentScanCode() && e->bUsesCollision) {
			e->m_scanCode = GetCurrentScanCode();

			colmodel = CModelInfo::GetColModel(e->GetModelIndex());
			if(CCollision::ProcessVerticalLine(*hit.line, e->GetMatrix(), *colmodel, *hit.point, mindist,
			                                   ignoreSeeThrough, poly))
				*hit.entity = e;
		}
	}

	if(mindist < *hit.dist) {
		*hit.dist = mindist;
		return true;
	} else
		return false;
}
