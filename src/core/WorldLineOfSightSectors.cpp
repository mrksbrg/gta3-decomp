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
CWorld::ProcessLineOfSightSector(CSector &sector, const CColLine &line, const CLineSearch &search, bool ignoreSomeObjects)
{
	float mindist = *search.dist;
	bool deadPeds = !!bIncludeDeadPeds;
	bIncludeDeadPeds = false;

	if(search.checkBuildings) {
		ProcessLineOfSightSectorList(sector.m_lists[ENTITYLIST_BUILDINGS], { &line, &*search.point, &mindist, &*search.entity },
		                             search.ignoreSeeThrough);
		ProcessLineOfSightSectorList(sector.m_lists[ENTITYLIST_BUILDINGS_OVERLAP], { &line, &*search.point, &mindist, &*search.entity },
		                             search.ignoreSeeThrough);
	}

	if(search.checkVehicles) {
		ProcessLineOfSightSectorList(sector.m_lists[ENTITYLIST_VEHICLES], { &line, &*search.point, &mindist, &*search.entity },
		                             search.ignoreSeeThrough);
		ProcessLineOfSightSectorList(sector.m_lists[ENTITYLIST_VEHICLES_OVERLAP], { &line, &*search.point, &mindist, &*search.entity },
		                             search.ignoreSeeThrough);
	}

	if(search.checkPeds) {
		if(deadPeds) bIncludeDeadPeds = true;
		ProcessLineOfSightSectorList(sector.m_lists[ENTITYLIST_PEDS], { &line, &*search.point, &mindist, &*search.entity },
		                             search.ignoreSeeThrough);
		ProcessLineOfSightSectorList(sector.m_lists[ENTITYLIST_PEDS_OVERLAP], { &line, &*search.point, &mindist, &*search.entity },
		                             search.ignoreSeeThrough);
		bIncludeDeadPeds = false;
	}

	if(search.checkObjects) {
		ProcessLineOfSightSectorList(sector.m_lists[ENTITYLIST_OBJECTS], { &line, &*search.point, &mindist, &*search.entity },
		                             search.ignoreSeeThrough, ignoreSomeObjects);
		ProcessLineOfSightSectorList(sector.m_lists[ENTITYLIST_OBJECTS_OVERLAP], { &line, &*search.point, &mindist, &*search.entity },
		                             search.ignoreSeeThrough, ignoreSomeObjects);
	}

	if(search.checkDummies) {
		ProcessLineOfSightSectorList(sector.m_lists[ENTITYLIST_DUMMIES], { &line, &*search.point, &mindist, &*search.entity },
		                             search.ignoreSeeThrough);
		ProcessLineOfSightSectorList(sector.m_lists[ENTITYLIST_DUMMIES_OVERLAP], { &line, &*search.point, &mindist, &*search.entity },
		                             search.ignoreSeeThrough);
	}

	bIncludeDeadPeds = deadPeds;

	if(mindist < *search.dist) {
		*search.dist = mindist;
		return true;
	} else
		return false;
}

static bool
CanLineHitPed(bool deadPeds, CEntity *e)
{
	return e->bUsesCollision || deadPeds && ((CPed *)e)->m_nPedState == PED_DEAD;
}

static bool
CanEntityBlockLine(bool deadPeds, CEntity *e, bool ignoreSomeObjects)
{
	return e != CWorld::pIgnoreEntity && (e->bUsesCollision || deadPeds) &&
		!(ignoreSomeObjects && CWorld::CameraToIgnoreThisObject(e));
}

static bool
MustCheckDeadPeds(const CPtrList &list)
{
	return list.first && CWorld::bIncludeDeadPeds && ((CEntity *)list.first->item)->IsPed();
}

static void
FindColModelToHit(bool deadPeds, CEntity *e, CColModel *&colmodel)
{
	if(e->IsPed()) {
		if(CanLineHitPed(deadPeds, e)) {
#ifdef PED_SKIN
			if(IsClumpSkinned(e->GetClump()))
				colmodel = ((CPedModelInfo *)CModelInfo::GetModelInfo(e->GetModelIndex()))->AnimatePedColModelSkinned(e->GetClump());
			else
#endif
			if(((CPed *)e)->UseGroundColModel())
				colmodel = &CTempColModels::ms_colModelPedGroundHit;
			else
#ifdef ANIMATE_PED_COL_MODEL
				colmodel = CPedModelInfo::AnimatePedColModel(
				    ((CPedModelInfo *)CModelInfo::GetModelInfo(e->GetModelIndex()))
				        ->GetHitColModel(),
				    RpClumpGetFrame(e->GetClump()));
#else
				colmodel =
				    ((CPedModelInfo *)CModelInfo::GetModelInfo(e->GetModelIndex()))
				        ->GetHitColModel();
#endif
		} else
			colmodel = nil;
	} else if(e->bUsesCollision)
		colmodel = CModelInfo::GetColModel(e->GetModelIndex());
}

bool
CWorld::ProcessLineOfSightSectorList(CPtrList &list, const CLineHit &hit, bool ignoreSeeThrough, bool ignoreSomeObjects)
{
	bool deadPeds = false;
	float mindist = *hit.dist;
	CPtrNode *node;
	CEntity *e;
	CColModel *colmodel;

	if(MustCheckDeadPeds(list)) deadPeds = true;

	for(node = list.first; node; node = node->next) {
		e = (CEntity *)node->item;
		if(e->m_scanCode != GetCurrentScanCode() && CanEntityBlockLine(deadPeds, e, ignoreSomeObjects)) {
			colmodel = nil;
			e->m_scanCode = GetCurrentScanCode();

			FindColModelToHit(deadPeds, e, colmodel);

			if(colmodel && CCollision::ProcessLineOfSight(*hit.line, e->GetMatrix(), *colmodel, { &*hit.point, &mindist, ignoreSeeThrough }))
				*hit.entity = e;
		}
	}

	if(mindist < *hit.dist) {
		*hit.dist = mindist;
		return true;
	} else
		return false;
}
