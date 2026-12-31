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

bool
CCollision::ProcessLineBox(const CColLine &line, const CColBox &box, CColPoint &point, float &mindist)
{
	float mint, t, x, y, z;
	CVector normal;
	CVector p;

	mint = 1.0f;
	// check if points are on opposite sides of min x plane
	if((box.min.x - line.p1.x) * (box.min.x - line.p0.x) < 0.0f){
		// parameter along line where we intersect
		t = (box.min.x - line.p0.x) / (line.p1.x - line.p0.x);
		// y of intersection
		y = line.p0.y + (line.p1.y - line.p0.y)*t;
		if(IsBetween(y, box.min.y, box.max.y)){
			// z of intersection
			z = line.p0.z + (line.p1.z - line.p0.z)*t;
			if(IsCloserHitInZ(box, z, t, mint)){
				mint = t;
				p = CVector(box.min.x, y, z);
				normal = CVector(-1.0f, 0.0f, 0.0f);
			}
		}
	}

	// max x plane
	if((line.p1.x - box.max.x) * (line.p0.x - box.max.x) < 0.0f){
		t = (line.p0.x - box.max.x) / (line.p0.x - line.p1.x);
		y = line.p0.y + (line.p1.y - line.p0.y)*t;
		if(IsBetween(y, box.min.y, box.max.y)){
			z = line.p0.z + (line.p1.z - line.p0.z)*t;
			if(IsCloserHitInZ(box, z, t, mint)){
				mint = t;
				p = CVector(box.max.x, y, z);
				normal = CVector(1.0f, 0.0f, 0.0f);
			}
		}
	}

	// min y plne
	if((box.min.y - line.p0.y) * (box.min.y - line.p1.y) < 0.0f){
		t = (box.min.y - line.p0.y) / (line.p1.y - line.p0.y);
		x = line.p0.x + (line.p1.x - line.p0.x)*t;
		if(IsBetween(x, box.min.x, box.max.x)){
			z = line.p0.z + (line.p1.z - line.p0.z)*t;
			if(IsCloserHitInZ(box, z, t, mint)){
				mint = t;
				p = CVector(x, box.min.y, z);
				normal = CVector(0.0f, -1.0f, 0.0f);
			}
		}
	}

	// max y plane
	if((line.p0.y - box.max.y) * (line.p1.y - box.max.y) < 0.0f){
		t = (line.p0.y - box.max.y) / (line.p0.y - line.p1.y);
		x = line.p0.x + (line.p1.x - line.p0.x)*t;
		if(IsBetween(x, box.min.x, box.max.x)){
			z = line.p0.z + (line.p1.z - line.p0.z)*t;
			if(IsCloserHitInZ(box, z, t, mint)){
				mint = t;
				p = CVector(x, box.max.y, z);
				normal = CVector(0.0f, 1.0f, 0.0f);
			}
		}
	}

	// min z plne
	if((box.min.z - line.p0.z) * (box.min.z - line.p1.z) < 0.0f){
		t = (box.min.z - line.p0.z) / (line.p1.z - line.p0.z);
		x = line.p0.x + (line.p1.x - line.p0.x)*t;
		if(IsBetween(x, box.min.x, box.max.x)){
			y = line.p0.y + (line.p1.y - line.p0.y)*t;
			if(IsCloserHitInY(box, y, t, mint)){
				mint = t;
				p = CVector(x, y, box.min.z);
				normal = CVector(0.0f, 0.0f, -1.0f);
			}
		}
	}

	// max z plane
	if((line.p0.z - box.max.z) * (line.p1.z - box.max.z) < 0.0f){
		t = (line.p0.z - box.max.z) / (line.p0.z - line.p1.z);
		x = line.p0.x + (line.p1.x - line.p0.x)*t;
		if(IsBetween(x, box.min.x, box.max.x)){
			y = line.p0.y + (line.p1.y - line.p0.y)*t;
			if(IsCloserHitInY(box, y, t, mint)){
				mint = t;
				p = CVector(x, y, box.max.z);
				normal = CVector(0.0f, 0.0f, 1.0f);
			}
		}
	}

	if(mint >= mindist)
		return false;

	point.point = p;
	point.normal = normal;
#ifndef VU_COLLISION
	point.surfaceA = 0;
	point.pieceA = 0;
	point.surfaceB = box.surface;
	point.pieceB = box.piece;
#endif
	mindist = mint;

	return true;
}
