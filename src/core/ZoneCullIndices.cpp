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

#define NUMUNCOMPRESSED (6000)
#define NUMTEMPINDICES (140000)

uint16* pTempArrayIndices;
int TempEntityIndicesUsed;

void
CCullZones::ResolveVisibilities(void)
{
	int fd;

	CFileMgr::SetDir("");
	fd = CFileMgr::OpenFile("DATA\\cullzone.dat", "rb");
	if(fd > 0){
		CFileMgr::Read(fd, (char*)&NumCullZones, sizeof(NumCullZones));
		CFileMgr::Read(fd, (char*)aZones, sizeof(aZones));
		CFileMgr::Read(fd, (char*)&NumAttributeZones, sizeof(NumAttributeZones));
		CFileMgr::Read(fd, (char*)aAttributeZones, sizeof(aAttributeZones));
		CFileMgr::Read(fd, (char*)aIndices, sizeof(aIndices));
		CFileMgr::Read(fd, (char*)aPointersToBigBuildingsForBuildings, sizeof(aPointersToBigBuildingsForBuildings));
		CFileMgr::Read(fd, (char*)aPointersToBigBuildingsForTreadables, sizeof(aPointersToBigBuildingsForTreadables));
		CFileMgr::CloseFile(fd);
	}else{
#ifndef MASTER
		EntityIndicesUsed = 0;
		BuildListForBigBuildings();
		pTempArrayIndices = new uint16[NUMTEMPINDICES];
		TempEntityIndicesUsed = 0;

//		if(!LoadTempFile())	// not in final game
		{
			for (int i = 0; i < NumCullZones; i++) {
//printf("testing zone %d (%d indices)\n", i, TempEntityIndicesUsed);
				DoVisibilityTestCullZone(i, true);
			}

//			SaveTempFile();	// not in final game
		}

		CompressIndicesArray();
		delete[] pTempArrayIndices;
		pTempArrayIndices = nil;

		fd = CFileMgr::OpenFileForWriting("data\\cullzone.dat");
		if (fd != 0) {
			CFileMgr::Write(fd, (char*)&NumCullZones, sizeof(NumCullZones));
			CFileMgr::Write(fd, (char*)aZones, sizeof(aZones));
			CFileMgr::Write(fd, (char*)&NumAttributeZones, sizeof(NumAttributeZones));
			CFileMgr::Write(fd, (char*)&aAttributeZones, sizeof(aAttributeZones));
			CFileMgr::Write(fd, (char*)&aIndices, sizeof(aIndices));
			CFileMgr::Write(fd, (char*)&aPointersToBigBuildingsForBuildings, sizeof(aPointersToBigBuildingsForBuildings));
			CFileMgr::Write(fd, (char*)&aPointersToBigBuildingsForTreadables, sizeof(aPointersToBigBuildingsForTreadables));
			CFileMgr::CloseFile(fd);
		}
#endif
	}
}

bool
CCullZones::LoadTempFile(void)
{
	int fd = CFileMgr::OpenFile("cullzone.tmp");
	if (fd != 0) {
		CFileMgr::Read(fd, (char*)&NumCullZones, sizeof(NumCullZones));
		CFileMgr::Read(fd, (char*)aZones, sizeof(aZones));
		CFileMgr::Read(fd, (char*)&NumAttributeZones, sizeof(NumAttributeZones));
		CFileMgr::Read(fd, (char*)&aAttributeZones, sizeof(aAttributeZones));
		CFileMgr::Read(fd, (char*)pTempArrayIndices, NUMTEMPINDICES*sizeof(uint16));
		CFileMgr::Read(fd, (char*)&TempEntityIndicesUsed, sizeof(TempEntityIndicesUsed));
		CFileMgr::Read(fd, (char*)&aPointersToBigBuildingsForBuildings, sizeof(aPointersToBigBuildingsForBuildings));
		CFileMgr::Read(fd, (char*)&aPointersToBigBuildingsForTreadables, sizeof(aPointersToBigBuildingsForTreadables));
		CFileMgr::CloseFile(fd);
		return true;
	}
	return false;
}

static void
WriteTempFile(int fd)
{
	CFileMgr::Write(fd, (char*)&CCullZones::NumCullZones, sizeof(CCullZones::NumCullZones));
	CFileMgr::Write(fd, (char*)CCullZones::aZones, sizeof(CCullZones::aZones));
	CFileMgr::Write(fd, (char*)&CCullZones::NumAttributeZones, sizeof(CCullZones::NumAttributeZones));
	CFileMgr::Write(fd, (char*)&CCullZones::aAttributeZones, sizeof(CCullZones::aAttributeZones));
	CFileMgr::Write(fd, (char*)pTempArrayIndices, NUMTEMPINDICES*sizeof(uint16));
	CFileMgr::Write(fd, (char*)&TempEntityIndicesUsed, sizeof(TempEntityIndicesUsed));
	CFileMgr::Write(fd, (char*)&CCullZones::aPointersToBigBuildingsForBuildings, sizeof(CCullZones::aPointersToBigBuildingsForBuildings));
	CFileMgr::Write(fd, (char*)&CCullZones::aPointersToBigBuildingsForTreadables, sizeof(CCullZones::aPointersToBigBuildingsForTreadables));
	CFileMgr::CloseFile(fd);
}

void
CCullZones::SaveTempFile(void)
{
	int fd = CFileMgr::OpenFileForWriting("cullzone.tmp");
	if (fd != 0) {
		WriteTempFile(fd);
	}
}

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

uint16 *pExtraArrayIndices;

static void
CompressSets(int numOccurrences, uint16 *set, int &numExtraIndices)
{
	int attempt = 0;
	while(attempt < 10000){
		for(;;){
			attempt++;

			int zone = CGeneral::GetRandomNumber() % CCullZones::NumCullZones;
			int group = CGeneral::GetRandomNumber() % 3;
			if(!CCullZones::PickRandomSetForGroup(zone, group, set))
				break;
			if(!CCullZones::DoWeHaveMoreThanXOccurencesOfSet(numOccurrences, set))
				break;

			// add this set
			attempt = 1;
			int setId = numExtraIndices + NUMUNCOMPRESSED;
			pExtraArrayIndices[numExtraIndices++] = set[0];
			pExtraArrayIndices[numExtraIndices++] = set[1];
			pExtraArrayIndices[numExtraIndices++] = set[2];
			CCullZones::ReplaceSetForAllGroups(set, setId);
		}
	}
}

void
CCullZones::CompressIndicesArray()
{
	uint16 set[3];

	// These are used to hold the compressed groups in sets of 3
	int numExtraIndices = 0;
	pExtraArrayIndices = new uint16[NUMTEMPINDICES];

	for(int numOccurrences = 6; numOccurrences > 1; numOccurrences--){
		if(NumCullZones == 0)
			break;

//printf("checking occurrences %d\n", numOccurrences);
		CompressSets(numOccurrences, set, numExtraIndices);
	}

	TidyUpAndMergeLists(pExtraArrayIndices, numExtraIndices);

	delete[] pExtraArrayIndices;
}

// Get three random indices for this group of a zone
static int
CountUsedIndices(int32 start, int32 size)
{
	int numIndices = 0;
	for(int i = 0; i < size; i++)
		if(pTempArrayIndices[start + i] != 0xFFFF)
			numIndices++;
	return numIndices;
}

bool
CCullZones::PickRandomSetForGroup(int32 zone, int32 group, uint16 *set)
{
	int32 start;
	int32 size;

	aZones[zone].GetGroupStartAndSize(group, start, size);
	if(size <= 0)
		return false;

	int numIndices = CountUsedIndices(start, size);
	if(numIndices < 3)
		return false;

	int first = CGeneral::GetRandomNumber() % (numIndices-2);

	numIndices = 0;
	int n = 0;
	for(int i = 0; i < size; i++)
		if(pTempArrayIndices[start + i] != 0xFFFF){
			if(n++ < first) continue;

			set[numIndices++] = pTempArrayIndices[start + i];
			if(numIndices == 3)
				break;
		}
	return true;
}

static int
CountMatches(int32 start, int32 size, uint16 *set)
{
	int n = 0;
	for (int j = 0; j < size; j++) {
		for (int k = 0; k < 3; k++) {
			if (pTempArrayIndices[start+j] == set[k])
				n++;
		}
	}
	return n;
}

bool
CCullZones::DoWeHaveMoreThanXOccurencesOfSet(int32 count, uint16 *set)
{
	int32 curCount;
	int32 start;
	int32 size;

	curCount = 0;
	for (int i = 0; i < NumCullZones; i++) {
		for (int group = 0; group < 3; group++) {
			aZones[i].GetGroupStartAndSize(group, start, size);
			if(size <= 0) continue;

			// check if the set is a subset of the group
			int n = CountMatches(start, size, set);
			// yes it is
			if(n != 3)
				continue;
			curCount++;
			// check if we have seen this set often enough
			if(curCount >= count)
				return true;
		}
	}
	return false;
}

static void
ReplaceElement(int32 start, int j, uint16 setid, bool &insertedSet)
{
	if(!insertedSet)
		pTempArrayIndices[start+j] = setid;
	else
		pTempArrayIndices[start+j] = 0xFFFF;
	insertedSet = true;
}

static void
ReplaceSetInGroup(const int32 &start, const int32 &size, uint16 *set, uint16 setid)
{
	bool insertedSet = false;
	for(int j = 0; j < size; j++){
		for(int k = 0; k < 3; k++){
			// replace first element by set, invalidate others
			if(pTempArrayIndices[start+j] != set[k])
				continue;
			ReplaceElement(start, j, setid, insertedSet);
		}
	}
}

void
CCullZones::ReplaceSetForAllGroups(uint16 *set, uint16 setid)
{
	int32 start;
	int32 size;

	for(int i = 0; i < NumCullZones; i++)
		for(int group = 0; group < 3; group++){
			aZones[i].GetGroupStartAndSize(group, start, size);
			if(size <= 0) continue;

			// check if the set is a subset of the group
			int n = CountMatches(start, size, set);

			// yes it is, so replace it
			if(n != 3)
				continue;
			ReplaceSetInGroup(start, size, set, setid);
		}
}

static void
CountUsedOfGroup(int i, int group, int16 &numUsed, int &j)
{
	for(int k = 0; k < CCullZones::aZones[i].m_groupIndexCount[group]; k++)
		if(pTempArrayIndices[j++] != 0xFFFF)
			numUsed++;
}

static void
CountIndicesOfZone(int i, int &j)
{
	CCullZones::aZones[i].m_numBuildings = 0;
	CCullZones::aZones[i].m_numTreadablesPlus10m = 0;
	CCullZones::aZones[i].m_numTreadables = 0;

	CountUsedOfGroup(i, 0, CCullZones::aZones[i].m_numBuildings, j);
	CountUsedOfGroup(i, 1, CCullZones::aZones[i].m_numTreadablesPlus10m, j);
	CountUsedOfGroup(i, 2, CCullZones::aZones[i].m_numTreadables, j);
}

static void
CopyUsedIndices(uint16 *indices, int32 numIndices, int numTempIndices)
{
	for(int i = 0; i < numIndices; i++)
		if(indices[i] != 0xFFFF){
			assert(CCullZones::EntityIndicesUsed < NUMZONEINDICES);
			if(indices[i] < NUMUNCOMPRESSED)
				CCullZones::aIndices[CCullZones::EntityIndicesUsed++] = indices[i];
			else
				CCullZones::aIndices[CCullZones::EntityIndicesUsed++] = indices[i] + numTempIndices;
		}
}

void
CCullZones::TidyUpAndMergeLists(uint16 *extraIndices, int32 numExtraIndices)
{
	int numTempIndices = CountUsedIndices(0, TempEntityIndicesUsed);

	// Fix up zone ranges such that there are no holes
	for(int i = 0; i < NumCullZones; i++){
		int j;
		int start = 0;
		for(j = 0; j < aZones[i].m_indexStart; j++)
			if(pTempArrayIndices[j] != 0xFFFF)
				start++;

		aZones[i].m_indexStart = start;
		CountIndicesOfZone(i, j);
	}

	// Now copy the actually used indices
	EntityIndicesUsed = 0;
	CopyUsedIndices(pTempArrayIndices, TempEntityIndicesUsed, numTempIndices);
	CopyUsedIndices(extraIndices, numExtraIndices, numTempIndices);
}
