#include "common.h"

#include "PathFind.h"
#include "PathRoadEnds.h"

extern int32 TempListLength;

// two links of a road that get the same lanes
struct CLinkPair
{
	int from;
	int to;
};

static void
CopyNumberOfLanes(CPathFind *paths, const CLinkPair &links, int node)
{
	if(paths->m_carPathLinks[links.from].pathNodeIndex == node){
		// why switch left and right here?
		paths->m_carPathLinks[links.to].numLeftLanes = paths->m_carPathLinks[links.from].numRightLanes;
		paths->m_carPathLinks[links.to].numRightLanes = paths->m_carPathLinks[links.from].numLeftLanes;
	}else{
		paths->m_carPathLinks[links.to].numLeftLanes = paths->m_carPathLinks[links.from].numLeftLanes;
		paths->m_carPathLinks[links.to].numRightLanes = paths->m_carPathLinks[links.from].numRightLanes;
	}
	paths->m_carPathLinks[links.to].pathNodeIndex = node;
}

static void
SetDefaultLanes(CPathFind *paths)
{
	int i, j, k;

	for(i = 0; i < paths->m_numPathNodes; i++)
		for(j = 0; j < paths->m_pathNodes[i].numLinks; j++){
			k = paths->m_carPathConnections[paths->m_pathNodes[i].firstLink + j];
			if(paths->m_carPathLinks[k].numLeftLanes < 0)
				paths->m_carPathLinks[k].numLeftLanes = 1;
			if(paths->m_carPathLinks[k].numRightLanes < 0)
				paths->m_carPathLinks[k].numRightLanes = 1;
		}
}

static void
CheckForDeadEnd(CPathFind *paths, int i, int &cont)
{
	int j, k;

	if(!paths->m_pathNodes[i].bDeadEnd){
		k = 0;
		for(j = 0; j < paths->m_pathNodes[i].numLinks; j++)
			if(!paths->m_pathNodes[paths->ConnectedNode(paths->m_pathNodes[i].firstLink + j)].bDeadEnd)
				k++;
		if(k < 2){
			paths->m_pathNodes[i].bDeadEnd = true;
			cont = 1;
		}
	}
}

// where the nodes of an object begin in the table, and which one it is
struct CSlotOfObject
{
	int start;
	int j;
};

static void
SetLanes(CTempNode *tempnodes, CPathInfoForObject *objectpathinfo, const CSlotOfObject &slot)
{
	tempnodes[TempListLength].numLeftLanes = objectpathinfo[slot.start + slot.j].numLeftLanes;
	tempnodes[TempListLength].numRightLanes = objectpathinfo[slot.start + slot.j].numRightLanes;
}

static bool
HasUnknownLanes(CPathFind *paths, int link)
{
	return paths->m_carPathLinks[link].numLeftLanes == -1;
}

static void
SpreadLanesAcrossNode(CPathFind *paths, int i, int &done)
{
	int l1, l2;

	l1 = paths->m_carPathConnections[paths->m_pathNodes[i].firstLink];
	l2 = paths->m_carPathConnections[paths->m_pathNodes[i].firstLink+1];

	if(HasUnknownLanes(paths, l1) &&
	   !HasUnknownLanes(paths, l2)){
		done = 0;
		CopyNumberOfLanes(paths, { l2, l1 }, i);
	}else if(!HasUnknownLanes(paths, l1) &&
	         HasUnknownLanes(paths, l2)){
		done = 0;
		CopyNumberOfLanes(paths, { l1, l2 }, i);
	}else if(HasUnknownLanes(paths, l1) &&
	         HasUnknownLanes(paths, l2))
		done = 0;
}

static void
SpreadNumberOfLanes(CPathFind *paths)
{
	int i, k;
	int done;

	done = 0;
	// Set number of lanes for all nodes somehow
	// very strange code
	for(k = 0; !done && k < 10; k++){
		done = 1;
		for(i = 0; i < paths->m_numPathNodes; i++){
			if(paths->m_pathNodes[i].numLinks != 2)
				continue;
			SpreadLanesAcrossNode(paths, i, done);
		}
	}
}

static void
EnableNode(CPathFind *paths, int i)
{
	paths->m_pathNodes[i].bDisabled = false;
	paths->m_pathNodes[i].bBetweenLevels = false;
}

static void
FindDeadEnds(CPathFind *paths)
{
	int i;
	int cont;

	do{
		cont = 0;
		for(i = 0; i < paths->m_numPathNodes; i++){
			EnableNode(paths, i);
			// See if node is a dead end, if so, we're not done yet
			CheckForDeadEnd(paths, i, cont);
		}
	}while(cont);
}

static int
FindLinkedNode(CPathInfoForObject *objectpathinfo, int start, int j)
{
	int k;
	int next;

	next = objectpathinfo[start + j].next;
	if(next < 0){
		// no link from this node, find link to this node
		next = 0;
		for(k = start; j != objectpathinfo[k].next; k++)
			next++;
	}
	return next;
}

static void
MergeWithNearestNode(CPathFind *paths, CTempNode *tempnodes, int nearestId, const CVector &CoorsXFormed)
{
	float dx, dy, mag;

	dx = paths->m_pathNodes[tempnodes[nearestId].link1].GetX() - paths->m_pathNodes[tempnodes[nearestId].link2].GetX();
	dy = paths->m_pathNodes[tempnodes[nearestId].link1].GetY() - paths->m_pathNodes[tempnodes[nearestId].link2].GetY();
	tempnodes[nearestId].pos = (tempnodes[nearestId].pos + CoorsXFormed)*0.5f;
	mag = Sqrt(dx*dx + dy*dy);
	tempnodes[nearestId].dirX = dx/mag;
	tempnodes[nearestId].dirY = dy/mag;
}

static void
SetNumberOfLanes(CPathFind *paths)
{
	SpreadNumberOfLanes(paths);

	// Fall back to default values for number of lanes
	SetDefaultLanes(paths);
}

static bool
HasLanesInBothDirections(const CTempNode &node)
{
	return node.numLeftLanes != 0 && node.numRightLanes != 0;
}

static bool
IsOneWayRoad(CPathInfoForObject *objectpathinfo, int start, int j)
{
	return objectpathinfo[start + j].numLeftLanes == 0 || objectpathinfo[start + j].numRightLanes == 0;
}

struct NodeInTable
{
	CPathInfoForObject *objectpathinfo;
	int start;
	int j;
};

static void
KeepOneWayRoad(CTempNode *tempnodes, int nearestId, const NodeInTable &node)
{
	if(HasLanesInBothDirections(tempnodes[nearestId]) &&
	   IsOneWayRoad(node.objectpathinfo, node.start, node.j)){
		// why switch left and right here?
		tempnodes[nearestId].numLeftLanes = node.objectpathinfo[node.start + node.j].numRightLanes;
		tempnodes[nearestId].numRightLanes = node.objectpathinfo[node.start + node.j].numLeftLanes;
	}
}

void
FinishCarPaths(CPathFind *paths, uint8 type)
{
	if(type == PATH_CAR){
		SetNumberOfLanes(paths);
	}

	// Set flags for car nodes
	if(type == PATH_CAR){
		FindDeadEnds(paths);
	}
}

static void
KeepFreeRoadEnd(CPathFind *paths, uint8 type, CTempNode *tempnodes, const RoadEnd &end)
{
	int next;

	// None found, add this one to temp list
	tempnodes[TempListLength].pos = end.pos;
	next = FindLinkedNode(end.objectpathinfo, end.start, end.j);
	// link to connecting internal node
	tempnodes[TempListLength].link1 = paths->m_mapObjects[end.object]->m_nodeIndices[type][next];
	if(type == PATH_CAR){
		SetLanes(tempnodes, end.objectpathinfo, { end.start, end.j });
	}
	tempnodes[TempListLength++].linkState = 1;
}

void
AddRoadEnd(CPathFind *paths, uint8 type, CTempNode *tempnodes, const RoadEnd &end)
{
	int next;

	if(end.nearestId < 0){
		KeepFreeRoadEnd(paths, type, tempnodes, end);
	}else{
		// Found nearest, connect it to our neighbour
		next = FindLinkedNode(end.objectpathinfo, end.start, end.j);
		tempnodes[end.nearestId].link2 = paths->m_mapObjects[end.object]->m_nodeIndices[type][next];
		tempnodes[end.nearestId].linkState = 2;

		// collapse this node with nearest we found
		MergeWithNearestNode(paths, tempnodes, end.nearestId, end.pos);
		// do something when number of lanes doesn't agree
		if(type == PATH_CAR)
			KeepOneWayRoad(tempnodes, end.nearestId, { end.objectpathinfo, end.start, end.j });
	}
}
