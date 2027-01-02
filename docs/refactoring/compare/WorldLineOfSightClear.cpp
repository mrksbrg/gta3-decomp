// The old and the new CWorld::GetIsLineOfSightClear side by side: lines by chance; every sector asked compared, in order, with sectors that end the search
// drawn: src/core/WorldLineOfSightClear.cpp a8da82ee6 ade6db908
// missed: WorldLineOfSightClear.cpp:337 `<` -> `<=` int step = point1.x < point2.x ? 1 : -1;, lines with equal x never come here
// missed: WorldLineOfSightClear.cpp:338 `<` -> `<=` int edge = point1.x < point2.x ? 1 : 0; // the side of a sector where the way leaves it, lines with equal x never come here
// missed: IsColumnClear: ` <= ` for ` < ` in `if(column.y1 < column.y2)`, with equal numbers both ways visit the same one sector
// missed: IsRowClear: ` <= ` for ` < ` in `if(row.x1 < row.x2) {`, with equal numbers both ways visit the same one sector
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
#include <initializer_list>
#include <cassert>
#include <cstdlib>
#define Abs(a) ((a) < 0 ? -(a) : (a))
#define NUMSECTORS_X 100
#define NUMSECTORS_Y 100
enum{ENTITYLIST_BUILDINGS,ENTITYLIST_BUILDINGS_OVERLAP,ENTITYLIST_OBJECTS,ENTITYLIST_OBJECTS_OVERLAP,ENTITYLIST_VEHICLES,ENTITYLIST_VEHICLES_OVERLAP,ENTITYLIST_PEDS,ENTITYLIST_PEDS_OVERLAP,ENTITYLIST_DUMMIES,ENTITYLIST_DUMMIES_OVERLAP,NUMSECTORENTITYLISTS};
struct CVector{float x,y,z;CVector(){}CVector(float a,float b,float c):x(a),y(b),z(c){}};
struct CColLine{CVector p0,p1;CColLine(const CVector&a,const CVector&b):p0(a),p1(b){}};struct CSightChecks{bool a,b,c,d,e,f,g;};struct CSector{int x,y;}sectors[100][100];int left_;void V(const CVector&v){F(v.x);F(v.y);F(v.z);}
namespace Old {
struct CWorld{static void AdvanceCurrentScanCode(){L(77);}static CSector*GetSector(int x,int y){sectors[y+0][x]={x,y};return&sectors[y][x];}static float GetWorldX(int x){return x*40.0f-2000.0f;}static int GetSectorIndexX(float f){return(int)((f+2000.0f)/40.0f);}static int GetSectorIndexY(float f){return(int)((f+2000.0f)/40.0f);}
static bool GetIsLineOfSightSectorClear(CSector&s,const CColLine&l,const CSightChecks&c){L(s.x*100+s.y);V(l.p0);V(l.p1);L(c.a|c.b<<1|c.c<<2|c.d<<3|c.e<<4|c.f<<5|c.g<<6);return left_--!=0;}
static bool GetIsLineOfSightClear(const CVector&,const CVector&,bool,bool,bool,bool,bool,bool,bool);};

static bool
IsSectorClear(int x, int y, const CColLine &line, const CSightChecks &checks)
{
	return CWorld::GetIsLineOfSightSectorClear(*CWorld::GetSector(x, y), line, checks);
}

struct CSectorColumn
{
	int x;
	int y1;
	int y2;
};

static bool
IsColumnClearUpwards(const CSectorColumn &column, const CColLine &line, const CSightChecks &checks)
{
	int y;

	for(y = column.y1; y <= column.y2; y++)
		if(!IsSectorClear(column.x, y, line, checks))
			return false;

	return true;
}

static bool
IsColumnClearDownwards(const CSectorColumn &column, const CColLine &line, const CSightChecks &checks)
{
	int y;

	for(y = column.y1; y >= column.y2; y--)
		if(!IsSectorClear(column.x, y, line, checks))
			return false;

	return true;
}

static bool
IsColumnClear(const CSectorColumn &column, const CColLine &line, const CSightChecks &checks)
{
	if(column.y1 < column.y2)
		return IsColumnClearUpwards(column, line, checks);
	return IsColumnClearDownwards(column, line, checks);
}

struct CSectorRow
{
	int y;
	int x1;
	int x2;
};

static bool
IsRowClearRightwards(const CSectorRow &row, const CVector &point1, const CVector &point2, const CSightChecks &checks)
{
	int x;

	for(x = row.x1; x <= row.x2; x++)
		if(!CWorld::GetIsLineOfSightSectorClear(*CWorld::GetSector(x, row.y), CColLine(point1, point2), checks)) return false;

	return true;
}

static bool
IsRowClearLeftwards(const CSectorRow &row, const CVector &point1, const CVector &point2, const CSightChecks &checks)
{
	int x;

	for(x = row.x1; x >= row.x2; x--)
		if(!CWorld::GetIsLineOfSightSectorClear(*CWorld::GetSector(x, row.y), CColLine(point1, point2), checks)) return false;

	return true;
}

static bool
IsRowClear(const CSectorRow &row, const CVector &point1, const CVector &point2, const CSightChecks &checks)
{
	if(row.x1 < row.x2) {
		return IsRowClearRightwards(row, point1, point2, checks);
	} else {
		return IsRowClearLeftwards(row, point1, point2, checks);
	}
}

struct CSectorWay
{
	int xstart;
	int xend;
	int ystart;
	int yend;
};

static bool
IsLastColumnClear(const CSectorWay &way, int y2, const CColLine &line, const CSightChecks &checks)
{
	int y1;

	y1 = y2;
	y2 = way.yend;
	if(!IsColumnClear({ way.xend, y1, y2 }, line, checks))
		return false;

	return true;
}

static bool
IsDiagonalWayClear(const CSectorWay &way, const CVector &point1, const CVector &point2, const CSightChecks &checks)
{
	int x;
	int y1, y2;

	if(point1.x < point2.x) {
		// Step from left to right
		float m = (point2.y - point1.y) / (point2.x - point1.x);

		y1 = way.ystart;
		y2 = CWorld::GetSectorIndexY((CWorld::GetWorldX(way.xstart + 1) - point1.x) * m + point1.y);
		if(!IsColumnClear({ way.xstart, y1, y2 }, CColLine(point1, point2), checks))
			return false;

		for(x = way.xstart + 1; x < way.xend; x++) {
			y1 = y2;
			y2 = CWorld::GetSectorIndexY((CWorld::GetWorldX(x + 1) - point1.x) * m + point1.y);
			if(!IsColumnClear({ x, y1, y2 }, CColLine(point1, point2), checks))
				return false;
		}
	} else {
		// Step from right to left
		float m = (point2.y - point1.y) / (point2.x - point1.x);

		y1 = way.ystart;
		y2 = CWorld::GetSectorIndexY((CWorld::GetWorldX(way.xstart) - point1.x) * m + point1.y);
		if(!IsColumnClear({ way.xstart, y1, y2 }, CColLine(point1, point2), checks))
			return false;

		for(x = way.xstart - 1; x > way.xend; x--) {
			y1 = y2;
			y2 = CWorld::GetSectorIndexY((CWorld::GetWorldX(x) - point1.x) * m + point1.y);
			if(!IsColumnClear({ x, y1, y2 }, CColLine(point1, point2), checks))
				return false;
		}
	}

	return IsLastColumnClear(way, y2, CColLine(point1, point2), checks);
}

bool
CWorld::GetIsLineOfSightClear(const CVector &point1, const CVector &point2, bool checkBuildings, bool checkVehicles,
                              bool checkPeds, bool checkObjects, bool checkDummies, bool ignoreSeeThrough,
                              bool ignoreSomeObjects)
{
	int xstart, xend;
	int ystart, yend;

	AdvanceCurrentScanCode();

	xstart = GetSectorIndexX(point1.x);
	ystart = GetSectorIndexY(point1.y);
	xend = GetSectorIndexX(point2.x);
	yend = GetSectorIndexY(point2.y);

#define LOSARGS                                                                                                        \
	CColLine(point1, point2), checkBuildings, checkVehicles, checkPeds, checkObjects, checkDummies,                \
	    ignoreSeeThrough, ignoreSomeObjects

	if(xstart == xend && ystart == yend) {
		// Only one sector
		return GetIsLineOfSightSectorClear(*GetSector(xstart, ystart), CColLine(point1, point2), { checkBuildings, checkVehicles, checkPeds, checkObjects, checkDummies, ignoreSeeThrough, ignoreSomeObjects });
	} else if(xstart == xend) {
		// Only step in y
		if(!IsColumnClear({ xstart, ystart, yend }, CColLine(point1, point2), { checkBuildings, checkVehicles, checkPeds, checkObjects, checkDummies, ignoreSeeThrough, ignoreSomeObjects }))
			return false;
	} else if(ystart == yend) {
		// Only step in x
		if(!IsRowClear({ ystart, xstart, xend }, point1, point2, { checkBuildings, checkVehicles, checkPeds, checkObjects, checkDummies, ignoreSeeThrough, ignoreSomeObjects }))
			return false;
	} else {
		if(!IsDiagonalWayClear({ xstart, xend, ystart, yend }, point1, point2, { checkBuildings, checkVehicles, checkPeds, checkObjects, checkDummies, ignoreSeeThrough, ignoreSomeObjects }))
			return false;
	}

	return true;

#undef LOSARGS
}

}
namespace New {
struct CWorld{static void AdvanceCurrentScanCode(){L(77);}static CSector*GetSector(int x,int y){sectors[y+0][x]={x,y};return&sectors[y][x];}static float GetWorldX(int x){return x*40.0f-2000.0f;}static int GetSectorIndexX(float f){return(int)((f+2000.0f)/40.0f);}static int GetSectorIndexY(float f){return(int)((f+2000.0f)/40.0f);}
static bool GetIsLineOfSightSectorClear(CSector&s,const CColLine&l,const CSightChecks&c){L(s.x*100+s.y);V(l.p0);V(l.p1);L(c.a|c.b<<1|c.c<<2|c.d<<3|c.e<<4|c.f<<5|c.g<<6);return left_--!=0;}
static bool GetIsLineOfSightClear(const CVector&,const CVector&,bool,bool,bool,bool,bool,bool,bool);};
// NEW CODE: above stand the stand-ins, below the words of the draft

static bool
IsSectorClear(int x, int y, const CColLine &line, const CSightChecks &checks)
{
	return CWorld::GetIsLineOfSightSectorClear(*CWorld::GetSector(x, y), line, checks);
}

struct CSectorColumn
{
	int x;
	int y1;
	int y2;
};

static bool
IsColumnClearUpwards(const CSectorColumn &column, const CColLine &line, const CSightChecks &checks)
{
	int y;

	for(y = column.y1; y <= column.y2; y++)
		if(!IsSectorClear(column.x, y, line, checks))
			return false;

	return true;
}

static bool
IsColumnClearDownwards(const CSectorColumn &column, const CColLine &line, const CSightChecks &checks)
{
	int y;

	for(y = column.y1; y >= column.y2; y--)
		if(!IsSectorClear(column.x, y, line, checks))
			return false;

	return true;
}

static bool
IsColumnClear(const CSectorColumn &column, const CColLine &line, const CSightChecks &checks)
{
	if(column.y1 < column.y2)
		return IsColumnClearUpwards(column, line, checks);
	return IsColumnClearDownwards(column, line, checks);
}

struct CSectorRow
{
	int y;
	int x1;
	int x2;
};

static bool
IsRowClearRightwards(const CSectorRow &row, const CVector &point1, const CVector &point2, const CSightChecks &checks)
{
	int x;

	for(x = row.x1; x <= row.x2; x++)
		if(!CWorld::GetIsLineOfSightSectorClear(*CWorld::GetSector(x, row.y), CColLine(point1, point2), checks)) return false;

	return true;
}

static bool
IsRowClearLeftwards(const CSectorRow &row, const CVector &point1, const CVector &point2, const CSightChecks &checks)
{
	int x;

	for(x = row.x1; x >= row.x2; x--)
		if(!CWorld::GetIsLineOfSightSectorClear(*CWorld::GetSector(x, row.y), CColLine(point1, point2), checks)) return false;

	return true;
}

static bool
IsRowClear(const CSectorRow &row, const CVector &point1, const CVector &point2, const CSightChecks &checks)
{
	if(row.x1 < row.x2) {
		return IsRowClearRightwards(row, point1, point2, checks);
	} else {
		return IsRowClearLeftwards(row, point1, point2, checks);
	}
}

struct CSectorWay
{
	int xstart;
	int xend;
	int ystart;
	int yend;
};

static bool
IsLastColumnClear(const CSectorWay &way, int y2, const CColLine &line, const CSightChecks &checks)
{
	int y1;

	y1 = y2;
	y2 = way.yend;
	if(!IsColumnClear({ way.xend, y1, y2 }, line, checks))
		return false;

	return true;
}

static bool
IsDiagonalWayClear(const CSectorWay &way, const CVector &point1, const CVector &point2, const CSightChecks &checks)
{
	// Step from left to right, or from right to left
	int step = point1.x < point2.x ? 1 : -1;
	int edge = point1.x < point2.x ? 1 : 0;	// the side of a sector where the way leaves it
	float m = (point2.y - point1.y) / (point2.x - point1.x);
	int y1;
	int y2 = way.ystart;

	for(int x = way.xstart; x != way.xend; x += step) {
		y1 = y2;
		y2 = CWorld::GetSectorIndexY((CWorld::GetWorldX(x + edge) - point1.x) * m + point1.y);
		if(!IsColumnClear({ x, y1, y2 }, CColLine(point1, point2), checks))
			return false;
	}

	return IsLastColumnClear(way, y2, CColLine(point1, point2), checks);
}

bool
CWorld::GetIsLineOfSightClear(const CVector &point1, const CVector &point2, bool checkBuildings, bool checkVehicles,
                              bool checkPeds, bool checkObjects, bool checkDummies, bool ignoreSeeThrough,
                              bool ignoreSomeObjects)
{
	int xstart, xend;
	int ystart, yend;

	AdvanceCurrentScanCode();

	xstart = GetSectorIndexX(point1.x);
	ystart = GetSectorIndexY(point1.y);
	xend = GetSectorIndexX(point2.x);
	yend = GetSectorIndexY(point2.y);

#define LOSARGS                                                                                                        \
	CColLine(point1, point2), checkBuildings, checkVehicles, checkPeds, checkObjects, checkDummies,                \
	    ignoreSeeThrough, ignoreSomeObjects

	if(xstart == xend && ystart == yend) {
		// Only one sector
		return GetIsLineOfSightSectorClear(*GetSector(xstart, ystart), CColLine(point1, point2), { checkBuildings, checkVehicles, checkPeds, checkObjects, checkDummies, ignoreSeeThrough, ignoreSomeObjects });
	} else if(xstart == xend) {
		// Only step in y
		if(!IsColumnClear({ xstart, ystart, yend }, CColLine(point1, point2), { checkBuildings, checkVehicles, checkPeds, checkObjects, checkDummies, ignoreSeeThrough, ignoreSomeObjects }))
			return false;
	} else if(ystart == yend) {
		// Only step in x
		if(!IsRowClear({ ystart, xstart, xend }, point1, point2, { checkBuildings, checkVehicles, checkPeds, checkObjects, checkDummies, ignoreSeeThrough, ignoreSomeObjects }))
			return false;
	} else {
		if(!IsDiagonalWayClear({ xstart, xend, ystart, yend }, point1, point2, { checkBuildings, checkVehicles, checkPeds, checkObjects, checkDummies, ignoreSeeThrough, ignoreSomeObjects }))
			return false;
	}

	return true;

#undef LOSARGS
}

}
// END OF NEW
int main(){const int n=1500000;int hit=0;std::vector<uint32>a,b;for(int k=0;k<n;k++){auto r=[](int m){return((int)R(2*m+1)-m)*.01f;};CVector p=VEC(r(190000),r(190000),r(5000)),q=VEC(r(190000),r(190000),r(5000));uint32 w=R(8);if(w<5){int far=w<2?9000:30000;q.x=p.x+r(far);q.y=p.y+r(far);}if(w==5)q.x=p.x;if(w==6)q.y=p.y;if(w==4){p.x=(int)(p.x/40)*40.0f;q.y=(int)(q.y/40)*40.0f;}
 if(Abs(q.x)>=1990||Abs(q.y)>=1990)q=VEC(r(190000),r(190000),0);uint32 f=R(128);int stop=R(3)?-1:R(8);a.clear();lg=&a;left_=stop;bool x=Old::CWorld::GetIsLineOfSightClear(p,q,f&1,f&2,f&4,f&8,f&16,f&32,f&64);b.clear();lg=&b;left_=stop;bool y=New::CWorld::GetIsLineOfSightClear(p,q,f&1,f&2,f&4,f&8,f&16,f&32,f&64);hit+=!x;if(x!=y||a!=b){printf("differs at line %d\n",k);return 1;}}printf("same: %d lines, %d of them blocked\n",n,hit);}
