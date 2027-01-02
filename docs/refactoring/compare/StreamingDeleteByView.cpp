// The old and the new deletion of models that the camera does not see side by side: a map with 30000 objects, the camera and the memory by chance; every call compared, in order
// drawn: src/core/StreamingDeleteByView.cpp a8da82ee6 23522344a
// missed: StreamingDeleteByView.cpp:397 `<=` -> `<` assert(min <= max);, it always holds
// missed: StreamingDeleteByView.cpp:422 `-` -> `+` to = Min(view.along - 10, view.numAlong - 1);, the first of the two numbers is always the smaller one
// missed: StreamingDeleteByView.cpp:424 `inc = -1;` -> `nothing` inc = -1;, the block before set the same value
// missed: StreamingDeleteByView.cpp:419 `inc = 1;` -> `nothing` inc = 1;, the block before set the same value
// missed: StreamingDeleteByView.cpp:397 `assert(min <= max);` -> `nothing` assert(min <= max);, it always holds
// missed: StreamingDeleteByView.cpp:417 `0` -> `1` to = Max(view.along + 10, 0);, along is never below 0
// missed: StreamingDeleteByView.cpp:422 `1` -> `2` to = Min(view.along - 10, view.numAlong - 1);, the first of the two numbers is always the smaller one
// missed: DeleteRwObjectsAlongAxis: `<` for `<=` in `assert(min <= max);`, it always holds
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
struct CEntity;std::vector<CEntity*>gone;struct CEntity{int id,model;bool bStreamingDontDelete,bImBeingRendered,m_rwObject,visible;CVector p;const CVector&GetPosition(){return p;}int GetModelIndex(){return model;}bool IsVisible(){L(3);return visible;}void DeleteRwObject(){L(id);m_rwObject=false;gone.push_back(this);}};
struct CPtrNode{void*item;CPtrNode*next;};struct CPtrList{CPtrNode*first;};struct CSector{CPtrList m_lists[NUMSECTORENTITYLISTS];};CSector sectors[100][100];
struct CWorld{static CSector*GetSector(int x,int y){static CSector none;if(x<0||y<0||x>=100||y>=100){L(5);L(x);L(y);return&none;}return&sectors[y][x];}static int GetSectorIndexX(float f){return(int)((f+2000.0f)/40.0f);}static int GetSectorIndexY(float f){return(int)((f+2000.0f)/40.0f);}};
CEntity es[30000];CPtrNode nodes[30000];
void fill(){for(int i=0;i<30000;i++){int x=R(100),y=R(100);CEntity&e=es[i];e.id=i;e.bStreamingDontDelete=R(6)==0;e.bImBeingRendered=R(6)==0;e.m_rwObject=R(6)!=0;e.p=VEC(x*40-2000+(int)R(200)-80,y*40-2000+(int)R(200)-80,0);e.model=R(500);e.visible=R(2);CPtrList&l=sectors[y][x].m_lists[R(NUMSECTORENTITYLISTS)];nodes[i]={&e,l.first};l.first=&nodes[i];}}
struct CBaseModelInfo{int refs;int GetNumRefs(){L(4);return refs;}}models[500];struct CModelInfo{static CBaseModelInfo*GetModelInfo(int i){return&models[i];}};struct Info_{bool m_next;}infos[500];
struct{CVector f,p;const CVector&GetForward(){return f;}const CVector&GetPosition(){return p;}}TheCamera;uint32 used;bool txds;
namespace Old {
struct CStreaming{static size_t ms_memoryUsed;static Info_*ms_aInfoForModel;static void DeleteRwObjectsBehindCamera(size_t);static bool DeleteRwObjectsBehindCameraInSectorList(CPtrList&,size_t);static bool DeleteRwObjectsNotInFrustumInSectorList(CPtrList&,size_t);static bool RemoveReferencedTxds(size_t m){L(1);L((uint32)m);return txds;}static void RemoveModel(int i){L(2);L(i);ms_memoryUsed-=i%7;}};size_t CStreaming::ms_memoryUsed;Info_*CStreaming::ms_aInfoForModel=infos;

// The sectors from xmin to xmax and from ymin to ymax; inc is the step in the direction of the view
struct SectorBlock
{
	int xmin, xmax, ymin, ymax;
	int inc;
};

static bool
DeleteRwObjectsBehindCameraInSector(CSector *sect, size_t mem)
{
	return CStreaming::DeleteRwObjectsBehindCameraInSectorList(sect->m_lists[ENTITYLIST_BUILDINGS], mem) ||
	       CStreaming::DeleteRwObjectsBehindCameraInSectorList(sect->m_lists[ENTITYLIST_DUMMIES], mem) ||
	       CStreaming::DeleteRwObjectsBehindCameraInSectorList(sect->m_lists[ENTITYLIST_OBJECTS], mem);
}

static bool
DeleteRwObjectsNotInFrustumInSector(CSector *sect, size_t mem)
{
	return CStreaming::DeleteRwObjectsNotInFrustumInSectorList(sect->m_lists[ENTITYLIST_BUILDINGS], mem) ||
	       CStreaming::DeleteRwObjectsNotInFrustumInSectorList(sect->m_lists[ENTITYLIST_DUMMIES], mem) ||
	       CStreaming::DeleteRwObjectsNotInFrustumInSectorList(sect->m_lists[ENTITYLIST_OBJECTS], mem);
}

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
IsLookingWestOrEast(void)
{
	return Abs(TheCamera.GetForward().x) > Abs(TheCamera.GetForward().y);
}

void
CStreaming::DeleteRwObjectsBehindCamera(size_t mem)
{
	int ix, iy;

	if(ms_memoryUsed < mem)
		return;

	ix = CWorld::GetSectorIndexX(TheCamera.GetPosition().x);
	iy = CWorld::GetSectorIndexY(TheCamera.GetPosition().y);

	if(IsLookingWestOrEast()){
		DeleteRwObjectsWestOrEast(ix, iy, mem);
	}else{
		DeleteRwObjectsNorthOrSouth(ix, iy, mem);
	}
}

static bool
CanDeleteObject(CEntity *e)
{
	return !e->bStreamingDontDelete && !e->bImBeingRendered &&
		e->m_rwObject && CStreaming::ms_aInfoForModel[e->GetModelIndex()].m_next;
}

static bool
FreesEnoughMemory(CEntity *e, size_t mem)
{
	e->DeleteRwObject();
	if(CModelInfo::GetModelInfo(e->GetModelIndex())->GetNumRefs() != 0)
		return false;
	CStreaming::RemoveModel(e->GetModelIndex());
	return CStreaming::ms_memoryUsed < mem;
}

static bool
DeleteRwObjectsInList(CPtrList &list, size_t mem, bool (*canDelete)(CEntity*))
{
	CPtrNode *node;
	CEntity *e;

	for(node = list.first; node; node = node->next){
		e = (CEntity*)node->item;
		if(!canDelete(e))
			continue;
		if(FreesEnoughMemory(e, mem))
			return true;
	}
	return false;
}

bool
CStreaming::DeleteRwObjectsBehindCameraInSectorList(CPtrList &list, size_t mem)
{
	return DeleteRwObjectsInList(list, mem, CanDeleteObject);
}

static bool
CanDeleteHiddenObject(CEntity *e)
{
	return !e->bStreamingDontDelete && !e->bImBeingRendered &&
		e->m_rwObject && !e->IsVisible() && CStreaming::ms_aInfoForModel[e->GetModelIndex()].m_next;
}

bool
CStreaming::DeleteRwObjectsNotInFrustumInSectorList(CPtrList &list, size_t mem)
{
	return DeleteRwObjectsInList(list, mem, CanDeleteHiddenObject);
}
}
namespace New {
struct CStreaming{static size_t ms_memoryUsed;static Info_*ms_aInfoForModel;static void DeleteRwObjectsBehindCamera(size_t);static bool DeleteRwObjectsBehindCameraInSectorList(CPtrList&,size_t);static bool DeleteRwObjectsNotInFrustumInSectorList(CPtrList&,size_t);static bool RemoveReferencedTxds(size_t m){L(1);L((uint32)m);return txds;}static void RemoveModel(int i){L(2);L(i);ms_memoryUsed-=i%7;}};size_t CStreaming::ms_memoryUsed;Info_*CStreaming::ms_aInfoForModel=infos;
// NEW CODE: above stand the stand-ins, below the words of the draft

// The sectors from xmin to xmax and from ymin to ymax; inc is the step in the direction of the view
struct SectorBlock
{
	int xmin, xmax, ymin, ymax;
	int inc;
};

static bool
DeleteRwObjectsBehindCameraInSector(CSector *sect, size_t mem)
{
	return CStreaming::DeleteRwObjectsBehindCameraInSectorList(sect->m_lists[ENTITYLIST_BUILDINGS], mem) ||
	       CStreaming::DeleteRwObjectsBehindCameraInSectorList(sect->m_lists[ENTITYLIST_DUMMIES], mem) ||
	       CStreaming::DeleteRwObjectsBehindCameraInSectorList(sect->m_lists[ENTITYLIST_OBJECTS], mem);
}

static bool
DeleteRwObjectsNotInFrustumInSector(CSector *sect, size_t mem)
{
	return CStreaming::DeleteRwObjectsNotInFrustumInSectorList(sect->m_lists[ENTITYLIST_BUILDINGS], mem) ||
	       CStreaming::DeleteRwObjectsNotInFrustumInSectorList(sect->m_lists[ENTITYLIST_DUMMIES], mem) ||
	       CStreaming::DeleteRwObjectsNotInFrustumInSectorList(sect->m_lists[ENTITYLIST_OBJECTS], mem);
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
IsLookingWestOrEast(void)
{
	return Abs(TheCamera.GetForward().x) > Abs(TheCamera.GetForward().y);
}

void
CStreaming::DeleteRwObjectsBehindCamera(size_t mem)
{
	int ix, iy;

	if(ms_memoryUsed < mem)
		return;

	ix = CWorld::GetSectorIndexX(TheCamera.GetPosition().x);
	iy = CWorld::GetSectorIndexY(TheCamera.GetPosition().y);

	if(IsLookingWestOrEast()){
		DeleteRwObjectsAlongAxis({ ix, iy, NUMSECTORS_X, NUMSECTORS_Y, TheCamera.GetForward().x, true }, mem);
	}else{
		DeleteRwObjectsAlongAxis({ iy, ix, NUMSECTORS_Y, NUMSECTORS_X, TheCamera.GetForward().y, false }, mem);
	}
}

static bool
CanDeleteObject(CEntity *e)
{
	return !e->bStreamingDontDelete && !e->bImBeingRendered &&
		e->m_rwObject && CStreaming::ms_aInfoForModel[e->GetModelIndex()].m_next;
}

static bool
FreesEnoughMemory(CEntity *e, size_t mem)
{
	e->DeleteRwObject();
	if(CModelInfo::GetModelInfo(e->GetModelIndex())->GetNumRefs() != 0)
		return false;
	CStreaming::RemoveModel(e->GetModelIndex());
	return CStreaming::ms_memoryUsed < mem;
}

static bool
DeleteRwObjectsInList(CPtrList &list, size_t mem, bool (*canDelete)(CEntity*))
{
	CPtrNode *node;
	CEntity *e;

	for(node = list.first; node; node = node->next){
		e = (CEntity*)node->item;
		if(!canDelete(e))
			continue;
		if(FreesEnoughMemory(e, mem))
			return true;
	}
	return false;
}

bool
CStreaming::DeleteRwObjectsBehindCameraInSectorList(CPtrList &list, size_t mem)
{
	return DeleteRwObjectsInList(list, mem, CanDeleteObject);
}

static bool
CanDeleteHiddenObject(CEntity *e)
{
	return !e->bStreamingDontDelete && !e->bImBeingRendered &&
		e->m_rwObject && !e->IsVisible() && CStreaming::ms_aInfoForModel[e->GetModelIndex()].m_next;
}

bool
CStreaming::DeleteRwObjectsNotInFrustumInSectorList(CPtrList &list, size_t mem)
{
	return DeleteRwObjectsInList(list, mem, CanDeleteHiddenObject);
}
}
// END OF NEW
template<class T>void run(size_t mem){T::ms_memoryUsed=used;T::DeleteRwObjectsBehindCamera(mem);L((uint32)T::ms_memoryUsed);for(CEntity*e:gone)e->m_rwObject=true;gone.clear();}
int main(){fill();for(int i=0;i<500;i++){models[i].refs=R(3)==0;infos[i].m_next=R(5)!=0;}int n=0,enough=0;std::vector<uint32>a,b;for(int k=0;k<60000;k++){auto c=[]{uint32 q=R(6);return q==0?-1999.0f+R(500):q==1?1999.0f-R(500):(float)(int)R(3998)-1999.0f;};TheCamera.p=VEC(c(),c(),0);TheCamera.f=VEC(((int)R(21)-10)*.1f,((int)R(21)-10)*.1f,0);used=5000;size_t mem=used-(R(20)?R(R(2)?60:900):-1);txds=R(4)==0;
 a.clear();lg=&a;run<Old::CStreaming>(mem);b.clear();lg=&b;run<New::CStreaming>(mem);enough+=a.back()<mem;if(a!=b){printf("differs at camera %d\n",k);return 1;}n++;}printf("same: %d cameras, %d of them found enough memory\n",n,enough);}
