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

// A line in the space of a model, and what it can hit there
struct VerticalLineAtModel
{
	const CColLine *line;
	CColModel *model;
	bool ignoreSeeThrough;
};

static void
HitSpheres(const VerticalLineAtModel &at, CColPoint &point, float &coldist)
{
	int i;
	for(i = 0; i < at.model->numSpheres; i++){
		if(IsSurfaceIgnored(at.ignoreSeeThrough, at.model->spheres[i].surface)) continue;
		CCollision::ProcessLineSphere(*at.line, at.model->spheres[i], point, coldist);
	}
}

static void
HitBoxes(const VerticalLineAtModel &at, CColPoint &point, float &coldist)
{
	int i;
	for(i = 0; i < at.model->numBoxes; i++){
		if(IsSurfaceIgnored(at.ignoreSeeThrough, at.model->boxes[i].surface)) continue;
		CCollision::ProcessLineBox(*at.line, at.model->boxes[i], point, coldist);
	}
}

static void
HitTriangles(const VerticalLineAtModel &at, CColPoint &point, float &coldist, CStoredCollPoly *poly)
{
	int i;
	for(i = 0; i < at.model->numTriangles; i++){
		if(IsSurfaceIgnored(at.ignoreSeeThrough, at.model->triangles[i].surface)) continue;
		CCollision::ProcessVerticalLineTriangle(*at.line, { at.model->vertices, &at.model->triangles[i], &at.model->trianglePlanes[i] }, { &point, &coldist, poly });
	}
}
#endif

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
#endif

#ifdef VU_COLLISION
// What the vector unit says about a triangle that it has checked
struct VuTriangleHit
{
	const CVuVector *pnt;
	const CVuVector *normal;
	float dist;
	uint8 surface;
};

static bool
RegisterHit(const VuTriangleHit &hit, CColPoint &point, float &coldist)
{
	if(hit.dist < coldist){
		point.point = *hit.pnt;
		point.normal = *hit.normal;
		point.Set(0, 0, hit.surface, 0);
		coldist = hit.dist;
		return true;
	}else
		return false;
}

// A line in the space of a model as the vector unit takes it, and what it can hit there
struct VuVerticalLineAtModel
{
	CVuVector *line;
	CColModel *model;
	bool ignoreSeeThrough;
};

static void
HitSpheresVu(const VuVerticalLineAtModel &at, CColPoint &point, float &coldist)
{
	int i;
	for(i = 0; i < at.model->numSpheres; i++){
		if(IsSurfaceIgnored(at.ignoreSeeThrough, at.model->spheres[i].surface)) continue;
		ProcessSphereAndSurface(*(CColLine*)at.line, at.model->spheres[i], point, coldist);
	}
}

static void
HitBoxesVu(const VuVerticalLineAtModel &at, CColPoint &point, float &coldist)
{
	int i;
	for(i = 0; i < at.model->numBoxes; i++){
		if(IsSurfaceIgnored(at.ignoreSeeThrough, at.model->boxes[i].surface)) continue;
		ProcessBoxAndSurface(*(CColLine*)at.line, at.model->boxes[i], point, coldist);
	}
}

static void
StoreTriangle(CStoredCollPoly &TempStoredPoly, const CColModel &model, const CColTriangle *lasttri)
{
	TempStoredPoly.verts[0] = model.vertices[lasttri->a].Get();
	TempStoredPoly.verts[1] = model.vertices[lasttri->b].Get();
	TempStoredPoly.verts[2] = model.vertices[lasttri->c].Get();
	TempStoredPoly.valid = true;
}

static void
StoreIfRegistered(bool registeredCol, CStoredCollPoly &TempStoredPoly, const CColModel &model, const CColTriangle *lasttri)
{
	if(registeredCol){
		StoreTriangle(TempStoredPoly, model, lasttri);
	}
}

// Gives the first triangle that counts to the vector unit
static void
SendFirstTriangle(const VuVerticalLineAtModel &at, int &i, VuTriangle &vutri, CColTriangle *&lasttri)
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

static void
MoveTriangleToWorld(const CMatrix &matrix, const CStoredCollPoly &TempStoredPoly, CStoredCollPoly *poly)
{
	if(TempStoredPoly.valid && poly){
		*poly = TempStoredPoly;
		poly->verts[0] = matrix * CVector(poly->verts[0]);
		poly->verts[1] = matrix * CVector(poly->verts[1]);
		poly->verts[2] = matrix * CVector(poly->verts[2]);
	}
}

static void
HitTrianglesVu(const VuVerticalLineAtModel &at, CColPoint &point, float &coldist, CStoredCollPoly &TempStoredPoly)
{
	int i;
	bool registeredCol;
	CColTriangle *lasttri = nil;
	VuTriangle vutri;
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

		if(GetVUresult(pnt, normal, dist)){
			registeredCol = RegisterHit({ &pnt, &normal, dist, lasttri->surface }, point, coldist);
		}else
			registeredCol = false;

		StoreIfRegistered(registeredCol, TempStoredPoly, *at.model, lasttri);

		LineToTriangleCollisionCompressed(at.line[0], at.line[1], vutri);
		lasttri = tri;
	}
	if(lasttri && GetVUresult(pnt, normal, dist)){
		registeredCol = RegisterHit({ &pnt, &normal, dist, lasttri->surface }, point, coldist);
	}else
		registeredCol = false;

	StoreIfRegistered(registeredCol, TempStoredPoly, *at.model, lasttri);
}
#endif

bool
CCollision::ProcessVerticalLine(const CColLine &line,
	const CMatrix &matrix, CColModel &model,
	CColPoint &point, float &mindist, bool ignoreSeeThrough, CStoredCollPoly *poly)
{
#ifdef VU_COLLISION
	static CStoredCollPoly TempStoredPoly;
	CMatrix matTransform;

	// transform line to model space
	Invert(matrix, matTransform);
	CVuVector newline[2];
	TransformPoints(newline, 2, matTransform, &line.p0, sizeof(CColLine)/2);

	if(mindist < 1.0f)
		newline[1] = newline[0] + (newline[1] - newline[0])*mindist;

	if(!TestLineBox(*(CColLine*)newline, model.boundingBox))
		return false;

	float coldist = 1.0f;
	HitSpheresVu({ newline, &model, ignoreSeeThrough }, point, coldist);

	HitBoxesVu({ newline, &model, ignoreSeeThrough }, point, coldist);

	CalculateTrianglePlanes(&model);
	TempStoredPoly.valid = false;
	if(model.numTriangles){
		HitTrianglesVu({ newline, &model, ignoreSeeThrough }, point, coldist, TempStoredPoly);
	}

	if(coldist < 1.0f){
		point.point = matrix * point.point;
		point.normal = Multiply3x3(matrix, point.normal);
		MoveTriangleToWorld(matrix, TempStoredPoly, poly);
		mindist *= coldist;
		return true;
	}
	return false;
#else
	static CStoredCollPoly TempStoredPoly;

	// transform line to model space
	// Why does the game seem to do this differently than above?
	CColLine newline(MultiplyInverse(matrix, line.p0), MultiplyInverse(matrix, line.p1));
	newline.p1.x = newline.p0.x;
	newline.p1.y = newline.p0.y;

	if(!TestVerticalLineBox(newline, model.boundingBox))
		return false;

	float coldist = mindist;
	HitSpheres({ &newline, &model, ignoreSeeThrough }, point, coldist);

	HitBoxes({ &newline, &model, ignoreSeeThrough }, point, coldist);

	CalculateTrianglePlanes(&model);
	TempStoredPoly.valid = false;
	HitTriangles({ &newline, &model, ignoreSeeThrough }, point, coldist, &TempStoredPoly);

	if(coldist < mindist){
		MoveHitToWorld(matrix, point, TempStoredPoly, poly);
		mindist = coldist;
		return true;
	}
	return false;
#endif
}
