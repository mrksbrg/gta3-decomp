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

static bool
IsBetterDirection(float angle, float bestDot, bool towards)
{
	return towards ? angle > bestDot : angle < bestDot;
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
		if(IsBetterDirection(angle, bestDot, towards)){
			bestDot = angle;
			bestNode = ConnectedNode(m_pathNodes[nodeId].firstLink + i);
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

static bool
IsMovedIntoDistance(CVector &pos, CMatrix *camMatrix, PedSpawnView &view)
{
	MoveABit(pos);
	float dist = Distance2D(pos, view.x, view.y);

	ChooseSpawnDistances(pos, camMatrix, view);
	return IsBetween(dist, view.minDist, view.maxDist);
}

static bool
IsPlaceForPed(CVector &pos, CMatrix *camMatrix, PedSpawnView &view)
{
	return IsInSpawnRange(pos, view) && IsMovedIntoDistance(pos, camMatrix, view);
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
			if(!IsPlaceForPed(pos, camMatrix, view))
				continue;

			*place.pNode1 = node1;
			*place.pNode2 = node2;
			*place.pPosition = pos;

			return PutPlaceOnGround(pos, place);
		}
	}
	return false;
}
