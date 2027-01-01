#include "common.h"
#include "General.h"
#include "FileMgr.h"	// only needed for empty function
#include "Camera.h"
#include "Vehicle.h"
#include "World.h"
#include "Lines.h"	// for debug
#include "PathFind.h"

// From where to where something reaches, along one axis
struct tRangeOfPlaces
{
	float min;
	float max;
};

static bool
IsBetween(float x, const tRangeOfPlaces &range)
{
	return range.min < x && x < range.max;
}

void
CPathFind::SetLinksBridgeLights(const BridgeArea &area, bool enable)
{
	int i;
	for(i = 0; i < m_numCarPathLinks; i++){
		CVector2D pos = m_carPathLinks[i].GetPosition();
		if(IsBetween(pos.x, { area.x1, area.x2 }) &&
		   IsBetween(pos.y, { area.y1, area.y2 }))
			m_carPathLinks[i].bBridgeLights = enable;
	}
}

// A node, and whether it is to be switched off
struct tNodeSwitch
{
	int node;
	bool disable;
};

static bool
IsSimpleNodeToSwitch(CPathFind *paths, const tNodeSwitch &change)
{
	return paths->m_pathNodes[change.node].bDisabled != change.disable &&
		paths->m_pathNodes[change.node].numLinks < 3;
}

void
CPathFind::SwitchOffNodeAndNeighbours(int32 nodeId, bool disable)
{
	int i, next;

	m_pathNodes[nodeId].bDisabled = disable;
	if(m_pathNodes[nodeId].numLinks < 3)
		for(i = 0; i < m_pathNodes[nodeId].numLinks; i++){
			next = ConnectedNode(m_pathNodes[nodeId].firstLink + i);
			if(IsSimpleNodeToSwitch(this, { next, disable }))
				SwitchOffNodeAndNeighbours(next, disable);
		}
}

static bool
IsInRange(float x, float min, float max)
{
	return min <= x && x <= max;
}

// The box in the world in which roads are switched on or off
struct SwitchedArea
{
	float x1;
	float x2;
	float y1;
	float y2;
	float z1;
	float z2;
};

static bool
IsInArea(const CVector &pos, const SwitchedArea &area)
{
	return IsInRange(pos.x, area.x1, area.x2) &&
		   IsInRange(pos.y, area.y1, area.y2) &&
		   IsInRange(pos.z, area.z1, area.z2);
}

static void
SwitchNodeInArea(CPathFind *paths, const SwitchedArea &area, const tNodeSwitch &change)
{
	CVector pos = paths->m_pathNodes[change.node].GetPosition();
	if(IsInArea(pos, area) &&
		change.disable != paths->m_pathNodes[change.node].bDisabled)
		paths->SwitchOffNodeAndNeighbours(change.node, change.disable);
}

void
CPathFind::SwitchRoadsOffInArea(const RoadArea &area, bool disable)
{
	int i;

	for(i = 0; i < m_numCarPathNodes; i++){
		SwitchNodeInArea(this, { area.x1, area.x2, area.y1, area.y2, area.z1, area.z2 }, { i, disable });
	}
}

void
CPathFind::SwitchPedRoadsOffInArea(const RoadArea &area, bool disable)
{
	int i;

	for(i = m_numCarPathNodes; i < m_numPathNodes; i++){
		SwitchNodeInArea(this, { area.x1, area.x2, area.y1, area.y2, area.z1, area.z2 }, { i, disable });
	}
}

static bool
IsOutside(float x, float length)
{
	return x < 0.0f || x > length;
}

// Two heights, of which the lower one has to come first
struct tHeightsToSort
{
	float *z1;
	float *z2;
};

static void
SortHeights(const tHeightsToSort &heights)
{
	if(*heights.z1 > *heights.z2){
		float tmp = *heights.z2;
		*heights.z2 = *heights.z1;
		*heights.z1 = tmp;
	}
}

static void
LimitAngleToFullTurn(float &angle)
{
	while(angle < 0.0f) angle += TWOPI;
	while(angle > TWOPI) angle -= TWOPI;
}

// The nodes of one type, from the first to the one behind the last
struct tNodesOfType
{
	int *firstNode;
	int *lastNode;
};

static void
FindNodesOfType(CPathFind *paths, uint8 type, const tNodesOfType &nodes)
{
	// this is NOT PATH_CAR
	if(type != 0){
		*nodes.firstNode = 0;
		*nodes.lastNode = paths->m_numCarPathNodes;
	}else{
		*nodes.firstNode = paths->m_numCarPathNodes;
		*nodes.lastNode = paths->m_numPathNodes;
	}
}

static bool
IsAboveOrBelow(const CVector &pos, const tRangeOfPlaces &heights)
{
	return pos.z < heights.min || pos.z > heights.max;
}

static void
SwitchNodeIfNeeded(CPathFind *paths, const tNodeSwitch &change)
{
	if(paths->m_pathNodes[change.node].bDisabled != change.disable)
		paths->SwitchOffNodeAndNeighbours(change.node, change.disable);
}

void
CPathFind::SwitchRoadsInAngledArea(AngledArea area, uint8 type, uint8 mode)
{
	int i;
	int firstNode, lastNode;

	FindNodesOfType(this, type, { &firstNode, &lastNode });

	SortHeights({ &area.z1, &area.z2 });

	// angle of vector from p2 to p1
	float angle = CGeneral::GetRadianAngleBetweenPoints(area.x1, area.y1, area.x2, area.y2) + HALFPI;
	LimitAngleToFullTurn(angle);
	// vector from p1 to p2
	CVector2D v12(area.x2 - area.x1, area.y2 - area.y1);
	float len12 = v12.Magnitude();
	v12 /= len12;

	// vector from p2 to new point p3
	CVector2D v23(Sin(angle)*area.length, -(Cos(angle)*area.length));
	v23 /= v23.Magnitude();	// obivously just 'length' but whatever

	bool disable = mode == SWITCH_OFF;
	for(i = firstNode; i < lastNode; i++){
		CVector pos = m_pathNodes[i].GetPosition();
		if(IsAboveOrBelow(pos, { area.z1, area.z2 }))
			continue;
		CVector2D d(pos.x - area.x1, pos.y - area.y1);
		float dot = DotProduct2D(d, v12);
		if(IsOutside(dot, len12))
			continue;
		dot = DotProduct2D(d, v23);
		if(IsOutside(dot, area.length))
			continue;
		SwitchNodeIfNeeded(this, { i, disable });
	}
}

void
CPathFind::MarkRoadsBetweenLevelsNodeAndNeighbours(int32 nodeId)
{
	int i, next;

	m_pathNodes[nodeId].bBetweenLevels = true;
	if(m_pathNodes[nodeId].numLinks < 3)
		for(i = 0; i < m_pathNodes[nodeId].numLinks; i++){
			next = ConnectedNode(m_pathNodes[nodeId].firstLink + i);
			if(!m_pathNodes[next].bBetweenLevels &&
			   m_pathNodes[next].numLinks < 3)
				MarkRoadsBetweenLevelsNodeAndNeighbours(next);
		}
}

static bool
IsStrictlyInsideArea(const CVector &pos, const RoadArea &area)
{
	return IsBetween(pos.x, { area.x1, area.x2 }) &&
		   IsBetween(pos.y, { area.y1, area.y2 }) &&
		   IsBetween(pos.z, { area.z1, area.z2 });
}

void
CPathFind::MarkRoadsBetweenLevelsInArea(const RoadArea &area)
{
	int i;

	for(i = 0; i < m_numPathNodes; i++){
		CVector pos = m_pathNodes[i].GetPosition();
		if(IsStrictlyInsideArea(pos, { area.x1, area.x2, area.y1, area.y2, area.z1, area.z2 }))
			MarkRoadsBetweenLevelsNodeAndNeighbours(i);
	}
}

void
CPathFind::PedMarkRoadsBetweenLevelsInArea(const RoadArea &area)
{
	int i;

	for(i = m_numCarPathNodes; i < m_numPathNodes; i++){
		CVector pos = m_pathNodes[i].GetPosition();
		if(IsStrictlyInsideArea(pos, { area.x1, area.x2, area.y1, area.y2, area.z1, area.z2 }))
			MarkRoadsBetweenLevelsNodeAndNeighbours(i);
	}
}
