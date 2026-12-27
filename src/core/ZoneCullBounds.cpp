#include "common.h"

#include "ZoneCullBounds.h"

extern int32 NumTestPoints;
extern int32 aTestPointsX[100];
extern int32 aTestPointsY[100];
extern int32 aTestPointsZ[100];
extern int32 ElementsX, ElementsY, ElementsZ;
extern uint8 *pMem;
#define MEM(x, y, z) pMem[((x)*ElementsY + (y))*ElementsZ + (z)]
#define FLAG_FREE 1

static void
SetTestPoint(int i, int x, int y, int z)
{
	aTestPointsX[i] = x;
	aTestPointsY[i] = y;
	aTestPointsZ[i] = z;
}

static void
NoteSmallest(int value, int &smallest, int point, const GridPoint &at)
{
	if(value < smallest){
		smallest = value;
		SetTestPoint(point, at.x, at.y, at.z);
	}
}

static void
NoteLargest(int value, int &largest, int point, const GridPoint &at)
{
	if(value > largest){
		largest = value;
		SetTestPoint(point, at.x, at.y, at.z);
	}
}

void
FindBoundPointsAtX(int x, bool &done)
{
	done = false;
	int minA = 10000;
	int minB = 10000;
	int maxA = -10000;
	int maxB = -10000;
	for(int y = 0; y < ElementsY; y++)
		for(int z = 0; z < ElementsZ; z++){
			if(!(MEM(x, y, z) & FLAG_FREE))
				continue;
			NoteSmallest(y + z, minA, NumTestPoints, { x, y, z });
			NoteLargest(y + z, maxA, NumTestPoints+1, { x, y, z });
			NoteSmallest(y - z, minB, NumTestPoints+2, { x, y, z });
			NoteLargest(y - z, maxB, NumTestPoints+3, { x, y, z });
			done = true;
		}
}

void
FindBoundPointsAtY(int y, bool &done)
{
	done = false;
	int minA = 10000;
	int minB = 10000;
	int maxA = -10000;
	int maxB = -10000;
	for(int x = 0; x < ElementsX; x++)
		for(int z = 0; z < ElementsZ; z++){
			if(!(MEM(x, y, z) & FLAG_FREE))
				continue;
			NoteSmallest(x + z, minA, NumTestPoints, { x, y, z });
			NoteLargest(x + z, maxA, NumTestPoints+1, { x, y, z });
			NoteSmallest(x - z, minB, NumTestPoints+2, { x, y, z });
			NoteLargest(x - z, maxB, NumTestPoints+3, { x, y, z });
			done = true;
		}
}

void
FindBoundPointsAtZ(int z, bool &done)
{
	done = false;
	int minA = 10000;
	int minB = 10000;
	int maxA = -10000;
	int maxB = -10000;
	for(int x = 0; x < ElementsX; x++)
		for(int y = 0; y < ElementsY; y++)
			if(MEM(x, y, z) & FLAG_FREE){
				NoteSmallest(x + y, minA, NumTestPoints, { x, y, z });
				NoteLargest(x + y, maxA, NumTestPoints+1, { x, y, z });
				NoteSmallest(x - y, minB, NumTestPoints+2, { x, y, z });
				NoteLargest(x - y, maxB, NumTestPoints+3, { x, y, z });
				done = true;
			}
}
