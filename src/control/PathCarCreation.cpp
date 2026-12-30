#include "common.h"
#include "General.h"
#include "PathFind.h"

// Two linked nodes, and how far each lies outside the circle on which cars appear
struct LinkedNodes
{
	int node1;
	int node2;
	float d1;
	float d2;
};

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

static void
StorePlace(const CreationPlace &place, const LinkedNodes &link, const CVector &pos)
{
	*place.pNode1 = link.node1;
	*place.pNode2 = link.node2;
	*place.pPosition = pos;
}

static bool
IsOnWantedSide(const SpawnView &view, float dot)
{
	if(view.forward)
		return dot > view.angleLimit;
	return dot <= view.angleLimit;
}

static bool
GeneratesPlaceOnLink(CPathFind *paths, const LinkedNodes &link, const SpawnView &view, const CreationPlace &place)
{
	// nodes are on different sides of spawn distance
	float f2 = GetCrossingBetween(link.d1, link.d2);
	*place.pPositionBetweenNodes = f2;
	CVector pos = GetPositionBetween(paths, link.node1, link.node2, f2);
	float dot = GetDotWithDirection(CVector2D(pos.x - view.x, pos.y - view.y), CVector2D(view.dirX, view.dirY));
	if(IsOnWantedSide(view, dot)){
		StorePlace(place, link, pos);
		return true;
	}
	return false;
}

struct SpawnNode
{
	int node1;
	float d1;
	bool ignoreDisabled;
};

static bool
GeneratesPlaceNearNode(CPathFind *paths, const SpawnNode &from, const SpawnView &view, const CreationPlace &place)
{
	int j;
	int node2;
	float dist2, d2;

	for(j = 0; j < paths->m_pathNodes[from.node1].numLinks; j++){
		node2 = paths->ConnectedNode(paths->m_pathNodes[from.node1].firstLink + j);
		if(IsClosedForCars(paths->m_pathNodes[node2], from.ignoreDisabled))
			continue;
		dist2 = Distance2D(paths->m_pathNodes[node2].GetPosition(), view.x, view.y);
		d2 = dist2 - view.spawnDist;
		if(AreOnDifferentSides(from.d1, d2)){
			if(GeneratesPlaceOnLink(paths, { from.node1, node2, from.d1, d2 }, view, place))
				return true;
		}
	}
	return false;
}

bool
CPathFind::NewGenerateCarCreationCoors(const SpawnView &view, const CreationPlace &place, bool ignoreDisabled)
{
	int i;
	int node1;
	float dist1, d1;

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
		if(GeneratesPlaceNearNode(this, { node1, d1, ignoreDisabled }, view, place))
			return true;
	}
	return false;
}
