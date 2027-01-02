// The old and the new ProcessColModels side by side: models with any number of spheres and lines, of which few or many are near; each call with the numbers in all that it gets, their order, and the answer compared
// settings: VU_COLLISION, FIX_BUGS
// missed: CollideModels: `+` for `*` in `CColModel &modelA = *models.modelA;`, a + for the star of a pointer does not compile; with the other setting the line is left out
// missed: CollideModels: `+` for `*` in `CColModel &modelB = *models.modelB;`, a + for the star of a pointer does not compile; with the other setting the line is left out
// missed: CollideModels: `+` for `*` in `CMatrix &matAB = *(CMatrix*)SPR(0x1FF0);`, a + for the star of a pointer does not compile; with the other setting the line is left out
// missed: CollideModels: `+` for `*` in `CMatrix &matBA = *(CMatrix*)SPR(0x2040);`, a + for the star of a pointer does not compile; with the other setting the line is left out
// missed: CollideModels: `+` for `*` in `CVuVector *aLinesA = (CVuVector*)SPR(0x1000);`, a + for the star of a pointer does not compile; with the other setting the line is left out
// missed: CollideModels: `+` for `*` in `CVuVector *aSpheresA = (CVuVector*)SPR(0x0000);`, a + for the star of a pointer does not compile; with the other setting the line is left out
// missed: CollideModels: `+` for `*` in `CVuVector *aSpheresB = (CVuVector*)SPR(0x0800);`, a + for the star of a pointer does not compile; with the other setting the line is left out
// missed: CollideModels: `+` for `*` in `bool *aCollided = (bool*)SPR(0x1FE0);`, a + for the star of a pointer does not compile; with the other setting the line is left out
// missed: CollideModels: `+` for `*` in `const CMatrix &matrixA = *models.matrixA;`, a + for the star of a pointer does not compile; with the other setting the line is left out
// missed: CollideModels: `+` for `*` in `const CMatrix &matrixB = *models.matrixB;`, a + for the star of a pointer does not compile; with the other setting the line is left out
// missed: CollideModels: `+` for `*` in `if(!CCollision::TestSphereBox(*(CColSphere*)&bsphereAB, modelB.boundingBox))`, a + for the star of a pointer does not compile; with the other setting the line is left out
// missed: CollideModels: `+` for `*` in `int32 *aBoxIndicesB = (int32*)SPR(0x1600);`, a + for the star of a pointer does not compile; with the other setting the line is left out
// missed: CollideModels: `+` for `*` in `int32 *aSphereIndicesA = (int32*)SPR(0x1200);`, a + for the star of a pointer does not compile; with the other setting the line is left out
// missed: CollideModels: `+` for `*` in `int32 *aSphereIndicesB = (int32*)SPR(0x1400);`, a + for the star of a pointer does not compile; with the other setting the line is left out
// missed: CollideModels: `+` for `*` in `int32 *aTriangleIndicesB = (int32*)SPR(0x1680);`, a + for the star of a pointer does not compile; with the other setting the line is left out
#include <cstdio>
#include <cstdint>
#include <cstdlib>
#include <cstring>
#include <vector>
typedef uint8_t uint8; typedef uint32_t uint32; typedef int32_t int32; typedef int16_t int16; typedef uint8 bool8;
std::vector<uint32>*lg; __declspec(noinline) void L(uint32 v){if(lg->size()>100000)exit(3);lg->push_back(v);} __declspec(noinline) void F(float f){uint32 u;memcpy(&u,&f,4);L(u);}
uint32 sd=1; __declspec(noinline) uint32 R(uint32 n){sd^=sd<<13;sd^=sd>>17;sd^=sd<<5;return (sd*2654435769u>>7)%n;}
#include <cassert>
#define nil nullptr
enum{MAXNUMSPHERES=128,MAXNUMBOXES=32,MAXNUMLINES=16,MAXNUMTRIS=600};
struct CVector{float x,y,z;};struct CVuVector{float x,y,z,w;operator CVector()const{CVector v={x,y,z};return v;}};struct CMatrix{uint32 id;void*m_attachment;CMatrix(){}CMatrix&operator*=(const CMatrix&o){L(50);L(id);L(o.id);id=id*31+o.id;L(m_attachment==0);m_attachment=this;return *this;}};
CMatrix&Invert(const CMatrix&a,CMatrix&b){L(51);L(a.id);b.id=a.id*17+1;return b;}CVector operator*(const CMatrix&m,const CVector&v){L(52);L(m.id);F(v.x);CVector r={v.x+m.id%97,v.y*2,v.z-1};return r;}
CMatrix&operator+=(CMatrix&a,const CMatrix&o){L(53);L(a.id);L(o.id);a.id=a.id*37+o.id;return a;}CVector operator+(const CMatrix&m,const CVector&v){L(54);L(m.id);F(v.x);return v;}
struct CColSphere{CVector center;float radius;};struct CColLine{CVector p0;int a;CVector p1;int b;};struct CColBox{int id;};struct CColPoint{int id;};
struct CColModel{CColSphere boundingSphere;CColBox boundingBox;int16 numSpheres,numLines,numBoxes,numTriangles;CColSphere*spheres;CColLine*lines;int id;};
uint32 kind;void V(const CVector&v){F(v.x);F(v.y);F(v.z);}void S(const CColSphere&s){V(s.center);F(s.radius);}
bool Some(){return kind==0?R(2)!=0:kind==1?R(12)==0:true;}
struct CCollision{static bool TestSphereBox(const CColSphere&s,const CColBox&b){L(1);S(s);L(b.id);return R(9)!=0;}static void CalculateTrianglePlanes(CColModel*m){L(2);L(m->id);}
static int32 ProcessColModels(const CMatrix&matrixA,CColModel&modelA,const CMatrix&matrixB,CColModel&modelB,CColPoint*spherepoints,CColPoint*linepoints,float*linedists);};
template<class T>void Ints(const T*a,int c){L(c);for(int i=0;i<c;i++)L(a[i]);}template<class T>void Pick(T*a,int&c,int from,int most){for(int i=0;i<from&&c<most;i++)if(Some())a[c++]=i;}
static bool HasNoVolumeNearby(int a,int b,int c){L(3);L(a);L(b);L(c);return a==0&&b==0&&c==0;}CColPoint*thePoints,*theLinePoints;float*theDists;
static void MovePointsToWorld(const CMatrix&m,CColPoint*p,int c){L(4);L(m.id);L(p==thePoints);L(c);for(int i=0;i<c;i++){L(p[i].id);p[i].id+=m.id;}}
#ifdef VU_COLLISION
#define SPR(off) ((uint8*)(fakeSPR + (off)))
struct VuSpheresOfModels
{
	CColModel *modelA;
	CColModel *modelB;
	CVuVector *aSpheresB;
};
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
static void Vus(const CVuVector*a,int c){L(c);for(int i=0;i<c;i++){F(a[i].x);F(a[i].y);F(a[i].z);F(a[i].w);}}
static void TransformPoint(CVuVector&out,const CMatrix&m,const CVector&v){L(5);L(m.id);V(v);out.x=v.x+m.id%89;out.y=v.y;out.z=v.z*3;out.w=7;}
static void TransformPoints(CVuVector*out,int c,const CMatrix&m,const CVector*in,int stride){L(6);L(c);L(m.id);L(stride);for(int i=0;i<c;i++){CVector v=*(const CVector*)((const uint8*)in+i*stride);V(v);out[i].x=v.x+m.id%83;out[i].y=v.y;out[i].z=v.z;out[i].w=1;}}
static void SetRadiusOfSpheres(const CColModel&m,CVuVector*a){L(7);L(m.id);for(int i=0;i<m.numSpheres;i++)a[i].w=m.spheres[i].radius;}
static int FindVuSpheresInBox(const CColModel&a,const CColModel&b,const CVuVector*s,int32*x){L(8);L(a.id);L(b.id);Vus(s,a.numSpheres);int c=0;Pick(x,c,a.numSpheres,128);return c;}
static void FindVuSpheresNearBox(const VuSpheresOfModels&s,int32*x,int&c){L(9);L(s.modelA->id);L(s.modelB->id);Vus(s.aSpheresB,s.modelB->numSpheres);L(c);Pick(x,c,s.modelB->numSpheres,128);}
static void FindBoxesInVuSphere(CColModel&b,const CVuVector&s,int32*x,int&c){L(10);L(b.id);Vus(&s,1);L(c);Pick(x,c,b.numBoxes,32);}
static void FindTrianglesInSphereWithVu(CColModel&b,const CVuVector&s,int32*x,int&c){L(11);L(b.id);Vus(&s,1);L(c);Pick(x,c,b.numTriangles,600);}
static int CollideVuSpheres(CColModel&b,const VuSpheresAndVolumes&v,CColPoint*p){L(12);L(b.id);L(v.modelA->id);Vus(v.aSpheresA,v.modelA->numSpheres);Ints(v.aSphereIndicesA,v.numSpheresA);Ints(v.aSphereIndicesB,v.numSpheresB);Ints(v.aBoxIndicesB,v.numBoxesB);Ints(v.aTriangleIndicesB,v.numTrianglesB);L(p==thePoints);int c=R(v.numSpheresA+1);for(int i=0;i<c;i++)p[i].id=R(999);return c;}
static void CollideVuLines(const CMatrix&m,CColModel&b,const VuLinesAndVolumes&v){L(13);L(m.id);L(b.id);L(v.modelA->id);Vus(v.aLinesA,v.modelA->numLines*2);Ints(v.aSphereIndicesB,v.numSpheresB);Ints(v.aBoxIndicesB,v.numBoxesB);Ints(v.aTriangleIndicesB,v.numTrianglesB);L(v.linepoints==theLinePoints);L(v.linedists==theDists);v.aCollided[0]=R(2);for(int i=0;i<v.modelA->numLines;i++){v.linepoints[i].id=R(99);v.linedists[i]=(float)R(99);}}
#else
struct ModelsAndMatrix
{
	CColModel *modelA;
	CColModel *modelB;
	CMatrix *matBA;
};
struct SpheresInOtherSpace
{
	CColModel *modelA;
	CColModel *modelB;
	CColSphere *aSpheresA;
};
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
struct LinesOfModel
{
	int *aLineIndicesA;
	int numLinesA;
	bool *aCollided;
};
static void TransformSpheres(const CColModel&a,const CMatrix&m,CColSphere*s){L(20);L(a.id);L(m.id);for(int i=0;i<a.numSpheres;i++){s[i]=a.spheres[i];s[i].center.x+=m.id%83;}}
static void TransformLines(const CColModel&a,const CMatrix&m,CColLine*l){L(21);L(a.id);L(m.id);for(int i=0;i<a.numLines;i++){l[i]=a.lines[i];l[i].p0.x+=m.id%83;}}
static void FindSpheresInBox(const SpheresInOtherSpace&s,int*x,int&c){L(22);L(s.modelA->id);L(s.modelB->id);for(int i=0;i<s.modelA->numSpheres;i++)S(s.aSpheresA[i]);L(c);Pick(x,c,s.modelA->numSpheres,128);}
static void TakeAllLines(const CColModel&a,int*x,int&c){L(23);L(a.id);L(c);for(int i=0;i<a.numLines;i++)x[c++]=i;}
static void FindSpheresNearBox(const ModelsAndMatrix&s,int*x,int&c){L(24);L(s.modelA->id);L(s.modelB->id);L(s.matBA->id);L(c);Pick(x,c,s.modelB->numSpheres,128);}
static void FindBoxesInSphere(CColModel&b,const CColSphere&s,int*x,int&c){L(25);L(b.id);S(s);L(c);Pick(x,c,b.numBoxes,32);}
static void FindTrianglesInSphere(CColModel&b,const CColSphere&s,int*x,int&c){L(26);L(b.id);S(s);L(c);Pick(x,c,b.numTriangles,600);}
static int CollideSpheres(CColModel&b,const SpheresAndVolumes&v,CColPoint*p){L(27);L(b.id);for(int i=0;i<v.numSpheresA;i++)S(v.aSpheresA[v.aSphereIndicesA[i]]);Ints(v.aSphereIndicesA,v.numSpheresA);Ints(v.aSphereIndicesB,v.numSpheresB);Ints(v.aBoxIndicesB,v.numBoxesB);Ints(v.aTriangleIndicesB,v.numTrianglesB);L(p==thePoints);int c=R(v.numSpheresA+1);for(int i=0;i<c;i++)p[i].id=R(999);return c;}
static void CollideLineWithVolumes(int i,CColModel&b,const VolumesNearLines&v){L(28);L(i);L(b.id);int j=v.aLineIndicesA[i];L(j);V(v.aLinesA[j].p0);V(v.aLinesA[j].p1);Ints(v.aSphereIndicesB,v.numSpheresB);Ints(v.aBoxIndicesB,v.numBoxesB);Ints(v.aTriangleIndicesB,v.numTrianglesB);L(v.linepoints==theLinePoints);L(v.linedists==theDists);v.aCollided[i]=R(2)!=0;v.linepoints[j].id=R(99);v.linedists[j]=(float)R(99);}
static void MoveLinePointsToWorld(const CMatrix&m,const LinesOfModel&l,CColPoint*p){L(29);L(m.id);Ints(l.aLineIndicesA,l.numLinesA);Ints(l.aCollided,l.numLinesA);L(p==theLinePoints);}
#endif
namespace Old {
struct CCollision : ::CCollision { static int32 ProcessColModels(const CMatrix &matrixA, CColModel &modelA, const CMatrix &matrixB, CColModel &modelB, CColPoint *spherepoints, CColPoint *linepoints, float *linedists); };
#ifdef VU_COLLISION
static uint8 fakeSPR[16*1024];
#endif
int32
CCollision::ProcessColModels(const CMatrix &matrixA, CColModel &modelA,
	const CMatrix &matrixB, CColModel &modelB,
	CColPoint *spherepoints, CColPoint *linepoints, float *linedists)
{
#ifdef VU_COLLISION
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
	if(!TestSphereBox(*(CColSphere*)&bsphereAB, modelB.boundingBox))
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
	CalculateTrianglePlanes(&modelB);
	FindTrianglesInSphereWithVu(modelB, bsphereAB, aTriangleIndicesB, numTrianglesB);
	// No collision
	if(HasNoVolumeNearby(numSpheresB, numBoxesB, numTrianglesB))
		return 0;

	// We now have the collision volumes in A and B that are worth processing.

	// Process A's spheres against B's collision volumes
	int numCollisions = CollideVuSpheres(modelB, { &modelA, aSpheresA, aSphereIndicesA, numSpheresA, aSphereIndicesB, numSpheresB, aBoxIndicesB, numBoxesB, aTriangleIndicesB, numTrianglesB }, spherepoints);
	MovePointsToWorld(matrixB, spherepoints, numCollisions);

	// And the same thing for the lines in A
	CollideVuLines(matrixB, modelB, { &modelA, aLinesA, aSphereIndicesB, numSpheresB, aBoxIndicesB, numBoxesB, aTriangleIndicesB, numTrianglesB, linepoints, linedists, aCollided });

	return numCollisions;	// sphere collisions
#else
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
	if(!TestSphereBox(bsphereAB, modelB.boundingBox))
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
	CalculateTrianglePlanes(&modelB);
	FindTrianglesInSphere(modelB, bsphereAB, aTriangleIndicesB, numTrianglesB);
	assert(numSpheresB <= MAXNUMSPHERES);
	assert(numBoxesB <= MAXNUMBOXES);
	assert(numTrianglesB <= MAXNUMTRIS);
	// No collision
	if(HasNoVolumeNearby(numSpheresB, numBoxesB, numTrianglesB))
		return 0;

	// We now have the collision volumes in A and B that are worth processing.

	// Process A's spheres against B's collision volumes
	int numCollisions = CollideSpheres(modelB, { aSpheresA, aSphereIndicesA, numSpheresA, aSphereIndicesB, numSpheresB, aBoxIndicesB, numBoxesB, aTriangleIndicesB, numTrianglesB }, spherepoints);
	MovePointsToWorld(matrixB, spherepoints, numCollisions);

	// And the same thing for the lines in A
	for(i = 0; i < numLinesA; i++){
		CollideLineWithVolumes(i, modelB, { aLinesA, aLineIndicesA, aSphereIndicesB, numSpheresB, aBoxIndicesB, numBoxesB, aTriangleIndicesB, numTrianglesB, linepoints, linedists, aCollided });
	}
	MoveLinePointsToWorld(matrixB, { aLineIndicesA, numLinesA, aCollided }, linepoints);

	return numCollisions;	// sphere collisions
#endif
}
}
// END OF OLD
namespace New {
struct CCollision : ::CCollision { static int32 ProcessColModels(const CMatrix &matrixA, CColModel &modelA, const CMatrix &matrixB, CColModel &modelB, CColPoint *spherepoints, CColPoint *linepoints, float *linedists); };
#ifdef VU_COLLISION
static uint8 fakeSPR[16*1024];
#endif
struct ModelsToCollide
{
	const CMatrix *matrixA;
	CColModel *modelA;
	const CMatrix *matrixB;
	CColModel *modelB;
};

#ifdef VU_COLLISION
static int32
CollideModels(const ModelsToCollide &models, CColPoint *spherepoints, CColPoint *linepoints, float *linedists)
{
	const CMatrix &matrixA = *models.matrixA;
	CColModel &modelA = *models.modelA;
	const CMatrix &matrixB = *models.matrixB;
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
	int numCollisions = CollideVuSpheres(modelB, { &modelA, aSpheresA, aSphereIndicesA, numSpheresA, aSphereIndicesB, numSpheresB, aBoxIndicesB, numBoxesB, aTriangleIndicesB, numTrianglesB }, spherepoints);
	MovePointsToWorld(matrixB, spherepoints, numCollisions);

	// And the same thing for the lines in A
	CollideVuLines(matrixB, modelB, { &modelA, aLinesA, aSphereIndicesB, numSpheresB, aBoxIndicesB, numBoxesB, aTriangleIndicesB, numTrianglesB, linepoints, linedists, aCollided });

	return numCollisions;	// sphere collisions
}
#else
static int32
CollideModels(const ModelsToCollide &models, CColPoint *spherepoints, CColPoint *linepoints, float *linedists)
{
	const CMatrix &matrixA = *models.matrixA;
	CColModel &modelA = *models.modelA;
	const CMatrix &matrixB = *models.matrixB;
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
	int numCollisions = CollideSpheres(modelB, { aSpheresA, aSphereIndicesA, numSpheresA, aSphereIndicesB, numSpheresB, aBoxIndicesB, numBoxesB, aTriangleIndicesB, numTrianglesB }, spherepoints);
	MovePointsToWorld(matrixB, spherepoints, numCollisions);

	// And the same thing for the lines in A
	for(i = 0; i < numLinesA; i++){
		CollideLineWithVolumes(i, modelB, { aLinesA, aLineIndicesA, aSphereIndicesB, numSpheresB, aBoxIndicesB, numBoxesB, aTriangleIndicesB, numTrianglesB, linepoints, linedists, aCollided });
	}
	MoveLinePointsToWorld(matrixB, { aLineIndicesA, numLinesA, aCollided }, linepoints);

	return numCollisions;	// sphere collisions
}
#endif

// This checks model A's spheres and lines against model B's spheres, boxes and triangles.
// Returns the number of A's spheres that collide.
// Returned ColPoints are in world space.
// NB: only vehicles can have col models with lines, exactly 4, one for each wheel
int32
CCollision::ProcessColModels(const CMatrix &matrixA, CColModel &modelA,
	const CMatrix &matrixB, CColModel &modelB,
	CColPoint *spherepoints, CColPoint *linepoints, float *linedists)
{
	return CollideModels({ &matrixA, &modelA, &matrixB, &modelB }, spherepoints, linepoints, linedists);
}
}
// END OF NEW

struct Model{CColModel m;CColSphere s[128];CColLine l[16];};void Make(Model&a,int id){CColModel&m=a.m;m.id=id;m.numSpheres=R(9);m.numLines=R(2)?4:0;m.numBoxes=R(5);m.numTriangles=R(9);m.boundingBox.id=id+5;m.boundingSphere.radius=(float)R(50);m.boundingSphere.center.x=(float)R(50);m.boundingSphere.center.y=(float)R(50);m.boundingSphere.center.z=(float)R(50);
m.spheres=a.s;m.lines=a.l;if(R(300)==0){kind=2;m.numSpheres=128;m.numLines=16;m.numBoxes=32;m.numTriangles=600;}for(int i=0;i<m.numSpheres;i++){a.s[i].radius=(float)R(90);a.s[i].center.x=(float)R(90);a.s[i].center.y=(float)R(90);a.s[i].center.z=(float)R(90);}for(int i=0;i<m.numLines;i++){a.l[i].p0.x=(float)R(90);a.l[i].p0.y=(float)R(90);a.l[i].p0.z=(float)R(90);a.l[i].p1.x=(float)R(90);a.l[i].p1.y=(float)R(90);a.l[i].p1.z=(float)R(90);}}
template<class F_>void run(uint32 seed,F_ go){sd=seed;kind=R(3);Model a,b;Make(a,100);Make(b,200);if(R(4)==0)b.m.numSpheres=b.m.numBoxes=b.m.numTriangles=0;if(R(4)==0)a.m.numSpheres=0;CMatrix x,y;x.id=R(900);y.id=R(900);CColPoint p[128]={},q[16]={};float d[16]={};thePoints=p;theLinePoints=q;theDists=d;
L(go(x,a.m,y,b.m,p,q,d));L(99);for(int i=0;i<128;i++)L(p[i].id);for(int i=0;i<16;i++){L(q[i].id);F(d[i]);}L(sd);}
#define GO(N) [](CMatrix&x,CColModel&a,CMatrix&y,CColModel&b,CColPoint*p,CColPoint*q,float*d){return N::CCollision::ProcessColModels(x,a,y,b,p,q,d);}
int main(){std::vector<uint32>a,b;const int n=150000;for(int k=1;k<=n;k++){a.clear();lg=&a;run(k*2654435u+1,GO(Old));b.clear();lg=&b;run(k*2654435u+1,GO(New));if(a!=b){printf("differs: pair %d\n",k);return 1;}}printf("same: %d pairs\n",n);}
