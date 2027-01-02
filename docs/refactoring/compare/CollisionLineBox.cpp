// The old and the new CCollision::ProcessLineBox side by side: lines and boxes by chance, many of them on the edges
// settings: VU_COLLISION
// drawn: src/collision/CollisionLineBox.cpp a8da82ee6 cadde165d
// missed: CollisionLineBox.cpp:223 `1.0f` -> `1.5f` HitOnBox hit = { 1.0f, CVector(), CVector() };, nothing above 1 is taken, as the callers hand in 1 or less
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
#include <initializer_list>
#include <cstdlib>
#include <cstdarg>
#define Abs(a) ((a) < 0 ? -(a) : (a))
struct CVector{float x,y,z;CVector(){}CVector(float a,float b,float c):x(a),y(b),z(c){}};void V(const CVector&v){F(v.x);F(v.y);F(v.z);}
CVector operator*(const CVector&a,float f){return CVector(a.x*f,a.y*f,a.z*f);}CVector operator*(float f,const CVector&a){return CVector(a.x*f,a.y*f,a.z*f);}CVector operator/(const CVector&a,float f){return CVector(a.x/f,a.y/f,a.z/f);}CVector operator+(const CVector&a,const CVector&b){return CVector(a.x+b.x,a.y+b.y,a.z+b.z);}CVector operator-(const CVector&a,const CVector&b){return CVector(a.x-b.x,a.y-b.y,a.z-b.z);}float DotProduct(const CVector&a,const CVector&b){return a.x*b.x+a.y*b.y+a.z*b.z;}
float rf(){return((int)R(20001)-10000)*.001f;}CVector rv(){float a=rf(),b=rf(),c=rf();return CVector(a,b,c);}
struct CColLine{CVector p0,p1;};struct CColBox{CVector min,max;uint8 surface,piece;};struct CColPoint{CVector point,normal;uint8 surfaceA,pieceA,surfaceB,pieceB;};
namespace Old {
struct CCollision{static bool ProcessLineBox(const CColLine&,const CColBox&,CColPoint&,float&);};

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

// A side of a box, and where along the line it is
struct SideOfBox
{
	float t;
	float place;
	float side;
};

static void
KeepHitOnX(const CColLine &line, const CColBox &box, const SideOfBox &at, HitOnBox &hit)
{
	float y, z;

	// y of intersection
	y = line.p0.y + (line.p1.y - line.p0.y)*at.t;
	if(IsBetween(y, box.min.y, box.max.y)){
		// z of intersection
		z = line.p0.z + (line.p1.z - line.p0.z)*at.t;
		if(IsCloserHitInZ(box, z, at.t, hit.mint)){
			hit.mint = at.t;
			hit.p = CVector(at.place, y, z);
			hit.normal = CVector(at.side, 0.0f, 0.0f);
		}
	}
}

static void
KeepHitOnY(const CColLine &line, const CColBox &box, const SideOfBox &at, HitOnBox &hit)
{
	float x, z;

	x = line.p0.x + (line.p1.x - line.p0.x)*at.t;
	if(IsBetween(x, box.min.x, box.max.x)){
		z = line.p0.z + (line.p1.z - line.p0.z)*at.t;
		if(IsCloserHitInZ(box, z, at.t, hit.mint)){
			hit.mint = at.t;
			hit.p = CVector(x, at.place, z);
			hit.normal = CVector(0.0f, at.side, 0.0f);
		}
	}
}

static void
KeepHitOnZ(const CColLine &line, const CColBox &box, const SideOfBox &at, HitOnBox &hit)
{
	float x, y;

	x = line.p0.x + (line.p1.x - line.p0.x)*at.t;
	if(IsBetween(x, box.min.x, box.max.x)){
		y = line.p0.y + (line.p1.y - line.p0.y)*at.t;
		if(IsCloserHitInY(box, y, at.t, hit.mint)){
			hit.mint = at.t;
			hit.p = CVector(x, y, at.place);
			hit.normal = CVector(0.0f, 0.0f, at.side);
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
		KeepHitOnX(line, box, { t, box.min.x, -1.0f }, hit);
	}

	// max x plane
	if((line.p1.x - box.max.x) * (line.p0.x - box.max.x) < 0.0f){
		t = (line.p0.x - box.max.x) / (line.p0.x - line.p1.x);
		KeepHitOnX(line, box, { t, box.max.x, 1.0f }, hit);
	}

	// min y plne
	if((box.min.y - line.p0.y) * (box.min.y - line.p1.y) < 0.0f){
		t = (box.min.y - line.p0.y) / (line.p1.y - line.p0.y);
		KeepHitOnY(line, box, { t, box.min.y, -1.0f }, hit);
	}

	// max y plane
	if((line.p0.y - box.max.y) * (line.p1.y - box.max.y) < 0.0f){
		t = (line.p0.y - box.max.y) / (line.p0.y - line.p1.y);
		KeepHitOnY(line, box, { t, box.max.y, 1.0f }, hit);
	}

	// min z plne
	if((box.min.z - line.p0.z) * (box.min.z - line.p1.z) < 0.0f){
		t = (box.min.z - line.p0.z) / (line.p1.z - line.p0.z);
		KeepHitOnZ(line, box, { t, box.min.z, -1.0f }, hit);
	}

	// max z plane
	if((line.p0.z - box.max.z) * (line.p1.z - box.max.z) < 0.0f){
		t = (line.p0.z - box.max.z) / (line.p0.z - line.p1.z);
		KeepHitOnZ(line, box, { t, box.max.z, 1.0f }, hit);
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
}
namespace New {
struct CCollision{static bool ProcessLineBox(const CColLine&,const CColBox&,CColPoint&,float&);};
// NEW CODE: above stand the stand-ins, below the words of the draft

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
}
// END OF NEW
int main(){const int n=6000000;int hits=0;std::vector<uint32>a,b;for(int k=0;k<n;k++){bool edge=R(3)==0;auto q=[&]{return edge?(float)(int)R(5)-2:((int)R(6001)-3000)*.001f;};CColBox x={CVector(-Abs(q()),-Abs(q()),-Abs(q())),CVector(Abs(q()),Abs(q()),Abs(q())),(uint8)R(256),(uint8)R(256)};CColLine l={CVector(q(),q(),q()),CVector(q(),q(),q())};CColPoint p;memset((void*)&p,7,sizeof p);CColPoint r=p;const float ds[]={1,1,.4f,0,.5f,.25f,.9f};float d=ds[R(7)],e=d;
 bool h=Old::CCollision::ProcessLineBox(l,x,p,d),g=New::CCollision::ProcessLineBox(l,x,r,e);hits+=h;if(h!=g||memcmp(&d,&e,4)||memcmp((void*)&p,(void*)&r,sizeof p)){printf("differs at line %d\n",k);return 1;}}printf("same: %d lines, %d of them hit\n",n,hits);}
