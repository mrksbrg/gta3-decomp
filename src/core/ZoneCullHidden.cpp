#include "common.h"
#include "Pools.h"
#include "ZoneCull.h"

extern uint16* pTempArrayIndices;
extern int TempEntityIndicesUsed;

#define NUMTEMPINDICES (140000)

static void
LinkBuildingIfClose(CBuilding *building, CBuilding *building2, int i, int j)
{
	if ((building2->GetPosition() - building->GetPosition()).Magnitude() < 5.0f) {
		CCullZones::aPointersToBigBuildingsForBuildings[j] = i;
	}
}

static void
LinkTreadableIfClose(CBuilding *building, int i, int j, CTreadable *treadable)
{
	if ((treadable->GetPosition() - building->GetPosition()).Magnitude() < 5.0f) {
		CCullZones::aPointersToBigBuildingsForTreadables[j] = i;
	}
}

static void
LinkCloseTreadables(CBuilding *building, CSimpleModelInfo *nonlod, int i)
{
	for (int j = CPools::GetTreadablePool()->GetSize()-1; j >= 0; j--) {
		CTreadable *treadable = CPools::GetTreadablePool()->GetSlot(j);
		if (treadable == nil || treadable->bIsBIGBuilding) continue;
		if (CModelInfo::GetModelInfo(treadable->GetModelIndex()) == nonlod) {
			LinkTreadableIfClose(building, i, j, treadable);
		}
	}
}

static void
LinkCloseEntities(CBuilding *building, CSimpleModelInfo *nonlod, int i)
{
	for (int j = CPools::GetBuildingPool()->GetSize()-1; j >= 0; j--) {
		CBuilding *building2 = CPools::GetBuildingPool()->GetSlot(j);
		if (building2 == nil || building2->bIsBIGBuilding) continue;
		if (CModelInfo::GetModelInfo(building2->GetModelIndex()) == nonlod) {
			LinkBuildingIfClose(building, building2, i, j);
		}
	}

	LinkCloseTreadables(building, nonlod, i);
}

void
CCullZones::BuildListForBigBuildings()
{
	for (int i = CPools::GetBuildingPool()->GetSize()-1; i >= 0; i--) {
		CBuilding *building = CPools::GetBuildingPool()->GetSlot(i);
		if (building == nil || !building->bIsBIGBuilding) continue;
		CSimpleModelInfo *nonlod = ((CSimpleModelInfo *)CModelInfo::GetModelInfo(building->GetModelIndex()))->GetRelatedModel();
		if (nonlod == nil) continue;

		LinkCloseEntities(building, nonlod, i);
	}
}

static CBuilding*
GetBigBuilding(int16 bigBuilding)
{
	CBuilding *LODbuilding = nil;
	if (bigBuilding != -1)
		LODbuilding = CPools::GetBuildingPool()->GetSlot(bigBuilding);
	return LODbuilding;
}

static void
AddIndexToGroup(int zoneId, int i, int group)
{
	assert(TempEntityIndicesUsed < NUMTEMPINDICES);
	pTempArrayIndices[TempEntityIndicesUsed++] = i;
	CCullZones::aZones[zoneId].m_groupIndexCount[group]++;
}

static void
AddHiddenTreadablesPlus10m(int zoneId)
{
	for (int i = CPools::GetTreadablePool()->GetSize() - 1; i >= 0; i--) {
		CBuilding* building = CPools::GetTreadablePool()->GetSlot(i);
		if (building != nil && CCullZones::aZones[zoneId].IsEntityCloseEnoughToZone(building, CCullZones::aPointersToBigBuildingsForTreadables[i] != -1)) {
			CBuilding *LODbuilding = GetBigBuilding(CCullZones::aPointersToBigBuildingsForTreadables[i]);

			if (!CCullZones::aZones[zoneId].TestEntityVisibilityFromCullZone(building, 10.0f, LODbuilding)) {
				AddIndexToGroup(zoneId, i, 1);
			}
		}
	}
}

static void
LookForIndex(int start, int end, int i, bool &alreadyAdded)
{
	for (int k = start; k < end; k++) {
#ifdef FIX_BUGS
		if (pTempArrayIndices[k] == i)
#else
		if (CCullZones::aIndices[k] == i)
#endif
			alreadyAdded = true;
	}
}

static void
AddTreadableIfHidden(int zoneId, int i, CBuilding *building)
{
	CBuilding *LODbuilding = GetBigBuilding(CCullZones::aPointersToBigBuildingsForTreadables[i]);
	if (!CCullZones::aZones[zoneId].TestEntityVisibilityFromCullZone(building, 0.0f, LODbuilding)) {
		AddIndexToGroup(zoneId, i, 2);
	}
}

static void
AddHiddenTreadables(int zoneId)
{
	for (int i = CPools::GetTreadablePool()->GetSize() - 1; i >= 0; i--) {
		CBuilding *building = CPools::GetTreadablePool()->GetSlot(i);
		if (building != nil && CCullZones::aZones[zoneId].CalcDistToCullZoneSquared(building->GetPosition().x, building->GetPosition().y) < SQR(200.0f)) {
			int start = CCullZones::aZones[zoneId].m_groupIndexCount[0] + CCullZones::aZones[zoneId].m_indexStart;
			int end = CCullZones::aZones[zoneId].m_groupIndexCount[1] + start;

			bool alreadyAdded = false;

			LookForIndex(start, end, i, alreadyAdded);

			if (!alreadyAdded) {
				AddTreadableIfHidden(zoneId, i, building);
			}
		}
	}
}

static bool
IsSmallBuildingNearZone(int zoneId, int i, CBuilding *building)
{
	return building != nil && !building->bIsBIGBuilding && CCullZones::aZones[zoneId].IsEntityCloseEnoughToZone(building, CCullZones::aPointersToBigBuildingsForBuildings[i] != -1);
}

static void
AddHiddenBuildings(int zoneId)
{
	for (int i = CPools::GetBuildingPool()->GetSize() - 1; i >= 0; i--) {
		CBuilding *building = CPools::GetBuildingPool()->GetSlot(i);
		if (IsSmallBuildingNearZone(zoneId, i, building)) {
			CBuilding *LODbuilding = GetBigBuilding(CCullZones::aPointersToBigBuildingsForBuildings[i]);

			if (!CCullZones::aZones[zoneId].TestEntityVisibilityFromCullZone(building, 0.0f, LODbuilding)) {
				AddIndexToGroup(zoneId, i, 0);
			}
		}
	}
}

void
CCullZones::DoVisibilityTestCullZone(int zoneId, bool findIndices)
{
	aZones[zoneId].m_groupIndexCount[0] = 0;
	aZones[zoneId].m_groupIndexCount[1] = 0;
	aZones[zoneId].m_groupIndexCount[2] = 0;
	aZones[zoneId].m_indexStart = TempEntityIndicesUsed;
	aZones[zoneId].FindTestPoints();

	if (!findIndices) return;

	AddHiddenBuildings(zoneId);

	AddHiddenTreadablesPlus10m(zoneId);

	AddHiddenTreadables(zoneId);
}
