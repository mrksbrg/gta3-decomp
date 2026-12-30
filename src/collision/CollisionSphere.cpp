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

static bool
IsCloseEnough(const CColSphere &sphere, float d, float mindistsq)
{
	return d*d < mindistsq && d < sphere.radius;
}

bool
CCollision::ProcessSphereSphere(const CColSphere &s1, const CColSphere &s2, CColPoint &point, float &mindistsq)
{
	CVector dist = s1.center - s2.center;
	float d = dist.Magnitude() - s2.radius;	// distance from s1's center to s2
	float depth = s1.radius - d;	// sphere overlap
	if(d < 0.0f) d = 0.0f;		// clamp to zero, i.e. if s1's center is inside s2
	// no collision if sphere is not close enough
	if(IsCloseEnough(s1, d, mindistsq)){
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

static bool
IsLargest(float f, float a, float b)
{
	return f > a && f > b;
}

static void
SetDepthInsideBox(const CColSphere &sph, const CColBox &box, const CVector &dist, CColPoint &point)
{
	// find absolute distance to the closer side in each dimension
	float dx = dist.x > 0.0f ?
		box.max.x - sph.center.x :
		sph.center.x - box.min.x;
	float dy = dist.y > 0.0f ?
		box.max.y - sph.center.y :
		sph.center.y - box.min.y;
	float dz = dist.z > 0.0f ?
		box.max.z - sph.center.z :
		sph.center.z - box.min.z;
	// collision depth is maximum of that:
	if(IsLargest(dx, dy, dz))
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

// On which side of a box the center of a sphere lies, for each axis
struct SidesOfBox
{
	int xpos;
	int ypos;
	int zpos;
};

static void
FindClosestPointOnBox(const CColSphere &sph, const CColBox &box, const SidesOfBox &sides, CVector &p)
{
	p.x = sides.xpos == 1 ? box.min.x :
	      sides.xpos == 2 ? box.max.x :
	      sph.center.x;
	p.y = sides.ypos == 1 ? box.min.y :
	      sides.ypos == 2 ? box.max.y :
	      sph.center.y;
	p.z = sides.zpos == 1 ? box.min.z :
	      sides.zpos == 2 ? box.max.z :
	      sph.center.z;
}

static bool
ReachesBox(const CColSphere &sph, const CColBox &box)
{
	if(sph.center.x + sph.radius < box.min.x) return false;
	if(sph.center.x - sph.radius > box.max.x) return false;
	if(sph.center.y + sph.radius < box.min.y) return false;
	if(sph.center.y - sph.radius > box.max.y) return false;
	if(sph.center.z + sph.radius < box.min.z) return false;
	if(sph.center.z - sph.radius > box.max.z) return false;
	return true;
}

bool
CCollision::ProcessSphereBox(const CColSphere &sph, const CColBox &box, CColPoint &point, float &mindistsq)
{
	CVector p;
	CVector dist;

	// GTA's code is too complicated, uses a huge 3x3x3 if statement
	// we can simplify the structure a lot

	// first make sure we have a collision at all
	if(!ReachesBox(sph, box))
		return false;

	// Now find out where the sphere center lies in relation to all the sides
	int xpos = sph.center.x < box.min.x ? 1 :
	           sph.center.x > box.max.x ? 2 :
	           0;
	int ypos = sph.center.y < box.min.y ? 1 :
	           sph.center.y > box.max.y ? 2 :
	           0;
	int zpos = sph.center.z < box.min.z ? 1 :
	           sph.center.z > box.max.z ? 2 :
	           0;

	if(IsInsideBox(xpos, ypos, zpos)){
		// sphere is inside the box
		return ProcessSphereInsideBox(sph, box, point, mindistsq);
	}else{
		// sphere is outside.
		// closest point on box:
		FindClosestPointOnBox(sph, box, { xpos, ypos, zpos }, p);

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

#ifndef VU_COLLISION
static bool
IsTooFar(const CColSphere &sphere, float dist, float mindistsq)
{
	return dist >= sphere.radius || dist*dist >= mindistsq;
}
#endif

#ifndef VU_COLLISION
static bool
IsOutOfReach(const CColSphere &sphere, float planedist, float distsq, float mindistsq)
{
	return Abs(planedist) > sphere.radius || distsq > mindistsq;
}
#endif

bool
CCollision::ProcessSphereTriangle(const CColSphere &sphere,
	const CompressedVector *verts, const CColTriangle &tri, const CColTrianglePlane &plane,
	CColPoint &point, float &mindistsq)
{
#ifdef VU_COLLISION
	// not used in favour of optimized loops
	VuTriangle vutri;
	verts[tri.a].Unpack(vutri.v0);
	verts[tri.b].Unpack(vutri.v1);
	verts[tri.c].Unpack(vutri.v2);
	plane.Unpack(vutri.plane);

	SphereToTriangleCollisionCompressed(*(CVuVector*)&sphere, vutri);

	CVuVector pnt, normal;
	float dist;
	if(GetVUresult(pnt, normal, dist) && dist*dist < mindistsq){
		float depth = sphere.radius - dist;
		if(depth > point.depth){
			point.point = pnt;
			point.normal = normal;
			point.depth = depth;
			mindistsq = dist*dist;
			return true;
		}
	}
	return false;
#else
	// If sphere and plane don't intersect, no collision
	float planedist = plane.CalcPoint(sphere.center);
	float distsq = planedist*planedist;
	if(IsOutOfReach(sphere, planedist, distsq, mindistsq))
		return false;

	const CVector &va = verts[tri.a].Get();
	const CVector &vb = verts[tri.b].Get();
	const CVector &vc = verts[tri.c].Get();

	// calculate two orthogonal basis vectors for the triangle
	CVector normal;
	plane.GetNormal(normal);
	CVector vec2 = vb - va;
	float len = vec2.Magnitude();
	vec2 = vec2 * (1.0f/len);
	CVector vec1 = CrossProduct(vec2, normal);

	// We know A has local coordinate [0,0] and B has [0,len].
	// Now calculate coordinates on triangle for these two vectors:
	CVector vac = vc - va;
	CVector vas = sphere.center - va;
	CVector2D b(0.0f, len);
	CVector2D c(DotProduct(vec1, vac), DotProduct(vec2, vac));
	CVector2D s(DotProduct(vec1, vas), DotProduct(vec2, vas));

	// The three triangle lines partition the space into 6 sectors,
	// find out in which the center lies.
	int insideAB = CrossProduct2D(s, b) >= 0.0f;
	int insideAC = CrossProduct2D(c, s) >= 0.0f;
	int insideBC = CrossProduct2D(s-b, c-b) >= 0.0f;

	int testcase = insideAB + insideAC + insideBC;
	float dist = 0.0f;
	CVector p;
	switch(testcase){
	case 1:
		// closest to a vertex
		if(insideAB) p = vc;
		else if(insideAC) p = vb;
		else if(insideBC) p = va;
		else assert(0);
		dist = (sphere.center - p).Magnitude();
		break;
	case 2:
		// closest to an edge
		// looks like original game as DistToLine manually inlined
		if(!insideAB) dist = DistToLine(&va, &vb, &sphere.center, p);
		else if(!insideAC) dist = DistToLine(&va, &vc, &sphere.center, p);
		else if(!insideBC) dist = DistToLine(&vb, &vc, &sphere.center, p);
		else assert(0);
		break;
	case 3:
		// center is in triangle
		dist = Abs(planedist);
		p = sphere.center - normal*planedist;
		break;
	default:
		assert(0);
	}

	if(IsTooFar(sphere, dist, mindistsq))
		return false;

	point.point = p;
	point.normal = sphere.center - p;
	point.normal.Normalise();
#ifndef VU_COLLISION
	point.surfaceA = sphere.surface;
	point.pieceA = sphere.piece;
	point.surfaceB = tri.surface;
	point.pieceB = 0;
#endif
	point.depth = sphere.radius - dist;
	mindistsq = dist*dist;
	return true;
#endif
}
