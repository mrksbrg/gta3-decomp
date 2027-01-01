#include "common.h"
#include "General.h"
#include "FileMgr.h"	// only needed for empty function
#include "Camera.h"
#include "Vehicle.h"
#include "World.h"
#include "Lines.h"	// for debug
#include "PathFind.h"

static bool
IsNearEnough(float fDist, float closestDist)
{
	return fDist < 200.0f || fDist < closestDist;
}

static bool
IsCloserToFirstNode(CPathFind *paths, int node1, int node2, const CVector &coors)
{
	return (coors - paths->m_pathNodes[node1].GetPosition()).MagnitudeSqr() < (coors - paths->m_pathNodes[node2].GetPosition()).MagnitudeSqr();
}

static float
GetRoughDistance(const CVector &vDist)
{
	return Abs(vDist.x) + Abs(vDist.y) + Abs(vDist.z);
}

struct LinkedNode
{
	CPathFind *paths;
	int node1;
};

static void
FindCloserLink(const LinkedNode &from, CVector &coors, float &closestDist, CTreadable *&closestMapObj)
{
	int k, node2;

	for(k = 0; k < from.paths->m_pathNodes[from.node1].numLinks; k++){
		node2 = from.paths->ConnectedNode(from.paths->m_pathNodes[from.node1].firstLink + k);
		float lineDist = CCollision::DistToLine(&from.paths->m_pathNodes[from.node1].GetPosition(), &from.paths->m_pathNodes[node2].GetPosition(), &coors);
		if(lineDist < closestDist){
			closestDist = lineDist;
			if(IsCloserToFirstNode(from.paths, from.node1, node2, coors))
				closestMapObj = from.paths->m_mapObjects[from.paths->m_pathNodes[from.node1].objectIndex];
			else
				closestMapObj = from.paths->m_mapObjects[from.paths->m_pathNodes[node2].objectIndex];
		}
	}
}

struct NodesOfRoad
{
	CPathFind *paths;
	int16 *nodeIndices;
};

static void
FindCloserLinkOfRoad(const NodesOfRoad &road, CVector &coors, float &closestDist, CTreadable *&closestMapObj)
{
	int j;
	int node1;

	for(j = 0; j < 12; j++){
		node1 = road.nodeIndices[j];
		if(node1 < 0)
			break;
		// FIX: game uses ThePaths here explicitly
		FindCloserLink({ road.paths, node1 }, coors, closestDist, closestMapObj);
	}
}

CTreadable*
CPathFind::FindRoadObjectClosestToCoors(CVector coors, uint8 type)
{
	int i;
	CTreadable *closestMapObj = nil;
	float closestDist = 10000.0f;

	for(i = 0; i < m_numMapObjects; i++){
		CTreadable *mapObj = m_mapObjects[i];
		if(mapObj->m_nodeIndices[type][0] < 0)
			continue;
		CVector vDist = mapObj->GetPosition() - coors;
		float fDist = GetRoughDistance(vDist);
		if(IsNearEnough(fDist, closestDist))
			FindCloserLinkOfRoad({ this, mapObj->m_nodeIndices[type] }, coors, closestDist, closestMapObj);
	}
	return closestMapObj;
}

static void
FindNodeOfClosestObject(CPathFind *paths, uint8 type, const CVector &coors, CPathNode *&node)
{
	int i;

	CTreadable *obj = paths->FindRoadObjectClosestToCoors(coors, type);
	float nodeDist = 1000000000.0f;
	for(i = 0; i < 12; i++){
		if(obj->m_nodeIndices[type][i] < 0)
			break;
		float dist = (coors - paths->m_pathNodes[obj->m_nodeIndices[type][i]].GetPosition()).MagnitudeSqr();
		if(dist < nodeDist){
			nodeDist = dist;
			node = &paths->m_pathNodes[obj->m_nodeIndices[type][i]];
		}
	}
}

static bool
LeadsToClosedNode(CPathFind *paths, CPathNode *node, int next)
{
	return !node->bDisabled && paths->m_pathNodes[next].bDisabled;
}

static void
FindDirectionInWest(const CVector2D &nodeDir, uint8 *nextDir)
{
	if(2.0f*Abs(nodeDir.y) < -nodeDir.x)
		*nextDir = 6;	// west
	else if(-2.0f*nodeDir.x < nodeDir.y)
		*nextDir = 0;	// north
	else if(2.0f*nodeDir.x > nodeDir.y)
		*nextDir = 4;	// south
	else if(nodeDir.y > 0.0f)
		*nextDir = 7;	// north west
	else
		*nextDir = 5;	// south west`
}

static void
FindDirectionOfNode(const CVector2D &nodeDir, uint8 *nextDir)
{
	// direction is 0, 2, 4, 6 for north, east, south, west
	// this could be done simpler...
	if(nodeDir.x < 0.0f){
		FindDirectionInWest(nodeDir, nextDir);
	}else{
		if(2.0f*Abs(nodeDir.y) < nodeDir.x)
			*nextDir = 2;	// east
		else if(2.0f*nodeDir.x < nodeDir.y)
			*nextDir = 0;	// north
		else if(-2.0f*nodeDir.x > nodeDir.y)
			*nextDir = 4;	// south
		else if(nodeDir.y > 0.0f)
			*nextDir = 1;	// north east
		else
			*nextDir = 3;	// south east`
	}
}

static bool
CanSeeNode(CPathFind *paths, int next, const CVector &coors)
{
	CVector pedCoors = coors;
	pedCoors.z += 1.0f;
	CVector nodeCoors = paths->m_pathNodes[next].GetPosition();
	nodeCoors.z += 1.0f;
	return CWorld::GetIsLineOfSightClear(pedCoors, nodeCoors, { true, false, false, false, false, false, false });
}

static void
TurnAround(CPathNode *node, CPathNode **nextNode, uint8 *nextDir)
{
	*nextDir = 0;
	*nextNode = node;
}

static CVector2D
GetDirectionVector(uint8 curDir)
{
	return CVector2D(Sin(curDir*PI/4.0f), Cos(curDir * PI / 4.0f));
}

static bool
IsFarFromLastNode(CPathNode **lastNode, const CVector &coors, CPathNode *&node)
{
	return lastNode == nil || (node = *lastNode) == nil || (coors - (*lastNode)->GetPosition()).MagnitudeSqr() > 7.0f;
}

static CPathNode*
FindNodeComingFrom(CPathFind *paths, uint8 type, const CVector &coors, CPathNode **lastNode)
{
	CPathNode *node;
	if(IsFarFromLastNode(lastNode, coors, node)){
		// need to find the node we're coming from
		node = nil;
		FindNodeOfClosestObject(paths, type, coors, node);
	}
	return node;
}

void
CPathFind::FindNextNodeWandering(uint8 type, CVector coors, const NodesOnWalk &nodes, const DirectionsOnWalk &directions)
{
	int i;
	CPathNode *node = FindNodeComingFrom(this, type, coors, nodes.lastNode);

	CVector2D vCurDir = GetDirectionVector(directions.curDir);
	*nodes.nextNode = 0;
	float bestDot = -999999.0f;
	for(i = 0; i < node->numLinks; i++){
		int next = ConnectedNode(node->firstLink+i);
		if(LeadsToClosedNode(this, node, next))
			continue;
		if(!CanSeeNode(this, next, coors))
			continue;
		CVector2D nodeDir = m_pathNodes[next].GetPosition() - node->GetPosition();
		nodeDir.Normalise();
		float dot = DotProduct2D(nodeDir, vCurDir);
		if(dot >= bestDot){
			*nodes.nextNode = &m_pathNodes[next];
			bestDot = dot;

			FindDirectionOfNode(nodeDir, directions.nextDir);
		}
	}
	if(*nodes.nextNode == nil){
		TurnAround(node, nodes.nextNode, directions.nextDir);
	}
}
