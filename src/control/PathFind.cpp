#include "common.h"

#include "General.h"
#include "FileMgr.h"	// only needed for empty function
#include "Camera.h"
#include "Vehicle.h"
#include "World.h"
#include "Lines.h"	// for debug
#include "PathFind.h"

bool gbShowPedPaths;
bool gbShowCarPaths;
bool gbShowCarPathsLinks;

CPathFind ThePaths;

#define MAX_DIST INT16_MAX-1
#define MIN_PED_ROUTE_DISTANCE 23.8f


#define NUMTEMPNODES 4000
#define NUMDETACHED_CARS 100
#define NUMDETACHED_PEDS 50


// object flags:
//	1	UseInRoadBlock
//	2	east/west road(?)

CPathInfoForObject *InfoForTileCars;
CPathInfoForObject *InfoForTilePeds;

// unused
CTempDetachedNode *DetachedNodesCars;
CTempDetachedNode *DetachedNodesPeds;

void
CPathFind::Init(void)
{
	int i;

	m_numPathNodes = 0;
	m_numMapObjects = 0;
	m_numConnections = 0;
	m_numCarPathLinks = 0;
	unk = 0;

	for(i = 0; i < NUM_PATHNODES; i++)
		m_pathNodes[i].distance = MAX_DIST;
}

bool
CPathFind::TestForPedTrafficLight(CPathNode *n1, CPathNode *n2)
{
	int i;
	for(i = 0; i < n1->numLinks; i++)
		if(&m_pathNodes[ConnectedNode(n1->firstLink + i)] == n2)
			return ConnectionHasTrafficLight(n1->firstLink + i);
	return false;
}

bool
CPathFind::TestCrossesRoad(CPathNode *n1, CPathNode *n2)
{
	int i;
	for(i = 0; i < n1->numLinks; i++)
		if(&m_pathNodes[ConnectedNode(n1->firstLink + i)] == n2)
			return ConnectionCrossesRoad(n1->firstLink + i);
	return false;
}

void
CPathFind::AddNodeToList(CPathNode *node, int32 listId)
{
	int i = listId & 0x1FF;
	node->SetNext(m_searchNodes[i].GetNext());
	node->SetPrev(&m_searchNodes[i]);
	if(m_searchNodes[i].GetNext())
		m_searchNodes[i].GetNext()->SetPrev(node);
	m_searchNodes[i].SetNext(node);
	node->distance = listId;
}

void
CPathFind::RemoveNodeFromList(CPathNode *node)
{
	node->GetPrev()->SetNext(node->GetNext());
	if(node->GetNext())
		node->GetNext()->SetPrev(node->GetPrev());
}

void
CPathFind::RemoveBadStartNode(CVector pos, CPathNode **nodes, int16 *n)
{
	int i;
	if(*n < 2)
		return;
	if(DotProduct2D(nodes[1]->GetPosition() - pos, nodes[0]->GetPosition() - pos) < 0.0f){
		(*n)--;
		for(i = 0; i < *n; i++)
			nodes[i] = nodes[i+1];
	}
}

static float
GetWeightedDistance(CPathNode &node, const CVector &coors)
{
	return Abs(node.GetX() - coors.x) +
	       Abs(node.GetY() - coors.y) +
	       3.0f*Abs(node.GetZ() - coors.z);
}

int32
CPathFind::FindNodeClosestToCoors(CVector coors, uint8 type, float distLimit, bool ignoreDisabled, bool ignoreBetweenLevels)
{
	int i;
	int firstNode, lastNode;
	float dist;
	float closestDist = 10000.0f;
	int closestNode = 0;

	switch(type){
	case PATH_CAR:
		firstNode = 0;
		lastNode = m_numCarPathNodes;
		break;
	case PATH_PED:
		firstNode = m_numCarPathNodes;
		lastNode = m_numPathNodes;
		break;
	}

	for(i = firstNode; i < lastNode; i++){
		if(ignoreDisabled && m_pathNodes[i].bDisabled) continue;
		if(ignoreBetweenLevels && m_pathNodes[i].bBetweenLevels) continue;
		switch(m_pathNodes[i].unkBits){
		case 1:
		case 2:
			dist = GetWeightedDistance(m_pathNodes[i], coors);
			if(dist < closestDist){
				closestDist = dist;
				closestNode = i;
			}
			break;
		}
	}
	return closestDist < distLimit ? closestNode : -1;
}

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
SetFirstNode(CPathNode *curNode, CPathNode **nodes, int16 *pNumNodes, int16 maxNumNodes)
{
	if(maxNumNodes == 0){
		*pNumNodes = 0;
	}else{
		nodes[0] = curNode;
		*pNumNodes = 1;
	}
}

static void
AddLinkedNodesToList(CPathFind *paths, CPathNode *node, int &numNodesToBeCleared)
{
	int j;

	for(j = 0; j < node->numLinks; j++){
		int next = paths->ConnectedNode(node->firstLink + j);
		int dist = node->distance + paths->m_distances[node->firstLink + j];
		if(dist < paths->m_pathNodes[next].distance){
			PutCloserNodeInList(paths, next, dist, numNodesToBeCleared);
		}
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

void
CPathFind::DoPathSearch(uint8 type, CVector start, int32 startNodeId, CVector target, CPathNode **nodes, int16 *pNumNodes, int16 maxNumNodes, CVehicle *vehicle, float *pDist, float distLimit, int32 targetNodeId)
{
	int i;

	// Find target
	if(targetNodeId < 0)
		targetNodeId = FindNodeClosestToCoors(target, type, distLimit);
	if(targetNodeId < 0) {
		SetNoPathFound(pNumNodes, pDist);
		return;
	}

	// Find start
	int numPathsToTry;
	CTreadable *startObj;
	if(startNodeId < 0){
		if(vehicle == nil || (startObj = vehicle->m_treadable[type]) == nil)
			startObj = FindRoadObjectClosestToCoors(start, type);
		numPathsToTry = CountPathsToTry(this, startObj, type, targetNodeId);
	}else{
		numPathsToTry = 1;
		startObj = m_mapObjects[m_pathNodes[startNodeId].objectIndex];
	}
	if(numPathsToTry == 0) {
		SetNoPathFound(pNumNodes, pDist);
		return;
	}

	if(startNodeId < 0){
		// why only check node 0?
		if(m_pathNodes[startObj->m_nodeIndices[type][0]].group !=
		   m_pathNodes[targetNodeId].group) {
			SetNoPathFound(pNumNodes, pDist);
			return;
		}
	}else{
		if(m_pathNodes[startNodeId].group != m_pathNodes[targetNodeId].group) {
			SetNoPathFound(pNumNodes, pDist);
			return;
		}
	}

	ClearSearchLists(this, i);
	AddNodeToList(&m_pathNodes[targetNodeId], 0);
	int numNodesToBeCleared = 0;
	apNodesToBeCleared[numNodesToBeCleared++] = &m_pathNodes[targetNodeId];

	// Dijkstra's algorithm
	// Find distances
	int numPathsFound = 0;
	if(IsTargetOnStart(this, startObj, startNodeId, targetNodeId))
		numPathsFound++;
	for(i = 0; numPathsFound < numPathsToTry; i = (i+1) & 0x1FF){
		CPathNode *node;
		for(node = m_searchNodes[i].GetNext(); node; node = node->GetNext()){
			if(IsStartNode(this, node, startObj, startNodeId))
				numPathsFound++;

			AddLinkedNodesToList(this, node, numNodesToBeCleared);

			RemoveNodeFromList(node);
		}
	}

	// Find out whence to start tracing back
	CPathNode *curNode;
	if(startNodeId < 0){
		int minDist = MAX_DIST;
		*pNumNodes = 1;
		for(i = 0; i < 12; i++){
			if(startObj->m_nodeIndices[type][i] < 0)
				break;
			int dist = (m_pathNodes[startObj->m_nodeIndices[type][i]].GetPosition() - start).Magnitude();
			if(m_pathNodes[startObj->m_nodeIndices[type][i]].distance + dist < minDist){
				minDist = m_pathNodes[startObj->m_nodeIndices[type][i]].distance + dist;
				curNode = &m_pathNodes[startObj->m_nodeIndices[type][i]];
			}
		}
		SetFirstNode(curNode, nodes, pNumNodes, maxNumNodes);
		StoreDistance(pDist, minDist);
	}else
	{
		curNode = &m_pathNodes[startNodeId];
		*pNumNodes = 0;
		StoreDistance(pDist, m_pathNodes[startNodeId].distance);
	}

	// Trace back to target and update list of nodes
	while(*pNumNodes < maxNumNodes && curNode != &m_pathNodes[targetNodeId])
		StepTowardsTarget(this, curNode, nodes, pNumNodes);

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
		DoPathSearch(type, start, -1, target, pNodeList, &DummyResult, 32, nil, &dist, 999999.88f, -1);
	else
		DoPathSearch(type, start, -1, target, nil, &DummyResult2, 0, nil, &dist, 50.0f, -1);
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

static void
SaveDisabledNodes(CPathFind *paths, uint8 *&buf)
{
	int i;

	for(i = 0; i < paths->m_numPathNodes; i++)
		if(paths->m_pathNodes[i].bDisabled)
			buf[i/8] |= 1 << i%8;
		else
			buf[i/8] &= ~(1 << i%8);
}

void
CPathFind::Save(uint8 *buf, uint32 *size)
{
	int i;
	int n = m_numPathNodes/8 + 1;

	*size = 2*n;

	SaveDisabledNodes(this, buf);

	for(i = 0; i < m_numPathNodes; i++)
		if(m_pathNodes[i].bBetweenLevels)
			buf[i/8 + n] |= 1 << i%8;
		else
			buf[i/8 + n] &= ~(1 << i%8);
}

static void
LoadDisabledNodes(CPathFind *paths, uint8 *buf)
{
	int i;

	for(i = 0; i < paths->m_numPathNodes; i++)
		if(buf[i/8] & (1 << i%8))
			paths->m_pathNodes[i].bDisabled = true;
		else
			paths->m_pathNodes[i].bDisabled = false;
}

void
CPathFind::Load(uint8 *buf, uint32 size)
{
	int i;
	int n = m_numPathNodes/8 + 1;

	LoadDisabledNodes(this, buf);

	for(i = 0; i < m_numPathNodes; i++)
		if(buf[i/8 + n] & (1 << i%8))
			m_pathNodes[i].bBetweenLevels = true;
		else
			m_pathNodes[i].bBetweenLevels = false;
}
