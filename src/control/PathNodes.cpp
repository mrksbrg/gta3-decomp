#include "common.h"
#include "General.h"
#include "FileMgr.h"	// only needed for empty function
#include "Camera.h"
#include "Vehicle.h"
#include "World.h"
#include "Lines.h"	// for debug
#include "PathFind.h"

int32
CPathFind::FindNodeClosestToCoorsFavourDirection(CVector coors, uint8 type, float dirX, float dirY)
{
	int i;
	int firstNode, lastNode;
	float dist, dX, dY;
	NormalizeXY(dirX, dirY);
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
		switch(m_pathNodes[i].unkBits){
		case 1:
		case 2:
			dX = m_pathNodes[i].GetX() - coors.x;
			dY = m_pathNodes[i].GetY() - coors.y;
			dist = Abs(dX) + Abs(dY) +
			       3.0f*Abs(m_pathNodes[i].GetZ() - coors.z);
			if(!(dist < closestDist))
				break;

			NormalizeXY(dX, dY);
			dist -= (dX*dirX + dY*dirY - 1.0f)*20.0f;
			if(dist < closestDist){
				closestDist = dist;
				closestNode = i;
			}
			break;
		}
	}
	return closestNode;
}

static void
FlattenDirection(CVector &dir)
{
	dir.z = 0.0f;
	dir.Normalise();
}

static float
FindFlatHeading(CVector &dir)
{
	FlattenDirection(dir);
	return RADTODEG(dir.Heading());
}

float
CPathFind::FindNodeOrientationForCarPlacement(int32 nodeId)
{
	if(m_pathNodes[nodeId].numLinks == 0)
		return 0.0f;
	CVector dir = m_pathNodes[ConnectedNode(m_pathNodes[nodeId].firstLink)].GetPosition() - m_pathNodes[nodeId].GetPosition();
	return FindFlatHeading(dir);
}

float
CPathFind::FindNodeOrientationForCarPlacementFacingDestination(int32 nodeId, float x, float y, bool towards)
{
	int i;

	CVector targetDir(x - m_pathNodes[nodeId].GetX(), y - m_pathNodes[nodeId].GetY(), 0.0f);
	targetDir.Normalise();
	CVector dir;

	if(m_pathNodes[nodeId].numLinks == 0)
		return 0.0f;

	int bestNode = ConnectedNode(m_pathNodes[nodeId].firstLink);
#ifdef FIX_BUGS
	float bestDot = towards ? -2.0f : 2.0f;
#else
	int bestDot = towards ? -2 : 2;	// why int?
#endif

	for(i = 0; i < m_pathNodes[nodeId].numLinks; i++){
		dir = m_pathNodes[ConnectedNode(m_pathNodes[nodeId].firstLink + i)].GetPosition() - m_pathNodes[nodeId].GetPosition();
		FlattenDirection(dir);
		float angle = DotProduct2D(dir, targetDir);
		if(towards){
			if(angle > bestDot){
				bestDot = angle;
				bestNode = ConnectedNode(m_pathNodes[nodeId].firstLink + i);
			}
		}else{
			if(angle < bestDot){
				bestDot = angle;
				bestNode = ConnectedNode(m_pathNodes[nodeId].firstLink + i);
			}
		}
	}

	dir = m_pathNodes[bestNode].GetPosition() - m_pathNodes[nodeId].GetPosition();
	return FindFlatHeading(dir);
}

static CVector
GetPositionBetween(CPathFind *paths, int32 node1, int32 node2, float f2)
{
	float f1 = 1.0f - f2;
	return paths->m_pathNodes[node1].GetPosition()*f1 + paths->m_pathNodes[node2].GetPosition()*f2;
}

static float
GetDotWithDirection(CVector2D dist2d, const CVector2D &dir)
{
	dist2d.Normalise();	// done manually in the game
	return DotProduct2D(dist2d, dir);
}

static bool
AreOnDifferentSides(float d1, float d2)
{
	return d1*d2 < 0.0f;
}

static float
GetCrossingBetween(float d1, float d2)
{
	return Abs(d1)/(Abs(d1) + Abs(d2));
}

static int32
PickCarNode(CPathFind *paths)
{
	return (CGeneral::GetRandomNumber()>>3) % paths->m_numCarPathNodes;
}

static bool
IsClosedForCars(const CPathNode &node, bool ignoreDisabled)
{
	return node.bDisabled && !ignoreDisabled;
}

// Two linked nodes, and how far each lies outside the circle on which cars appear
struct LinkedNodes
{
	int node1;
	int node2;
	float d1;
	float d2;
};

static void
StorePlace(const CreationPlace &place, const LinkedNodes &link, const CVector &pos)
{
	*place.pNode1 = link.node1;
	*place.pNode2 = link.node2;
	*place.pPosition = pos;
}

static bool
GeneratesPlaceOnLink(CPathFind *paths, const LinkedNodes &link, const SpawnView &view, const CreationPlace &place)
{
	// nodes are on different sides of spawn distance
	float f2 = GetCrossingBetween(link.d1, link.d2);
	*place.pPositionBetweenNodes = f2;
	CVector pos = GetPositionBetween(paths, link.node1, link.node2, f2);
	float dot = GetDotWithDirection(CVector2D(pos.x - view.x, pos.y - view.y), CVector2D(view.dirX, view.dirY));
	if(view.forward){
		if(dot > view.angleLimit){
			StorePlace(place, link, pos);
			return true;
		}
	}else{
		if(dot <= view.angleLimit){
			StorePlace(place, link, pos);
			return true;
		}
	}
	return false;
}

bool
CPathFind::NewGenerateCarCreationCoors(const SpawnView &view, const CreationPlace &place, bool ignoreDisabled)
{
	int i, j;
	int node1, node2;
	float dist1, dist2, d1, d2;

	if(m_numCarPathNodes == 0)
		return false;

	for(i = 0; i < 500; i++){
		node1 = PickCarNode(this);
		if(IsClosedForCars(m_pathNodes[node1], ignoreDisabled))
			continue;
		dist1 = Distance2D(m_pathNodes[node1].GetPosition(), view.x, view.y);
		if(!(dist1 < view.spawnDist + 60.0f))
			continue;

		d1 = dist1 - view.spawnDist;
		for(j = 0; j < m_pathNodes[node1].numLinks; j++){
			node2 = ConnectedNode(m_pathNodes[node1].firstLink + j);
			if(IsClosedForCars(m_pathNodes[node2], ignoreDisabled))
				continue;
			dist2 = Distance2D(m_pathNodes[node2].GetPosition(), view.x, view.y);
			d2 = dist2 - view.spawnDist;
			if(AreOnDifferentSides(d1, d2)){
				if(GeneratesPlaceOnLink(this, { node1, node2, d1, d2 }, view, place))
					return true;
			}
		}
	}
	return false;
}

static bool
IsEitherDisabled(CPathFind *paths, int32 node1, int32 node2)
{
	return paths->m_pathNodes[node1].bDisabled || paths->m_pathNodes[node2].bDisabled;
}

static bool
IsBetween(float dist, float minDist, float maxDist)
{
	return minDist < dist && dist < maxDist;
}

static void
SeesCreationCoors(const CVector &pos, CMatrix *camMatrix, bool &visible)
{
	if(camMatrix)
		visible = TheCamera.IsSphereVisible(pos, 2.0f, camMatrix);
	else
		visible = TheCamera.IsSphereVisible(pos, 2.0f);
}

static void
MoveABit(CVector &pos)
{
	pos.x += ((CGeneral::GetRandomNumber()&0xFF)-128)*0.01f;
	pos.y += ((CGeneral::GetRandomNumber()&0xFF)-128)*0.01f;
}

static int32
PickPedNode(CPathFind *paths)
{
	return paths->m_numCarPathNodes + CGeneral::GetRandomNumber() % paths->m_numPedPathNodes;
}

static int32
PickLink(CPathNode &node)
{
	return node.firstLink + CGeneral::GetRandomNumber() % node.numLinks;
}

static CVector
PickPositionBetween(CPathFind *paths, int32 node1, int32 node2, float *pPositionBetweenNodes)
{
	float f2 = (CGeneral::GetRandomNumber()&0xFF)/256.0f;
	*pPositionBetweenNodes = f2;
	CVector pos = GetPositionBetween(paths, node1, node2, f2);
	return pos;
}

static bool
FindGroundNear(const CVector &pos, float &groundZ)
{
	bool found;
	groundZ = CWorld::FindGroundZFor3DCoord(pos.x, pos.y, pos.z+2.0f, &found);
	if(!found)
		return false;
	if(Abs(groundZ - pos.z) > 3.0f)
		return false;
	return true;
}

static bool
PickNeighbour(CPathFind *paths, int32 node1, int &node2)
{
	if(paths->m_pathNodes[node1].numLinks == 0)
		return false;
	int link = PickLink(paths->m_pathNodes[node1]);
	if(paths->ConnectionCrossesRoad(link))
		return false;
	node2 = paths->ConnectedNode(link);
	if(IsEitherDisabled(paths, node1, node2))
		return false;
	return true;
}

static void
ChooseSpawnDistances(const CVector &pos, CMatrix *camMatrix, PedSpawnView &view)
{
	bool visible;
	SeesCreationCoors(pos, camMatrix, visible);
	if(!visible){
		view.minDist = view.minDistOffScreen;
		view.maxDist = view.maxDistOffScreen;
	}
}

static bool
IsInSpawnRange(const CVector &pos, const PedSpawnView &view)
{
	return Distance2D(pos, view.x, view.y) < view.maxDist+20.0f;
}

static bool
IsNodeInSpawnRange(CPathNode &node, const PedSpawnView &view)
{
	return DistanceSqr2D(node.GetPosition(), view.x, view.y) < sq(view.maxDist+30.0f);
}

static bool
PutPlaceOnGround(const CVector &pos, const CreationPlace &place)
{
	float groundZ;
	if(!FindGroundNear(pos, groundZ))
		return false;
	place.pPosition->z = groundZ;
	return true;
}

bool
CPathFind::GeneratePedCreationCoors(PedSpawnView view, const CreationPlace &place, CMatrix *camMatrix)
{
	int i;
	int node1, node2;

	if(m_numPedPathNodes == 0)
		return false;

	for(i = 0; i < 400; i++){
		node1 = PickPedNode(this);
		if(IsNodeInSpawnRange(m_pathNodes[node1], view)){
			if(!PickNeighbour(this, node1, node2))
				continue;

			CVector pos = PickPositionBetween(this, node1, node2, place.pPositionBetweenNodes);
			if(!(IsInSpawnRange(pos, view)))
				continue;

			MoveABit(pos);
			float dist = Distance2D(pos, view.x, view.y);

			ChooseSpawnDistances(pos, camMatrix, view);
			if(!IsBetween(dist, view.minDist, view.maxDist))
				continue;

			*place.pNode1 = node1;
			*place.pNode2 = node2;
			*place.pPosition = pos;

			return PutPlaceOnGround(pos, place);
		}
	}
	return false;
}
