#pragma once

// There's a LOT of copy and paste in here. Maybe this could be refactored somehow
struct CFlightPath
{
	CPlaneNode *pathNodes;
	int numPathNodes;
	float totalLengthOfFlightPath;
};

void AdvancePathNode(const CFlightPath &path, float pathPosition, int &curPathNode, int &nextPathNode);
void AdvancePlane(CPlane *plane, const CFlightPath &path, float pathPosition, int &nextPathNode);
CVector FindPositionOnPath(const CFlightPath &path, int curPathNode, int nextPathNode, float pathPosition);
float FindPathPositionAhead(float pathPosition, float ahead, float totalLength);
