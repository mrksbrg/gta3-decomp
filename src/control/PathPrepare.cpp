#include "common.h"
#include "General.h"
#include "FileMgr.h"	// only needed for empty function
#include "Camera.h"
#include "Vehicle.h"
#include "World.h"
#include "Lines.h"	// for debug
#include "PathFind.h"

#define NUMTEMPNODES 4000
#define NUMDETACHED_CARS 100
#define NUMDETACHED_PEDS 50

extern CPathInfoForObject *InfoForTileCars;
extern CPathInfoForObject *InfoForTilePeds;
extern CTempDetachedNode *DetachedNodesCars;
extern CTempDetachedNode *DetachedNodesPeds;

void
CPathFind::AllocatePathFindInfoMem(int16 numPathGroups)
{
	delete[] InfoForTileCars;
	InfoForTileCars = nil;
	delete[] InfoForTilePeds;
	InfoForTilePeds = nil;

	// NB: MIAMI doesn't use numPathGroups here but hardcodes 4500
	InfoForTileCars = new CPathInfoForObject[12*numPathGroups];
	memset(InfoForTileCars, 0, 12*numPathGroups*sizeof(CPathInfoForObject));
	InfoForTilePeds = new CPathInfoForObject[12*numPathGroups];
	memset(InfoForTilePeds, 0, 12*numPathGroups*sizeof(CPathInfoForObject));

	// unused
	delete[] DetachedNodesCars;
	DetachedNodesCars = nil;
	delete[] DetachedNodesPeds;
	DetachedNodesPeds = nil;
	DetachedNodesCars = new CTempDetachedNode[NUMDETACHED_CARS];
	memset(DetachedNodesCars, 0, NUMDETACHED_CARS*sizeof(CTempDetachedNode));
	DetachedNodesPeds = new CTempDetachedNode[NUMDETACHED_PEDS];
	memset(DetachedNodesPeds, 0, NUMDETACHED_PEDS*sizeof(CTempDetachedNode));
}

void
CPathFind::RegisterMapObject(CTreadable *mapObject)
{
	m_mapObjects[m_numMapObjects++] = mapObject;
}

static void
WarnAboutSamePedNodes(int16 id, int16 x, int16 y, int j)
{
	if(x == InfoForTilePeds[j].x && y == InfoForTilePeds[j].y){
		printf("^^^^^^^^^^^^^ AARON IS TOO CHICKEN TO EAT MEAT!\n");
		printf("Several ped nodes on one road segment have identical coordinates (%d==%d && %d==%d)\n",
			x, InfoForTilePeds[j].x, y, InfoForTilePeds[j].y);
		printf("Modelindex of cullprit: %d\n\n", id);
	}
}

void
CPathFind::StoreNodeInfoPed(const TileNode &tileNode, const NodeLink &link, const NodePlace &place, bool crossing)
{
	int i, j;

	i = tileNode.id*12 + tileNode.node;
	InfoForTilePeds[i].type = link.type;
	InfoForTilePeds[i].next = link.next;
	InfoForTilePeds[i].x = place.x;
	InfoForTilePeds[i].y = place.y;
	InfoForTilePeds[i].z = place.z;
	InfoForTilePeds[i].numLeftLanes = 0;
	InfoForTilePeds[i].numRightLanes = 0;
	InfoForTilePeds[i].crossing = crossing;

	if(link.type)
		for(i = 0; i < tileNode.node; i++){
			j = tileNode.id*12 + i;
			WarnAboutSamePedNodes(tileNode.id, place.x, place.y, j);
		}
}

void
CPathFind::StoreNodeInfoCar(const TileNode &tileNode, const NodeLink &link, const NodePlace &place, const NodeLanes &lanes)
{
	int i, j;

	i = tileNode.id*12 + tileNode.node;
	InfoForTileCars[i].type = link.type;
	InfoForTileCars[i].next = link.next;
	InfoForTileCars[i].x = place.x;
	InfoForTileCars[i].y = place.y;
	InfoForTileCars[i].z = place.z;
	InfoForTileCars[i].numLeftLanes = lanes.numLeft;
	InfoForTileCars[i].numRightLanes = lanes.numRight;


	if(link.type)
		for(i = 0; i < tileNode.node; i++){
			j = tileNode.id*12 + i;
			if(place.x == InfoForTileCars[j].x && place.y == InfoForTileCars[j].y){
				printf("^^^^^^^^^^^^^ AARON IS TOO CHICKEN TO EAT MEAT!\n");
				printf("Several car nodes on one road segment have identical coordinates (%d==%d && %d==%d)\n",
					place.x, InfoForTileCars[j].x, place.y, InfoForTileCars[j].y);
				printf("Modelindex of cullprit: %d\n\n", tileNode.id);
			}
		}
}

bool
CPathFind::LoadPathFindData(void)
{
	CFileMgr::SetDir("");
	return false;
}

// the size of an object along the ground
struct CFlatSize
{
	float maxX;
	float maxY;
};

static void
SetEastWestFlag(uint8 &objectFlags, const CFlatSize &size)
{
	if(size.maxX > size.maxY)
		objectFlags |= ObjectEastWest;
	else
		objectFlags &= ~ObjectEastWest;
}

static void
WarnAboutLanes(int i, int j)
{
	if(InfoForTileCars[i*12 + j].numLeftLanes < 0)
		printf("ILLEGAL BLOCK. NEGATIVE NUMBER OF LANES (Obj:%d)\n", i);
	if(InfoForTileCars[i*12 + j].numRightLanes < 0)
		printf("ILLEGAL BLOCK. NEGATIVE NUMBER OF LANES (Obj:%d)\n", i);
	if(InfoForTileCars[i*12 + j].numLeftLanes + InfoForTileCars[i*12 + j].numRightLanes <= 0)
		printf("ILLEGAL BLOCK. NO LANES IN NODE (Obj:%d)\n", i);
}

static void
CheckNumberOfLanes(void)
{
	int i, j;

	for(i = 0; i < PATHNODESIZE; i++)
		for(j = 0; j < 12; j++)
			if(InfoForTileCars[i*12 + j].type == NodeTypeExtern){
				// MIAMI has MI:%d here but no argument for it
				WarnAboutLanes(i, j);
			}
}

static void
DeletePathInfo()
{
	delete[] InfoForTileCars;
	InfoForTileCars = nil;
	delete[] InfoForTilePeds;
	InfoForTilePeds = nil;

	delete[] DetachedNodesCars;
	DetachedNodesCars = nil;
	delete[] DetachedNodesPeds;
	DetachedNodesPeds = nil;
}

static bool
IsTileInfoAllocated()
{
	return InfoForTileCars && InfoForTilePeds &&
		DetachedNodesCars && DetachedNodesPeds;
}

// how many nodes of an object lie inside and at its edge
struct CNodeCount
{
	int numIntern;
	int numExtern;
};

static bool
IsJunction(const CNodeCount &count)
{
	return count.numIntern > 1 && count.numExtern != 2;
}

static void
ForgetConnections(CPathFind *paths)
{
	int i;

	paths->m_numConnections = 0;

	for(i = 0; i < PATHNODESIZE; i++)
		paths->m_pathNodes[i].unkBits = 0;
}

static void
AllowRoadBlock(CPathFind *paths, int i, const CFlatSize &size)
{
	paths->m_objectFlags[i] |= UseInRoadBlock;
	SetEastWestFlag(paths->m_objectFlags[i], { size.maxX, size.maxY });
}

static void
AllowSomeRoadBlocks(CPathFind *paths, int i, const CFlatSize &size)
{
	if((i & 7) == 4){		// 1/8 probability
		AllowRoadBlock(paths, i, { size.maxX, size.maxY });
	}
}

// How many lanes a road has, and how far its ends are from the middle
struct RoadSize
{
	int numLanes;
	float maxX;
	float maxY;
};

static void
ChooseRoadBlocks(CPathFind *paths, int i, const RoadSize &road)
{
	if(road.numLanes < 4){
		AllowSomeRoadBlocks(paths, i, { road.maxX, road.maxY });
	}else{
		AllowRoadBlock(paths, i, { road.maxX, road.maxY });
	}
}

static void
MarkRoadsForBlocks(CPathFind *paths)
{
	int i, j, k;
	int numExtern, numIntern, numLanes;
	float maxX, maxY;

	// TODO: figure out what exactly is going on here
	// Some roads seem to get a west/east flag
	for(i = 0; i < paths->m_numMapObjects; i++){
		numExtern = 0;
		numIntern = 0;
		numLanes = 0;
		maxX = 0.0f;
		maxY = 0.0f;
		for(j = 0; j < 12; j++){
			k = paths->m_mapObjects[i]->GetModelIndex()*12 + j;
			if(InfoForTileCars[k].type == NodeTypeExtern){
				numExtern++;
				numLanes = Max(numLanes, InfoForTileCars[k].numLeftLanes + InfoForTileCars[k].numRightLanes);
				maxX = Max(maxX, Abs(InfoForTileCars[k].x));
				maxY = Max(maxY, Abs(InfoForTileCars[k].y));
			}else if(InfoForTileCars[k].type == NodeTypeIntern)
				numIntern++;
		}

		if(numIntern == 1 && numExtern == 2){
			ChooseRoadBlocks(paths, i, { numLanes, maxX, maxY });
		}
	}
}

static void
ReportIllegalTile(int i, const CNodeCount &count)
{
	if(IsJunction({ count.numIntern, count.numExtern }))
		printf("ILLEGAL BLOCK. MORE THAN 1 INTERNALS AND NOT 2 EXTERNALS (Modelindex:%d)\n", i);
}

static void
CheckTiles(void)
{
	int i, j;
	int numExtern, numIntern;

	for(i = 0; i < PATHNODESIZE; i++){
		numExtern = 0;
		numIntern = 0;
		for(j = 0; j < 12; j++){
			if(InfoForTileCars[i*12 + j].type == NodeTypeExtern)
				numExtern++;
			if(InfoForTileCars[i*12 + j].type == NodeTypeIntern)
				numIntern++;
		}
		ReportIllegalTile(i, { numIntern, numExtern });
	}
}

void
CPathFind::PreparePathData(void)
{
	CTempNode *tempNodes;

	printf("PreparePathData\n");
	if(!CPathFind::LoadPathFindData() &&	// empty
	   IsTileInfoAllocated()
		){
		tempNodes = new CTempNode[NUMTEMPNODES];

		ForgetConnections(this);

		CheckTiles();

		CheckNumberOfLanes();

		m_numPathNodes = 0;
		PreparePathDataForType(PATH_CAR, { tempNodes, InfoForTileCars, 1.0f, DetachedNodesCars, NUMDETACHED_CARS });
		m_numCarPathNodes = m_numPathNodes;
		PreparePathDataForType(PATH_PED, { tempNodes, InfoForTilePeds, 1.0f, DetachedNodesPeds, NUMDETACHED_PEDS });
		m_numPedPathNodes = m_numPathNodes - m_numCarPathNodes;

		MarkRoadsForBlocks(this);

		delete[] tempNodes;

		CountFloodFillGroups(PATH_CAR);
		CountFloodFillGroups(PATH_PED);

		DeletePathInfo();
	}
	printf("Done with PreparePathData\n");
}

// a position without its height
struct CGroundPoint
{
	float x;
	float y;
};

static bool
IsLinkedNodeNear(CPathNode &node, const CGroundPoint &point)
{
	return Abs(node.GetX() - point.x) < 80.0f &&
		Abs(node.GetY() - point.y) < 80.0f &&
		node.numLinks > 0;
}

static void
ReportNegativeLanes(CPathFind *paths, int i, int j, int8 numLanes)
{
	if(numLanes < 0)
		printf("Link from object %d to %d (MIs)\n",
			paths->m_mapObjects[paths->m_pathNodes[i].objectIndex]->GetModelIndex(),
			paths->m_mapObjects[paths->m_pathNodes[paths->ConnectedNode(paths->m_pathNodes[i].firstLink + j)].objectIndex]->GetModelIndex());
}

float
CPathFind::CalcRoadDensity(float x, float y)
{
	int i, j;
	float density = 0.0f;

	for(i = 0; i < m_numCarPathNodes; i++){
		if(IsLinkedNodeNear(m_pathNodes[i], { x, y })){
			for(j = 0; j < m_pathNodes[i].numLinks; j++){
				int next = ConnectedNode(m_pathNodes[i].firstLink + j);
				float dist = (m_pathNodes[i].GetPosition() - m_pathNodes[next].GetPosition()).Magnitude2D();
				next = m_carPathConnections[m_pathNodes[i].firstLink + j];
				density += m_carPathLinks[next].numLeftLanes * dist;
				density += m_carPathLinks[next].numRightLanes * dist;

				ReportNegativeLanes(this, i, j, m_carPathLinks[next].numLeftLanes);
				ReportNegativeLanes(this, i, j, m_carPathLinks[next].numRightLanes);
			}
		}
	}
	return density/2500.0f;
}
