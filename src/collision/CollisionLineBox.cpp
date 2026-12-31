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
IsBetween(float f, float min, float max)
{
	return f > min && f < max;
}

static bool
IsCloserHitInZ(const CColBox &box, float z, float t, float mint)
{
	return IsBetween(z, box.min.z, box.max.z) && t < mint;
}

static bool
IsCloserHitInY(const CColBox &box, float y, float t, float mint)
{
	return IsBetween(y, box.min.y, box.max.y) && t < mint;
}

// The nearest place where a line goes into a box
struct HitOnBox
{
	float mint;
	CVector p;
	CVector normal;
};

static void
KeepHitOnX(const CColLine &line, const CColBox &box, float t, HitOnBox &hit)
{
	float y, z;

	// y of intersection
	y = line.p0.y + (line.p1.y - line.p0.y)*t;
	if(IsBetween(y, box.min.y, box.max.y)){
		// z of intersection
		z = line.p0.z + (line.p1.z - line.p0.z)*t;
		if(IsCloserHitInZ(box, z, t, hit.mint)){
			hit.mint = t;
			hit.p = CVector(box.min.x, y, z);
			hit.normal = CVector(-1.0f, 0.0f, 0.0f);
		}
	}
}

static void
KeepHitOnY(const CColLine &line, const CColBox &box, float t, HitOnBox &hit)
{
	float x, z;

	x = line.p0.x + (line.p1.x - line.p0.x)*t;
	if(IsBetween(x, box.min.x, box.max.x)){
		z = line.p0.z + (line.p1.z - line.p0.z)*t;
		if(IsCloserHitInZ(box, z, t, hit.mint)){
			hit.mint = t;
			hit.p = CVector(x, box.min.y, z);
			hit.normal = CVector(0.0f, -1.0f, 0.0f);
		}
	}
}

static void
KeepHitOnZ(const CColLine &line, const CColBox &box, float t, HitOnBox &hit)
{
	float x, y;

	x = line.p0.x + (line.p1.x - line.p0.x)*t;
	if(IsBetween(x, box.min.x, box.max.x)){
		y = line.p0.y + (line.p1.y - line.p0.y)*t;
		if(IsCloserHitInY(box, y, t, hit.mint)){
			hit.mint = t;
			hit.p = CVector(x, y, box.max.z);
			hit.normal = CVector(0.0f, 0.0f, 1.0f);
		}
	}
}

bool
CCollision::ProcessLineBox(const CColLine &line, const CColBox &box, CColPoint &point, float &mindist)
{
	float t, x, y, z;
	HitOnBox hit = { 1.0f, CVector(), CVector() };

	// check if points are on opposite sides of min x plane
	if((box.min.x - line.p1.x) * (box.min.x - line.p0.x) < 0.0f){
		// parameter along line where we intersect
		t = (box.min.x - line.p0.x) / (line.p1.x - line.p0.x);
		KeepHitOnX(line, box, t, hit);
	}

	// max x plane
	if((line.p1.x - box.max.x) * (line.p0.x - box.max.x) < 0.0f){
		t = (line.p0.x - box.max.x) / (line.p0.x - line.p1.x);
		y = line.p0.y + (line.p1.y - line.p0.y)*t;
		if(IsBetween(y, box.min.y, box.max.y)){
			z = line.p0.z + (line.p1.z - line.p0.z)*t;
			if(IsCloserHitInZ(box, z, t, hit.mint)){
				hit.mint = t;
				hit.p = CVector(box.max.x, y, z);
				hit.normal = CVector(1.0f, 0.0f, 0.0f);
			}
		}
	}

	// min y plne
	if((box.min.y - line.p0.y) * (box.min.y - line.p1.y) < 0.0f){
		t = (box.min.y - line.p0.y) / (line.p1.y - line.p0.y);
		KeepHitOnY(line, box, t, hit);
	}

	// max y plane
	if((line.p0.y - box.max.y) * (line.p1.y - box.max.y) < 0.0f){
		t = (line.p0.y - box.max.y) / (line.p0.y - line.p1.y);
		x = line.p0.x + (line.p1.x - line.p0.x)*t;
		if(IsBetween(x, box.min.x, box.max.x)){
			z = line.p0.z + (line.p1.z - line.p0.z)*t;
			if(IsCloserHitInZ(box, z, t, hit.mint)){
				hit.mint = t;
				hit.p = CVector(x, box.max.y, z);
				hit.normal = CVector(0.0f, 1.0f, 0.0f);
			}
		}
	}

	// min z plne
	if((box.min.z - line.p0.z) * (box.min.z - line.p1.z) < 0.0f){
		t = (box.min.z - line.p0.z) / (line.p1.z - line.p0.z);
		x = line.p0.x + (line.p1.x - line.p0.x)*t;
		if(IsBetween(x, box.min.x, box.max.x)){
			y = line.p0.y + (line.p1.y - line.p0.y)*t;
			if(IsCloserHitInY(box, y, t, hit.mint)){
				hit.mint = t;
				hit.p = CVector(x, y, box.min.z);
				hit.normal = CVector(0.0f, 0.0f, -1.0f);
			}
		}
	}

	// max z plane
	if((line.p0.z - box.max.z) * (line.p1.z - box.max.z) < 0.0f){
		t = (line.p0.z - box.max.z) / (line.p0.z - line.p1.z);
		KeepHitOnZ(line, box, t, hit);
	}

	if(hit.mint >= mindist)
		return false;

	point.point = hit.p;
	point.normal = hit.normal;
#ifndef VU_COLLISION
	point.surfaceA = 0;
	point.pieceA = 0;
	point.surfaceB = box.surface;
	point.pieceB = box.piece;
#endif
	mindist = hit.mint;

	return true;
}
