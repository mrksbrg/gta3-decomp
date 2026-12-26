#include "common.h"
#include "General.h"
#include "FileMgr.h"	// only needed for empty function
#include "Camera.h"
#include "Vehicle.h"
#include "World.h"
#include "Lines.h"	// for debug
#include "PathFind.h"

void
CPathFind::CalcNodeCoors(int16 x, int16 y, int16 z, int id, CVector *out)
{
	CVector pos;
	pos.x = x / 16.0f;
	pos.y = y / 16.0f;
	pos.z = z / 16.0f;
	*out = m_mapObjects[id]->GetMatrix() * pos;
}

int32 TempListLength;

static void
CopyNumberOfLanes(CPathFind *paths, int from, int to, int node)
{
	if(paths->m_carPathLinks[from].pathNodeIndex == node){
		// why switch left and right here?
		paths->m_carPathLinks[to].numLeftLanes = paths->m_carPathLinks[from].numRightLanes;
		paths->m_carPathLinks[to].numRightLanes = paths->m_carPathLinks[from].numLeftLanes;
	}else{
		paths->m_carPathLinks[to].numLeftLanes = paths->m_carPathLinks[from].numLeftLanes;
		paths->m_carPathLinks[to].numRightLanes = paths->m_carPathLinks[from].numRightLanes;
	}
	paths->m_carPathLinks[to].pathNodeIndex = node;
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
RemovePedNodeFromMapObject(CPathFind *path, int i, int j, int k)
{
	int l;

	if(path->m_mapObjects[j]->m_nodeIndices[PATH_PED][k] == i){
		// remove this one
		for(l = k; l < 12-1; l++)
			path->m_mapObjects[j]->m_nodeIndices[PATH_PED][l] = path->m_mapObjects[j]->m_nodeIndices[PATH_PED][l+1];
		path->m_mapObjects[j]->m_nodeIndices[PATH_PED][11] = -1;
	}else if(path->m_mapObjects[j]->m_nodeIndices[PATH_PED][k] > i)
		path->m_mapObjects[j]->m_nodeIndices[PATH_PED][k]--;
}

static bool
IsSameLink(CPathFind *paths, CTempNode *tempnodes, int j, int k)
{
	return paths->m_carPathLinks[k].dir.x == tempnodes[j].dirX &&
		paths->m_carPathLinks[k].dir.y == tempnodes[j].dirY &&
		paths->m_carPathLinks[k].pos.x == tempnodes[j].pos.x &&
		paths->m_carPathLinks[k].pos.y == tempnodes[j].pos.y;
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

static void
SetLanes(CTempNode *tempnodes, CPathInfoForObject *objectpathinfo, int start, int j)
{
	tempnodes[TempListLength].numLeftLanes = objectpathinfo[start + j].numLeftLanes;
	tempnodes[TempListLength].numRightLanes = objectpathinfo[start + j].numRightLanes;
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
		CopyNumberOfLanes(paths, l2, l1, i);
	}else if(!HasUnknownLanes(paths, l1) &&
	         HasUnknownLanes(paths, l2)){
		done = 0;
		CopyNumberOfLanes(paths, l1, l2, i);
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

static void
ConnectCarNodeToExternal(CPathFind *paths, CTempNode *tempnodes, int i, int j)
{
	int k;

	// IMPROVE: use a goto here
	// Find existing car path link
	for(k = 0; k < paths->m_numCarPathLinks; k++){
		if(IsSameLink(paths, tempnodes, j, k)){
			paths->m_carPathConnections[paths->m_numConnections] = k;
			k = paths->m_numCarPathLinks;
		}
	}
	// k is m_numCarPathLinks+1 if we found one
	if(k == paths->m_numCarPathLinks){
		paths->m_carPathLinks[paths->m_numCarPathLinks].dir.x = tempnodes[j].dirX;
		paths->m_carPathLinks[paths->m_numCarPathLinks].dir.y = tempnodes[j].dirY;
		paths->m_carPathLinks[paths->m_numCarPathLinks].pos.x = tempnodes[j].pos.x;
		paths->m_carPathLinks[paths->m_numCarPathLinks].pos.y = tempnodes[j].pos.y;
		paths->m_carPathLinks[paths->m_numCarPathLinks].pathNodeIndex = i;
		paths->m_carPathLinks[paths->m_numCarPathLinks].numLeftLanes = tempnodes[j].numLeftLanes;
		paths->m_carPathLinks[paths->m_numCarPathLinks].numRightLanes = tempnodes[j].numRightLanes;
		paths->m_carPathLinks[paths->m_numCarPathLinks].trafficLightType = 0;
		assert(paths->m_numCarPathLinks <= NUM_CARPATHLINKS);
		paths->m_carPathConnections[paths->m_numConnections] = paths->m_numCarPathLinks++;
	}
}

static bool
HasDirection(const CCarPathLink &link, float dx, float dy)
{
	return link.dir.x == dx && link.dir.y == dy;
}

static bool
IsAtPosition(const CCarPathLink &link, float posx, float posy)
{
	return link.pos.x == posx && link.pos.y == posy;
}

static void
ConnectInternalCarNodes(CPathFind *paths, int i, int j)
{
	int k;
	float posx, posy;
	float dx, dy, mag;

	posx = (paths->m_pathNodes[i].GetX() + paths->m_pathNodes[j].GetX())*0.5f;
	posy = (paths->m_pathNodes[i].GetY() + paths->m_pathNodes[j].GetY())*0.5f;
	dx = paths->m_pathNodes[j].GetX() - paths->m_pathNodes[i].GetX();
	dy = paths->m_pathNodes[j].GetY() - paths->m_pathNodes[i].GetY();
	mag = Sqrt(dx*dx + dy*dy);
	dx /= mag;
	dy /= mag;
	if(i < j){
		dx = -dx;
		dy = -dy;
	}
	// IMPROVE: use a goto here
	// Find existing car path link
	for(k = 0; k < paths->m_numCarPathLinks; k++){
		if(HasDirection(paths->m_carPathLinks[k], dx, dy) &&
		   IsAtPosition(paths->m_carPathLinks[k], posx, posy)){
			paths->m_carPathConnections[paths->m_numConnections] = k;
			k = paths->m_numCarPathLinks;
		}
	}
	// k is m_numCarPathLinks+1 if we found one
	if(k == paths->m_numCarPathLinks){
		paths->m_carPathLinks[paths->m_numCarPathLinks].dir.x = dx;
		paths->m_carPathLinks[paths->m_numCarPathLinks].dir.y = dy;
		paths->m_carPathLinks[paths->m_numCarPathLinks].pos.x = posx;
		paths->m_carPathLinks[paths->m_numCarPathLinks].pos.y = posy;
		paths->m_carPathLinks[paths->m_numCarPathLinks].pathNodeIndex = i;
		paths->m_carPathLinks[paths->m_numCarPathLinks].numLeftLanes = -1;
		paths->m_carPathLinks[paths->m_numCarPathLinks].numRightLanes = -1;
		paths->m_carPathLinks[paths->m_numCarPathLinks].trafficLightType = 0;
		assert(paths->m_numCarPathLinks <= NUM_CARPATHLINKS);
		paths->m_carPathConnections[paths->m_numConnections] = paths->m_numCarPathLinks++;
	}
}

static void
CloseGapInNodes(CPathFind *paths, int i)
{
int j;
	for(j = i; j < paths->m_numPathNodes-1; j++)
		paths->m_pathNodes[j] = paths->m_pathNodes[j+1];
}

static void
RenumberConnections(CPathFind *paths, int i, int oldNumLinks)
{
int j;
	for(j = oldNumLinks; j < paths->m_numConnections; j++){
		int node = paths->ConnectedNode(j);
		if(node >= i)
			paths->m_connections[j] = node-1;
	}
}

static void
RemovePedNodeFromMapObjects(CPathFind *paths, int i)
{
int j, k;
	for(j = 0; j < paths->m_numMapObjects; j++)
		for(k = 0; k < 12; k++){
			RemovePedNodeFromMapObject(paths, i, j, k);
		}
}

static void
RemovePedNode(CPathFind *paths, int i, int oldNumLinks)
{

	// Remove node
	CloseGapInNodes(paths, i);

	// Fix links
	RenumberConnections(paths, i, oldNumLinks);

	// Also in treadables
	RemovePedNodeFromMapObjects(paths, i);
}

static void
RemoveIsolatedPedNodes(CPathFind *paths, uint8 type, int oldNumPathNodes, int oldNumLinks)
{
	int i;

	if(type == PATH_PED)
		for(i = oldNumPathNodes; i < paths->m_numPathNodes; i++){
			if(paths->m_pathNodes[i].numLinks != 0)
				continue;

			RemovePedNode(paths, i, oldNumLinks);

			i--;
			paths->m_numPathNodes--;
		}
}

static int
FindNearestFreeNode(CTempNode *tempnodes, const CVector &CoorsXFormed, float maxdist)
{
	int k;
	float dx, dy;
	float nearestDist;
	int nearestId;

	nearestId = -1;
	nearestDist = maxdist;
	for(k = 0; k < TempListLength; k++){
		if(tempnodes[k].linkState != 1)
			continue;
		dx = tempnodes[k].pos.x - CoorsXFormed.x;
		if(!(Abs(dx) < nearestDist))
			continue;

		dy = tempnodes[k].pos.y - CoorsXFormed.y;
		if(Abs(dy) < nearestDist){
			nearestDist = Max(Abs(dx), Abs(dy));
			nearestId = k;
		}
	}
	return nearestId;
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
CalcCoorsOfNode(CPathFind *paths, const CPathInfoForObject &node, int id, CVector *out)
{
	paths->CalcNodeCoors(node.x, node.y, node.z, id, out);
}

static void
AddInternalNode(CPathFind *paths, uint8 type, int i, int j)
{
	paths->m_pathNodes[paths->m_numPathNodes].objectIndex = i;
	paths->m_pathNodes[paths->m_numPathNodes].unkBits = 1;
	paths->m_mapObjects[i]->m_nodeIndices[type][j] = paths->m_numPathNodes;
	paths->m_numPathNodes++;
}

static void
AddInternalNodes(CPathFind *paths, uint8 type, CPathInfoForObject *objectpathinfo, CVector &CoorsXFormed)
{
	int i, j;
	int start;
	int tileStart;

	for(i = 0; i < paths->m_numMapObjects; i++){
		tileStart = paths->m_numPathNodes;
		start = 12 * paths->m_mapObjects[i]->GetModelIndex();
		for(j = 0; j < 12; j++){
			if(objectpathinfo[start + j].type == NodeTypeIntern){
				CalcCoorsOfNode(paths, objectpathinfo[start + j], i, &CoorsXFormed);
				paths->m_pathNodes[paths->m_numPathNodes].SetPosition(CoorsXFormed);
				AddInternalNode(paths, type, i, j);
			}
		}
	}
}

static void
ForgetNodesOfObjects(CPathFind *paths, uint8 type)
{
	int i, j;

	for(i = 0; i < paths->m_numMapObjects; i++)
		for(j = 0; j < 12; j++)
			paths->m_mapObjects[i]->m_nodeIndices[type][j] = -1;
}

static bool
AreInSameObject(CPathFind *paths, int i, int j)
{
	return paths->m_pathNodes[i].objectIndex == paths->m_pathNodes[j].objectIndex;
}

static int
FindIndexInSegment(CPathFind *paths, int oldNumPathNodes, int i)
{
	int j;
	int iseg;

	iseg = 0;
	for(j = Max(oldNumPathNodes, i-12); j < i; j++)
		if(AreInSameObject(paths, j, i))
			iseg++;
	return iseg;
}

static void
SetLinkLength(CPathFind *paths, int i, int node)
{
	float dist = (paths->m_pathNodes[i].GetPosition() - paths->m_pathNodes[node].GetPosition()).Magnitude();
	paths->m_distances[paths->m_numConnections] = dist;
}

static void
CountLink(CPathFind *paths, int i)
{
	paths->m_pathNodes[i].numLinks++;
	paths->m_numConnections++;
}

static bool
CrossesRoadTo(const CPathInfoForObject &node, int other)
{
	return node.next == other && node.crossing;
}

// Where two linked nodes stand in their segment
struct LinkedPlaces
{
	int iseg;
	int jseg;
};

static void
MarkCrossing(CPathFind *paths, const CPathInfoForObject &node, const CPathInfoForObject &other, const LinkedPlaces &places)
{
	// Crosses road
	if(CrossesRoadTo(node, places.jseg) ||
	   CrossesRoadTo(other, places.iseg))
		paths->m_connectionFlags[paths->m_numConnections].bCrossesRoad = true;
	else
		paths->m_connectionFlags[paths->m_numConnections].bCrossesRoad = false;
}

// Two internal nodes, and where the first stands in its segment and in the table
struct NodePair
{
	int i;
	int j;
	int iseg;
	int istart;
};

static void
LinkNodesOfSegment(CPathFind *paths, uint8 type, CPathInfoForObject *objectpathinfo, const NodePair &pair)
{
	int jseg, jstart;

	jseg = pair.j-pair.i + pair.iseg;

	jstart = 12 * paths->m_mapObjects[paths->m_pathNodes[pair.j].objectIndex]->GetModelIndex();
	if(objectpathinfo[pair.istart + pair.iseg].next == jseg ||
	   objectpathinfo[jstart + jseg].next == pair.iseg){
		// Found a link between i and jConnectionSetCrossesRoad
		// NB this clears the flags in MIAMI
		paths->m_connections[paths->m_numConnections] = pair.j;
		SetLinkLength(paths, pair.i, pair.j);

		if(type == PATH_CAR){
			ConnectInternalCarNodes(paths, pair.i, pair.j);
		}else{
			MarkCrossing(paths, objectpathinfo[pair.istart + pair.iseg], objectpathinfo[jstart + jseg], { pair.iseg, jseg });
		}

		CountLink(paths, pair.i);
	}
}

// A new node, and how many nodes there were before the new ones
struct AddedNode
{
	int i;
	int oldNumPathNodes;
};

static void
LinkToInternalNodes(CPathFind *paths, uint8 type, CPathInfoForObject *objectpathinfo, const AddedNode &node)
{
	int j;
	int iseg;
	int istart;

	// Find i inside path segment
	iseg = FindIndexInSegment(paths, node.oldNumPathNodes, node.i);

	istart = 12 * paths->m_mapObjects[paths->m_pathNodes[node.i].objectIndex]->GetModelIndex();
	// Add links to other internal nodes
	for(j = Max(node.oldNumPathNodes, node.i-12); j < Min(paths->m_numPathNodes, node.i+12); j++){
		if(!AreInSameObject(paths, node.i, j) || node.i == j)
			continue;
		// N.B.: in every path segment, the externals have to be at the end
		LinkNodesOfSegment(paths, type, objectpathinfo, { node.i, j, iseg, istart });
	}
}

static void
LinkToExternalNodes(CPathFind *paths, uint8 type, CTempNode *tempnodes, int i)
{
	int j;

	for(j = 0; j < TempListLength; j++){
		if(tempnodes[j].linkState != 2)
			continue;

		// Add link to other side of the external
		// NB this clears the flags in MIAMI
		if(tempnodes[j].link1 == i)
			paths->m_connections[paths->m_numConnections] = tempnodes[j].link2;
		else if(tempnodes[j].link2 == i)
			paths->m_connections[paths->m_numConnections] = tempnodes[j].link1;
		else
			continue;

		SetLinkLength(paths, i, paths->ConnectedNode(paths->m_numConnections));
		paths->m_connectionFlags[paths->m_numConnections].flags = 0;

		if(type == PATH_CAR){
			ConnectCarNodeToExternal(paths, tempnodes, i, j);
		}

		CountLink(paths, i);
	}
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

// Where a node stands in the table of the roads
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

static void
InitLinks(CPathFind *paths, int i)
{
	paths->m_pathNodes[i].numLinks = 0;
	paths->m_pathNodes[i].firstLink = paths->m_numConnections;
}

static bool
HasSamePosition(CTreadable *obj1, CTreadable *obj2)
{
	return obj1->GetPosition().x == obj2->GetPosition().x && obj1->GetPosition().y == obj2->GetPosition().y && obj1->GetPosition().z == obj2->GetPosition().z;
}

static bool
HasSameRotation(CTreadable *obj1, CTreadable *obj2)
{
	return obj1->GetRight().x == obj2->GetRight().x && obj1->GetForward().x == obj2->GetForward().x && obj1->GetUp().x == obj2->GetUp().x &&
	       obj1->GetRight().y == obj2->GetRight().y && obj1->GetForward().y == obj2->GetForward().y && obj1->GetUp().y == obj2->GetUp().y &&
	       obj1->GetRight().z == obj2->GetRight().z && obj1->GetForward().z == obj2->GetForward().z && obj1->GetUp().z == obj2->GetUp().z;
}

static bool
IsDoubleRoadObject(CTreadable *obj1, CTreadable *obj2)
{
	return obj1->GetModelIndex() == obj2->GetModelIndex() &&
		HasSamePosition(obj1, obj2) &&
		HasSameRotation(obj1, obj2);
}

#ifndef MASTER
static void
WarnAboutDoubleRoads(CPathFind *paths)
{
	int i;
	int j;

	for (i = 0; i < paths->m_numMapObjects-1; i++)
		for (j = i+1; j < paths->m_numMapObjects; j++) {
			CTreadable *obj1 = paths->m_mapObjects[i];
			CTreadable *obj2 = paths->m_mapObjects[j];
			if (IsDoubleRoadObject(obj1, obj2)) {
					printf("THIS IS VERY BAD INDEED. FIX IMMEDIATELY!!!\n");
					printf("Double road objects at the following coors: %f %f %f\n", obj1->GetPosition().x, obj1->GetPosition().y, obj1->GetPosition().z);
				}
		}
}
#endif

static void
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

// The nodes at the ends of the roads, and the table of the nodes of every object
struct LinkTables
{
	CTempNode *tempnodes;
	CPathInfoForObject *objectpathinfo;
};

static void
LinkAddedNodes(CPathFind *paths, uint8 type, const LinkTables &tables, int oldNumPathNodes)
{
	int i;

	for(i = oldNumPathNodes; i < paths->m_numPathNodes; i++){
		// Init link
		InitLinks(paths, i);

		// See if node connects to external nodes
		LinkToExternalNodes(paths, type, tables.tempnodes, i);

		LinkToInternalNodes(paths, type, tables.objectpathinfo, { i, oldNumPathNodes });
	}
}

// The outer end of a road: its node in the table, the object it belongs to, the nearest free end and the place
struct RoadEnd
{
	CPathInfoForObject *objectpathinfo;
	int start;
	int j;
	int object;
	int nearestId;
	CVector pos;
};

static void
AddRoadEnd(CPathFind *paths, uint8 type, CTempNode *tempnodes, const RoadEnd &end)
{
	int next;

	if(end.nearestId < 0){
		// None found, add this one to temp list
		tempnodes[TempListLength].pos = end.pos;
		next = FindLinkedNode(end.objectpathinfo, end.start, end.j);
		// link to connecting internal node
		tempnodes[TempListLength].link1 = paths->m_mapObjects[end.object]->m_nodeIndices[type][next];
		if(type == PATH_CAR){
			SetLanes(tempnodes, end.objectpathinfo, end.start, end.j);
		}
		tempnodes[TempListLength++].linkState = 1;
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

void
CPathFind::PreparePathDataForType(uint8 type, CTempNode *tempnodes, CPathInfoForObject *objectpathinfo,
	float maxdist, CTempDetachedNode *detachednodes, int numDetached)
{
	int i, j;
	int start;
	int nearestId;
	int oldNumPathNodes, oldNumLinks;
	static CVector CoorsXFormed;

#ifndef MASTER
	WarnAboutDoubleRoads(this);
#endif // !MASTER

	oldNumPathNodes = m_numPathNodes;
	oldNumLinks = m_numConnections;

#define OBJECTINDEX(n) (m_pathNodes[(n)].objectIndex)
	// Initialize map objects
	ForgetNodesOfObjects(this, type);

	// Calculate internal nodes, store them and connect them to defining object
	AddInternalNodes(this, type, objectpathinfo, CoorsXFormed);


	// Insert external nodes into TempList
	TempListLength = 0;
	for(i = 0; i < m_numMapObjects; i++){
		start = 12 * m_mapObjects[i]->GetModelIndex();
		for(j = 0; j < 12; j++){
			if(objectpathinfo[start + j].type != NodeTypeExtern)
				continue;
			CalcCoorsOfNode(this, objectpathinfo[start + j], i, &CoorsXFormed);

			// find closest unconnected node
			nearestId = FindNearestFreeNode(tempnodes, CoorsXFormed, maxdist);

			AddRoadEnd(this, type, tempnodes, { objectpathinfo, start, j, i, nearestId, CoorsXFormed });
		}
	}

	// Loop through previously added internal nodes and link them
	LinkAddedNodes(this, type, { tempnodes, objectpathinfo }, oldNumPathNodes);

	FinishCarPaths(this, type);

	// Remove isolated ped nodes
	RemoveIsolatedPedNodes(this, type, oldNumPathNodes, oldNumLinks);
}
