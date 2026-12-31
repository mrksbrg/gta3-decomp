#include "common.h"
#include "VuVector.h"
#include "main.h"
#include "Lists.h"
#include "Game.h"
#include "Zones.h"
#include "General.h"
#include "ZoneCull.h"
#include "World.h"
#include "Entity.h"
#include "Train.h"
#include "Streaming.h"
#include "Pad.h"
#include "DMAudio.h"
#include "Population.h"
#include "FileLoader.h"
#include "Replay.h"
#include "CutsceneMgr.h"
#include "RenderBuffer.h"
#include "SurfaceTable.h"
#include "Lines.h"
#include "Collision.h"
#include "Frontend.h"

//
// Process
//

// For Spheres mindist is the squared distance to its center
// For Lines mindist is between [0,1]

bool
CCollision::ProcessSphereSphere(const CColSphere &s1, const CColSphere &s2, CColPoint &point, float &mindistsq)
{
	CVector dist = s1.center - s2.center;
	float d = dist.Magnitude() - s2.radius;	// distance from s1's center to s2
	float depth = s1.radius - d;	// sphere overlap
	if(d < 0.0f) d = 0.0f;		// clamp to zero, i.e. if s1's center is inside s2
	// no collision if sphere is not close enough
	if(d*d < mindistsq && d < s1.radius){
		dist.Normalise();
		point.point = s1.center - dist*d;
		point.normal = dist;
#ifndef VU_COLLISION
		point.surfaceA = s1.surface;
		point.pieceA = s1.piece;
		point.surfaceB = s2.surface;
		point.pieceB = s2.piece;
#endif
		point.depth = depth;	
		mindistsq = d*d;		// collision radius
		return true;
	}
	return false;
}

// The box and the center of the sphere along one axis
struct CenterAndSides
{
	float min;
	float max;
	float center;
};

static float
FindDepthOnAxis(float dist, const CenterAndSides &axis)
{
	return dist > 0.0f ?
		axis.max - axis.center :
		axis.center - axis.min;
}

static void
SetDepthInsideBox(const CColSphere &sph, const CColBox &box, const CVector &dist, CColPoint &point)
{
	// find absolute distance to the closer side in each dimension
	float dx = FindDepthOnAxis(dist.x, { box.min.x, box.max.x, sph.center.x });
	float dy = FindDepthOnAxis(dist.y, { box.min.y, box.max.y, sph.center.y });
	float dz = FindDepthOnAxis(dist.z, { box.min.z, box.max.z, sph.center.z });
	// collision depth is maximum of that:
	if(dx > dy && dx > dz)
		point.depth = dx;
	else if(dy > dz)
		point.depth = dy;
	else
		point.depth = dz;
}

static bool
IsInsideBox(int xpos, int ypos, int zpos)
{
	return xpos == 0 && ypos == 0 && zpos == 0;
}

static bool
ProcessSphereInsideBox(const CColSphere &sph, const CColBox &box, CColPoint &point, float mindistsq)
{
	CVector p;
	CVector dist;

	p = (box.min + box.max)*0.5f;

	dist = sph.center - p;
	float lensq = dist.MagnitudeSqr();
	if(lensq < mindistsq){
		point.normal = dist * (1.0f/Sqrt(lensq));
		point.point = sph.center - point.normal;
#ifndef VU_COLLISION
		point.surfaceA = sph.surface;
		point.pieceA = sph.piece;
		point.surfaceB = box.surface;
		point.pieceB = box.piece;
#endif

		SetDepthInsideBox(sph, box, dist, point);
		return true;
	}
	return false;
}

static bool
IsApartFromBox(const CColSphere &sph, const CColBox &box)
{
	if(sph.center.x + sph.radius < box.min.x) return true;
	if(sph.center.x - sph.radius > box.max.x) return true;
	if(sph.center.y + sph.radius < box.min.y) return true;
	if(sph.center.y - sph.radius > box.max.y) return true;
	if(sph.center.z + sph.radius < box.min.z) return true;
	if(sph.center.z - sph.radius > box.max.z) return true;
	return false;
}

static int
FindSideOfBox(const CenterAndSides &axis)
{
	return axis.center < axis.min ? 1 :
	       axis.center > axis.max ? 2 :
	       0;
}

static float
FindClosestOnAxis(int pos, const CenterAndSides &axis)
{
	return pos == 1 ? axis.min :
	       pos == 2 ? axis.max :
	       axis.center;
}

bool
CCollision::ProcessSphereBox(const CColSphere &sph, const CColBox &box, CColPoint &point, float &mindistsq)
{
	CVector p;
	CVector dist;

	// GTA's code is too complicated, uses a huge 3x3x3 if statement
	// we can simplify the structure a lot

	// first make sure we have a collision at all
	if(IsApartFromBox(sph, box))
		return false;

	// Now find out where the sphere center lies in relation to all the sides
	int xpos = FindSideOfBox({ box.min.x, box.max.x, sph.center.x });
	int ypos = FindSideOfBox({ box.min.y, box.max.y, sph.center.y });
	int zpos = FindSideOfBox({ box.min.z, box.max.z, sph.center.z });

	if(IsInsideBox(xpos, ypos, zpos)){
		// sphere is inside the box
		return ProcessSphereInsideBox(sph, box, point, mindistsq);
	}else{
		// sphere is outside.
		// closest point on box:
		p.x = FindClosestOnAxis(xpos, { box.min.x, box.max.x, sph.center.x });
		p.y = ypos == 1 ? box.min.y :
		      ypos == 2 ? box.max.y :
		      sph.center.y;
		p.z = zpos == 1 ? box.min.z :
		      zpos == 2 ? box.max.z :
		      sph.center.z;

		dist = sph.center - p;
		float lensq = dist.MagnitudeSqr();
		if(lensq < mindistsq){
			float len = Sqrt(lensq);
			point.point = p;
			point.normal = dist * (1.0f/len);
#ifndef VU_COLLISION
			point.surfaceA = sph.surface;
			point.pieceA = sph.piece;
			point.surfaceB = box.surface;
			point.pieceB = box.piece;
#endif
			point.depth = sph.radius - len;
			mindistsq = lensq;
			return true;
		}
	}
	return false;
}
