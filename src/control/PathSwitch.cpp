#include "common.h"
#include "General.h"
#include "FileMgr.h"	// only needed for empty function
#include "Camera.h"
#include "Vehicle.h"
#include "World.h"
#include "Lines.h"	// for debug
#include "PathFind.h"

static bool
IsBetween(float x, float min, float max)
{
	return min < x && x < max;
}

void
CPathFind::SetLinksBridgeLights(const BridgeArea &area, bool enable)
{
	int i;
	for(i = 0; i < m_numCarPathLinks; i++){
		CVector2D pos = m_carPathLinks[i].GetPosition();
		if(IsBetween(pos.x, area.x1, area.x2) &&
		   IsBetween(pos.y, area.y1, area.y2))
			m_carPathLinks[i].bBridgeLights = enable;
	}
}

static bool
IsSimpleNodeToSwitch(CPathFind *paths, bool disable, int next)
{
	return paths->m_pathNodes[next].bDisabled != disable &&
		paths->m_pathNodes[next].numLinks < 3;
}

void
CPathFind::SwitchOffNodeAndNeighbours(int32 nodeId, bool disable)
{
	int i, next;

	m_pathNodes[nodeId].bDisabled = disable;
	if(m_pathNodes[nodeId].numLinks < 3)
		for(i = 0; i < m_pathNodes[nodeId].numLinks; i++){
			next = ConnectedNode(m_pathNodes[nodeId].firstLink + i);
			if(IsSimpleNodeToSwitch(this, disable, next))
				SwitchOffNodeAndNeighbours(next, disable);
		}
}

static bool
IsInRange(float x, float min, float max)
{
	return min <= x && x <= max;
}

static bool
IsInArea(const CVector &pos, float x1, float x2, float y1, float y2, float z1, float z2)
{
	return IsInRange(pos.x, x1, x2) &&
		   IsInRange(pos.y, y1, y2) &&
		   IsInRange(pos.z, z1, z2);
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

static void
SwitchNodeInArea(CPathFind *paths, int i, const SwitchedArea &area, bool disable)
{
	CVector pos = paths->m_pathNodes[i].GetPosition();
	if(IsInArea(pos, area.x1, area.x2, area.y1, area.y2, area.z1, area.z2) &&
		disable != paths->m_pathNodes[i].bDisabled)
		paths->SwitchOffNodeAndNeighbours(i, disable);
}

void
CPathFind::SwitchRoadsOffInArea(float x1, float x2, float y1, float y2, float z1, float z2, bool disable)
{
	int i;

	for(i = 0; i < m_numCarPathNodes; i++){
		SwitchNodeInArea(this, i, { x1, x2, y1, y2, z1, z2 }, disable);
	}
}

void
CPathFind::SwitchPedRoadsOffInArea(float x1, float x2, float y1, float y2, float z1, float z2, bool disable)
{
	int i;

	for(i = m_numCarPathNodes; i < m_numPathNodes; i++){
		SwitchNodeInArea(this, i, { x1, x2, y1, y2, z1, z2 }, disable);
	}
}

static bool
IsOutside(float x, float length)
{
	return x < 0.0f || x > length;
}

static void
SortHeights(float &z1, float &z2)
{
	if(z1 > z2){
		float tmp = z2;
		z2 = z1;
		z1 = tmp;
	}
}

static void
LimitAngleToFullTurn(float &angle)
{
	while(angle < 0.0f) angle += TWOPI;
	while(angle > TWOPI) angle -= TWOPI;
}

static void
FindNodesOfType(CPathFind *paths, uint8 type, int &firstNode, int &lastNode)
{
	// this is NOT PATH_CAR
	if(type != 0){
		firstNode = 0;
		lastNode = paths->m_numCarPathNodes;
	}else{
		firstNode = paths->m_numCarPathNodes;
		lastNode = paths->m_numPathNodes;
	}
}

static bool
IsAboveOrBelow(const CVector &pos, float z1, float z2)
{
	return pos.z < z1 || pos.z > z2;
}

static void
SwitchNodeIfNeeded(CPathFind *paths, int i, bool disable)
{
	if(paths->m_pathNodes[i].bDisabled != disable)
		paths->SwitchOffNodeAndNeighbours(i, disable);
}

void
CPathFind::SwitchRoadsInAngledArea(float x1, float y1, float z1, float x2, float y2, float z2, float length, uint8 type, uint8 mode)
{
	int i;
	int firstNode, lastNode;

	FindNodesOfType(this, type, firstNode, lastNode);

	SortHeights(z1, z2);

	// angle of vector from p2 to p1
	float angle = CGeneral::GetRadianAngleBetweenPoints(x1, y1, x2, y2) + HALFPI;
	LimitAngleToFullTurn(angle);
	// vector from p1 to p2
	CVector2D v12(x2 - x1, y2 - y1);
	float len12 = v12.Magnitude();
	v12 /= len12;

	// vector from p2 to new point p3
	CVector2D v23(Sin(angle)*length, -(Cos(angle)*length));
	v23 /= v23.Magnitude();	// obivously just 'length' but whatever

	bool disable = mode == SWITCH_OFF;
	for(i = firstNode; i < lastNode; i++){
		CVector pos = m_pathNodes[i].GetPosition();
		if(IsAboveOrBelow(pos, z1, z2))
			continue;
		CVector2D d(pos.x - x1, pos.y - y1);
		float dot = DotProduct2D(d, v12);
		if(IsOutside(dot, len12))
			continue;
		dot = DotProduct2D(d, v23);
		if(IsOutside(dot, length))
			continue;
		SwitchNodeIfNeeded(this, i, disable);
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
IsStrictlyInsideArea(const CVector &pos, float x1, float x2, float y1, float y2, float z1, float z2)
{
	return IsBetween(pos.x, x1, x2) &&
		   IsBetween(pos.y, y1, y2) &&
		   IsBetween(pos.z, z1, z2);
}

void
CPathFind::MarkRoadsBetweenLevelsInArea(float x1, float x2, float y1, float y2, float z1, float z2)
{
	int i;

	for(i = 0; i < m_numPathNodes; i++){
		CVector pos = m_pathNodes[i].GetPosition();
		if(IsStrictlyInsideArea(pos, x1, x2, y1, y2, z1, z2))
			MarkRoadsBetweenLevelsNodeAndNeighbours(i);
	}
}

void
CPathFind::PedMarkRoadsBetweenLevelsInArea(float x1, float x2, float y1, float y2, float z1, float z2)
{
	int i;

	for(i = m_numCarPathNodes; i < m_numPathNodes; i++){
		CVector pos = m_pathNodes[i].GetPosition();
		if(IsStrictlyInsideArea(pos, x1, x2, y1, y2, z1, z2))
			MarkRoadsBetweenLevelsNodeAndNeighbours(i);
	}
}
