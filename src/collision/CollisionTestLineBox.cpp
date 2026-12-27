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
IsLineStartInBox(const CColLine &line, const CColBox &box)
{
	return line.p0.x > box.min.x && line.p0.x < box.max.x &&
		line.p0.y > box.min.y && line.p0.y < box.max.y &&
		line.p0.z > box.min.z && line.p0.z < box.max.z;
}

static bool
IsLineEndInBox(const CColLine &line, const CColBox &box)
{
	return line.p1.x > box.min.x && line.p1.x < box.max.x &&
		line.p1.y > box.min.y && line.p1.y < box.max.y &&
		line.p1.z > box.min.z && line.p1.z < box.max.z;
}

static bool
IsBetween(float f, float min, float max)
{
	return f > min && f < max;
}

static bool
CrossesZPlaneInBox(const CColLine &line, const CColBox &box)
{
	float t, x, y;
	// min z plne
	if((box.min.z - line.p0.z) * (box.min.z - line.p1.z) < 0.0f){
		t = (box.min.z - line.p0.z) / (line.p1.z - line.p0.z);
		x = line.p0.x + (line.p1.x - line.p0.x)*t;
		if(IsBetween(x, box.min.x, box.max.x)){
			y = line.p0.y + (line.p1.y - line.p0.y)*t;
			if(IsBetween(y, box.min.y, box.max.y))
				return true;
		}
	}

	// max z plane
	if((line.p0.z - box.max.z) * (line.p1.z - box.max.z) < 0.0f){
		t = (line.p0.z - box.max.z) / (line.p0.z - line.p1.z);
		x = line.p0.x + (line.p1.x - line.p0.x)*t;
		if(IsBetween(x, box.min.x, box.max.x)){
			y = line.p0.y + (line.p1.y - line.p0.y)*t;
			if(IsBetween(y, box.min.y, box.max.y))
				return true;
		}
	}
	return false;
}

static bool
CrossesBoxYZ(const CColLine &line, const CColBox &box, float t)
{
	float y, z;
	// y of intersection
	y = line.p0.y + (line.p1.y - line.p0.y)*t;
	if(IsBetween(y, box.min.y, box.max.y)){
		// z of intersection
		z = line.p0.z + (line.p1.z - line.p0.z)*t;
		if(IsBetween(z, box.min.z, box.max.z))
			return true;
	}
	return false;
}

static bool
CrossesSideOfBox(const CColLine &line, const CColBox &box)
{
	float t, x, z;

	// check if points are on opposite sides of min x plane
	if((box.min.x - line.p1.x) * (box.min.x - line.p0.x) < 0.0f){
		// parameter along line where we intersect
		t = (box.min.x - line.p0.x) / (line.p1.x - line.p0.x);
		if(CrossesBoxYZ(line, box, t))
			return true;
	}

	// same test with max x plane
	if((line.p1.x - box.max.x) * (line.p0.x - box.max.x) < 0.0f){
		t = (line.p0.x - box.max.x) / (line.p0.x - line.p1.x);
		if(CrossesBoxYZ(line, box, t))
			return true;
	}

	// min y plne
	if((box.min.y - line.p0.y) * (box.min.y - line.p1.y) < 0.0f){
		t = (box.min.y - line.p0.y) / (line.p1.y - line.p0.y);
		x = line.p0.x + (line.p1.x - line.p0.x)*t;
		if(IsBetween(x, box.min.x, box.max.x)){
			z = line.p0.z + (line.p1.z - line.p0.z)*t;
			if(IsBetween(z, box.min.z, box.max.z))
				return true;
		}
	}

	// max y plane
	if((line.p0.y - box.max.y) * (line.p1.y - box.max.y) < 0.0f){
		t = (line.p0.y - box.max.y) / (line.p0.y - line.p1.y);
		x = line.p0.x + (line.p1.x - line.p0.x)*t;
		if(IsBetween(x, box.min.x, box.max.x)){
			z = line.p0.z + (line.p1.z - line.p0.z)*t;
			if(IsBetween(z, box.min.z, box.max.z))
				return true;
		}
	}
	return false;
}

bool
CCollision::TestLineBox(const CColLine &line, const CColBox &box)
{
	// If either line point is in the box, we have a collision
	if(IsLineStartInBox(line, box))
		return true;
	if(IsLineEndInBox(line, box))
		return true;

	if(CrossesSideOfBox(line, box))
		return true;

	if(CrossesZPlaneInBox(line, box))
		return true;
	return false;
}

static bool
IsVerticalLineBesideBox(const CColLine &line, const CColBox &box)
{
	if(line.p0.x <= box.min.x) return true;
	if(line.p0.y <= box.min.y) return true;
	if(line.p0.x >= box.max.x) return true;
	if(line.p0.y >= box.max.y) return true;
	return false;
}

bool
CCollision::TestVerticalLineBox(const CColLine &line, const CColBox &box)
{
	if(IsVerticalLineBesideBox(line, box))
		return false;
	if(line.p0.z < line.p1.z){
		if(line.p0.z > box.max.z) return false;
		if(line.p1.z < box.min.z) return false;
	}else{
		if(line.p1.z > box.max.z) return false;
		if(line.p0.z < box.min.z) return false;
	}
	return true;
}
