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

#ifdef VU_COLLISION
static bool
TakeVuResult(const CColSphere &sphere, CColPoint &point, float &mindistsq)
{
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
}
#endif

#ifndef VU_COLLISION
static void
PlaceHitOnTriangle(const CColSphere &sphere, const CVector &p, CColPoint &point)
{
	point.point = p;
	point.normal = sphere.center - p;
	point.normal.Normalise();
}

// The corners of a triangle, and the sides that the center of a sphere lies inside of
struct SidesOfTriangle
{
	const CVector *va;
	const CVector *vb;
	const CVector *vc;
	int insideAB;
	int insideAC;
	int insideBC;
};

static void
FindClosestCorner(const SidesOfTriangle &sides, CVector &p)
{
	if(sides.insideAB) p = *sides.vc;
	else if(sides.insideAC) p = *sides.vb;
	else if(sides.insideBC) p = *sides.va;
	else assert(0);
}

static void
FindClosestEdge(const SidesOfTriangle &sides, const CColSphere &sphere, CVector &p, float &dist)
{
	if(!sides.insideAB) dist = CCollision::DistToLine(sides.va, sides.vb, &sphere.center, p);
	else if(!sides.insideAC) dist = CCollision::DistToLine(sides.va, sides.vc, &sphere.center, p);
	else if(!sides.insideBC) dist = CCollision::DistToLine(sides.vb, sides.vc, &sphere.center, p);
	else assert(0);
}

// A sphere and the plane of a triangle
struct SphereAndPlane
{
	const CColSphere *sphere;
	const CVector *normal;
	float planedist;
};

static void
FindClosestPoint(const SidesOfTriangle &sides, const SphereAndPlane &plane, CVector &p, float &dist)
{
	int testcase = sides.insideAB + sides.insideAC + sides.insideBC;
	switch(testcase){
	case 1:
		// closest to a vertex
		FindClosestCorner(sides, p);
		dist = (plane.sphere->center - p).Magnitude();
		break;
	case 2:
		// closest to an edge
		// looks like original game as DistToLine manually inlined
		FindClosestEdge(sides, *plane.sphere, p, dist);
		break;
	case 3:
		// center is in triangle
		dist = Abs(plane.planedist);
		p = plane.sphere->center - *plane.normal*plane.planedist;
		break;
	default:
		assert(0);
	}
}
#endif

bool
CCollision::ProcessSphereTriangle(const CColSphere &sphere,
	const CColTriangleInModel &triangle,
	CColPoint &point, float &mindistsq)
{
#ifdef VU_COLLISION
	// not used in favour of optimized loops
	VuTriangle vutri;
	triangle.verts[triangle.tri->a].Unpack(vutri.v0);
	triangle.verts[triangle.tri->b].Unpack(vutri.v1);
	triangle.verts[triangle.tri->c].Unpack(vutri.v2);
	triangle.plane->Unpack(vutri.plane);

	SphereToTriangleCollisionCompressed(*(CVuVector*)&sphere, vutri);

	return TakeVuResult(sphere, point, mindistsq);
#else
	// If sphere and plane don't intersect, no collision
	float planedist = triangle.plane->CalcPoint(sphere.center);
	float distsq = planedist*planedist;
	if(Abs(planedist) > sphere.radius || distsq > mindistsq)
		return false;

	const CVector &va = triangle.verts[triangle.tri->a].Get();
	const CVector &vb = triangle.verts[triangle.tri->b].Get();
	const CVector &vc = triangle.verts[triangle.tri->c].Get();

	// calculate two orthogonal basis vectors for the triangle
	CVector normal;
	triangle.plane->GetNormal(normal);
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

	float dist = 0.0f;
	CVector p;
	FindClosestPoint({ &va, &vb, &vc, insideAB, insideAC, insideBC }, { &sphere, &normal, planedist }, p, dist);

	if(dist >= sphere.radius || dist*dist >= mindistsq)
		return false;

	PlaceHitOnTriangle(sphere, p, point);
#ifndef VU_COLLISION
	point.surfaceA = sphere.surface;
	point.pieceA = sphere.piece;
	point.surfaceB = triangle.tri->surface;
	point.pieceB = 0;
#endif
	point.depth = sphere.radius - dist;
	mindistsq = dist*dist;
	return true;
#endif
}
