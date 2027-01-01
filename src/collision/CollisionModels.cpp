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

enum {
	MAXNUMSPHERES = 128,
	MAXNUMBOXES = 32,
	MAXNUMLINES = 16,
	MAXNUMTRIS = 600
};

#ifdef VU_COLLISION
#ifdef GTA_PS2
#define SPR(off) ((uint8*)(0x70000000 + (off)))
#else
static uint8 fakeSPR[16*1024];
#define SPR(off) ((uint8*)(fakeSPR + (off)))
#endif
#endif

#ifndef VU_COLLISION
static void
TransformSpheres(const CColModel &model, const CMatrix &matrix, CColSphere *spheres)
{
	for(int i = 0; i < model.numSpheres; i++){
		CColSphere &s = model.spheres[i];
		spheres[i].Set(s.radius, matrix * s.center, s.surface, s.piece);
	}
}
#endif

#ifndef VU_COLLISION
static void
TransformLines(const CColModel &model, const CMatrix &matrix, CColLine *lines)
{
	for(int i = 0; i < model.numLines; i++)
		lines[i].Set(matrix * model.lines[i].p0, matrix * model.lines[i].p1);
}
#endif

#ifndef VU_COLLISION
static void
FindBoxesInSphere(CColModel &modelB, const CColSphere &bsphereAB, int *aBoxIndicesB, int &numBoxesB)
{
	for(int i = 0; i < modelB.numBoxes; i++)
		if(CCollision::TestSphereBox(bsphereAB, modelB.boxes[i]))
			aBoxIndicesB[numBoxesB++] = i;
}
#endif

#ifndef VU_COLLISION
static void
FindTrianglesInSphere(CColModel &modelB, const CColSphere &bsphereAB, int *aTriangleIndicesB, int &numTrianglesB)
{
	for(int i = 0; i < modelB.numTriangles; i++)
		if(CCollision::TestSphereTriangle(bsphereAB, modelB.vertices, modelB.triangles[i], modelB.trianglePlanes[i]))
			aTriangleIndicesB[numTrianglesB++] = i;
}

struct VolumesNearSpheres
{
	CColSphere *aSpheresA;
	int *aSphereIndicesA;
	int *aSphereIndicesB;
	int numSpheresB;
	int *aBoxIndicesB;
	int numBoxesB;
	int *aTriangleIndicesB;
	int numTrianglesB;
	CColPoint *spherepoints;
	int numCollisions;
};

static bool
CollideSphereWithVolumes(int i, CColModel &modelB, const VolumesNearSpheres &volumes)
{
	int j;

	float coldist = 1.0e24f;
	bool hasCollided = false;

	for(j = 0; j < volumes.numSpheresB; j++)
		hasCollided |= CCollision::ProcessSphereSphere(
			volumes.aSpheresA[volumes.aSphereIndicesA[i]],
			modelB.spheres[volumes.aSphereIndicesB[j]],
			volumes.spherepoints[volumes.numCollisions], coldist);
	for(j = 0; j < volumes.numBoxesB; j++)
		hasCollided |= CCollision::ProcessSphereBox(
			volumes.aSpheresA[volumes.aSphereIndicesA[i]],
			modelB.boxes[volumes.aBoxIndicesB[j]],
			volumes.spherepoints[volumes.numCollisions], coldist);
	for(j = 0; j < volumes.numTrianglesB; j++)
		hasCollided |= CCollision::ProcessSphereTriangle(
			volumes.aSpheresA[volumes.aSphereIndicesA[i]],
			{ modelB.vertices,
			  &modelB.triangles[volumes.aTriangleIndicesB[j]],
			  &modelB.trianglePlanes[volumes.aTriangleIndicesB[j]] },
			volumes.spherepoints[volumes.numCollisions], coldist);

	return hasCollided;
}

struct VolumesNearLines
{
	CColLine *aLinesA;
	int *aLineIndicesA;
	int *aSphereIndicesB;
	int numSpheresB;
	int *aBoxIndicesB;
	int numBoxesB;
	int *aTriangleIndicesB;
	int numTrianglesB;
	CColPoint *linepoints;
	float *linedists;
	bool *aCollided;
};

static void
CollideLineWithVolumes(int i, CColModel &modelB, const VolumesNearLines &volumes)
{
	int j;

	volumes.aCollided[i] = false;

	for(j = 0; j < volumes.numSpheresB; j++)
		volumes.aCollided[i] |= CCollision::ProcessLineSphere(
			volumes.aLinesA[volumes.aLineIndicesA[i]],
			modelB.spheres[volumes.aSphereIndicesB[j]],
			volumes.linepoints[volumes.aLineIndicesA[i]],
			volumes.linedists[volumes.aLineIndicesA[i]]);
	for(j = 0; j < volumes.numBoxesB; j++)
		volumes.aCollided[i] |= CCollision::ProcessLineBox(
			volumes.aLinesA[volumes.aLineIndicesA[i]],
			modelB.boxes[volumes.aBoxIndicesB[j]],
			volumes.linepoints[volumes.aLineIndicesA[i]],
			volumes.linedists[volumes.aLineIndicesA[i]]);
	for(j = 0; j < volumes.numTrianglesB; j++)
		volumes.aCollided[i] |= CCollision::ProcessLineTriangle(
			volumes.aLinesA[volumes.aLineIndicesA[i]],
			{ modelB.vertices,
			  &modelB.triangles[volumes.aTriangleIndicesB[j]],
			  &modelB.trianglePlanes[volumes.aTriangleIndicesB[j]] },
			volumes.linepoints[volumes.aLineIndicesA[i]],
			volumes.linedists[volumes.aLineIndicesA[i]]);
}

struct ModelsAndMatrix
{
	CColModel *modelA;
	CColModel *modelB;
	CMatrix *matBA;
};

static void
FindSpheresNearBox(const ModelsAndMatrix &models, int *aSphereIndicesB, int &numSpheresB)
{
	CColSphere s;
	int i;
	for(i = 0; i < models.modelB->numSpheres; i++){
		s.radius = models.modelB->spheres[i].radius;
		s.center = *models.matBA * models.modelB->spheres[i].center;
		if(CCollision::TestSphereBox(s, models.modelA->boundingBox))
			aSphereIndicesB[numSpheresB++] = i;
	}
}

struct SpheresInOtherSpace
{
	CColModel *modelA;
	CColModel *modelB;
	CColSphere *aSpheresA;
};

static void
FindSpheresInBox(const SpheresInOtherSpace &spheres, int *aSphereIndicesA, int &numSpheresA)
{
	int i;
	for(i = 0; i < spheres.modelA->numSpheres; i++)
		if(CCollision::TestSphereBox(spheres.aSpheresA[i], spheres.modelB->boundingBox))
			aSphereIndicesA[numSpheresA++] = i;
}

struct SpheresAndVolumes
{
	CColSphere *aSpheresA;
	int *aSphereIndicesA;
	int numSpheresA;
	int *aSphereIndicesB;
	int numSpheresB;
	int *aBoxIndicesB;
	int numBoxesB;
	int *aTriangleIndicesB;
	int numTrianglesB;
};

static int
CollideSpheres(CColModel &modelB, const SpheresAndVolumes &vols, CColPoint *spherepoints)
{
	int i;
	int numCollisions = 0;
	for(i = 0; i < vols.numSpheresA; i++){
		bool hasCollided = CollideSphereWithVolumes(i, modelB, { vols.aSpheresA, vols.aSphereIndicesA, vols.aSphereIndicesB, vols.numSpheresB, vols.aBoxIndicesB, vols.numBoxesB, vols.aTriangleIndicesB, vols.numTrianglesB, spherepoints, numCollisions });

		if(hasCollided)
			numCollisions++;
	}
	return numCollisions;
}
#endif

static bool
HasNoVolumeNearby(int numSpheresB, int numBoxesB, int numTrianglesB)
{
	return numSpheresB == 0 && numBoxesB == 0 && numTrianglesB == 0;
}

static void
MovePointToWorld(const CMatrix &matrixB, CColPoint &point)
{
	point.point = matrixB * point.point;
	point.normal = Multiply3x3(matrixB, point.normal);
}

static void
MovePointsToWorld(const CMatrix &matrixB, CColPoint *spherepoints, int numCollisions)
{
	int i;

	// TODO: both VU0 macros
	for(i = 0; i < numCollisions; i++){
		MovePointToWorld(matrixB, spherepoints[i]);
	}
}

#ifndef VU_COLLISION
static void
TakeAllLines(const CColModel &modelA, int *aLineIndicesA, int &numLinesA)
{
	int i;
	for(i = 0; i < modelA.numLines; i++)
		aLineIndicesA[numLinesA++] = i;
}

struct LinesOfModel
{
	int *aLineIndicesA;
	int numLinesA;
	bool *aCollided;
};

static void
MoveLinePointsToWorld(const CMatrix &matrixB, const LinesOfModel &lines, CColPoint *linepoints)
{
	int i, j;
	for(i = 0; i < lines.numLinesA; i++)
		if(lines.aCollided[i]){
			j = lines.aLineIndicesA[i];
			MovePointToWorld(matrixB, linepoints[j]);
		}
}
#endif

#ifdef VU_COLLISION
static CColTriangle*
UnpackTriangle(CColModel &modelB, int i, VuTriangle &vutri)
{
	CColTriangle *tri = &modelB.triangles[i];
	modelB.vertices[tri->a].Unpack(vutri.v0);
	modelB.vertices[tri->b].Unpack(vutri.v1);
	modelB.vertices[tri->c].Unpack(vutri.v2);
	modelB.trianglePlanes[i].Unpack(vutri.plane);
	return tri;
}

struct TrianglesNearSphere
{
	CColSphere *sphA;
	CVuVector *vusphA;
	int32 *aTriangleIndicesB;
	int numTrianglesB;
	CColPoint *spherepoints;
	int numCollisions;
};

// Reads the result of the vector unit for this triangle
static void
CheckSphereResult(const TrianglesNearSphere &triangles, const CColTriangle *lasttri, bool &hasCollided)
{
	CVuVector point, normal;
	float depth;
	bool registeredCol;
	if(GetVUresult(point, normal, depth)){
		depth = triangles.sphA->radius - depth;
		if(depth > triangles.spherepoints[triangles.numCollisions].depth){
			triangles.spherepoints[triangles.numCollisions].point = point;
			triangles.spherepoints[triangles.numCollisions].normal = normal;
			triangles.spherepoints[triangles.numCollisions].Set(depth,
				triangles.sphA->surface, triangles.sphA->piece, lasttri->surface, 0);
			registeredCol = true;
		}else
			registeredCol = false;
	}else
		registeredCol = false;

	if(registeredCol)
		hasCollided = true;
}

static void
CollideSphereWithVuTriangles(CColModel &modelB, const TrianglesNearSphere &triangles, bool &hasCollided)
{
	int j, k;

	if(triangles.numTrianglesB){
		CColTriangle *lasttri;

		VuTriangle vutri;
		// process the first triangle
		k = triangles.aTriangleIndicesB[0];
		CColTriangle *tri = UnpackTriangle(modelB, k, vutri);

		SphereToTriangleCollisionCompressed(*triangles.vusphA, vutri);
		lasttri = tri;

		for(j = 1; j < triangles.numTrianglesB; j++){
			k = triangles.aTriangleIndicesB[j];
			// set up the next triangle while VU0 is running
			tri = UnpackTriangle(modelB, k, vutri);

			// check previous result
			// TODO: this looks inlined but triangles.spherepoints[triangles.numCollisions] does not...
			CheckSphereResult(triangles, lasttri, hasCollided);

			// kick off this one
			SphereToTriangleCollisionCompressed(*triangles.vusphA, vutri);
			lasttri = tri;
		}

		// check last result
		// TODO: this looks inlined but triangles.spherepoints[triangles.numCollisions] does not...
		CheckSphereResult(triangles, lasttri, hasCollided);
	}
}

struct VolumesNearSphere
{
	CColSphere *sphA;
	CVuVector *vusphA;
	int32 *aSphereIndicesB;
	int numSpheresB;
	int32 *aBoxIndicesB;
	int numBoxesB;
	CColPoint *spherepoints;
	int numCollisions;
};

static void
CollideSphereWithBoxes(CColModel &modelB, const VolumesNearSphere &near, float &coldist, bool &hasCollided)
{
	int j;

	for(j = 0; j < near.numBoxesB; j++)
		if(CCollision::ProcessSphereBox(*(CColSphere*)near.vusphA, modelB.boxes[near.aBoxIndicesB[j]],
				near.spherepoints[near.numCollisions], coldist)){
			near.spherepoints[near.numCollisions].Set(
				near.sphA->surface, near.sphA->piece,
				modelB.boxes[near.aBoxIndicesB[j]].surface, modelB.boxes[near.aBoxIndicesB[j]].piece);
			hasCollided = true;
		}
}

static void
CollideSphereWithSpheresAndBoxes(CColModel &modelB, const VolumesNearSphere &near, float &coldist, bool &hasCollided)
{
	int j;

	for(j = 0; j < near.numSpheresB; j++)
		// This actually looks like something was inlined here
		if(CCollision::ProcessSphereSphere(*(CColSphere*)near.vusphA, modelB.spheres[near.aSphereIndicesB[j]],
				near.spherepoints[near.numCollisions], coldist)){
			near.spherepoints[near.numCollisions].Set(
				near.sphA->surface, near.sphA->piece,
				modelB.spheres[near.aSphereIndicesB[j]].surface, modelB.spheres[near.aSphereIndicesB[j]].piece);
			hasCollided = true;
		}
	CollideSphereWithBoxes(modelB, near, coldist, hasCollided);
}

struct TrianglesNearLine
{
	CVuVector *lineA;
	int32 *aTriangleIndicesB;
	int numTrianglesB;
	CColPoint *linepoints;
	float *linedists;
	bool *aCollided;
	int i;
};

// Reads the result of the vector unit for this triangle
static void
CheckLineResult(const TrianglesNearLine &triangles, const CColTriangle *lasttri)
{
	CVuVector point, normal;
	float dist;
	bool registeredCol;
	if(GetVUresult(point, normal, dist)){
		if(dist < triangles.linedists[triangles.i]){
			triangles.linepoints[triangles.i].point = point;
			triangles.linepoints[triangles.i].normal = normal;
			triangles.linedists[triangles.i] = dist;
			triangles.linepoints[triangles.i].Set(0, 0, lasttri->surface, 0);
			registeredCol = true;
		}else
			registeredCol = false;
	}else
		registeredCol = false;

	if(registeredCol)
		triangles.aCollided[triangles.i] = true;
}

static void
CollideLineWithVuTriangles(CColModel &modelB, const TrianglesNearLine &triangles)
{
	int j, k;

	if(triangles.numTrianglesB){
		CColTriangle *lasttri;

		VuTriangle vutri;
		// process the first triangle
		k = triangles.aTriangleIndicesB[0];
		CColTriangle *tri = UnpackTriangle(modelB, k, vutri);

		LineToTriangleCollisionCompressed(triangles.lineA[0], triangles.lineA[1], vutri);
		lasttri = tri;

		for(j = 1; j < triangles.numTrianglesB; j++){
			k = triangles.aTriangleIndicesB[j];
			// set up the next triangle while VU0 is running
			CColTriangle *tri = UnpackTriangle(modelB, k, vutri);

			// check previous result
			// TODO: this again somewhat looks inlined
			CheckLineResult(triangles, lasttri);

			// kick of this one
			LineToTriangleCollisionCompressed(triangles.lineA[0], triangles.lineA[1], vutri);
			lasttri = tri;
		}

		// check last result
		CheckLineResult(triangles, lasttri);
	}
}

static void
FindTrianglesInSphereWithVu(CColModel &modelB, const CVuVector &bsphereAB, int32 *aTriangleIndicesB, int &numTrianglesB)
{
	int i;

	if(modelB.numTriangles){
		VuTriangle vutri;
		// process the first triangle
		CColTriangle *tri = UnpackTriangle(modelB, 0, vutri);

		SphereToTriangleCollisionCompressed(bsphereAB, vutri);

		for(i = 1; i < modelB.numTriangles; i++){
			// set up the next triangle while VU0 is running
			tri = UnpackTriangle(modelB, i, vutri);

			// check previous result
			if(GetVUresult())
				aTriangleIndicesB[numTrianglesB++] = i-1;

			// kick off this one
			SphereToTriangleCollisionCompressed(bsphereAB, vutri);
		}

		// check last result
		if(GetVUresult())
			aTriangleIndicesB[numTrianglesB++] = i-1;
	}
}

static void
FindBoxesInVuSphere(CColModel &modelB, const CVuVector &bsphereAB, int32 *aBoxIndicesB, int &numBoxesB)
{
	int i;

	for(i = 0; i < modelB.numBoxes; i++)
		if(CCollision::TestSphereBox(*(CColSphere*)&bsphereAB, modelB.boxes[i]))
			aBoxIndicesB[numBoxesB++] = i;
}

static int
FindVuSpheresInBox(const CColModel &modelA, const CColModel &modelB, const CVuVector *aSpheresA, int32 *aSphereIndicesA)
{
	int i;

	int numSpheresA = 0;
	for(i = 0; i < modelA.numSpheres; i++)
		if(CCollision::TestSphereBox(*(CColSphere*)&aSpheresA[i], modelB.boundingBox))
			aSphereIndicesA[numSpheresA++] = i;

	return numSpheresA;
}

static void
SetRadiusOfSpheres(const CColModel &model, CVuVector *aSpheres)
{
	int i;

	for(i = 0; i < model.numSpheres; i++)
		aSpheres[i].w = model.spheres[i].radius;
}

struct VolumesNearLine
{
	CVuVector *lineA;
	int32 *aSphereIndicesB;
	int numSpheresB;
	int32 *aBoxIndicesB;
	int numBoxesB;
	CColPoint *linepoints;
	float *linedists;
	bool *aCollided;
	int i;
};

static void
CollideLineWithBoxes(CColModel &modelB, const VolumesNearLine &near)
{
	int j;

	for(j = 0; j < near.numBoxesB; j++)
		if(CCollision::ProcessLineBox(*(CColLine*)near.lineA, modelB.boxes[near.aBoxIndicesB[j]],
				near.linepoints[near.i], near.linedists[near.i])){
			near.linepoints[near.i].Set(0, 0,
				modelB.boxes[near.aBoxIndicesB[j]].surface, modelB.boxes[near.aBoxIndicesB[j]].piece);
			near.aCollided[near.i] = true;
		}
}

static void
CollideLineWithSpheresAndBoxes(CColModel &modelB, const VolumesNearLine &near)
{
	int j;

	for(j = 0; j < near.numSpheresB; j++)
		if(CCollision::ProcessLineSphere(*(CColLine*)near.lineA, modelB.spheres[near.aSphereIndicesB[j]],
				near.linepoints[near.i], near.linedists[near.i])){
			near.linepoints[near.i].Set(0, 0,
#ifdef FIX_BUGS
				modelB.spheres[near.aSphereIndicesB[j]].surface, modelB.spheres[near.aSphereIndicesB[j]].piece);
#else
				modelB.spheres[j].surface, modelB.spheres[j].piece);
#endif
			near.aCollided[near.i] = true;
		}
	CollideLineWithBoxes(modelB, near);
}

struct VuSpheresAndVolumes
{
	CColModel *modelA;
	CVuVector *aSpheresA;
	int32 *aSphereIndicesA;
	int numSpheresA;
	int32 *aSphereIndicesB;
	int numSpheresB;
	int32 *aBoxIndicesB;
	int numBoxesB;
	int32 *aTriangleIndicesB;
	int numTrianglesB;
};

static int
CollideVuSpheres(CColModel &modelB, const VuSpheresAndVolumes &vols, CColPoint *spherepoints)
{
	int i;
	int numCollisions = 0;
	spherepoints[numCollisions].depth = -1.0f;
	for(i = 0; i < vols.numSpheresA; i++){
		float coldist = 1.0e24f;
		bool hasCollided = false;
		CColSphere *sphA = &vols.modelA->spheres[vols.aSphereIndicesA[i]];
		CVuVector *vusphA = &vols.aSpheresA[vols.aSphereIndicesA[i]];

		CollideSphereWithSpheresAndBoxes(modelB, { sphA, vusphA, vols.aSphereIndicesB, vols.numSpheresB, vols.aBoxIndicesB, vols.numBoxesB, spherepoints, numCollisions }, coldist, hasCollided);
		CollideSphereWithVuTriangles(modelB, { sphA, vusphA, vols.aTriangleIndicesB, vols.numTrianglesB, spherepoints, numCollisions }, hasCollided);

		if(hasCollided){
			numCollisions++;
			if(numCollisions == MAX_COLLISION_POINTS)
				break;
			spherepoints[numCollisions].depth = -1.0f;
		}
	}
	return numCollisions;
}

struct VuLinesAndVolumes
{
	CColModel *modelA;
	CVuVector *aLinesA;
	int32 *aSphereIndicesB;
	int numSpheresB;
	int32 *aBoxIndicesB;
	int numBoxesB;
	int32 *aTriangleIndicesB;
	int numTrianglesB;
	CColPoint *linepoints;
	float *linedists;
	bool *aCollided;
};

static void
CollideVuLines(const CMatrix &matrixB, CColModel &modelB, const VuLinesAndVolumes &vols)
{
	int i;
	for(i = 0; i < vols.modelA->numLines; i++){
		vols.aCollided[i] = false;
		CVuVector *lineA = &vols.aLinesA[i*2];

		CollideLineWithSpheresAndBoxes(modelB, { lineA, vols.aSphereIndicesB, vols.numSpheresB, vols.aBoxIndicesB, vols.numBoxesB, vols.linepoints, vols.linedists, vols.aCollided, i });
		CollideLineWithVuTriangles(modelB, { lineA, vols.aTriangleIndicesB, vols.numTrianglesB, vols.linepoints, vols.linedists, vols.aCollided, i });

		if(vols.aCollided[i]){
			// TODO: both VU0 macros
			MovePointToWorld(matrixB, vols.linepoints[i]);
		}
	}
}

struct VuSpheresOfModels
{
	CColModel *modelA;
	CColModel *modelB;
	CVuVector *aSpheresB;
};

static void
FindVuSpheresNearBox(const VuSpheresOfModels &spheres, int32 *aSphereIndicesB, int &numSpheresB)
{
	int i;
	for(i = 0; i < spheres.modelB->numSpheres; i++)
		if(CCollision::TestSphereBox(*(CColSphere*)&spheres.aSpheresB[i], spheres.modelA->boundingBox))
			aSphereIndicesB[numSpheresB++] = i;
}
#endif

// This checks model A's spheres and lines against model B's spheres, boxes and triangles.
// Returns the number of A's spheres that collide.
// Returned ColPoints are in world space.
// NB: only vehicles can have col models with lines, exactly 4, one for each wheel
// Two models and where they are
struct PlacedModels
{
	const CMatrix *matrixA;
	CColModel *modelA;
	const CMatrix *matrixB;
	CColModel *modelB;
};

// Where the points go in which two models touch
struct PointsToFill
{
	CColPoint *spherepoints;
	CColPoint *linepoints;
	float *linedists;
};

#ifdef VU_COLLISION
static int32
CollideModels(const PlacedModels &models, const PointsToFill &found)
{
	const CMatrix &matrixA = *models.matrixA;
	const CMatrix &matrixB = *models.matrixB;
	CColModel &modelA = *models.modelA;
	CColModel &modelB = *models.modelB;

	CVuVector *aSpheresA = (CVuVector*)SPR(0x0000);
	CVuVector *aSpheresB = (CVuVector*)SPR(0x0800);
	CVuVector *aLinesA = (CVuVector*)SPR(0x1000);
	int32 *aSphereIndicesA = (int32*)SPR(0x1200);
	int32 *aSphereIndicesB = (int32*)SPR(0x1400);
	int32 *aBoxIndicesB = (int32*)SPR(0x1600);
	int32 *aTriangleIndicesB = (int32*)SPR(0x1680);
	bool *aCollided = (bool*)SPR(0x1FE0);
	CMatrix &matAB = *(CMatrix*)SPR(0x1FF0);
	CMatrix &matBA = *(CMatrix*)SPR(0x2040);

#ifdef FIX_BUGS
	// actually not needed on PS2 because *= doesn't update attachment
	// and on PC the attachment happens to be zero. still nicer to make sure
	matAB.m_attachment = nil;
	matBA.m_attachment = nil;
#endif

	// From model A space to model B space
	Invert(matrixB, matAB);
	matAB *= matrixA;

	CVuVector bsphereAB;	// bounding sphere of A in B space
	TransformPoint(bsphereAB, matAB, modelA.boundingSphere.center);	// inlined
	bsphereAB.w = modelA.boundingSphere.radius;
	if(!CCollision::TestSphereBox(*(CColSphere*)&bsphereAB, modelB.boundingBox))
		return 0;

	// transform modelA's spheres and lines to B space
	TransformPoints(aSpheresA, modelA.numSpheres, matAB, &modelA.spheres->center, sizeof(CColSphere));
	SetRadiusOfSpheres(modelA, aSpheresA);
	TransformPoints(aLinesA, modelA.numLines*2, matAB, &modelA.lines->p0, sizeof(CColLine)/2);

	// Test them against model B's bounding volumes
	int numSpheresA = FindVuSpheresInBox(modelA, modelB, aSpheresA, aSphereIndicesA);
	// No collision
	if(numSpheresA == 0 && modelA.numLines == 0)
		return 0;


	// B to A space
	Invert(matrixA, matBA);
	matBA *= matrixB;

	// transform modelB's spheres to A space
	TransformPoints(aSpheresB, modelB.numSpheres, matBA, &modelB.spheres->center, sizeof(CColSphere));
	SetRadiusOfSpheres(modelB, aSpheresB);

	// Check model B against A's bounding volumes
	int numSpheresB = 0;
	int numBoxesB = 0;
	int numTrianglesB = 0;
	FindVuSpheresNearBox({ &modelA, &modelB, aSpheresB }, aSphereIndicesB, numSpheresB);
	FindBoxesInVuSphere(modelB, bsphereAB, aBoxIndicesB, numBoxesB);
	CCollision::CalculateTrianglePlanes(&modelB);
	FindTrianglesInSphereWithVu(modelB, bsphereAB, aTriangleIndicesB, numTrianglesB);
	// No collision
	if(HasNoVolumeNearby(numSpheresB, numBoxesB, numTrianglesB))
		return 0;

	// We now have the collision volumes in A and B that are worth processing.

	// Process A's spheres against B's collision volumes
	int numCollisions = CollideVuSpheres(modelB, { &modelA, aSpheresA, aSphereIndicesA, numSpheresA, aSphereIndicesB, numSpheresB, aBoxIndicesB, numBoxesB, aTriangleIndicesB, numTrianglesB }, found.spherepoints);
	MovePointsToWorld(matrixB, found.spherepoints, numCollisions);

	// And the same thing for the lines in A
	CollideVuLines(matrixB, modelB, { &modelA, aLinesA, aSphereIndicesB, numSpheresB, aBoxIndicesB, numBoxesB, aTriangleIndicesB, numTrianglesB, found.linepoints, found.linedists, aCollided });

	return numCollisions;	// sphere collisions
}
#else
static int32
CollideModels(const PlacedModels &models, const PointsToFill &found)
{
	const CMatrix &matrixA = *models.matrixA;
	const CMatrix &matrixB = *models.matrixB;
	CColModel &modelA = *models.modelA;
	CColModel &modelB = *models.modelB;

	static int aSphereIndicesA[MAXNUMSPHERES];
	static int aLineIndicesA[MAXNUMLINES];
	static int aSphereIndicesB[MAXNUMSPHERES];
	static int aBoxIndicesB[MAXNUMBOXES];
	static int aTriangleIndicesB[MAXNUMTRIS];
	static bool aCollided[MAXNUMLINES];
	static CColSphere aSpheresA[MAXNUMSPHERES];
	static CColLine aLinesA[MAXNUMLINES];
	static CMatrix matAB, matBA;
	int i;

	assert(modelA.numSpheres <= MAXNUMSPHERES);
	assert(modelA.numLines <= MAXNUMLINES);

	// From model A space to model B space
	matAB = Invert(matrixB, matAB);
	matAB *= matrixA;

	CColSphere bsphereAB;	// bounding sphere of A in B space
	bsphereAB.radius = modelA.boundingSphere.radius;
	bsphereAB.center = matAB * modelA.boundingSphere.center;
	if(!CCollision::TestSphereBox(bsphereAB, modelB.boundingBox))
		return 0;
	// B to A space
	matBA = Invert(matrixA, matBA);
	matBA *= matrixB;

	// transform modelA's spheres and lines to B space
	TransformSpheres(modelA, matAB, aSpheresA);
	TransformLines(modelA, matAB, aLinesA);

	// Test them against model B's bounding volumes
	int numSpheresA = 0;
	int numLinesA = 0;
	FindSpheresInBox({ &modelA, &modelB, aSpheresA }, aSphereIndicesA, numSpheresA);
	// no actual check???
	TakeAllLines(modelA, aLineIndicesA, numLinesA);
	// No collision
	if(numSpheresA == 0 && numLinesA == 0)
		return 0;

	// Check model B against A's bounding volumes
	int numSpheresB = 0;
	int numBoxesB = 0;
	int numTrianglesB = 0;
	FindSpheresNearBox({ &modelA, &modelB, &matBA }, aSphereIndicesB, numSpheresB);
	FindBoxesInSphere(modelB, bsphereAB, aBoxIndicesB, numBoxesB);
	CCollision::CalculateTrianglePlanes(&modelB);
	FindTrianglesInSphere(modelB, bsphereAB, aTriangleIndicesB, numTrianglesB);
	assert(numSpheresB <= MAXNUMSPHERES);
	assert(numBoxesB <= MAXNUMBOXES);
	assert(numTrianglesB <= MAXNUMTRIS);
	// No collision
	if(HasNoVolumeNearby(numSpheresB, numBoxesB, numTrianglesB))
		return 0;

	// We now have the collision volumes in A and B that are worth processing.

	// Process A's spheres against B's collision volumes
	int numCollisions = CollideSpheres(modelB, { aSpheresA, aSphereIndicesA, numSpheresA, aSphereIndicesB, numSpheresB, aBoxIndicesB, numBoxesB, aTriangleIndicesB, numTrianglesB }, found.spherepoints);
	MovePointsToWorld(matrixB, found.spherepoints, numCollisions);

	// And the same thing for the lines in A
	for(i = 0; i < numLinesA; i++){
		CollideLineWithVolumes(i, modelB, { aLinesA, aLineIndicesA, aSphereIndicesB, numSpheresB, aBoxIndicesB, numBoxesB, aTriangleIndicesB, numTrianglesB, found.linepoints, found.linedists, aCollided });
	}
	MoveLinePointsToWorld(matrixB, { aLineIndicesA, numLinesA, aCollided }, found.linepoints);

	return numCollisions;	// sphere collisions
}
#endif

int32
CCollision::ProcessColModels(const CMatrix &matrixA, CColModel &modelA,
	const CMatrix &matrixB, CColModel &modelB,
	CColPoint *spherepoints, CColPoint *linepoints, float *linedists)
{
	return CollideModels({ &matrixA, &modelA, &matrixB, &modelB }, { spherepoints, linepoints, linedists });
}
