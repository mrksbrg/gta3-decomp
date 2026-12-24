#include "common.h"
#include "ColModel.h"
#include "Game.h"
#include "MemoryHeap.h"

CColModel::CColModel(void)
{
	numSpheres = 0;
	spheres = nil;
	numLines = 0;
	lines = nil;
	numBoxes = 0;
	boxes = nil;
	numTriangles = 0;
	vertices = nil;
	triangles = nil;
	trianglePlanes = nil;
	level = CGame::currLevel;
	ownsCollisionVolumes = true;
}

CColModel::~CColModel(void)
{
	RemoveCollisionVolumes();
	RemoveTrianglePlanes();
}

void
CColModel::RemoveCollisionVolumes(void)
{
	if(ownsCollisionVolumes){
		RwFree(spheres);
		RwFree(lines);
		RwFree(boxes);
		RwFree(vertices);
		RwFree(triangles);
	}
	numSpheres = 0;
	numLines = 0;
	numBoxes = 0;
	numTriangles = 0;
	spheres = nil;
	lines = nil;
	boxes = nil;
	vertices = nil;
	triangles = nil;
}

void
CColModel::CalculateTrianglePlanes(void)
{
	PUSH_MEMID(MEMID_COLLISION);

	// HACK: allocate space for one more element to stuff the link pointer into
	trianglePlanes = (CColTrianglePlane*)RwMalloc(sizeof(CColTrianglePlane) * (numTriangles+1));
	REGISTER_MEMPTR(&trianglePlanes);
	for(int i = 0; i < numTriangles; i++)
		trianglePlanes[i].Set(vertices, triangles[i]);

	POP_MEMID();
}

void
CColModel::RemoveTrianglePlanes(void)
{
	RwFree(trianglePlanes);
	trianglePlanes = nil;
}

void
CColModel::SetLinkPtr(CLink<CColModel*> *lptr)
{
	assert(trianglePlanes);
	*(CLink<CColModel*>**)ALIGNPTR(&trianglePlanes[numTriangles]) = lptr;
}

CLink<CColModel*>*
CColModel::GetLinkPtr(void)
{
	assert(trianglePlanes);
	return *(CLink<CColModel*>**)ALIGNPTR(&trianglePlanes[numTriangles]);
}

void
CColModel::GetTrianglePoint(CVector &v, int i) const
{
	v = vertices[i].Get();
}

static void
FreeSpheres(CColModel *model)
{
	model->numSpheres = 0;
	if(model->spheres)
		RwFree(model->spheres);
	model->spheres = nil;
}

static void
ResizeAndCopySpheres(CColModel *model, const CColModel &other)
{
	int i;

	if(model->numSpheres != other.numSpheres){
		model->numSpheres = other.numSpheres;
		if(model->spheres)
			RwFree(model->spheres);
		model->spheres = (CColSphere*)RwMalloc(model->numSpheres*sizeof(CColSphere));
	}
	for(i = 0; i < model->numSpheres; i++)
		model->spheres[i] = other.spheres[i];
}

static void
CopySpheres(CColModel *model, const CColModel &other)
{

	if(other.numSpheres){
		ResizeAndCopySpheres(model, other);
	}else{
		FreeSpheres(model);
	}
}

static void
CopyVertices(CColModel *model, const CColModel &other, int numVerts)
{
	int i;

	if(model->vertices)
		RwFree(model->vertices);
	if(numVerts){
		model->vertices = (CompressedVector*)RwMalloc(numVerts*sizeof(CompressedVector));
		for(i = 0; i < numVerts; i++)
			model->vertices[i] = other.vertices[i];
	}
}

static void
RemoveMesh(CColModel *model)
{
	model->numTriangles = 0;
	if(model->triangles)
		RwFree(model->triangles);
	model->triangles = nil;
	if(model->vertices)
		RwFree(model->vertices);
	model->vertices = nil;
}

static void
ResizeTriangles(CColModel *model, const CColModel &other)
{
	if(model->numTriangles != other.numTriangles){
		model->numTriangles = other.numTriangles;
		if(model->triangles)
			RwFree(model->triangles);
		model->triangles = (CColTriangle*)RwMalloc(model->numTriangles*sizeof(CColTriangle));
	}
}

static void
CopyUsedBoxes(CColModel *model, const CColModel &other)
{
	int i;

	if(model->numBoxes != other.numBoxes){
		model->numBoxes = other.numBoxes;
		if(model->boxes)
			RwFree(model->boxes);
		model->boxes = (CColBox*)RwMalloc(model->numBoxes*sizeof(CColBox));
	}
	for(i = 0; i < model->numBoxes; i++)
		model->boxes[i] = other.boxes[i];
}

static void
FreeLines(CColModel *model)
{
	model->numLines = 0;
	if(model->lines)
		RwFree(model->lines);
	model->lines = nil;
}

static void
FreeBoxes(CColModel *model)
{
	model->numBoxes = 0;
	if(model->boxes)
		RwFree(model->boxes);
	model->boxes = nil;
}

static void
CopyBoxes(CColModel *model, const CColModel &other)
{
	if(other.numBoxes){
		CopyUsedBoxes(model, other);
	}else{
		FreeBoxes(model);
	}
}

static void
CopyLines(CColModel *model, const CColModel &other, int &i)
{
	if(other.numLines){
		if(model->numLines != other.numLines){
			model->numLines = other.numLines;
			if(model->lines)
				RwFree(model->lines);
			model->lines = (CColLine*)RwMalloc(model->numLines*sizeof(CColLine));
		}
		for(i = 0; i < model->numLines; i++)
			model->lines[i] = other.lines[i];
	}else{
		FreeLines(model);
	}
}

CColModel&
CColModel::operator=(const CColModel &other)
{
	int i;
	int numVerts;

	boundingSphere = other.boundingSphere;
	boundingBox = other.boundingBox;

	// copy spheres
	CopySpheres(this, other);

	// copy lines
	CopyLines(this, other, i);

	// copy boxes
	CopyBoxes(this, other);

	// copy mesh
	if(other.numTriangles){
		// copy vertices
		numVerts = 0;
		for(i = 0; i < other.numTriangles; i++){
			if(other.triangles[i].a > numVerts)
				numVerts = other.triangles[i].a;
			if(other.triangles[i].b > numVerts)
				numVerts = other.triangles[i].b;
			if(other.triangles[i].c > numVerts)
				numVerts = other.triangles[i].c;
		}
		numVerts++;
		CopyVertices(this, other, numVerts);

		// copy triangles
		ResizeTriangles(this, other);
		for(i = 0; i < numTriangles; i++)
			triangles[i] = other.triangles[i];
	}else{
		RemoveMesh(this);
	}
	return *this;
}
