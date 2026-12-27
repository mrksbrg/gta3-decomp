#pragma once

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

void FinishCarPaths(CPathFind *paths, uint8 type);
void AddRoadEnd(CPathFind *paths, uint8 type, CTempNode *tempnodes, const RoadEnd &end);
