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
AreDummiesClear(bool checkDummies, bool ignoreSeeThrough, const CColLine &line, CSector &sector)
{
	if(checkDummies) {
		if(!CWorld::GetIsLineOfSightSectorListClear(sector.m_lists[ENTITYLIST_DUMMIES], line, ignoreSeeThrough))
			return false;
		if(!CWorld::GetIsLineOfSightSectorListClear(sector.m_lists[ENTITYLIST_DUMMIES_OVERLAP], line, ignoreSeeThrough))
			return false;
	}

	return true;
}

static bool
AreBuildingsClear(CSector &sector, const CColLine &line, bool ignoreSeeThrough)
{
	if(!CWorld::GetIsLineOfSightSectorListClear(sector.m_lists[ENTITYLIST_BUILDINGS], line, ignoreSeeThrough))
		return false;
	if(!CWorld::GetIsLineOfSightSectorListClear(sector.m_lists[ENTITYLIST_BUILDINGS_OVERLAP], line,
	                                    ignoreSeeThrough))
		return false;
	return true;
}

static bool
AreVehiclesClear(CSector &sector, const CColLine &line, bool ignoreSeeThrough)
{
	if(!CWorld::GetIsLineOfSightSectorListClear(sector.m_lists[ENTITYLIST_VEHICLES], line, ignoreSeeThrough))
		return false;
	if(!CWorld::GetIsLineOfSightSectorListClear(sector.m_lists[ENTITYLIST_VEHICLES_OVERLAP], line,
	                                    ignoreSeeThrough))
		return false;
	return true;
}

static bool
AreObjectsAndDummiesClear(CSector &sector, const CColLine &line, const CSightChecks &checks)
{
	if(checks.checkObjects) {
		if(!CWorld::GetIsLineOfSightSectorListClear(sector.m_lists[ENTITYLIST_OBJECTS], line, checks.ignoreSeeThrough,
		                                    checks.ignoreSomeObjects))
			return false;
		if(!CWorld::GetIsLineOfSightSectorListClear(sector.m_lists[ENTITYLIST_OBJECTS_OVERLAP], line, checks.ignoreSeeThrough,
		                                    checks.ignoreSomeObjects))
			return false;
	}

	return AreDummiesClear(checks.checkDummies, checks.ignoreSeeThrough, line, sector);
}

bool
CWorld::GetIsLineOfSightSectorClear(CSector &sector, const CColLine &line, const CSightChecks &checks)
{
	if(checks.checkBuildings && !AreBuildingsClear(sector, line, checks.ignoreSeeThrough))
		return false;

	if(checks.checkVehicles && !AreVehiclesClear(sector, line, checks.ignoreSeeThrough))
		return false;

	if(checks.checkPeds) {
		if(!GetIsLineOfSightSectorListClear(sector.m_lists[ENTITYLIST_PEDS], line, checks.ignoreSeeThrough))
			return false;
		if(!GetIsLineOfSightSectorListClear(sector.m_lists[ENTITYLIST_PEDS_OVERLAP], line, checks.ignoreSeeThrough))
			return false;
	}

	return AreObjectsAndDummiesClear(sector, line, checks);
}

static bool
CanBlockLine(CEntity *e, bool ignoreSomeObjects)
{
	return e != CWorld::pIgnoreEntity && !(ignoreSomeObjects && CWorld::CameraToIgnoreThisObject(e));
}

bool
CWorld::GetIsLineOfSightSectorListClear(CPtrList &list, const CColLine &line, bool ignoreSeeThrough,
                                        bool ignoreSomeObjects)
{
	CPtrNode *node;
	CEntity *e;
	CColModel *colmodel;

	for(node = list.first; node; node = node->next) {
		e = (CEntity *)node->item;
		if(e->m_scanCode == GetCurrentScanCode() || !e->bUsesCollision)
			continue;

		e->m_scanCode = GetCurrentScanCode();

		if(!CanBlockLine(e, ignoreSomeObjects))
			continue;

		colmodel = CModelInfo::GetColModel(e->GetModelIndex());

		if(CCollision::TestLineOfSight(line, e->GetMatrix(), *colmodel, ignoreSeeThrough))
			return false;
	}

	return true;
}
