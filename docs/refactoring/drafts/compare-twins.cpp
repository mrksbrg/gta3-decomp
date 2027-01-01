#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include <assert.h>
#include <vector>
typedef int int32; typedef short int16;
struct RwV3d{float x,y,z;}; struct CVector:RwV3d{CVector(){} CVector(float a,float b,float c){x=a;y=b;z=c;}};
template<class T>T Max(T a,T b){return a>b?a:b;} template<class T>T Min(T a,T b){return a<b?a:b;}
#define Abs(a) ((a)<0?-(a):(a))
#define NUMSECTORS_X 100
#define NUMSECTORS_Y 100
std::vector<long> L; int stopAt=-1;
bool note(long k){ L.push_back(k); return (int)L.size()==stopAt; }
struct CSector{int x,y;}; struct CWorld{ static CSector*GetSector(int x,int y){static CSector s;  s.x=x;s.y=y;return &s;} static float GetWorldX(int x){return x*40.0f-2000.0f;} static int GetSectorIndexY(float y){return (int)((y+2000.0f)/40.0f);} static int GetSectorIndexX(float y){return (int)((y+2000.0f)/40.0f);} };
struct CStreaming{ static int32 ms_oldSectorX,ms_oldSectorY; static bool RemoveReferencedTxds(size_t){return note(-7);} }; int32 CStreaming::ms_oldSectorX,CStreaming::ms_oldSectorY;
struct Cam{CVector f; CVector&GetForward(){return f;}} TheCamera;
void DeleteFarAwayRwObjectsInSector(int x,int y){note(x*1000+y+CStreaming::ms_oldSectorX*1000000L+CStreaming::ms_oldSectorY*1000000000L);}
bool DeleteRwObjectsBehindCameraInSector(CSector*s,size_t){return note(1000000+s->x*1000+s->y);}
bool DeleteRwObjectsNotInFrustumInSector(CSector*s,size_t){return note(2000000+s->x*1000+s->y);}
struct CColLine{CVector p0,p1;CColLine(CVector a,CVector b):p0(a),p1(b){}}; struct CColBox{CVector min,max;};
struct CSightChecks{}; struct CSectorWay{int xstart,xend,ystart,yend;}; struct Col{int x,y1,y2;};
bool IsColumnClear(Col c,CColLine,const CSightChecks&){return !note(c.x*1000000L+c.y1*1000L+c.y2);} bool IsLastColumnClear(const CSectorWay&w,int y2,CColLine,const CSightChecks&){return !note(-y2);}
namespace A{
static void
DeleteFarAwayRwObjectsInColumn(int x, int r)
{
	int y, i;

	for(i = -r; i <= r; i++){
		y = CStreaming::ms_oldSectorY + i;
		if(y < 0)
			continue;
		if(y >= NUMSECTORS_Y)
			break;

		DeleteFarAwayRwObjectsInSector(x, y);
	}
}

static void
DeleteFarAwayRwObjectsInRow(int y, int r)
{
	int x, i;

	for(i = -r; i <= r; i++){
		x = CStreaming::ms_oldSectorX + i;
		if(x < 0)
			continue;
		if(x >= NUMSECTORS_X)
			break;

		DeleteFarAwayRwObjectsInSector(x, y);
	}
}

static void
DeleteRwObjectsLeftInTheEast()
{
	int r, x;

	for(r = 2; r <= 10; r++){
		x = CStreaming::ms_oldSectorX + r;
		if(x < 0)
			continue;
		if(x >= NUMSECTORS_X)
			break;

		DeleteFarAwayRwObjectsInColumn(x, r);
	}
}

static void
DeleteRwObjectsLeftInTheNorth()
{
	int r, y;

	for(r = 2; r <= 10; r++){
		y = CStreaming::ms_oldSectorY + r;
		if(y < 0)
			continue;
		if(y >= NUMSECTORS_Y)
			break;

		DeleteFarAwayRwObjectsInRow(y, r);
	}
}

static void
DeleteRwObjectsLeftInTheWest()
{
	int r, x;

	for(r = 2; r <= 10; r++){
		x = CStreaming::ms_oldSectorX - r;
		if(x < 0)
			break;
		if(x >= NUMSECTORS_X)
			continue;

		DeleteFarAwayRwObjectsInColumn(x, r);
	}
}

static void
DeleteRwObjectsLeftInTheSouth()
{
	int r, y;

	for(r = 2; r <= 10; r++){
		y = CStreaming::ms_oldSectorY - r;
		if(y < 0)
			break;
		if(y >= NUMSECTORS_Y)
			continue;

		DeleteFarAwayRwObjectsInRow(y, r);
	}
}

static void
MoveOldSectorEastOrWest(int posx)
{
	while(posx != CStreaming::ms_oldSectorX){
		if(posx < CStreaming::ms_oldSectorX){
			DeleteRwObjectsLeftInTheEast();
			CStreaming::ms_oldSectorX--;
		}else{
			DeleteRwObjectsLeftInTheWest();
			CStreaming::ms_oldSectorX++;
		}
	}
}

static void
MoveOldSectorNorthOrSouth(int posy)
{
	while(posy != CStreaming::ms_oldSectorY){
		if(posy < CStreaming::ms_oldSectorY){
			DeleteRwObjectsLeftInTheNorth();
			CStreaming::ms_oldSectorY--;
		}else{
			DeleteRwObjectsLeftInTheSouth();
			CStreaming::ms_oldSectorY++;
		}
	}
}

struct SectorBlock
{
	int xmin, xmax, ymin, ymax;
	int inc;
};
static bool
DeleteRowByRow(const SectorBlock &block, size_t mem, bool (*deleteInSector)(CSector*, size_t))
{
	int x, y;
	CSector *sect;

	for(y = block.ymin; y <= block.ymax; y++){
		for(x = block.xmin; x != block.xmax; x += block.inc){
			sect = CWorld::GetSector(x, y);
			if(deleteInSector(sect, mem))
				return true;
		}
	}
	return false;
}

static bool
DeleteBehindCameraRowByRow(const SectorBlock &block, size_t mem)
{
	return DeleteRowByRow(block, mem, DeleteRwObjectsBehindCameraInSector);
}

static bool
DeleteNotInFrustumRowByRow(const SectorBlock &block, size_t mem)
{
	return DeleteRowByRow(block, mem, DeleteRwObjectsNotInFrustumInSector);
}

static void
DeleteFromFarthestColumn(const SectorBlock &block, size_t mem)
{
	int x, y;
	CSector *sect;

	for(y = block.ymin; y <= block.ymax; y++){
		for(x = block.xmax; x != block.xmin; x -= block.inc){
			sect = CWorld::GetSector(x, y);
			if(DeleteRwObjectsBehindCameraInSector(sect, mem))
				return;
		}
	}
}

static void
DeleteRwObjectsWestOrEast(int ix, int iy, size_t mem)
{
	int xmin, xmax, ymin, ymax;
	int inc;

	// looking west/east

	ymin = Max(iy - 10, 0);
	ymax = Min(iy + 10, NUMSECTORS_Y - 1);
	assert(ymin <= ymax);

	// Delete a block of sectors that we know is behind the camera
	if(TheCamera.GetForward().x > 0.0f){
		// looking east
		xmax = Max(ix - 2, 0);
		xmin = Max(ix - 10, 0);
		inc = 1;
	}else{
		// looking west
		xmax = Min(ix + 2, NUMSECTORS_X - 1);
		xmin = Min(ix + 10, NUMSECTORS_X - 1);
		inc = -1;
	}
	if(DeleteBehindCameraRowByRow({ xmin, xmax, ymin, ymax, inc }, mem))
		return;


	// Now a block that intersects with the camera's frustum
	if(TheCamera.GetForward().x > 0.0f){
		// looking east
		xmax = Max(ix + 10, 0);
		xmin = Max(ix - 2, 0);
		inc = 1;
	}else{
		// looking west
		xmax = Min(ix - 10, NUMSECTORS_X - 1);
		xmin = Min(ix + 2, NUMSECTORS_X - 1);
		inc = -1;
	}
	if(DeleteNotInFrustumRowByRow({ xmin, xmax, ymin, ymax, inc }, mem))
		return;


	if(CStreaming::RemoveReferencedTxds(mem))
		return;

	// As last resort, delete objects from the last step more aggressively
	DeleteFromFarthestColumn({ xmin, xmax, ymin, ymax, inc }, mem);
}

static bool
DeleteColumnByColumn(const SectorBlock &block, size_t mem, bool (*deleteInSector)(CSector*, size_t))
{
	int x, y;
	CSector *sect;

	for(x = block.xmin; x <= block.xmax; x++){
		for(y = block.ymin; y != block.ymax; y += block.inc){
			sect = CWorld::GetSector(x, y);
			if(deleteInSector(sect, mem))
				return true;
		}
	}
	return false;
}

static bool
DeleteBehindCameraColumnByColumn(const SectorBlock &block, size_t mem)
{
	return DeleteColumnByColumn(block, mem, DeleteRwObjectsBehindCameraInSector);
}

static bool
DeleteNotInFrustumColumnByColumn(const SectorBlock &block, size_t mem)
{
	return DeleteColumnByColumn(block, mem, DeleteRwObjectsNotInFrustumInSector);
}

static void
DeleteFromFarthestRow(const SectorBlock &block, size_t mem)
{
	int x, y;
	CSector *sect;

	for(x = block.xmin; x <= block.xmax; x++){
		for(y = block.ymax; y != block.ymin; y -= block.inc){
			sect = CWorld::GetSector(x, y);
			if(DeleteRwObjectsBehindCameraInSector(sect, mem))
				return;
		}
	}
}

static void
DeleteRwObjectsNorthOrSouth(int ix, int iy, size_t mem)
{
	int xmin, xmax, ymin, ymax;
	int inc;

	// looking north/south

	xmin = Max(ix - 10, 0);
	xmax = Min(ix + 10, NUMSECTORS_X - 1);
	assert(xmin <= xmax);

	// Delete a block of sectors that we know is behind the camera
	if(TheCamera.GetForward().y > 0.0f){
		// looking north
		ymax = Max(iy - 2, 0);
		ymin = Max(iy - 10, 0);
		inc = 1;
	}else{
		// looking south
		ymax = Min(iy + 2, NUMSECTORS_Y - 1);
		ymin = Min(iy + 10, NUMSECTORS_Y - 1);
		inc = -1;
	}
	if(DeleteBehindCameraColumnByColumn({ xmin, xmax, ymin, ymax, inc }, mem))
		return;

	// Now a block that intersects with the camera's frustum
	if(TheCamera.GetForward().y > 0.0f){
		// looking north
		ymax = Max(iy + 10, 0);
		ymin = Max(iy - 2, 0);
		inc = 1;
	}else{
		// looking south
		ymax = Min(iy - 10, NUMSECTORS_Y - 1);
		ymin = Min(iy + 2, NUMSECTORS_Y - 1);
		inc = -1;
	}
	if(DeleteNotInFrustumColumnByColumn({ xmin, xmax, ymin, ymax, inc }, mem))
		return;

	if(CStreaming::RemoveReferencedTxds(mem))
		return;

	// As last resort, delete objects from the last step more aggressively
	DeleteFromFarthestRow({ xmin, xmax, ymin, ymax, inc }, mem);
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
ProcessLineBox(const CColLine &line, const CColBox &box, CVector &pp, CVector &pn, float &mindist)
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

	pp = hit.p;
	pn = hit.normal;
	mindist = hit.mint;

	return true;
}
}
namespace B{
static bool
IsSectorOnMap(int x, int y)
{
	return x >= 0 && x < NUMSECTORS_X && y >= 0 && y < NUMSECTORS_Y;
}

// side is 1 for the sectors in the east or north of the old one, and -1 for those in the west or south
static void
DeleteRwObjectsLeftBehind(bool alongX, int side)
{
	int r, i;
	int x, y;

	for(r = 2; r <= 10; r++){
		for(i = -r; i <= r; i++){
			x = CStreaming::ms_oldSectorX + (alongX ? side*r : i);
			y = CStreaming::ms_oldSectorY + (alongX ? i : side*r);
			if(IsSectorOnMap(x, y))
				DeleteFarAwayRwObjectsInSector(x, y);
		}
	}
}

static void
MoveOldSector(int32 &oldSector, int pos, bool alongX)
{
	while(pos != oldSector){
		int step = pos < oldSector ? -1 : 1;
		DeleteRwObjectsLeftBehind(alongX, -step);
		oldSector += step;
	}
}

// The sectors in front of or behind a camera that looks along one axis of the map
struct SectorStrip
{
	int from, to, inc;	// along the axis
	int min, max;	// across it
	bool alongX;
};

// Where the camera is and looks, along one axis of the map
struct ViewAlongAxis
{
	int along, across;
	int numAlong, numAcross;
	float forward;
	bool alongX;
};

static bool
DeleteLineByLine(const SectorStrip &strip, size_t mem, bool (*deleteInSector)(CSector*, size_t))
{
	int along, across;
	CSector *sect;

	for(across = strip.min; across <= strip.max; across++){
		for(along = strip.from; along != strip.to; along += strip.inc){
			sect = strip.alongX ? CWorld::GetSector(along, across) : CWorld::GetSector(across, along);
			if(deleteInSector(sect, mem))
				return true;
		}
	}
	return false;
}

static void
DeleteRwObjectsAlongAxis(const ViewAlongAxis &view, size_t mem)
{
	int min, max;
	int from, to;
	int inc;

	min = Max(view.across - 10, 0);
	max = Min(view.across + 10, view.numAcross - 1);
	assert(min <= max);

	// Delete a block of sectors that we know is behind the camera
	if(view.forward > 0.0f){
		// looking east/north
		to = Max(view.along - 2, 0);
		from = Max(view.along - 10, 0);
		inc = 1;
	}else{
		// looking west/south
		to = Min(view.along + 2, view.numAlong - 1);
		from = Min(view.along + 10, view.numAlong - 1);
		inc = -1;
	}
	if(DeleteLineByLine({ from, to, inc, min, max, view.alongX }, mem, DeleteRwObjectsBehindCameraInSector))
		return;

	// Now a block that intersects with the camera's frustum
	if(view.forward > 0.0f){
		// looking east/north
		to = Max(view.along + 10, 0);
		from = Max(view.along - 2, 0);
		inc = 1;
	}else{
		// looking west/south
		to = Min(view.along - 10, view.numAlong - 1);
		from = Min(view.along + 2, view.numAlong - 1);
		inc = -1;
	}
	if(DeleteLineByLine({ from, to, inc, min, max, view.alongX }, mem, DeleteRwObjectsNotInFrustumInSector))
		return;

	if(CStreaming::RemoveReferencedTxds(mem))
		return;

	// As last resort, delete objects from the last step more aggressively
	DeleteLineByLine({ to, from, -inc, min, max, view.alongX }, mem, DeleteRwObjectsBehindCameraInSector);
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
ProcessLineBox(const CColLine &line, const CColBox &box, CVector &pp, CVector &pn, float &mindist)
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

	pp = hit.p;
	pn = hit.normal;
	mindist = hit.mint;

	return true;
}
}

std::vector<long> K; long n=0; void same(const char*w){ if(K!=L){printf("DIFFERENT %s\n",w);exit(1);} n++; }
float r(float a,float b){return a+(b-a)*(rand()/(float)RAND_MAX);}
int main(){
 int sp[]={0,1,2,5,9,10,11,50,88,89,90,97,98,99};
 for(int ox:sp)for(int oy:sp)for(int px:sp)for(int py:sp){ CStreaming::ms_oldSectorX=ox;CStreaming::ms_oldSectorY=oy;L.clear();A::MoveOldSectorEastOrWest(px);A::MoveOldSectorNorthOrSouth(py);K=L;CStreaming::ms_oldSectorX=ox;CStreaming::ms_oldSectorY=oy;L.clear();B::MoveOldSector(CStreaming::ms_oldSectorX,px,true);B::MoveOldSector(CStreaming::ms_oldSectorY,py,false);same("delete"); }
 printf("StreamingDelete %ld same\n",n);n=0;
 for(int ix:sp)for(int iy:sp)for(int d=-1;d<=1;d++)for(int st:{-1,1,7,150,200,210,300,430,500,650}){ stopAt=st; TheCamera.f=CVector(d*.9f,d*.8f,0); L.clear();A::DeleteRwObjectsWestOrEast(ix,iy,1);K=L;L.clear();B::DeleteRwObjectsAlongAxis({ix,iy,100,100,TheCamera.f.x,true},1);same("x"); L.clear();A::DeleteRwObjectsNorthOrSouth(ix,iy,1);K=L;L.clear();B::DeleteRwObjectsAlongAxis({iy,ix,100,100,TheCamera.f.y,false},1);same("y"); }
 printf("StreamingDeleteByView %ld same\n",n);n=0;
 for(int i=0;i<3000000;i++){ CVector a(r(-1900,1900),r(-1900,1900),0),c(r(-1900,1900),r(-1900,1900),0); if(i&1){c.x=a.x+r(-130,130);c.y=a.y+r(-130,130);} if(Abs(c.x)>=2000||Abs(c.y)>=2000)continue; CSectorWay w={CWorld::GetSectorIndexX(a.x),CWorld::GetSectorIndexX(c.x),CWorld::GetSectorIndexY(a.y),CWorld::GetSectorIndexY(c.y)}; if(w.xstart==w.xend||w.ystart==w.yend)continue; stopAt=i%5?-1:i%7; L.clear();bool x=A::IsDiagonalWayClear(w,a,c,{});K=L;L.clear();bool y=B::IsDiagonalWayClear(w,a,c,{});if(x!=y){puts("DIFFERENT clear");return 1;}same("way"); }
 printf("WorldLineOfSightClear %ld same\n",n);n=0; long hits=0;
 for(int i=0;i<5000000;i++){ auto q=[&]{return i%3?r(-3,3):(float)(rand()%5-2);}; CColBox bx={CVector(-Abs(q()),-Abs(q()),-Abs(q())),CVector(Abs(q()),Abs(q()),Abs(q()))}; CColLine l(CVector(q(),q(),q()),CVector(q(),q(),q())); float v[2][7]; memset(v,0,sizeof v); for(int k=0;k<2;k++){CVector p(0,0,0),m(0,0,0);float d=i%4?1.0f:.4f; bool z=k?B::ProcessLineBox(l,bx,p,m,d):A::ProcessLineBox(l,bx,p,m,d); if(z&&!k)hits++; float t[7]={p.x,p.y,p.z,m.x,m.y,m.z,z?d:-d};memcpy(v[k],t,sizeof t);} if(memcmp(v[0],v[1],sizeof v[0])){puts("DIFFERENT box");return 1;} n++; }
 printf("CollisionLineBox %ld same, %ld hits\n",n,hits);
}
