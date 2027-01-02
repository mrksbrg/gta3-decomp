// The old and the new functions that place the test points of a cull zone side by side: each of the six planes of random grids, the hardcoded points, and whole zones with random walls; all test points and their order compared
// missed: GrowRange: ` <= ` for ` < ` in `if(value < range.min) range.min = value;`, an equal value is written over itself
// missed: GrowRange: ` >= ` for ` > ` in `if(value > range.max) range.max = value;`, an equal value is written over itself
// missed: AddHardcodedPoints: ` <= ` for ` < ` in `for(int i = 0; i < ARRAY_SIZE(ExtraFudgePointsCoors); i++)`, it reads behind the table, and what stands there lies in none of these zones; the line is the old one
#include <cstdio>
#include <cstdint>
#include <cstdlib>
#include <cstring>
#include <vector>
typedef uint8_t uint8; typedef uint32_t uint32; typedef int32_t int32;
#define nil NULL
#define ARRAY_SIZE(array) (sizeof(array) / sizeof(array[0]))
#define Clamp(v, low, high) ((v)<(low) ? (low) : (v)>(high) ? (high) : (v))
uint32 sd=1; uint32 R(uint32 n){sd^=sd<<13;sd^=sd>>17;sd^=sd<<5;return (sd*2654435769u>>7)%n;}
struct CVector{float x,y,z;CVector(){} CVector(float a,float b,float c):x(a),y(b),z(c){}};
uint32 walls; // how many of 16 ways between two points of a grid have a wall
struct CCullZone{CVector position;float minx,maxx,miny,maxy,minz,maxz;
bool PointFallsWithinZone(CVector p,float r){return p.x>=minx-r&&p.x<=maxx+r&&p.y>=miny-r&&p.y<=maxy+r&&p.z>=minz-r&&p.z<=maxz+r;}
bool TestLine(CVector a,CVector b){int k[6]={(int)(a.x*8),(int)(a.y*8),(int)(a.z*8),(int)(b.x*8),(int)(b.y*8),(int)(b.z*8)};uint32 h=walls*77;for(int i=0;i<6;i++)h=(h^(uint32)k[i])*16777619u;return (h>>13)%16<walls;}};
struct GridPoint{int x;int y;int z;};
CVector ExtraFudgePointsCoors[] = {
	CVector(978.0f, -394.0f, 18.0f),
	CVector(1189.7f, -414.6f, 27.0f),
	CVector(978.8f, -391.0f, 19.0f),
	CVector(1199.0f, -502.3f, 28.0f),
	CVector(1037.0f, -391.9f, 18.4f),
	CVector(1140.0f, -608.7f, 16.0f),
	CVector(1051.0f, -26.0f, 11.0f),
	CVector(951.5f, -345.1f, 12.0f),
	CVector(958.2f, -394.6f, 16.0f),
	CVector(1036.5f, -390.0f, 15.2f),
	CVector(960.6f, -390.5f, 20.9f),
	CVector(1061.0f, -640.6f, 16.3f),
	CVector(1034.5f, -388.96f, 14.78f),
	CVector(1038.4f, -13.98f, 12.2f),
	CVector(1047.2f, -16.7f, 10.6f),
	CVector(1257.9f, -333.3f, 40.0f),
	CVector(885.6f, -424.9f, 17.0f),
	CVector(1127.5f, -795.8f, 17.7f),
	CVector(1133.0f, -716.0f, 19.0f),
	CVector(1125.0f, -694.0f, 18.5f),
	CVector(1125.0f, -670.0f, 16.3f),
	CVector(1051.6f, 36.3f, 17.9f),
	CVector(1054.6f, -11.4f, 15.0f),
	CVector(1058.9f, -278.0f, 15.0f),
	CVector(1059.4f, -261.0f, 10.9f),
	CVector(1051.5f, -638.5f, 16.5f),
	CVector(1058.2f, -643.4f, 15.5f),
	CVector(1058.2f, -643.4f, 18.0f),
	CVector(826.0f, -260.0f, 7.0f),
	CVector(826.0f, -260.0f, 11.0f),
	CVector(833.0f, -603.6f, 16.4f),
	CVector(833.0f, -603.6f, 20.0f),
	CVector(1002.0f, -318.5f, 10.5f),
	CVector(998.0f, -318.0f, 9.8f),
	CVector(1127.0f, -183.0f, 18.1f),
	CVector(1123.0f, -331.5f, 23.8f),
	CVector(1123.8f, -429.0f, 24.0f),
	CVector(1197.0f, -30.0f, 13.7f),
	CVector(1117.5f, -230.0f, 17.3f),
	CVector(1117.5f, -230.0f, 20.0f),
	CVector(1120.0f, -281.6f, 21.5f),
	CVector(1120.0f, -281.6f, 24.0f),
	CVector(1084.5f, -1022.7f, 17.0f),
	CVector(1071.5f, 5.4f, 4.6f),
	CVector(1177.2f, -215.7f, 27.6f),
	CVector(841.6f, -460.0f, 19.7f),
	CVector(874.8f, -456.6f, 16.6f),
	CVector(918.3f, -451.8f, 17.8f),
	CVector(844.0f, -495.7f, 16.7f),
	CVector(842.0f, -493.4f, 21.0f),
	CVector(1433.5f, -774.4f, 16.9f),
	CVector(1051.0f, -205.0f, 7.5f),
	CVector(885.5f, -425.6f, 15.6f),
	CVector(182.6f, -470.4f, 27.8f),
	CVector(132.5f, -930.2f, 29.0f),
	CVector(124.7f, -904.0f, 28.0f),
	CVector(-50.0f, -686.0f, 22.0f),
	CVector(-49.1f, -694.5f, 22.5f),
	CVector(1063.8f, -404.45f, 16.2f),
	CVector(1062.2f, -405.5f, 17.0f)
};
int32 NumTestPoints; int32 aTestPointsX[100]; int32 aTestPointsY[100]; int32 aTestPointsZ[100]; CVector aTestPoints[100];
int32 ElementsX, ElementsY, ElementsZ; float StepX, StepY, StepZ; int32 Memsize; uint8 *pMem;
#define MEM(x, y, z) pMem[((x)*ElementsY + (y))*ElementsZ + (z)]
#define FLAG_FREE 1
#define FLAG_PROCESSED 2
// What the step does not change, and the functions of ZoneCullBounds.cpp
static void
SetBoundPoint(int i, int x, int y, int z)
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
		SetBoundPoint(point, at.x, at.y, at.z);
	}
}

static void
NoteLargest(int value, int &largest, int point, const GridPoint &at)
{
	if(value > largest){
		largest = value;
		SetBoundPoint(point, at.x, at.y, at.z);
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

static void
AllocateTestGrid(CCullZone *zone)
{
	NumTestPoints = 0;
	ElementsX = (zone->maxx-zone->minx) < 1.0f ? 2 : (zone->maxx-zone->minx)+1.0f;
	ElementsY = (zone->maxy-zone->miny) < 1.0f ? 2 : (zone->maxy-zone->miny)+1.0f;
	ElementsZ = (zone->maxz-zone->minz) < 1.0f ? 2 : (zone->maxz-zone->minz)+1.0f;
	if(ElementsX > 32) ElementsX = 32;
	if(ElementsY > 32) ElementsY = 32;
	if(ElementsZ > 32) ElementsZ = 32;
	Memsize = ElementsX * ElementsY * ElementsZ;
	StepX = (zone->maxx-zone->minx)/(ElementsX-1);
	StepY = (zone->maxy-zone->miny)/(ElementsY-1);
	StepZ = (zone->maxz-zone->minz)/(ElementsZ-1);

	pMem = new uint8[Memsize];
	memset(pMem, 0, Memsize);
}

static void
RemovePoint(int j)
{
	for(int k = j; k < NumTestPoints-1; k++){
		aTestPointsX[k] = aTestPointsX[k+1];
		aTestPointsY[k] = aTestPointsY[k+1];
		aTestPointsZ[k] = aTestPointsZ[k+1];
	}
	NumTestPoints--;
}

static bool
IsSamePoint(int i, int j)
{
	return aTestPointsX[j] == aTestPointsX[i] &&
	       aTestPointsY[j] == aTestPointsY[i] &&
	       aTestPointsZ[j] == aTestPointsZ[i];
}

static void
RemoveDuplicatePoints(void)
{
	for(int i = 0; i < NumTestPoints; i++)
		for(int j = i+1; j < NumTestPoints; j++)
			if(IsSamePoint(i, j)){
				// get rid of [j]
				RemovePoint(j);
			}
}

static bool
IsNewPointReached(CCullZone *zone, const GridPoint &at, const CVector &from, const CVector &to)
{
	return !(MEM(at.x, at.y, at.z) & (FLAG_FREE | FLAG_PROCESSED)) &&
	       !zone->TestLine(from, to);
}

// A point of the grid next to another one, if it is still in the grid
struct NextGridPoint
{
	bool inside;
	int x;
	int y;
	int z;
};

static void
MarkIfReached(CCullZone *zone, const NextGridPoint &next, const CVector &from, const CVector &to)
{
	if(next.inside && IsNewPointReached(zone, { next.x, next.y, next.z }, from, to))
		MEM(next.x, next.y, next.z) |= FLAG_FREE;
}

static void
MarkNeighbours(CCullZone *zone, const GridPoint &at)
{
	float pX = at.x*StepX + zone->minx;
	float pY = at.y*StepY + zone->miny;
	float pZ = at.z*StepZ + zone->minz;

	MarkIfReached(zone, { at.x > 0, at.x-1, at.y, at.z }, CVector(pX, pY, pZ), CVector(pX-StepX, pY, pZ));
	MarkIfReached(zone, { at.x < ElementsX-1, at.x+1, at.y, at.z }, CVector(pX, pY, pZ), CVector(pX+StepX, pY, pZ));

	MarkIfReached(zone, { at.y > 0, at.x, at.y-1, at.z }, CVector(pX, pY, pZ), CVector(pX, pY-StepY, pZ));
	MarkIfReached(zone, { at.y < ElementsY-1, at.x, at.y+1, at.z }, CVector(pX, pY, pZ), CVector(pX, pY+StepY, pZ));

	MarkIfReached(zone, { at.z > 0, at.x, at.y, at.z-1 }, CVector(pX, pY, pZ), CVector(pX, pY, pZ-StepZ));
	MarkIfReached(zone, { at.z < ElementsZ-1, at.x, at.y, at.z+1 }, CVector(pX, pY, pZ), CVector(pX, pY, pZ+StepZ));
}

static void
MarkFreeColumn(CCullZone *zone, int x, int y, bool &notDoneYet)
{
	for(int z = 0; z < ElementsZ; z++){
		if(!(MEM(x, y, z) & FLAG_FREE) || MEM(x, y, z) & FLAG_PROCESSED)
			continue;

		MarkNeighbours(zone, { x, y, z });

		notDoneYet = true;
		MEM(x, y, z) |= FLAG_PROCESSED;
	}
}

static void
MarkFreePoints(CCullZone *zone)
{
	bool notDoneYet;
	do{
		notDoneYet = false;
		for(int x = 0; x < ElementsX; x++){
			for(int y = 0; y < ElementsY; y++){
				MarkFreeColumn(zone, x, y, notDoneYet);
			}
		}
	}while(notDoneYet);
}
namespace Old {
struct CCullZone : ::CCullZone{void FindTestPoints();};
int32 MinValX, MaxValX;
int32 MinValY, MaxValY;
int32 MinValZ, MaxValZ;
int32 Point1, Point2;
int32 NewPointX, NewPointY, NewPointZ;

static void
SetTestPoint(int i, int x, int y, int z)
{
	aTestPointsX[i] = x;
	aTestPointsY[i] = y;
	aTestPointsZ[i] = z;
}

static void
AddHardcodedPoints(CCullZone *zone)
{
	for(int i = 0; i < ARRAY_SIZE(ExtraFudgePointsCoors); i++)
		if(zone->PointFallsWithinZone(ExtraFudgePointsCoors[i], 0.0f)){
			int x = ElementsX * (ExtraFudgePointsCoors[i].x-zone->minx)/(zone->maxx-zone->minx);
			int y = ElementsY * (ExtraFudgePointsCoors[i].y-zone->miny)/(zone->maxy-zone->miny);
			int z = ElementsZ * (ExtraFudgePointsCoors[i].z-zone->minz)/(zone->maxz-zone->minz);
			if(MEM(x, y, z) & FLAG_FREE){
				SetTestPoint(NumTestPoints, x, y, z);
				NumTestPoints++;
			}
		}
}

static void
GrowBoundsYZ(int y, int z)
{
	if(y < MinValY) MinValY = y;
	if(z < MinValZ) MinValZ = z;
	if(y > MaxValY) MaxValY = y;
	if(z > MaxValZ) MaxValZ = z;
}

static void
AddPointIfFree(int x, int y, int z)
{
	if(MEM(x, y, z) & FLAG_FREE){
		SetTestPoint(NumTestPoints, x, y, z);
		NumTestPoints++;
	}
}

static void
PickPointAtX(int x)
{
	NewPointY = (Point1 + 0.5f)*(MaxValY - MinValY)*0.5f + MinValY;
	NewPointZ = (Point2 + 0.5f)*(MaxValZ - MinValZ)*0.5f + MinValZ;
	AddPointIfFree(x, NewPointY, NewPointZ);
}

static void
PickPointsAtX(int x)
{
	for(Point1 = 0; Point1 < 2; Point1++)
		for(Point2 = 0; Point2 < 2; Point2++)
			PickPointAtX(x);
}

static void
ResetBoundsYZ(void)
{
	MinValY = 999999;
	MinValZ = 999999;
	MaxValY = 0;
	MaxValZ = 0;
}

static void
FindBoundsAtX(int x)
{
	int y, z;

	for(y = 0; y < ElementsY; y++)
		for(z = 0; z < ElementsZ; z++)
			if(MEM(x, y, z) & FLAG_FREE){
				GrowBoundsYZ(y, z);
			}
}

static void
AddTestPointsAtX(int x)
{
	ResetBoundsYZ();
	FindBoundsAtX(x);
	// pick 4 points in the found bounds and add new test points
	if(MaxValY != 0 && MaxValZ != 0)
		PickPointsAtX(x);
}

static void
GrowBoundsXZ(int x, int z)
{
	if(x < MinValX) MinValX = x;
	if(z < MinValZ) MinValZ = z;
	if(x > MaxValX) MaxValX = x;
	if(z > MaxValZ) MaxValZ = z;
}

static void
PickPointAtY(int y)
{
	NewPointX = (Point1 + 0.5f)*(MaxValX - MinValX)*0.5f + MinValX;
	NewPointZ = (Point2 + 0.5f)*(MaxValZ - MinValZ)*0.5f + MinValZ;
	AddPointIfFree(NewPointX, y, NewPointZ);
}

static void
PickPointsAtY(int y)
{
	for(Point1 = 0; Point1 < 2; Point1++)
		for(Point2 = 0; Point2 < 2; Point2++)
			PickPointAtY(y);
}

static void
ResetBoundsXZ(void)
{
	MinValX = 999999;
	MinValZ = 999999;
	MaxValX = 0;
	MaxValZ = 0;
}

static void
AddTestPointsAtY(int y)
{
	int x, z;

	ResetBoundsXZ();
	for(x = 0; x < ElementsX; x++)
		for(z = 0; z < ElementsZ; z++)
			if(MEM(x, y, z) & FLAG_FREE){
				GrowBoundsXZ(x, z);
			}
	// pick 4 points in the found bounds and add new test points
	if(MaxValX != 0 && MaxValZ != 0)
		PickPointsAtY(y);
}

static void
GrowBoundsXY(int x, int y)
{
	if(x < MinValX) MinValX = x;
	if(y < MinValY) MinValY = y;
	if(x > MaxValX) MaxValX = x;
	if(y > MaxValY) MaxValY = y;
}

static void
PickPointAtZ(int z)
{
	NewPointX = (Point1 + 0.5f)*(MaxValX - MinValX)*0.5f + MinValX;
	NewPointY = (Point2 + 0.5f)*(MaxValY - MinValY)*0.5f + MinValY;
	AddPointIfFree(NewPointX, NewPointY, z);
}

static void
PickPointsAtZ(int z)
{
	for(Point1 = 0; Point1 < 2; Point1++)
		for(Point2 = 0; Point2 < 2; Point2++)
			PickPointAtZ(z);
}

static void
ResetBoundsXY(void)
{
	MinValX = 999999;
	MinValY = 999999;
	MaxValX = 0;
	MaxValY = 0;
}

static void
AddTestPointsAtZ(int z)
{
	int x, y;

	ResetBoundsXY();
	for(x = 0; x < ElementsX; x++)
		for(y = 0; y < ElementsY; y++)
			if(MEM(x, y, z) & FLAG_FREE){
				GrowBoundsXY(x, y);
			}
	// pick 4 points in the found bounds and add new test points
	if(MaxValX != 0 && MaxValY != 0)
		PickPointsAtZ(z);
}

void
CCullZone::FindTestPoints()
{
	static int CZNumber;

	AllocateTestGrid(this);

	// indices of center
	int x = ElementsX * (position.x-minx)/(maxx-minx);
	x = Clamp(x, 0, ElementsX-1);
	int y = ElementsY * (position.y-miny)/(maxy-miny);
	y = Clamp(y, 0, ElementsY-1);
	int z = ElementsZ * (position.z-minz)/(maxz-minz);
	z = Clamp(z, 0, ElementsZ-1);

	// Mark which test points inside the zone are not occupied by buildings.
	// To do this, mark the start point as free and do a food fill.

	// NB: we just assume the start position is free here!
	MEM(x, y, z) |= FLAG_FREE;
	SetTestPoint(NumTestPoints, x, y, z);
	NumTestPoints++;

	MarkFreePoints(this);

	bool done;

	// Find bound planes of free space

	// increase x, bounds in y and z
	x = 0;
	do{
		FindBoundPointsAtX(x, done);
		x++;
	}while(!done);
	NumTestPoints += 4;

	// decrease x, bounds in y and z
	x = ElementsX-1;
	do{
		FindBoundPointsAtX(x, done);
		x--;
	}while(!done);
	NumTestPoints += 4;

	// increase y, bounds in x and z
	y = 0;
	do{
		FindBoundPointsAtY(y, done);
		y++;
	}while(!done);
	NumTestPoints += 4;

	// decrease y, bounds in x and z
	y = ElementsY-1;
	do{
		FindBoundPointsAtY(y, done);
		y--;
	}while(!done);
	NumTestPoints += 4;

	// increase z, bounds in x and y
	z = 0;
	do{
		FindBoundPointsAtZ(z, done);
		z++;
	}while(!done);
	NumTestPoints += 4;

	// decrease z, bounds in x and y
	z = ElementsZ-1;
	do{
		FindBoundPointsAtZ(z, done);
		z--;
	}while(!done);
	NumTestPoints += 4;

	// divide the axis aligned bounding planes into 4 and place some test points

	// x = 0 plane
	AddTestPointsAtX(0);

	// x = ElementsX-1 plane
	AddTestPointsAtX(ElementsX-1);

	// y = 0 plane
	AddTestPointsAtY(0);

	// y = ElementsY-1 plane
	AddTestPointsAtY(ElementsY-1);

	// z = 0 plane
	AddTestPointsAtZ(0);

	// z = ElementsZ-1 plane
	AddTestPointsAtZ(ElementsZ-1);

	// add some hardcoded test points
	AddHardcodedPoints(this);

	// remove duplicate points
	RemoveDuplicatePoints();

	// convert points to floating point
	for(int i = 0; i < NumTestPoints; i++){
		aTestPoints[i].x = aTestPointsX[i]*StepX + minx;
		aTestPoints[i].y = aTestPointsY[i]*StepY + miny;
		aTestPoints[i].z = aTestPointsZ[i]*StepZ + minz;
	}

	CZNumber++;

	delete[] pMem;
	pMem = nil;
}
}
// END OF OLD
namespace New {
struct CCullZone : ::CCullZone{void FindTestPoints();};
static void
AddTestPoint(const GridPoint &at)
{
	aTestPointsX[NumTestPoints] = at.x;
	aTestPointsY[NumTestPoints] = at.y;
	aTestPointsZ[NumTestPoints] = at.z;
	NumTestPoints++;
}

static void
AddHardcodedPoints(CCullZone *zone)
{
	for(int i = 0; i < ARRAY_SIZE(ExtraFudgePointsCoors); i++)
		if(zone->PointFallsWithinZone(ExtraFudgePointsCoors[i], 0.0f)){
			int x = ElementsX * (ExtraFudgePointsCoors[i].x-zone->minx)/(zone->maxx-zone->minx);
			int y = ElementsY * (ExtraFudgePointsCoors[i].y-zone->miny)/(zone->maxy-zone->miny);
			int z = ElementsZ * (ExtraFudgePointsCoors[i].z-zone->minz)/(zone->maxz-zone->minz);
			if(MEM(x, y, z) & FLAG_FREE)
				AddTestPoint({ x, y, z });
		}
}

enum GridAxis
{
	GRID_AXIS_X,
	GRID_AXIS_Y,
	GRID_AXIS_Z
};

// All points of the grid that have the same value along one axis
struct GridPlane
{
	GridAxis axis;
	int at;
};

struct GridRange
{
	int min;
	int max;
};

static GridPoint
PointInPlane(const GridPlane &plane, int a, int b)
{
	switch(plane.axis){
	case GRID_AXIS_X: return { plane.at, a, b };
	case GRID_AXIS_Y: return { a, plane.at, b };
	default: return { a, b, plane.at };
	}
}

static void
GrowRange(GridRange &range, int value)
{
	if(value < range.min) range.min = value;
	if(value > range.max) range.max = value;
}

static void
FindFreeRanges(const GridPlane &plane, GridRange &rangeA, GridRange &rangeB)
{
	int numA = plane.axis == GRID_AXIS_X ? ElementsY : ElementsX;
	int numB = plane.axis == GRID_AXIS_Z ? ElementsY : ElementsZ;

	for(int a = 0; a < numA; a++)
		for(int b = 0; b < numB; b++){
			GridPoint at = PointInPlane(plane, a, b);
			if(MEM(at.x, at.y, at.z) & FLAG_FREE){
				GrowRange(rangeA, a);
				GrowRange(rangeB, b);
			}
		}
}

static int
MiddleOfHalf(const GridRange &range, int half)
{
	return (half + 0.5f)*(range.max - range.min)*0.5f + range.min;
}

static void
AddPointIfFree(const GridPoint &at)
{
	if(MEM(at.x, at.y, at.z) & FLAG_FREE)
		AddTestPoint(at);
}

static void
AddTestPointsInPlane(const GridPlane &plane)
{
	GridRange rangeA = { 999999, 0 };
	GridRange rangeB = { 999999, 0 };
	FindFreeRanges(plane, rangeA, rangeB);
	// pick 4 points in the found bounds and add new test points
	if(rangeA.max != 0 && rangeB.max != 0)
		for(int i = 0; i < 2; i++)
			for(int j = 0; j < 2; j++)
				AddPointIfFree(PointInPlane(plane, MiddleOfHalf(rangeA, i), MiddleOfHalf(rangeB, j)));
}

void
CCullZone::FindTestPoints()
{
	static int CZNumber;

	AllocateTestGrid(this);

	// indices of center
	int x = ElementsX * (position.x-minx)/(maxx-minx);
	x = Clamp(x, 0, ElementsX-1);
	int y = ElementsY * (position.y-miny)/(maxy-miny);
	y = Clamp(y, 0, ElementsY-1);
	int z = ElementsZ * (position.z-minz)/(maxz-minz);
	z = Clamp(z, 0, ElementsZ-1);

	// Mark which test points inside the zone are not occupied by buildings.
	// To do this, mark the start point as free and do a food fill.

	// NB: we just assume the start position is free here!
	MEM(x, y, z) |= FLAG_FREE;
	AddTestPoint({ x, y, z });

	MarkFreePoints(this);

	bool done;

	// Find bound planes of free space

	// increase x, bounds in y and z
	x = 0;
	do{
		FindBoundPointsAtX(x, done);
		x++;
	}while(!done);
	NumTestPoints += 4;

	// decrease x, bounds in y and z
	x = ElementsX-1;
	do{
		FindBoundPointsAtX(x, done);
		x--;
	}while(!done);
	NumTestPoints += 4;

	// increase y, bounds in x and z
	y = 0;
	do{
		FindBoundPointsAtY(y, done);
		y++;
	}while(!done);
	NumTestPoints += 4;

	// decrease y, bounds in x and z
	y = ElementsY-1;
	do{
		FindBoundPointsAtY(y, done);
		y--;
	}while(!done);
	NumTestPoints += 4;

	// increase z, bounds in x and y
	z = 0;
	do{
		FindBoundPointsAtZ(z, done);
		z++;
	}while(!done);
	NumTestPoints += 4;

	// decrease z, bounds in x and y
	z = ElementsZ-1;
	do{
		FindBoundPointsAtZ(z, done);
		z--;
	}while(!done);
	NumTestPoints += 4;

	// divide the axis aligned bounding planes into 4 and place some test points

	// x = 0 plane
	AddTestPointsInPlane({ GRID_AXIS_X, 0 });

	// x = ElementsX-1 plane
	AddTestPointsInPlane({ GRID_AXIS_X, ElementsX-1 });

	// y = 0 plane
	AddTestPointsInPlane({ GRID_AXIS_Y, 0 });

	// y = ElementsY-1 plane
	AddTestPointsInPlane({ GRID_AXIS_Y, ElementsY-1 });

	// z = 0 plane
	AddTestPointsInPlane({ GRID_AXIS_Z, 0 });

	// z = ElementsZ-1 plane
	AddTestPointsInPlane({ GRID_AXIS_Z, ElementsZ-1 });

	// add some hardcoded test points
	AddHardcodedPoints(this);

	// remove duplicate points
	RemoveDuplicatePoints();

	// convert points to floating point
	for(int i = 0; i < NumTestPoints; i++){
		aTestPoints[i].x = aTestPointsX[i]*StepX + minx;
		aTestPoints[i].y = aTestPointsY[i]*StepY + miny;
		aTestPoints[i].z = aTestPointsZ[i]*StepZ + minz;
	}

	CZNumber++;

	delete[] pMem;
	pMem = nil;
}
}
// END OF NEW

typedef std::vector<int32> V;
void begin(int n){NumTestPoints=n;memset(aTestPointsX,0,sizeof aTestPointsX);memset(aTestPointsY,0,sizeof aTestPointsY);memset(aTestPointsZ,0,sizeof aTestPointsZ);memset((void*)aTestPoints,0,sizeof aTestPoints);}
V all(){V v;v.push_back(NumTestPoints);for(int i=0;i<100;i++){v.push_back(aTestPointsX[i]);v.push_back(aTestPointsY[i]);v.push_back(aTestPointsZ[i]);int32 u[3];memcpy(u,&aTestPoints[i],12);v.insert(v.end(),u,u+3);}return v;}
void oldPlane(int p){if(p==0)Old::AddTestPointsAtX(0);if(p==1)Old::AddTestPointsAtX(ElementsX-1);if(p==2)Old::AddTestPointsAtY(0);if(p==3)Old::AddTestPointsAtY(ElementsY-1);if(p==4)Old::AddTestPointsAtZ(0);if(p==5)Old::AddTestPointsAtZ(ElementsZ-1);}
void newPlane(int p){New::GridPlane q[6]={{New::GRID_AXIS_X,0},{New::GRID_AXIS_X,ElementsX-1},{New::GRID_AXIS_Y,0},{New::GRID_AXIS_Y,ElementsY-1},{New::GRID_AXIS_Z,0},{New::GRID_AXIS_Z,ElementsZ-1}};New::AddTestPointsInPlane(q[p]);}
template<class Z>Z zone(const float*b){Z z;z.minx=b[0];z.maxx=b[1];z.miny=b[2];z.maxy=b[3];z.minz=b[4];z.maxz=b[5];z.position=CVector(b[6],b[7],b[8]);return z;}
int main(){const int n=60000,m=6000;
for(int k=0;k<n;k++){ElementsX=2+R(k%9?7:31);ElementsY=2+R(k%9?7:31);ElementsZ=2+R(k%9?7:31);Memsize=ElementsX*ElementsY*ElementsZ;std::vector<uint8> mem(Memsize);uint32 full=R(17);for(int i=0;i<Memsize;i++)mem[i]=(R(16)<full?1:0)|(R(2)?2:0);pMem=&mem[0];
int p=k%6,s=R(40);begin(s);oldPlane(p);V a=all();begin(s);newPlane(p);if(a!=all()){printf("differs: plane %d\n",k);return 1;}}
for(int k=0;k<m;k++){float b[9];CVector c=k%3?CVector((float)R(4000)-2000,(float)R(4000)-2000,(float)R(100)):ExtraFudgePointsCoors[R(ARRAY_SIZE(ExtraFudgePointsCoors))];float q[3]={c.x,c.y,c.z};
for(int i=0;i<3;i++){float w=k%11==i?0.5f:3.0f+R(k%5?60:400)/8.0f;b[2*i]=q[i]-w*(1+R(6))/8.0f-0.01f;b[2*i+1]=b[2*i]+w;b[6+i]=b[2*i]+w*R(9)/8.0f;}
walls=R(17);begin(0);Old::CCullZone o=zone<Old::CCullZone>(b);o.FindTestPoints();V a=all();begin(0);New::CCullZone w=zone<New::CCullZone>(b);w.FindTestPoints();if(a!=all()){printf("differs: zone %d\n",k);return 1;}}
printf("same: %d planes and %d zones\n",n,m);}
