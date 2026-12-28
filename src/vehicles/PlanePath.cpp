#include "common.h"

#include "Plane.h"
#include "PlanePath.h"

// returns where the part of the path that begins at curPathNode ends
static float
FindNextPathNode(const CFlightPath &path, int curPathNode, int &nextTrackNode)
{
	float pos2;
	nextTrackNode = curPathNode + 1;
	if(nextTrackNode < path.numPathNodes)
		pos2 = path.pathNodes[nextTrackNode].t;
	else{
		nextTrackNode = 0;
		pos2 = path.totalLengthOfFlightPath;
	}
	return pos2;
}

static CVector
InterpolateNodes(const CPlaneNode &node, const CPlaneNode &nextNode, float pathPosition, float dist)
{
	float f = (pathPosition - node.t)/dist;
	return (1.0f - f)*node.p + f*nextNode.p;
}

// Finds the part of the path that a position lies on
void
AdvancePathNode(const CFlightPath &path, float pathPosition, int &curPathNode, int &nextPathNode)
{
	float pos1, pos2;
	pos1 = path.pathNodes[curPathNode].t;
	pos2 = FindNextPathNode(path, curPathNode, nextPathNode);
	while(pathPosition < pos1 || pathPosition > pos2){
		curPathNode = (curPathNode+1) % path.numPathNodes;
		pos1 = path.pathNodes[curPathNode].t;
		pos2 = FindNextPathNode(path, curPathNode, nextPathNode);
	}
}

// Finds the part of the path that the tail of the plane is on
void
AdvancePlane(CPlane *plane, const CFlightPath &path, float pathPosition, int &nextPathNode)
{
	float pos1, pos2;
	pos1 = path.pathNodes[plane->m_nCurPathNode].t;
	pos2 = FindNextPathNode(path, plane->m_nCurPathNode, nextPathNode);
	while(pathPosition < pos1 || pathPosition > pos2){
		plane->m_nCurPathNode = (plane->m_nCurPathNode+1) % path.numPathNodes;
		pos1 = path.pathNodes[plane->m_nCurPathNode].t;
		pos2 = FindNextPathNode(path, plane->m_nCurPathNode, nextPathNode);
	}
}

CVector
FindPositionOnPath(const CFlightPath &path, int curPathNode, int nextPathNode, float pathPosition)
{
	float dist = path.pathNodes[nextPathNode].t - path.pathNodes[curPathNode].t;
	if(dist < 0.0f)
		dist += path.totalLengthOfFlightPath;
	return InterpolateNodes(path.pathNodes[curPathNode], path.pathNodes[nextPathNode], pathPosition, dist);
}

float
FindPathPositionAhead(float pathPosition, float ahead, float totalLength)
{
	float pathPositionAhead = pathPosition + ahead;
	if(pathPositionAhead > totalLength)
		pathPositionAhead -= totalLength;
	return pathPositionAhead;
}
