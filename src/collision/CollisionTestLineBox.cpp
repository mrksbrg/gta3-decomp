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

static bool
IsPointInsideBox(const CVector &p, const CColBox &box)
{
	return p.x > box.min.x && p.x < box.max.x &&
		p.y > box.min.y && p.y < box.max.y &&
		p.z > box.min.z && p.z < box.max.z;
}

static bool
IsBetween(float f, float min, float max)
{
	return f > min && f < max;
}

// Where a line starts and ends in the two directions of a face of the box, and the bounds of the face
struct LineOverFace
{
	float startA;
	float endA;
	float minA;
	float maxA;
	float startB;
	float endB;
	float minB;
	float maxB;
};

static bool
IsInsideFace(const LineOverFace &face, float t)
{
	float a, b;
	a = face.startA + (face.endA - face.startA)*t;
	if(IsBetween(a, face.minA, face.maxA)){
		b = face.startB + (face.endB - face.startB)*t;
		if(IsBetween(b, face.minB, face.maxB))
			return true;
	}
	return false;
}

// The product is negative if the ends of the line are on opposite sides of the face
static bool
CrossesFaceBetween(const LineOverFace &face, float product, float fromStart, float length)
{
	float t;
	if(product < 0.0f){
		t = fromStart / length;
		if(IsInsideFace(face, t))
			return true;
	}
	return false;
}

// How far both ends of a line are from the plane of a face, and how far the line goes in that direction
static bool
CrossesFace(const LineOverFace &face, float fromStart, float fromEnd, float length)
{
	return CrossesFaceBetween(face, fromStart * fromEnd, fromStart, length);
}

static bool
CrossesZPlaneInBox(const CColLine &line, const CColBox &box)
{
	// min z plne
	if(CrossesFace({ line.p0.x, line.p1.x, box.min.x, box.max.x, line.p0.y, line.p1.y, box.min.y, box.max.y }, box.min.z - line.p0.z, box.min.z - line.p1.z, line.p1.z - line.p0.z))
		return true;

	// max z plane
	if(CrossesFace({ line.p0.x, line.p1.x, box.min.x, box.max.x, line.p0.y, line.p1.y, box.min.y, box.max.y }, line.p0.z - box.max.z, line.p1.z - box.max.z, line.p0.z - line.p1.z))
		return true;
	return false;
}

static bool
CrossesBoxYZ(const CColLine &line, const CColBox &box, float t)
{
	return IsInsideFace({ line.p0.y, line.p1.y, box.min.y, box.max.y, line.p0.z, line.p1.z, box.min.z, box.max.z }, t);
}

static bool
CrossesSideOfBox(const CColLine &line, const CColBox &box)
{
	float t;

	// check if points are on opposite sides of min x plane
	if(CrossesFaceBetween({ line.p0.y, line.p1.y, box.min.y, box.max.y, line.p0.z, line.p1.z, box.min.z, box.max.z }, (box.min.x - line.p1.x) * (box.min.x - line.p0.x), box.min.x - line.p0.x, line.p1.x - line.p0.x))
		return true;

	// same test with max x plane
	if((line.p1.x - box.max.x) * (line.p0.x - box.max.x) < 0.0f){
		t = (line.p0.x - box.max.x) / (line.p0.x - line.p1.x);
		if(CrossesBoxYZ(line, box, t))
			return true;
	}

	// min y plne
	if(CrossesFace({ line.p0.x, line.p1.x, box.min.x, box.max.x, line.p0.z, line.p1.z, box.min.z, box.max.z }, box.min.y - line.p0.y, box.min.y - line.p1.y, line.p1.y - line.p0.y))
		return true;

	// max y plane
	if(CrossesFace({ line.p0.x, line.p1.x, box.min.x, box.max.x, line.p0.z, line.p1.z, box.min.z, box.max.z }, line.p0.y - box.max.y, line.p1.y - box.max.y, line.p0.y - line.p1.y))
		return true;
	return false;
}

bool
CCollision::TestLineBox(const CColLine &line, const CColBox &box)
{
	// If either line point is in the box, we have a collision
	if(IsPointInsideBox(line.p0, box))
		return true;
	if(IsPointInsideBox(line.p1, box))
		return true;

	if(CrossesSideOfBox(line, box))
		return true;

	if(CrossesZPlaneInBox(line, box))
		return true;
	return false;
}

