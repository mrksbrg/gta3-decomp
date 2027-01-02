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

// The nearest place where a line goes into a box
struct HitOnBox
{
	float mint;
	CVector p;
	CVector normal;
};

// A side of a box, and where along the line it is
struct SideOfBox
{
	float t;
	float place;
	float side;
	float CVector::*across;
	float CVector::*first;
	float CVector::*second;
};

static void
KeepHitOnSide(const CColLine &line, const CColBox &box, const SideOfBox &at, HitOnBox &hit)
{
	float first, second;

	first = line.p0.*at.first + (line.p1.*at.first - line.p0.*at.first)*at.t;
	if(IsBetween(first, box.min.*at.first, box.max.*at.first)){
		second = line.p0.*at.second + (line.p1.*at.second - line.p0.*at.second)*at.t;
		if(IsBetween(second, box.min.*at.second, box.max.*at.second) && at.t < hit.mint){
			hit.mint = at.t;
			hit.p.*at.across = at.place;
			hit.p.*at.first = first;
			hit.p.*at.second = second;
			hit.normal = CVector(0.0f, 0.0f, 0.0f);
			hit.normal.*at.across = at.side;
		}
	}
}

bool
CCollision::ProcessLineBox(const CColLine &line, const CColBox &box, CColPoint &point, float &mindist)
{
	float t;
	HitOnBox hit = { 1.0f, CVector(), CVector() };

	// check if points are on opposite sides of min x plane
	if((box.min.x - line.p1.x) * (box.min.x - line.p0.x) < 0.0f){
		// parameter along line where we intersect
		t = (box.min.x - line.p0.x) / (line.p1.x - line.p0.x);
		KeepHitOnSide(line, box, { t, box.min.x, -1.0f, &CVector::x, &CVector::y, &CVector::z }, hit);
	}

	// max x plane
	if((line.p1.x - box.max.x) * (line.p0.x - box.max.x) < 0.0f){
		t = (line.p0.x - box.max.x) / (line.p0.x - line.p1.x);
		KeepHitOnSide(line, box, { t, box.max.x, 1.0f, &CVector::x, &CVector::y, &CVector::z }, hit);
	}

	// min y plne
	if((box.min.y - line.p0.y) * (box.min.y - line.p1.y) < 0.0f){
		t = (box.min.y - line.p0.y) / (line.p1.y - line.p0.y);
		KeepHitOnSide(line, box, { t, box.min.y, -1.0f, &CVector::y, &CVector::x, &CVector::z }, hit);
	}

	// max y plane
	if((line.p0.y - box.max.y) * (line.p1.y - box.max.y) < 0.0f){
		t = (line.p0.y - box.max.y) / (line.p0.y - line.p1.y);
		KeepHitOnSide(line, box, { t, box.max.y, 1.0f, &CVector::y, &CVector::x, &CVector::z }, hit);
	}

	// min z plne
	if((box.min.z - line.p0.z) * (box.min.z - line.p1.z) < 0.0f){
		t = (box.min.z - line.p0.z) / (line.p1.z - line.p0.z);
		KeepHitOnSide(line, box, { t, box.min.z, -1.0f, &CVector::z, &CVector::x, &CVector::y }, hit);
	}

	// max z plane
	if((line.p0.z - box.max.z) * (line.p1.z - box.max.z) < 0.0f){
		t = (line.p0.z - box.max.z) / (line.p0.z - line.p1.z);
		KeepHitOnSide(line, box, { t, box.max.z, 1.0f, &CVector::z, &CVector::x, &CVector::y }, hit);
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
