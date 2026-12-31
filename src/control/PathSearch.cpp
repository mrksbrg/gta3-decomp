#include "common.h"
#include "General.h"
#include "FileMgr.h"	// only needed for empty function
#include "Camera.h"
#include "Vehicle.h"
#include "World.h"
#include "Lines.h"	// for debug
#include "PathFind.h"

#define MAX_DIST INT16_MAX-1

static CPathNode *apNodesToBeCleared[4995];

static void
ClearSearchLists(CPathFind *paths, int &i)
{
	for(i = 0; i < ARRAY_SIZE(paths->m_searchNodes); i++)
		paths->m_searchNodes[i].SetNext(nil);
}

static void
ResetDistances(int numNodesToBeCleared)
{
	int i;

	for(i = 0; i < numNodesToBeCleared; i++)
		apNodesToBeCleared[i]->distance = MAX_DIST;
}

static void
SetNoPathFound(int16 *pNumNodes, float *pDist)
{
	*pNumNodes = 0;
	if(pDist) *pDist = 100000.0f;
}

static void
PutCloserNodeInList(CPathFind *paths, int next, int dist, int &numNodesToBeCleared)
{
	if(paths->m_pathNodes[next].distance != MAX_DIST)
		paths->RemoveNodeFromList(&paths->m_pathNodes[next]);
	if(paths->m_pathNodes[next].distance == MAX_DIST)
		apNodesToBeCleared[numNodesToBeCleared++] = &paths->m_pathNodes[next];
	paths->AddNodeToList(&paths->m_pathNodes[next], dist);
}

static void
SetFirstNode(CPathNode *const &curNode, CPathNode **nodes, int16 *pNumNodes, int16 maxNumNodes)
{
	if(maxNumNodes == 0){
		*pNumNodes = 0;
	}else{
		nodes[0] = curNode;
		*pNumNodes = 1;
	}
}

static void
AddLinkedNodeToList(CPathFind *paths, CPathNode *node, int j, int &numNodesToBeCleared)
{
	int next = paths->ConnectedNode(node->firstLink + j);
	int dist = node->distance + paths->m_distances[node->firstLink + j];
	if(dist < paths->m_pathNodes[next].distance){
		PutCloserNodeInList(paths, next, dist, numNodesToBeCleared);
	}
}

static void
AddLinkedNodesToList(CPathFind *paths, CPathNode *node, int &numNodesToBeCleared)
{
	int j;

	for(j = 0; j < node->numLinks; j++){
		AddLinkedNodeToList(paths, node, j, numNodesToBeCleared);
	}
}

static bool
IsStartNode(CPathFind *paths, CPathNode *node, CTreadable *startObj, int32 startNodeId)
{
	return paths->m_mapObjects[node->objectIndex] == startObj &&
	          (startNodeId < 0 || node == &paths->m_pathNodes[startNodeId]);
}

static int
CountPathsToTry(CPathFind *paths, CTreadable *startObj, uint8 type, int32 targetNodeId)
{
	int i;
	int numPathsToTry;

	numPathsToTry = 0;
	for(i = 0; i < 12; i++){
		if(startObj->m_nodeIndices[type][i] < 0)
			break;
		if(paths->m_pathNodes[startObj->m_nodeIndices[type][i]].group == paths->m_pathNodes[targetNodeId].group)
			numPathsToTry++;
	}
	return numPathsToTry;
}

static void
StoreDistance(float *pDist, float distance)
{
	if(pDist)
		*pDist = distance;
}

static void
StepTowardsTarget(CPathFind *paths, CPathNode *&curNode, CPathNode **nodes, int16 *pNumNodes)
{
	int i;

	for(i = 0; i < curNode->numLinks; i++){
		int next = paths->ConnectedNode(curNode->firstLink + i);
		if(curNode->distance - paths->m_distances[curNode->firstLink + i] == paths->m_pathNodes[next].distance){
			curNode = &paths->m_pathNodes[next];
			nodes[(*pNumNodes)++] = curNode;
			i = 29030;	// could have used a break...
		}
	}
}

static bool
IsTargetOnStart(CPathFind *paths, CTreadable *startObj, int32 startNodeId, int32 targetNodeId)
{
	return startNodeId < 0 && paths->m_mapObjects[paths->m_pathNodes[targetNodeId].objectIndex] == startObj;
}

// The kind of path, the road where it starts and the place
struct StartOfPath
{
	uint8 type;
	CTreadable *startObj;
	CVector start;
};

static int
FindNearestStartNode(CPathFind *paths, const StartOfPath &from, CPathNode *&curNode, int16 *pNumNodes)
{
	int i;
	int minDist = MAX_DIST;
	*pNumNodes = 1;
	for(i = 0; i < 12; i++){
		if(from.startObj->m_nodeIndices[from.type][i] < 0)
			break;
		int dist = (paths->m_pathNodes[from.startObj->m_nodeIndices[from.type][i]].GetPosition() - from.start).Magnitude();
		if(paths->m_pathNodes[from.startObj->m_nodeIndices[from.type][i]].distance + dist < minDist){
			minDist = paths->m_pathNodes[from.startObj->m_nodeIndices[from.type][i]].distance + dist;
			curNode = &paths->m_pathNodes[from.startObj->m_nodeIndices[from.type][i]];
		}
	}
	return minDist;
}

// The road and the node where the path starts, its last node, and how many starts there are
struct NodesToFind
{
	CTreadable *startObj;
	int32 startNodeId;
	int32 targetNodeId;
	int numPathsToTry;
};

static void
FindDistancesFromTarget(CPathFind *paths, const NodesToFind &search, int &numNodesToBeCleared)
{
	int i;

	int numPathsFound = 0;
	if(IsTargetOnStart(paths, search.startObj, search.startNodeId, search.targetNodeId))
		numPathsFound++;
	for(i = 0; numPathsFound < search.numPathsToTry; i = (i+1) & 0x1FF){
		CPathNode *node;
		for(node = paths->m_searchNodes[i].GetNext(); node; node = node->GetNext()){
			if(IsStartNode(paths, node, search.startObj, search.startNodeId))
				numPathsFound++;

			AddLinkedNodesToList(paths, node, numNodesToBeCleared);

			paths->RemoveNodeFromList(node);
		}
	}
}

static CTreadable*
FindRoadOfStart(CPathFind *paths, CVehicle *vehicle, uint8 type, const CVector &start)
{
	CTreadable *startObj;
	if(vehicle == nil || (startObj = vehicle->m_treadable[type]) == nil)
		startObj = paths->FindRoadObjectClosestToCoors(start, type);
	return startObj;
}

struct CPathEnds
{
	CTreadable *startObj;
	uint8 type;
	int32 startNodeId;
	int32 targetNodeId;
};

static bool
AreGroupsApart(CPathFind *paths, const CPathEnds &ends)
{
	if(ends.startNodeId < 0){
		// why only check node 0?
		return paths->m_pathNodes[ends.startObj->m_nodeIndices[ends.type][0]].group !=
		       paths->m_pathNodes[ends.targetNodeId].group;
	}
	return paths->m_pathNodes[ends.startNodeId].group != paths->m_pathNodes[ends.targetNodeId].group;
}

static bool
IsPathUnfinished(CPathNode *curNode, CPathNode *targetNode, int16 numNodes, int16 maxNumNodes)
{
	return numNodes < maxNumNodes && curNode != targetNode;
}

void
CPathFind::DoPathSearch(const PathToFind &path, CVehicle *vehicle, EndOfPath end)
{
	int i;

	// Find target
	if(end.targetNodeId < 0)
		end.targetNodeId = FindNodeClosestToCoors(path.target, { path.type, end.distLimit });
	if(end.targetNodeId < 0) {
		SetNoPathFound(path.pNumNodes, end.pDist);
		return;
	}

	// Find start
	int numPathsToTry;
	CTreadable *startObj;
	if(path.startNodeId < 0){
		startObj = FindRoadOfStart(this, vehicle, path.type, path.start);
		numPathsToTry = CountPathsToTry(this, startObj, path.type, end.targetNodeId);
	}else{
		numPathsToTry = 1;
		startObj = m_mapObjects[m_pathNodes[path.startNodeId].objectIndex];
	}
	if(numPathsToTry == 0) {
		SetNoPathFound(path.pNumNodes, end.pDist);
		return;
	}

	if(AreGroupsApart(this, { startObj, path.type, path.startNodeId, end.targetNodeId })) {
		SetNoPathFound(path.pNumNodes, end.pDist);
		return;
	}

	ClearSearchLists(this, i);
	AddNodeToList(&m_pathNodes[end.targetNodeId], 0);
	int numNodesToBeCleared = 0;
	apNodesToBeCleared[numNodesToBeCleared++] = &m_pathNodes[end.targetNodeId];

	// Dijkstra's algorithm
	// Find distances
	FindDistancesFromTarget(this, { startObj, path.startNodeId, end.targetNodeId, numPathsToTry }, numNodesToBeCleared);

	// Find out whence to start tracing back
	CPathNode *curNode;
	if(path.startNodeId < 0){
		int minDist = FindNearestStartNode(this, { path.type, startObj, path.start }, curNode, path.pNumNodes);
		SetFirstNode(curNode, path.nodes, path.pNumNodes, path.maxNumNodes);
		StoreDistance(end.pDist, minDist);
	}else
	{
		curNode = &m_pathNodes[path.startNodeId];
		*path.pNumNodes = 0;
		StoreDistance(end.pDist, m_pathNodes[path.startNodeId].distance);
	}

	// Trace back to target and update list of nodes
	while(IsPathUnfinished(curNode, &m_pathNodes[end.targetNodeId], *path.pNumNodes, path.maxNumNodes))
		StepTowardsTarget(this, curNode, path.nodes, path.pNumNodes);

	ResetDistances(numNodesToBeCleared);
	return;
}

static CPathNode *pNodeList[32];
static int16 DummyResult;
static int16 DummyResult2;

bool
CPathFind::TestCoorsCloseness(CVector target, uint8 type, CVector start)
{
	float dist;

	if(type == PATH_CAR)
		DoPathSearch({ type, start, -1, target, pNodeList, &DummyResult, 32 }, nil, { &dist, 999999.88f, -1 });
	else
		DoPathSearch({ type, start, -1, target, nil, &DummyResult2, 0 }, nil, { &dist, 50.0f, -1 });
#ifdef FIX_BUGS
	// dist has GenerationDistMultiplier as a factor, so our reference dist should have it too
	if(type == PATH_CAR)
		return dist < 160.0f*TheCamera.GenerationDistMultiplier;
	else
		return dist < 100.0f*TheCamera.GenerationDistMultiplier;
#else
	if(type == PATH_CAR)
		return dist < 160.0f;
	else
		return dist < 100.0f;
#endif
}
