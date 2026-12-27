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
IsSurfaceIgnored(bool ignoreSeeThrough, const uint8 &surface)
{
	return ignoreSeeThrough && IsSeeThrough(surface);
}

#ifndef VU_COLLISION
static void
MoveHitToWorld(const CMatrix &matrix, CColPoint &point, const CStoredCollPoly &TempStoredPoly, CStoredCollPoly *poly)
{
	point.point = matrix * point.point;
	point.normal = Multiply3x3(matrix, point.normal);
	if(TempStoredPoly.valid && poly){
		*poly = TempStoredPoly;
		poly->verts[0] = matrix * poly->verts[0];
		poly->verts[1] = matrix * poly->verts[1];
		poly->verts[2] = matrix * poly->verts[2];
	}
}
#endif

#ifndef VU_COLLISION
bool
CCollision::ProcessVerticalLine(const CColLine &line,
	const CMatrix &matrix, CColModel &model,
	CColPoint &point, float &mindist, bool ignoreSeeThrough, CStoredCollPoly *poly)
{
	static CStoredCollPoly TempStoredPoly;
	int i;

	// transform line to model space
	// Why does the game seem to do this differently than above?
	CColLine newline(MultiplyInverse(matrix, line.p0), MultiplyInverse(matrix, line.p1));
	newline.p1.x = newline.p0.x;
	newline.p1.y = newline.p0.y;

	if(!TestVerticalLineBox(newline, model.boundingBox))
		return false;

	float coldist = mindist;
	for(i = 0; i < model.numSpheres; i++){
		if(IsSurfaceIgnored(ignoreSeeThrough, model.spheres[i].surface)) continue;
		ProcessLineSphere(newline, model.spheres[i], point, coldist);
	}

	for(i = 0; i < model.numBoxes; i++){
		if(IsSurfaceIgnored(ignoreSeeThrough, model.boxes[i].surface)) continue;
		ProcessLineBox(newline, model.boxes[i], point, coldist);
	}

	CalculateTrianglePlanes(&model);
	TempStoredPoly.valid = false;
	for(i = 0; i < model.numTriangles; i++){
		if(IsSurfaceIgnored(ignoreSeeThrough, model.triangles[i].surface)) continue;
		ProcessVerticalLineTriangle(newline, model.vertices, model.triangles[i], model.trianglePlanes[i], point, coldist, &TempStoredPoly);
	}

	if(coldist < mindist){
		MoveHitToWorld(matrix, point, TempStoredPoly, poly);
		mindist = coldist;
		return true;
	}
	return false;
}
#endif
