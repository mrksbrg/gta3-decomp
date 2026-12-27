#pragma once

// A point in the grid that is laid over a zone
struct GridPoint
{
	int x;
	int y;
	int z;
};

void FindBoundPointsAtX(int x, bool &done);
void FindBoundPointsAtY(int y, bool &done);
void FindBoundPointsAtZ(int z, bool &done);
