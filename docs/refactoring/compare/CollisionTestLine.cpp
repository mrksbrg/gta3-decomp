// The old and the new TestLineOfSight side by side: same models, and every test that they ask for compared. -DVU_COLLISION: the half for the vector unit
// settings: FIX_BUGS, VU_COLLISION
// drawn: src/collision/CollisionTestLine.cpp a8da82ee6 80a1f1f8a
// missed: CCollision::TestLineOfSight: `+` for `*` in `CColLine newline(matTransform * line.p0, matTransform * line.p1);`, it builds in no setting that holds this line
// missed: TestLineAgainstTriangles: `+` for `*` in `LineToTriangleCollisionCompressed(*(CVuVector*)&newline.p0, *(CVuVector*)&newline.p1, vutri);`, it builds in no setting that holds this line
// missed: UnpackTriangle: `+` for `*` in `CColTriangle *tri = &model.triangles[i];`, it builds in no setting that holds this line
// missed: CCollision::TestLineOfSight: `+` for `*` in `const CColLine &newline = *(CColLine*)ends;`, it builds in no setting that holds this line
#include <cstdio>
#include <cstdint>
#include <cstring>
#include <cmath>
#include <vector>
typedef uint8_t uint8; typedef uint32_t uint32; typedef int32_t int32; typedef int8_t int8; typedef uint16_t uint16; typedef int16_t int16; typedef uint16_t wchar; typedef uint8 bool8;
#define nil nullptr
#define ARRAY_SIZE(a) (sizeof(a)/sizeof(*(a)))
#define Min(a,b) ((a) < (b) ? (a) : (b))
#define Max(a,b) ((a) > (b) ? (a) : (b))
std::vector<uint32>*lg; void L(uint32 v){lg->push_back(v);} void F(float f){uint32 u;memcpy(&u,&f,4);L(u);} void S(const char*s){uint32 h=5;for(;*s;s++)h=h*33+*s;L(h);}
uint32 sd=1; uint32 R(uint32 n){sd^=sd<<13;sd^=sd>>17;sd^=sd<<5;return (sd*2654435769u>>7)%n;}
float v_[3]; // one after the other: a compiler may choose the order of arguments
#define VEC(a,b,c) (v_[0]=(a),v_[1]=(b),v_[2]=(c),CVector(v_[0],v_[1],v_[2]))
struct CVector{float x,y,z;CVector(){}CVector(float a,float b,float c):x(a),y(b),z(c){}float MagnitudeSqr()const{return x*x+y*y+z*z;}};
inline CVector operator-(const CVector&a,const CVector&b){return CVector(a.x-b.x,a.y-b.y,a.z-b.z);} inline float DotProduct(const CVector&a,const CVector&b){return a.x*b.x+a.y*b.y+a.z*b.z;} inline float Sqrt(float f){return sqrtf(f);}
struct alignas(16) CVuVector{float x,y,z,w;};
struct CMatrix{float f;};inline CVector operator*(const CMatrix&m,const CVector&v){L(1);F(m.f);return CVector(v.x+m.f,v.y,v.z);} void Invert(const CMatrix&a,CMatrix&b){L(2);b.f=-a.f;}
struct CColLine{CVector p0;int pad0;CVector p1;int pad1;CColLine(){}CColLine(const CVector&a,const CVector&b):p0(a),p1(b){}};
struct CColSphere{CVector center;float radius;uint8 surface;};struct CColBox{CVector min,max;uint8 surface;};struct CColTriangle{uint16 a,b,c;uint8 surface;};struct CColTrianglePlane{int n;void Unpack(CVuVector&v)const{v.x=n;}};struct CompressedVector{float n;void Unpack(CVuVector&v)const{v.x=n;}};
struct CColModel{int numSpheres,numBoxes,numTriangles;CColSphere spheres[6];CColBox boxes[6],boundingBox;CColTriangle triangles[8];CompressedVector vertices[12];CColTrianglePlane trianglePlanes[8];};
struct VuTriangle{CVuVector v0,v1,v2,plane;};
#if defined VU_COLLISION && !defined FIX_BUGS // the old code sends the first triangle twice here: only the answers are compared
#define V(x)
#else
#define V(x) x
#endif
int vu;void TransformPoints(CVuVector*o,int n,const CMatrix&m,const CVector*p,int step){L(3);L(n);L(step);for(int i=0;i<n;i++){const CVector&v=*(const CVector*)((const char*)p+i*step);o[i].x=v.x+m.f;o[i].y=v.y;o[i].z=v.z;}}
void LineToTriangleCollisionCompressed(const CVuVector&a,const CVuVector&b,VuTriangle&t){V(L(4));V(F(a.x));V(F(b.x));V(F(a.y));V(F(b.z));V(F(t.v0.x));V(F(t.v1.x));V(F(t.v2.x));V(F(t.plane.x));vu=((int)(a.x+b.y+t.v0.x*3+t.v1.x*5+t.v2.x*7+t.plane.x)%6+6)%6==0;}bool GetVUresult(){V(L(5));return vu;}
bool IsSeeThrough(uint8 s){V(L(6));V(L(s));return s>5;}
namespace Old {
struct CCollision{static bool TestLineSphere(const CColLine&,const CColSphere&);static bool TestLineOfSight(const CColLine&,const CMatrix&,CColModel&,bool);static void CalculateTrianglePlanes(CColModel*m){L(7);for(int i=0;i<m->numTriangles;i++)m->trianglePlanes[i].n=i*11;}
 static bool TestLineBox(const CColLine&l,const CColBox&b){L(8);F(l.p0.x);F(l.p1.z);F(b.min.x);return ((int)(l.p0.x+l.p1.y+b.min.x)%5+5)%5!=b.surface%5;}
 static bool TestLineTriangle(const CColLine&l,const CompressedVector*v,const CColTriangle&t,const CColTrianglePlane&p){L(9);F(l.p0.x);F(v[t.a].n);F(v[t.b].n);F(v[t.c].n);L(p.n);return ((int)(l.p1.x+v[t.a].n*3+p.n)%6+6)%6==0;}};

// Test if line segment intersects with sphere.
// If the first point is inside the sphere this test does not register a collision!
// The code is reversed from the original code and rather ugly, see Process for a clear version.
// TODO: actually rewrite this mess
bool
CCollision::TestLineSphere(const CColLine &line, const CColSphere &sph)
{
	CVector v01 = line.p1 - line.p0;	// vector from p0 to p1
	CVector v0c = sph.center - line.p0;	// vector from p0 to center
	float linesq = v01.MagnitudeSqr();
	// I leave in the strange -2 factors even though they serve no real purpose
	float projline = -2.0f * DotProduct(v01, v0c);	// project v0c onto line
	// Square of tangent from p0 multiplied by line length so we can compare with projline.
	// The length of the tangent would be this: Sqrt((c-p0)^2 - r^2).
	// Negative if p0 is inside the sphere! This breaks the test!
	float tansq = 4.0f * linesq *
		(sph.center.MagnitudeSqr() - 2.0f*DotProduct(sph.center, line.p0) + line.p0.MagnitudeSqr() - sph.radius*sph.radius);
	float diffsq = projline*projline - tansq;
	// if diffsq < 0 that means the line is a passant, so no intersection
	if(diffsq < 0.0f)
		return false;
	// projline (negative in GTA for some reason) is the point on the line
	// in the middle of the two intersection points (startin from p0).
	// Sqrt(diffsq) somehow works out to be the distance from that
	// midpoint to the intersection points.
	// So subtract that and get rid of the awkward scaling:
	float f = (-projline - Sqrt(diffsq)) / (2.0f*linesq);
	// f should now be in range [0, 1] for [p0, p1]
	return f >= 0.0f && f <= 1.0f;
}

static bool
IsSurfaceIgnored(bool ignoreSeeThrough, const uint8 &surface)
{
	return ignoreSeeThrough && IsSeeThrough(surface);
}

#ifndef VU_COLLISION
static bool
TestLineAgainstSpheres(const CColLine &newline, CColModel &model, bool ignoreSeeThrough)
{
	int i;

	for(i = 0; i < model.numSpheres; i++){
		if(IsSurfaceIgnored(ignoreSeeThrough, model.spheres[i].surface)) continue;
		if(CCollision::TestLineSphere(newline, model.spheres[i]))
			return true;
	}

	return false;
}

static bool
TestLineAgainstTriangles(const CColLine &newline, CColModel &model, bool ignoreSeeThrough)
{
	int i;

	CCollision::CalculateTrianglePlanes(&model);
	for(i = 0; i < model.numTriangles; i++){
		if(IsSurfaceIgnored(ignoreSeeThrough, model.triangles[i].surface)) continue;
		if(CCollision::TestLineTriangle(newline, model.vertices, model.triangles[i], model.trianglePlanes[i]))
			return true;
	}

	return false;
}

static bool
TestLineAgainstParts(const CColLine &newline, CColModel &model, bool ignoreSeeThrough)
{
	int i;

	if(TestLineAgainstSpheres(newline, model, ignoreSeeThrough))
		return true;

	for(i = 0; i < model.numBoxes; i++){
		if(IsSurfaceIgnored(ignoreSeeThrough, model.boxes[i].surface)) continue;
		if(CCollision::TestLineBox(newline, model.boxes[i]))
			return true;
	}

	return TestLineAgainstTriangles(newline, model, ignoreSeeThrough);
}
#endif

bool
CCollision::TestLineOfSight(const CColLine &line, const CMatrix &matrix, CColModel &model, bool ignoreSeeThrough)
{
#ifdef VU_COLLISION
	CMatrix matTransform;
	int i;

	// transform line to model space
	Invert(matrix, matTransform);
	CVuVector newline[2];
	TransformPoints(newline, 2, matTransform, &line.p0, sizeof(CColLine)/2);

	// If we don't intersect with the bounding box, no chance on the rest
	if(!TestLineBox(*(CColLine*)newline, model.boundingBox))
		return false;

	for(i = 0; i < model.numSpheres; i++){
		if(IsSurfaceIgnored(ignoreSeeThrough, model.spheres[i].surface)) continue;
		if(TestLineSphere(*(CColLine*)newline, model.spheres[i]))
			return true;
	}

	for(i = 0; i < model.numBoxes; i++){
		if(IsSurfaceIgnored(ignoreSeeThrough, model.boxes[i].surface)) continue;
		if(TestLineBox(*(CColLine*)newline, model.boxes[i]))
			return true;
	}

	CalculateTrianglePlanes(&model);
	int lastTest = -1;
	VuTriangle vutri;
	for(i = 0; i < model.numTriangles; i++){
		if(IsSurfaceIgnored(ignoreSeeThrough, model.triangles[i].surface)) continue;

		CColTriangle *tri = &model.triangles[i];
		model.vertices[tri->a].Unpack(vutri.v0);
		model.vertices[tri->b].Unpack(vutri.v1);
		model.vertices[tri->c].Unpack(vutri.v2);
		model.trianglePlanes[i].Unpack(vutri.plane);

		LineToTriangleCollisionCompressed(newline[0], newline[1], vutri);
		lastTest = i;
		break;
	}
#ifdef FIX_BUGS
	// no need to check first again
	i++;
#endif
	for(; i < model.numTriangles; i++){
		if(IsSurfaceIgnored(ignoreSeeThrough, model.triangles[i].surface)) continue;

		CColTriangle *tri = &model.triangles[i];
		model.vertices[tri->a].Unpack(vutri.v0);
		model.vertices[tri->b].Unpack(vutri.v1);
		model.vertices[tri->c].Unpack(vutri.v2);
		model.trianglePlanes[i].Unpack(vutri.plane);

		if(GetVUresult())
			return true;

		LineToTriangleCollisionCompressed(newline[0], newline[1], vutri);
		lastTest = i;

	}
	if(lastTest != -1 && GetVUresult())
		return true;

	return false;
#else
	static CMatrix matTransform;

	// transform line to model space
	Invert(matrix, matTransform);
	CColLine newline(matTransform * line.p0, matTransform * line.p1);

	// If we don't intersect with the bounding box, no chance on the rest
	if(!TestLineBox(newline, model.boundingBox))
		return false;

	return TestLineAgainstParts(newline, model, ignoreSeeThrough);
#endif
}
}
namespace New {
struct CCollision{static bool TestLineSphere(const CColLine&,const CColSphere&);static bool TestLineOfSight(const CColLine&,const CMatrix&,CColModel&,bool);static void CalculateTrianglePlanes(CColModel*m){L(7);for(int i=0;i<m->numTriangles;i++)m->trianglePlanes[i].n=i*11;}
 static bool TestLineBox(const CColLine&l,const CColBox&b){L(8);F(l.p0.x);F(l.p1.z);F(b.min.x);return ((int)(l.p0.x+l.p1.y+b.min.x)%5+5)%5!=b.surface%5;}
 static bool TestLineTriangle(const CColLine&l,const CompressedVector*v,const CColTriangle&t,const CColTrianglePlane&p){L(9);F(l.p0.x);F(v[t.a].n);F(v[t.b].n);F(v[t.c].n);L(p.n);return ((int)(l.p1.x+v[t.a].n*3+p.n)%6+6)%6==0;}};
// NEW CODE: above stand the stand-ins, below the words of the draft

// Test if line segment intersects with sphere.
// If the first point is inside the sphere this test does not register a collision!
// The code is reversed from the original code and rather ugly, see Process for a clear version.
// TODO: actually rewrite this mess
bool
CCollision::TestLineSphere(const CColLine &line, const CColSphere &sph)
{
	CVector v01 = line.p1 - line.p0;	// vector from p0 to p1
	CVector v0c = sph.center - line.p0;	// vector from p0 to center
	float linesq = v01.MagnitudeSqr();
	// I leave in the strange -2 factors even though they serve no real purpose
	float projline = -2.0f * DotProduct(v01, v0c);	// project v0c onto line
	// Square of tangent from p0 multiplied by line length so we can compare with projline.
	// The length of the tangent would be this: Sqrt((c-p0)^2 - r^2).
	// Negative if p0 is inside the sphere! This breaks the test!
	float tansq = 4.0f * linesq *
		(sph.center.MagnitudeSqr() - 2.0f*DotProduct(sph.center, line.p0) + line.p0.MagnitudeSqr() - sph.radius*sph.radius);
	float diffsq = projline*projline - tansq;
	// if diffsq < 0 that means the line is a passant, so no intersection
	if(diffsq < 0.0f)
		return false;
	// projline (negative in GTA for some reason) is the point on the line
	// in the middle of the two intersection points (startin from p0).
	// Sqrt(diffsq) somehow works out to be the distance from that
	// midpoint to the intersection points.
	// So subtract that and get rid of the awkward scaling:
	float f = (-projline - Sqrt(diffsq)) / (2.0f*linesq);
	// f should now be in range [0, 1] for [p0, p1]
	return f >= 0.0f && f <= 1.0f;
}

static bool
IsSurfaceIgnored(bool ignoreSeeThrough, const uint8 &surface)
{
	return ignoreSeeThrough && IsSeeThrough(surface);
}

static bool
TestLineAgainstSpheres(const CColLine &newline, CColModel &model, bool ignoreSeeThrough)
{
	int i;

	for(i = 0; i < model.numSpheres; i++){
		if(IsSurfaceIgnored(ignoreSeeThrough, model.spheres[i].surface)) continue;
		if(CCollision::TestLineSphere(newline, model.spheres[i]))
			return true;
	}

	return false;
}

#ifdef VU_COLLISION
static void
UnpackTriangle(CColModel &model, int i, VuTriangle &vutri)
{
	CColTriangle *tri = &model.triangles[i];
	model.vertices[tri->a].Unpack(vutri.v0);
	model.vertices[tri->b].Unpack(vutri.v1);
	model.vertices[tri->c].Unpack(vutri.v2);
	model.trianglePlanes[i].Unpack(vutri.plane);
}

// Each triangle goes to the vector unit while the answer for the one before is fetched
static bool
TestLineAgainstTriangles(const CColLine &newline, CColModel &model, bool ignoreSeeThrough)
{
	bool isTestRunning = false;
	VuTriangle vutri;

	CCollision::CalculateTrianglePlanes(&model);
	for(int i = 0; i < model.numTriangles; i++){
		if(IsSurfaceIgnored(ignoreSeeThrough, model.triangles[i].surface)) continue;

		UnpackTriangle(model, i, vutri);
		if(isTestRunning && GetVUresult())
			return true;

		LineToTriangleCollisionCompressed(*(CVuVector*)&newline.p0, *(CVuVector*)&newline.p1, vutri);
		isTestRunning = true;
	}
	return isTestRunning && GetVUresult();
}
#else
static bool
TestLineAgainstTriangles(const CColLine &newline, CColModel &model, bool ignoreSeeThrough)
{
	int i;

	CCollision::CalculateTrianglePlanes(&model);
	for(i = 0; i < model.numTriangles; i++){
		if(IsSurfaceIgnored(ignoreSeeThrough, model.triangles[i].surface)) continue;
		if(CCollision::TestLineTriangle(newline, model.vertices, model.triangles[i], model.trianglePlanes[i]))
			return true;
	}

	return false;
}
#endif

static bool
TestLineAgainstParts(const CColLine &newline, CColModel &model, bool ignoreSeeThrough)
{
	int i;

	if(TestLineAgainstSpheres(newline, model, ignoreSeeThrough))
		return true;

	for(i = 0; i < model.numBoxes; i++){
		if(IsSurfaceIgnored(ignoreSeeThrough, model.boxes[i].surface)) continue;
		if(CCollision::TestLineBox(newline, model.boxes[i]))
			return true;
	}

	return TestLineAgainstTriangles(newline, model, ignoreSeeThrough);
}

bool
CCollision::TestLineOfSight(const CColLine &line, const CMatrix &matrix, CColModel &model, bool ignoreSeeThrough)
{
	// transform line to model space
#ifdef VU_COLLISION
	CMatrix matTransform;
	Invert(matrix, matTransform);
	CVuVector ends[2];	// the vector unit needs them at a multiple of 16
	TransformPoints(ends, 2, matTransform, &line.p0, sizeof(CColLine)/2);
	const CColLine &newline = *(CColLine*)ends;
#else
	static CMatrix matTransform;
	Invert(matrix, matTransform);
	CColLine newline(matTransform * line.p0, matTransform * line.p1);
#endif

	// If we don't intersect with the bounding box, no chance on the rest
	if(!TestLineBox(newline, model.boundingBox))
		return false;

	return TestLineAgainstParts(newline, model, ignoreSeeThrough);
}
}
// END OF NEW
CVector P(int n){return VEC((int)R(n)-n/2,(int)R(n)-n/2,(int)R(n)-n/2);}
int main(){const int n=600000;int hit=0;for(int k=0;k<n;k++){static CColModel m;m.numSpheres=R(4)?R(4):0;m.numBoxes=R(3)?R(3):0;m.numTriangles=R(8);for(auto&s:m.spheres){s.center=P(40);s.radius=R(9);s.surface=R(12);}for(auto&s:m.boxes){s.min=P(40);s.surface=R(3)?5+(((int)s.min.x%5+5)%5):R(12);}m.boundingBox.min=P(40);m.boundingBox.surface=R(5);for(auto&t:m.triangles){t.a=R(12);t.b=R(12);t.c=R(12);t.surface=R(12);}for(auto&v:m.vertices)v.n=R(50);
 CVector la=P(40),lb=P(40);CColLine l(la,lb);CMatrix x={(float)R(9)};bool ig=R(2);static std::vector<uint32>a,b;a.clear();b.clear();vu=0;lg=&a;bool p=Old::CCollision::TestLineOfSight(l,x,m,ig);vu=0;lg=&b;bool q=New::CCollision::TestLineOfSight(l,x,m,ig);hit+=p;if(a!=b||p!=q){printf("differs at try %d\n",k);return 1;}
 a.clear();lg=&a;if(Old::CCollision::TestLineSphere(l,m.spheres[0])!=New::CCollision::TestLineSphere(l,m.spheres[0])){printf("differs: sphere, try %d\n",k);return 1;}}printf("same: %d models, %d of them hit\n",n,hit);}
