#include "common.h"

#include "General.h"
#include "Building.h"
#include "Treadable.h"
#include "Train.h"
#include "Pools.h"
#include "Timer.h"
#include "Camera.h"
#include "World.h"
#include "FileMgr.h"
#include "ZoneCull.h"
#include "Zones.h"

#include "Debug.h"
#include "Renderer.h"

extern int32 NumTestPoints;
extern CVector aTestPoints[100];

static void
AddExtraHeight(float extraDist, float boundMinZ, float &boundMaxZ)
{
	if(boundMaxZ-boundMinZ + extraDist < 0.5f)
		boundMaxZ = boundMinZ + 0.5f;
	else
		boundMaxZ += extraDist;
}

// One corner of the box around an entity, and its three edges from there
struct BoxOfEntity
{
	CVector vecMin;
	CVector dirx;
	CVector diry;
	CVector dirz;
};

static bool
IsColumnInsideZone(CCullZone *zone, const CVector &posY, const CVector &dirz)
{
	int z;
	for(z = 0; z < 9; z++){
 				CVector posZ = posY + z/8.0f*dirz;
		if(zone->PointFallsWithinZone(posZ, 2.0f))
			return true;
	}
	return false;
}

static bool
IsBoxInsideZone(CCullZone *zone, const BoxOfEntity &box)
{
	int x, y;
	for(x = 0; x < 9; x++){
		CVector posX = box.vecMin + x/8.0f*box.dirx;
		for(y = 0; y < 9; y++){
			CVector posY = posX + y/8.0f*box.diry;
			if(IsColumnInsideZone(zone, posY, box.dirz))
				return true;
		}
	}
	return false;
}

// The points on the box that are looked at
struct GridOnBox
{
	int numX;
	int numY;
	int numZ;
	float stepX;
	float stepY;
	float stepZ;
};

// From where the box is looked at; dot says which of two opposite faces is the near one
struct ViewOfBox
{
	CVector testPoint;
	CEntity *entity;
	float dot;
};

// Points in a row on two opposite faces of the box
struct RowOnFace
{
	int first;
	CVector pMin;
	CVector pMax;
	float step;
	CVector dir;
};

static bool
IsPointInRowVisible(const ViewOfBox &view, const RowOnFace &row, int i)
{
	if(view.dot > 0.0f)
		return CCullZone::DoThoroughLineTest(view.testPoint, row.pMin + i*row.step*row.dir, view.entity);
	return CCullZone::DoThoroughLineTest(view.testPoint, row.pMax + i*row.step*row.dir, view.entity);
}

static bool
IsRowVisible(const ViewOfBox &view, const RowOnFace &row, int end)
{
	for(int i = row.first; i < end; i++)
		if(IsPointInRowVisible(view, row, i))
			return true;
	return false;
}

// Rows of points on two opposite faces of the box, and the points in each row
struct FaceOfBox
{
	int first;
	int end;
	float step;
	CVector along;
	CVector across;
	int firstInRow;
	int endOfRow;
	float stepInRow;
	CVector alongRow;
};

static bool
IsFaceVisible(const ViewOfBox &view, const CVector &vecMin, const FaceOfBox &face)
{
	int i;
	for(i = face.first; i < face.end; i++){
		CVector pMin = vecMin + i*face.step*face.along;
		CVector pMax = vecMin + i*face.step*face.along + face.across;
		if(IsRowVisible(view, { face.firstInRow, pMin, pMax, face.stepInRow, face.alongRow }, face.endOfRow))
			return true;
	}
	return false;
}

static bool
IsFaceXYVisible(const ViewOfBox &view, const BoxOfEntity &box, const GridOnBox &grid)
{
	return IsFaceVisible(view, box.vecMin, { 0, grid.numX, grid.stepX, box.dirx, box.dirz, 0, grid.numY, grid.stepY, box.diry });
}

static bool
IsFaceXZVisible(const ViewOfBox &view, const BoxOfEntity &box, const GridOnBox &grid)
{
	int x;
	for(x = 0; x < grid.numX; x++){
		CVector pMinY = box.vecMin + x*grid.stepX*box.dirx;
		CVector pMaxY = box.vecMin + x*grid.stepX*box.dirx + box.diry;
		if(IsRowVisible(view, { 1, pMinY, pMaxY, grid.stepZ, box.dirz }, grid.numZ-1))	// edge cases already handled
			return true;
	}
	return false;
}

static bool
IsFaceYZVisible(const ViewOfBox &view, const BoxOfEntity &box, const GridOnBox &grid)
{
	int y;
	for(y = 1; y < grid.numY-1; y++){	// edge cases already handled
		CVector pMinX = box.vecMin + y*grid.stepY*box.diry;
		CVector pMaxX = box.vecMin + y*grid.stepY*box.diry + box.dirx;
		if(IsRowVisible(view, { 1, pMinX, pMaxX, grid.stepZ, box.dirz }, grid.numZ-1))	// edge cases already handled
			return true;
	}
	return false;
}

bool
CCullZone::TestEntityVisibilityFromCullZone(CEntity *entity, float extraDist, CEntity *LODentity)
{
	CColModel *colmodel = entity->GetColModel();
	float boundMaxX = colmodel->boundingBox.max.x;
	float boundMaxY = colmodel->boundingBox.max.y;
	float boundMaxZ = colmodel->boundingBox.max.z;
	float boundMinX = colmodel->boundingBox.min.x;
	float boundMinY = colmodel->boundingBox.min.y;
	float boundMinZ = colmodel->boundingBox.min.z;
	if(LODentity){
		colmodel = LODentity->GetColModel();
		boundMaxX = Max(boundMaxX, colmodel->boundingBox.max.x);
		boundMaxY = Max(boundMaxY, colmodel->boundingBox.max.y);
		boundMaxZ = Max(boundMaxZ, colmodel->boundingBox.max.z);
		boundMinX = Min(boundMinX, colmodel->boundingBox.min.x);
		boundMinY = Min(boundMinY, colmodel->boundingBox.min.y);
		boundMinZ = Min(boundMinZ, colmodel->boundingBox.min.z);
	}

	AddExtraHeight(extraDist, boundMinZ, boundMaxZ);

	CVector vecMin = entity->GetMatrix() * CVector(boundMinX, boundMinY, boundMinZ);
	CVector vecMaxX = entity->GetMatrix() * CVector(boundMaxX, boundMinY, boundMinZ);
	CVector vecMaxY = entity->GetMatrix() * CVector(boundMinX, boundMaxY, boundMinZ);
	CVector vecMaxZ = entity->GetMatrix() * CVector(boundMinX, boundMinY, boundMaxZ);
	CVector dirx = vecMaxX - vecMin;
	CVector diry = vecMaxY - vecMin;
	CVector dirz = vecMaxZ - vecMin;

	// If building intersects zone at all, it's visible
	if(IsBoxInsideZone(this, { vecMin, dirx, diry, dirz }))
		return true;

	float distToZone = CalcDistToCullZone(entity->GetPosition().x, entity->GetPosition().y)/15.0f;
	distToZone = Max(distToZone, 7.0f);
	int numX = (boundMaxX - boundMinX)/distToZone + 2.0f;
	int numY = (boundMaxY - boundMinY)/distToZone + 2.0f;
	int numZ = (boundMaxZ - boundMinZ)/distToZone + 2.0f;

	float stepX = 1.0f/(numX-1);
	float stepY = 1.0f/(numY-1);
	float stepZ = 1.0f/(numZ-1);
	float midX = (boundMaxX + boundMinX)/2.0f;
	float midY = (boundMaxY + boundMinY)/2.0f;
	float midZ = (boundMaxZ + boundMinZ)/2.0f;

	// check both xy planes
	for(int i = 0; i < NumTestPoints; i++){
		CVector testPoint = aTestPoints[i];
		CVector mid = entity->GetMatrix() * CVector(midX, midY, midZ);
		mid.z += 0.1f;
		if(DoThoroughLineTest(testPoint, mid, entity))
			return true;

		CVector ray = entity->GetPosition() - testPoint;

		float dotX = DotProduct(ray, dirx);
		float dotY = DotProduct(ray, diry);
		float dotZ = DotProduct(ray, dirz);

		if(IsFaceXYVisible({ testPoint, entity, dotZ }, { vecMin, dirx, diry, dirz }, { numX, numY, numZ, stepX, stepY, stepZ }))
			return true;

		if(IsFaceXZVisible({ testPoint, entity, dotY }, { vecMin, dirx, diry, dirz }, { numX, numY, numZ, stepX, stepY, stepZ }))
			return true;

		if(IsFaceYZVisible({ testPoint, entity, dotX }, { vecMin, dirx, diry, dirz }, { numX, numY, numZ, stepX, stepY, stepZ }))
			return true;
	}

	return false;
}
