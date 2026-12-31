#include "common.h"
#include "General.h"
#include "FileMgr.h"	// only needed for empty function
#include "Camera.h"
#include "Vehicle.h"
#include "World.h"
#include "Lines.h"	// for debug
#include "PathFind.h"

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

struct tNodeToCheck
{
	CPathFind *paths;
	int i;
};

static void
KeepClosestNode(const tNodeToCheck &node, const CVector &coors, float &closestDist, int &closestNode)
{
	float dist;

	dist = GetWeightedDistance(node.paths->m_pathNodes[node.i], coors);
	if(dist < closestDist){
		closestDist = dist;
		closestNode = node.i;
	}
}

static bool
IsNodeIgnored(const CPathNode &node, bool ignoreDisabled, bool ignoreBetweenLevels)
{
	if(ignoreDisabled && node.bDisabled) return true;
	if(ignoreBetweenLevels && node.bBetweenLevels) return true;
	return false;
}

static void
FindFirstAndLastNode(CPathFind *paths, uint8 type, int &firstNode, int &lastNode)
{
	switch(type){
	case PATH_CAR:
		firstNode = 0;
		lastNode = paths->m_numCarPathNodes;
		break;
	case PATH_PED:
		firstNode = paths->m_numCarPathNodes;
		lastNode = paths->m_numPathNodes;
		break;
	}
}

int32
CPathFind::FindNodeClosestToCoors(CVector coors, const tNodesInReach &nodes, bool ignoreDisabled, bool ignoreBetweenLevels)
{
	int i;
	int firstNode, lastNode;
	float closestDist = 10000.0f;
	int closestNode = 0;

	FindFirstAndLastNode(this, nodes.type, firstNode, lastNode);

	for(i = firstNode; i < lastNode; i++){
		if(IsNodeIgnored(m_pathNodes[i], ignoreDisabled, ignoreBetweenLevels)) continue;
		switch(m_pathNodes[i].unkBits){
		case 1:
		case 2:
			KeepClosestNode({ this, i }, coors, closestDist, closestNode);
			break;
		}
	}
	return closestDist < nodes.distLimit ? closestNode : -1;
}
