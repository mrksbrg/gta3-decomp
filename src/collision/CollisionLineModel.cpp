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

#ifdef VU_COLLISION
static void
ProcessSphereAndSurface(const CColLine &line, const CColSphere &sphere, CColPoint &point, float &coldist)
{
	if(CCollision::ProcessLineSphere(line, sphere, point, coldist))
		point.Set(0, 0, sphere.surface, sphere.piece);
}
#endif

#ifdef VU_COLLISION
static void
ProcessBoxAndSurface(const CColLine &line, const CColBox &box, CColPoint &point, float &coldist)
{
	if(CCollision::ProcessLineBox(line, box, point, coldist))
		point.Set(0, 0, box.surface, box.piece);
}

// A line in the space of a model as the vector unit takes it, and what it can hit there
struct VuLineAtModel
{
	CVuVector *line;
	CColModel *model;
	bool ignoreSeeThrough;
};

static void
HitSpheresVu(const VuLineAtModel &at, CColPoint &point, float &coldist)
{
	int i;
	for(i = 0; i < at.model->numSpheres; i++){
		if(IsSurfaceIgnored(at.ignoreSeeThrough, at.model->spheres[i].surface)) continue;
		ProcessSphereAndSurface(*(CColLine*)at.line, at.model->spheres[i], point, coldist);
	}
}

static void
HitBoxesVu(const VuLineAtModel &at, CColPoint &point, float &coldist)
{
	int i;
	for(i = 0; i < at.model->numBoxes; i++){
		if(IsSurfaceIgnored(at.ignoreSeeThrough, at.model->boxes[i].surface)) continue;
		ProcessBoxAndSurface(*(CColLine*)at.line, at.model->boxes[i], point, coldist);
	}
}

// Gives the first triangle that counts to the vector unit
static void
SendFirstTriangle(const VuLineAtModel &at, int &i, VuTriangle &vutri, CColTriangle *&lasttri)
{
	for(i = 0; i < at.model->numTriangles; i++){
		if(IsSurfaceIgnored(at.ignoreSeeThrough, at.model->triangles[i].surface)) continue;

		CColTriangle *tri = &at.model->triangles[i];
		at.model->vertices[tri->a].Unpack(vutri.v0);
		at.model->vertices[tri->b].Unpack(vutri.v1);
		at.model->vertices[tri->c].Unpack(vutri.v2);
		at.model->trianglePlanes[i].Unpack(vutri.plane);

		LineToTriangleCollisionCompressed(at.line[0], at.line[1], vutri);
		lasttri = tri;
		break;
	}
}

// Where the line hit the last triangle that was sent
struct VuHit
{
	CVuVector *pnt;
	CVuVector *normal;
	float dist;
	CColTriangle *tri;
};

static void
TakeCloserHit(const VuHit &hit, CColPoint &point, float &coldist)
{
	if(hit.dist < coldist){
		point.point = *hit.pnt;
		point.normal = *hit.normal;
		point.Set(0, 0, hit.tri->surface, 0);
		coldist = hit.dist;
	}
}

static void
HitTrianglesVu(const VuLineAtModel &at, CColPoint &point, float &coldist)
{
	int i;
	VuTriangle vutri;
	CColTriangle *lasttri = nil;
	SendFirstTriangle(at, i, vutri, lasttri);
#ifdef FIX_BUGS
	// no need to check first again
	i++;
#endif
	CVuVector pnt, normal;
	float dist;
	for(; i < at.model->numTriangles; i++){
		if(IsSurfaceIgnored(at.ignoreSeeThrough, at.model->triangles[i].surface)) continue;

		CColTriangle *tri = &at.model->triangles[i];
		at.model->vertices[tri->a].Unpack(vutri.v0);
		at.model->vertices[tri->b].Unpack(vutri.v1);
		at.model->vertices[tri->c].Unpack(vutri.v2);
		at.model->trianglePlanes[i].Unpack(vutri.plane);

		if(GetVUresult(pnt, normal, dist))
			TakeCloserHit({ &pnt, &normal, dist, lasttri }, point, coldist);

		LineToTriangleCollisionCompressed(at.line[0], at.line[1], vutri);
		lasttri = tri;
	}
	if(lasttri && GetVUresult(pnt, normal, dist))
		TakeCloserHit({ &pnt, &normal, dist, lasttri }, point, coldist);
}
#endif

#ifndef VU_COLLISION
static void
MoveHitToWorld(const CMatrix &matrix, CColPoint &point)
{
	point.point = matrix * point.point;
	point.normal = Multiply3x3(matrix, point.normal);
}

// A line in the space of a model, and what it can hit there
struct LineAtModel
{
	const CColLine *line;
	CColModel *model;
	bool ignoreSeeThrough;
};

static void
HitSpheres(const LineAtModel &at, CColPoint &point, float &coldist)
{
	int i;
	for(i = 0; i < at.model->numSpheres; i++){
		if(IsSurfaceIgnored(at.ignoreSeeThrough, at.model->spheres[i].surface)) continue;
		CCollision::ProcessLineSphere(*at.line, at.model->spheres[i], point, coldist);
	}
}

static void
HitBoxes(const LineAtModel &at, CColPoint &point, float &coldist)
{
	int i;
	for(i = 0; i < at.model->numBoxes; i++){
		if(IsSurfaceIgnored(at.ignoreSeeThrough, at.model->boxes[i].surface)) continue;
		CCollision::ProcessLineBox(*at.line, at.model->boxes[i], point, coldist);
	}
}

static void
HitTriangles(const LineAtModel &at, CColPoint &point, float &coldist)
{
	int i;
	for(i = 0; i < at.model->numTriangles; i++){
		if(IsSurfaceIgnored(at.ignoreSeeThrough, at.model->triangles[i].surface)) continue;
		CCollision::ProcessLineTriangle(*at.line, { at.model->vertices, &at.model->triangles[i], &at.model->trianglePlanes[i] }, point, coldist);
	}
}
#endif

bool
CCollision::ProcessLineOfSight(const CColLine &line,
	const CMatrix &matrix, CColModel &model, const CPointInSight &inSight)
{
#ifdef VU_COLLISION
	CMatrix matTransform;

	// transform line to model space
	Invert(matrix, matTransform);
	CVuVector newline[2];
	TransformPoints(newline, 2, matTransform, &line.p0, sizeof(CColLine)/2);

	if(*inSight.mindist < 1.0f)
		newline[1] = newline[0] + (newline[1] - newline[0])**inSight.mindist;

	// If we don't intersect with the bounding box, no chance on the rest
	if(!TestLineBox(*(CColLine*)newline, model.boundingBox))
		return false;

	float coldist = 1.0f;
	HitSpheresVu({ newline, &model, inSight.ignoreSeeThrough }, *inSight.point, coldist);

	HitBoxesVu({ newline, &model, inSight.ignoreSeeThrough }, *inSight.point, coldist);

	CalculateTrianglePlanes(&model);
	HitTrianglesVu({ newline, &model, inSight.ignoreSeeThrough }, *inSight.point, coldist);

	if(coldist < 1.0f){
		inSight.point->point = matrix * inSight.point->point;
		inSight.point->normal = Multiply3x3(matrix, inSight.point->normal);
		*inSight.mindist *= coldist;
		return true;
	}
	return false;
#else
	static CMatrix matTransform;

	// transform line to model space
	Invert(matrix, matTransform);
	CColLine newline(matTransform * line.p0, matTransform * line.p1);

	// If we don't intersect with the bounding box, no chance on the rest
	if(!TestLineBox(newline, model.boundingBox))
		return false;

	float coldist = *inSight.mindist;
	HitSpheres({ &newline, &model, inSight.ignoreSeeThrough }, *inSight.point, coldist);

	HitBoxes({ &newline, &model, inSight.ignoreSeeThrough }, *inSight.point, coldist);

	CalculateTrianglePlanes(&model);
	HitTriangles({ &newline, &model, inSight.ignoreSeeThrough }, *inSight.point, coldist);

	if(coldist < *inSight.mindist){
		MoveHitToWorld(matrix, *inSight.point);
		*inSight.mindist = coldist;
		return true;
	}
	return false;
#endif
}
