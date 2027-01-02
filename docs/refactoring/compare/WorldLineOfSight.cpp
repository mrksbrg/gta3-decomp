// The old and the new ProcessLineOfSight side by side: every sector that is looked at, in order, with everything that is handed to it
// drawn: src/core/WorldLineOfSight.cpp a8da82ee6 031f6d9bc
// missed: WorldLineOfSight.cpp:310 `<` -> `<=` int step = point1.x < point2.x ? 1 : -1;, lines with equal x never come here
// missed: WorldLineOfSight.cpp:311 `<` -> `<=` int edge = point1.x < point2.x ? 1 : 0; // the side of a sector where the way leaves it, lines with equal x never come here
// missed: WorldLineOfSight.cpp:244 `<` -> `<=` if(column.y1 < column.y2), with equal numbers both ways visit the same one sector
// missed: WorldLineOfSight.cpp:269 `<` -> `<=` if(row.x1 < row.x2), with equal numbers both ways visit the same one sector
// missed: ScanColumn: ` <= ` for ` < ` in `if(column.y1 < column.y2)`, with equal numbers both ways visit the same one sector
// missed: ScanRow: ` <= ` for ` < ` in `if(row.x1 < row.x2)`, with equal numbers both ways visit the same one sector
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
struct CVector{float x,y,z;CVector(){}CVector(float a,float b,float c):x(a),y(b),z(c){}};struct CColPoint{CVector point;};struct CEntity{int n;}who[9];struct CColLine{CVector p0,p1;CColLine(const CVector&a,const CVector&b):p0(a),p1(b){}};struct CSector{}sectors[100][100];
struct CLineSearch{CColPoint*point;float*dist;CEntity**entity;bool checkBuildings,checkVehicles,checkPeds,checkObjects,checkDummies,ignoreSeeThrough;};
void V(const CVector&v){F(v.x);F(v.y);F(v.z);}
namespace Old {
struct CWorld{static void AdvanceCurrentScanCode(){L(1);}static int GetSectorIndexX(float f){return (int)(f/40.0f+50.0f);}static int GetSectorIndexY(float f){return (int)(f/40.0f+50.0f);}static float GetWorldX(int x){return x*40.0f-2000.0f;}static CSector*GetSector(int x,int y){L(2);L(x);L(y);if(x<0||x>99||y<0||y>99){static CSector out;return&out;}return&sectors[y][x];}
 static bool ProcessLineOfSightSector(CSector&,const CColLine&l,const CLineSearch&s,bool some){L(3);V(l.p0);V(l.p1);V(s.point->point);F(*s.dist);L(*s.entity?(*s.entity)->n:77);L(s.checkBuildings|s.checkVehicles<<1|s.checkPeds<<2|s.checkObjects<<3|s.checkDummies<<4|s.ignoreSeeThrough<<5|some<<6);uint32 h=7;for(size_t i=lg->size()-22;i<lg->size();i++)h=h*16777619u^(*lg)[i];h>>=9;if(h%7)return false;*s.dist*=0.75f;s.point->point=CVector(l.p0.x+(l.p1.x-l.p0.x)*(h%16)/16,l.p0.y+(l.p1.y-l.p0.y)*(h%16)/16,1);*s.entity=&who[h%9];return true;}
 static bool ProcessLineOfSight(const CVector&,const CVector&,CColPoint&,CEntity*&,bool,bool,bool,bool,bool,bool,bool);};

struct SectorColumn
{
	int x;
	int y1;
	int y2;
};

struct SectorRow
{
	int x1;
	int x2;
	int y;
};

struct LineSearch
{
	const CVector *point1;
	const CVector *point2;
	CColPoint *point;
	float *dist;
	CEntity **entity;
	bool checkBuildings;
	bool checkVehicles;
	bool checkPeds;
	bool checkObjects;
	bool checkDummies;
	bool ignoreSeeThrough;
	bool ignoreSomeObjects;
};

// point1 may be part of point, so the line is made again for every sector
static void
ScanColumnUpwards(const SectorColumn &column, const LineSearch &search)
{
	int y;

	for(y = column.y1; y <= column.y2; y++) CWorld::ProcessLineOfSightSector(*CWorld::GetSector(column.x, y), CColLine(*search.point1, *search.point2), { &*search.point, &*search.dist, &*search.entity, search.checkBuildings, search.checkVehicles, search.checkPeds, search.checkObjects, search.checkDummies, search.ignoreSeeThrough }, search.ignoreSomeObjects);
}

static void
ScanColumnDownwards(const SectorColumn &column, const LineSearch &search)
{
	int y;

	for(y = column.y1; y >= column.y2; y--) CWorld::ProcessLineOfSightSector(*CWorld::GetSector(column.x, y), CColLine(*search.point1, *search.point2), { &*search.point, &*search.dist, &*search.entity, search.checkBuildings, search.checkVehicles, search.checkPeds, search.checkObjects, search.checkDummies, search.ignoreSeeThrough }, search.ignoreSomeObjects);
}

static void
ScanColumn(const SectorColumn &column, const LineSearch &search)
{
	if(column.y1 < column.y2)
		ScanColumnUpwards(column, search);
	else
		ScanColumnDownwards(column, search);
}

static void
ScanRowRightwards(const SectorRow &row, const LineSearch &search)
{
	int x;

	for(x = row.x1; x <= row.x2; x++) CWorld::ProcessLineOfSightSector(*CWorld::GetSector(x, row.y), CColLine(*search.point1, *search.point2), { &*search.point, &*search.dist, &*search.entity, search.checkBuildings, search.checkVehicles, search.checkPeds, search.checkObjects, search.checkDummies, search.ignoreSeeThrough }, search.ignoreSomeObjects);
}

static void
ScanRowLeftwards(const SectorRow &row, const LineSearch &search)
{
	int x;

	for(x = row.x1; x >= row.x2; x--) CWorld::ProcessLineOfSightSector(*CWorld::GetSector(x, row.y), CColLine(*search.point1, *search.point2), { &*search.point, &*search.dist, &*search.entity, search.checkBuildings, search.checkVehicles, search.checkPeds, search.checkObjects, search.checkDummies, search.ignoreSeeThrough }, search.ignoreSomeObjects);
}

static void
ScanRow(const SectorRow &row, const LineSearch &search)
{
	if(row.x1 < row.x2)
		ScanRowRightwards(row, search);
	else
		ScanRowLeftwards(row, search);
}

bool
CWorld::ProcessLineOfSight(const CVector &point1, const CVector &point2, CColPoint &point, CEntity *&entity,
                           bool checkBuildings, bool checkVehicles, bool checkPeds, bool checkObjects,
                           bool checkDummies, bool ignoreSeeThrough, bool ignoreSomeObjects)
{
	int x, xstart, xend;
	int ystart, yend;
	int y1, y2;
	float dist;

	AdvanceCurrentScanCode();

	entity = nil;
	dist = 1.0f;

	xstart = GetSectorIndexX(point1.x);
	ystart = GetSectorIndexY(point1.y);
	xend = GetSectorIndexX(point2.x);
	yend = GetSectorIndexY(point2.y);

#define LOSARGS                                                                                                        \
	CColLine(point1, point2), point, dist, entity, checkBuildings, checkVehicles, checkPeds, checkObjects,         \
	    checkDummies, ignoreSeeThrough, ignoreSomeObjects

	if(xstart == xend && ystart == yend) {
		// Only one sector
		return ProcessLineOfSightSector(*GetSector(xstart, ystart), CColLine(point1, point2), { &point, &dist, &entity, checkBuildings, checkVehicles, checkPeds, checkObjects, checkDummies, ignoreSeeThrough }, ignoreSomeObjects);
	} else if(xstart == xend) {
		// Only step in y
		ScanColumn({ xstart, ystart, yend }, { &point1, &point2, &point, &dist, &entity, checkBuildings, checkVehicles, checkPeds, checkObjects, checkDummies, ignoreSeeThrough, ignoreSomeObjects });
		return dist < 1.0f;
	} else if(ystart == yend) {
		// Only step in x
		ScanRow({ xstart, xend, ystart }, { &point1, &point2, &point, &dist, &entity, checkBuildings, checkVehicles, checkPeds, checkObjects, checkDummies, ignoreSeeThrough, ignoreSomeObjects });
		return dist < 1.0f;
	} else {
		if(point1.x < point2.x) {
			// Step from left to right
			float m = (point2.y - point1.y) / (point2.x - point1.x);

			y1 = ystart;
			y2 = GetSectorIndexY((GetWorldX(xstart + 1) - point1.x) * m + point1.y);
			ScanColumn({ xstart, y1, y2 }, { &point1, &point2, &point, &dist, &entity, checkBuildings, checkVehicles, checkPeds, checkObjects, checkDummies, ignoreSeeThrough, ignoreSomeObjects });

			for(x = xstart + 1; x < xend; x++) {
				y1 = y2;
				y2 = GetSectorIndexY((GetWorldX(x + 1) - point1.x) * m + point1.y);
				ScanColumn({ x, y1, y2 }, { &point1, &point2, &point, &dist, &entity, checkBuildings, checkVehicles, checkPeds, checkObjects, checkDummies, ignoreSeeThrough, ignoreSomeObjects });
			}
		} else {
			// Step from right to left
			float m = (point2.y - point1.y) / (point2.x - point1.x);

			y1 = ystart;
			y2 = GetSectorIndexY((GetWorldX(xstart) - point1.x) * m + point1.y);
			ScanColumn({ xstart, y1, y2 }, { &point1, &point2, &point, &dist, &entity, checkBuildings, checkVehicles, checkPeds, checkObjects, checkDummies, ignoreSeeThrough, ignoreSomeObjects });

			for(x = xstart - 1; x > xend; x--) {
				y1 = y2;
				y2 = GetSectorIndexY((GetWorldX(x) - point1.x) * m + point1.y);
				ScanColumn({ x, y1, y2 }, { &point1, &point2, &point, &dist, &entity, checkBuildings, checkVehicles, checkPeds, checkObjects, checkDummies, ignoreSeeThrough, ignoreSomeObjects });
			}
		}

		y1 = y2;
		y2 = yend;
		ScanColumn({ xend, y1, y2 }, { &point1, &point2, &point, &dist, &entity, checkBuildings, checkVehicles, checkPeds, checkObjects, checkDummies, ignoreSeeThrough, ignoreSomeObjects });
		return dist < 1.0f;
	}

#undef LOSARGS
}

}
namespace New {
struct CWorld{static void AdvanceCurrentScanCode(){L(1);}static int GetSectorIndexX(float f){return (int)(f/40.0f+50.0f);}static int GetSectorIndexY(float f){return (int)(f/40.0f+50.0f);}static float GetWorldX(int x){return x*40.0f-2000.0f;}static CSector*GetSector(int x,int y){L(2);L(x);L(y);if(x<0||x>99||y<0||y>99){static CSector out;return&out;}return&sectors[y][x];}
 static bool ProcessLineOfSightSector(CSector&,const CColLine&l,const CLineSearch&s,bool some){L(3);V(l.p0);V(l.p1);V(s.point->point);F(*s.dist);L(*s.entity?(*s.entity)->n:77);L(s.checkBuildings|s.checkVehicles<<1|s.checkPeds<<2|s.checkObjects<<3|s.checkDummies<<4|s.ignoreSeeThrough<<5|some<<6);uint32 h=7;for(size_t i=lg->size()-22;i<lg->size();i++)h=h*16777619u^(*lg)[i];h>>=9;if(h%7)return false;*s.dist*=0.75f;s.point->point=CVector(l.p0.x+(l.p1.x-l.p0.x)*(h%16)/16,l.p0.y+(l.p1.y-l.p0.y)*(h%16)/16,1);*s.entity=&who[h%9];return true;}
 static bool ProcessLineOfSight(const CVector&,const CVector&,CColPoint&,CEntity*&,bool,bool,bool,bool,bool,bool,bool);};
// NEW CODE: above stand the stand-ins, below the words of the draft

struct SectorColumn
{
	int x;
	int y1;
	int y2;
};

struct SectorRow
{
	int x1;
	int x2;
	int y;
};

struct LineSearch
{
	const CVector *point1;
	const CVector *point2;
	CColPoint *point;
	float *dist;
	CEntity **entity;
	bool checkBuildings;
	bool checkVehicles;
	bool checkPeds;
	bool checkObjects;
	bool checkDummies;
	bool ignoreSeeThrough;
	bool ignoreSomeObjects;
};

// point1 may be part of point, so the line is made again for every sector
static void
ScanColumnUpwards(const SectorColumn &column, const LineSearch &search)
{
	int y;

	for(y = column.y1; y <= column.y2; y++) CWorld::ProcessLineOfSightSector(*CWorld::GetSector(column.x, y), CColLine(*search.point1, *search.point2), { &*search.point, &*search.dist, &*search.entity, search.checkBuildings, search.checkVehicles, search.checkPeds, search.checkObjects, search.checkDummies, search.ignoreSeeThrough }, search.ignoreSomeObjects);
}

static void
ScanColumnDownwards(const SectorColumn &column, const LineSearch &search)
{
	int y;

	for(y = column.y1; y >= column.y2; y--) CWorld::ProcessLineOfSightSector(*CWorld::GetSector(column.x, y), CColLine(*search.point1, *search.point2), { &*search.point, &*search.dist, &*search.entity, search.checkBuildings, search.checkVehicles, search.checkPeds, search.checkObjects, search.checkDummies, search.ignoreSeeThrough }, search.ignoreSomeObjects);
}

static void
ScanColumn(const SectorColumn &column, const LineSearch &search)
{
	if(column.y1 < column.y2)
		ScanColumnUpwards(column, search);
	else
		ScanColumnDownwards(column, search);
}

static void
ScanRowRightwards(const SectorRow &row, const LineSearch &search)
{
	int x;

	for(x = row.x1; x <= row.x2; x++) CWorld::ProcessLineOfSightSector(*CWorld::GetSector(x, row.y), CColLine(*search.point1, *search.point2), { &*search.point, &*search.dist, &*search.entity, search.checkBuildings, search.checkVehicles, search.checkPeds, search.checkObjects, search.checkDummies, search.ignoreSeeThrough }, search.ignoreSomeObjects);
}

static void
ScanRowLeftwards(const SectorRow &row, const LineSearch &search)
{
	int x;

	for(x = row.x1; x >= row.x2; x--) CWorld::ProcessLineOfSightSector(*CWorld::GetSector(x, row.y), CColLine(*search.point1, *search.point2), { &*search.point, &*search.dist, &*search.entity, search.checkBuildings, search.checkVehicles, search.checkPeds, search.checkObjects, search.checkDummies, search.ignoreSeeThrough }, search.ignoreSomeObjects);
}

static void
ScanRow(const SectorRow &row, const LineSearch &search)
{
	if(row.x1 < row.x2)
		ScanRowRightwards(row, search);
	else
		ScanRowLeftwards(row, search);
}

bool
CWorld::ProcessLineOfSight(const CVector &point1, const CVector &point2, CColPoint &point, CEntity *&entity,
                           bool checkBuildings, bool checkVehicles, bool checkPeds, bool checkObjects,
                           bool checkDummies, bool ignoreSeeThrough, bool ignoreSomeObjects)
{
	int x, xstart, xend;
	int ystart, yend;
	int y1, y2;
	float dist;

	AdvanceCurrentScanCode();

	entity = nil;
	dist = 1.0f;

	xstart = GetSectorIndexX(point1.x);
	ystart = GetSectorIndexY(point1.y);
	xend = GetSectorIndexX(point2.x);
	yend = GetSectorIndexY(point2.y);

#define LOSARGS                                                                                                        \
	CColLine(point1, point2), point, dist, entity, checkBuildings, checkVehicles, checkPeds, checkObjects,         \
	    checkDummies, ignoreSeeThrough, ignoreSomeObjects

	if(xstart == xend && ystart == yend) {
		// Only one sector
		return ProcessLineOfSightSector(*GetSector(xstart, ystart), CColLine(point1, point2), { &point, &dist, &entity, checkBuildings, checkVehicles, checkPeds, checkObjects, checkDummies, ignoreSeeThrough }, ignoreSomeObjects);
	} else if(xstart == xend) {
		// Only step in y
		ScanColumn({ xstart, ystart, yend }, { &point1, &point2, &point, &dist, &entity, checkBuildings, checkVehicles, checkPeds, checkObjects, checkDummies, ignoreSeeThrough, ignoreSomeObjects });
		return dist < 1.0f;
	} else if(ystart == yend) {
		// Only step in x
		ScanRow({ xstart, xend, ystart }, { &point1, &point2, &point, &dist, &entity, checkBuildings, checkVehicles, checkPeds, checkObjects, checkDummies, ignoreSeeThrough, ignoreSomeObjects });
		return dist < 1.0f;
	} else {
		// Step from left to right, or from right to left
		int step = point1.x < point2.x ? 1 : -1;
		int edge = point1.x < point2.x ? 1 : 0;	// the side of a sector where the way leaves it
		float m = (point2.y - point1.y) / (point2.x - point1.x);

		y2 = ystart;
		for(x = xstart; x != xend; x += step) {
			y1 = y2;
			y2 = GetSectorIndexY((GetWorldX(x + edge) - point1.x) * m + point1.y);
			ScanColumn({ x, y1, y2 }, { &point1, &point2, &point, &dist, &entity, checkBuildings, checkVehicles, checkPeds, checkObjects, checkDummies, ignoreSeeThrough, ignoreSomeObjects });
		}

		y1 = y2;
		y2 = yend;
		ScanColumn({ xend, y1, y2 }, { &point1, &point2, &point, &dist, &entity, checkBuildings, checkVehicles, checkPeds, checkObjects, checkDummies, ignoreSeeThrough, ignoreSomeObjects });
		return dist < 1.0f;
	}

#undef LOSARGS
}

}
// END OF NEW
template<class C>void run(CVector a,CVector b,int f,int own,std::vector<uint32>&l){lg=&l;l.clear();for(int i=0;i<22;i++)L(0);CColPoint p;p.point=own==1?a:own==2?b:CVector(5,6,7);CEntity*e=&who[3];L(C::ProcessLineOfSight(own==1?p.point:a,own==2?p.point:b,p,e,f&1,f&2,f&4,f&8,f&16,f&32,f&64));V(p.point);L(e?e->n:77);}
int main(){const int n=500000;for(int i=0;i<9;i++)who[i].n=i;std::vector<uint32>a,b;for(int k=0;k<n;k++){int r=R(5)?300:3900;CVector p=VEC((int)R(3900)-1950,(int)R(3900)-1950,R(50)),q=VEC(p.x+(int)R(2*r)-r,p.y+(int)R(2*r)-r,R(50));if(R(6)==0)q.x=p.x;if(R(6)==0)q.y=p.y;if(R(8)==0)p.x=40*((int)p.x/40);if(R(8)==0)q.x=40*((int)q.x/40);if(q.x<-1990)q.x=-1990;if(q.x>1990)q.x=1990;if(q.y<-1990)q.y=-1990;if(q.y>1990)q.y=1990;
 int f=R(128),own=R(5)>2?1+R(2):0;run<Old::CWorld>(p,q,f,own,a);run<New::CWorld>(p,q,f,own,b);if(a!=b){printf("differs at line %d: %g %g to %g %g\n",k,p.x,p.y,q.x,q.y);return 1;}}printf("same: %d lines\n",n);}
