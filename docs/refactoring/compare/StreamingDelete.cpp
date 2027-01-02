// The old and the new deletion of models far away side by side: a map with 30000 objects, the old sector moved to another one by chance; every object deleted compared, in order
// drawn: src/core/StreamingDelete.cpp a8da82ee6 bf5b05bb4
// missed: StreamingDelete.cpp:336 `<` -> `<=` int step = pos < oldSector ? -1 : 1;, both are never equal in this loop
// missed: StreamingDelete.cpp:402 `3.0f` -> `3.5f` if(Abs(ix - x) > 3.0f &&, both sides are whole numbers
// missed: StreamingDelete.cpp:403 `3.0f` -> `3.5f` Abs(iy - y) > 3.0f){, both sides are whole numbers
// missed: MoveOldSector: ` <= ` for ` < ` in `int step = pos < oldSector ? -1 : 1;`, both are never equal in this loop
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
struct CEntity{int id;bool bStreamingDontDelete,bImBeingRendered,m_rwObject;CVector p;const CVector&GetPosition(){return p;}void DeleteRwObject(){L(id);}};
struct CPtrNode{void*item;CPtrNode*next;};struct CPtrList{CPtrNode*first;};struct CSector{CPtrList m_lists[NUMSECTORENTITYLISTS];};CSector sectors[100][100];
struct CWorld{static CSector*GetSector(int x,int y){if(x<0||y<0||x>=100||y>=100){printf("no sector %d %d\n",x,y);exit(1);}return&sectors[y][x];}static int GetSectorIndexX(float f){return(int)((f+2000.0f)/40.0f);}static int GetSectorIndexY(float f){return(int)((f+2000.0f)/40.0f);}};
CEntity es[30000];CPtrNode nodes[30000];
void fill(){for(int i=0;i<30000;i++){int x=R(100),y=R(100);CEntity&e=es[i];e.id=i;e.bStreamingDontDelete=R(6)==0;e.bImBeingRendered=R(6)==0;e.m_rwObject=R(6)!=0;e.p=VEC(x*40-2000+(int)R(200)-80,y*40-2000+(int)R(200)-80,0);CPtrList&l=sectors[y][x].m_lists[R(NUMSECTORENTITYLISTS)];nodes[i]={&e,l.first};l.first=&nodes[i];}}
namespace Old {
struct CStreaming{static int32 ms_oldSectorX,ms_oldSectorY;static void DeleteFarAwayRwObjects(const CVector&);static void DeleteAllRwObjects(void);static void DeleteRwObjectsAfterDeath(const CVector&);static void DeleteRwObjectsInSectorList(CPtrList&);static void DeleteRwObjectsInOverlapSectorList(CPtrList&,int32,int32);};int32 CStreaming::ms_oldSectorX,CStreaming::ms_oldSectorY;

#ifdef FIX_BUGS
#endif

static void
DeleteFarAwayRwObjectsInSector(int x, int y)
{
	CSector *sect;

	sect = CWorld::GetSector(x, y);
	CStreaming::DeleteRwObjectsInSectorList(sect->m_lists[ENTITYLIST_BUILDINGS]);
	CStreaming::DeleteRwObjectsInOverlapSectorList(sect->m_lists[ENTITYLIST_BUILDINGS_OVERLAP], CStreaming::ms_oldSectorX, CStreaming::ms_oldSectorY);
	CStreaming::DeleteRwObjectsInSectorList(sect->m_lists[ENTITYLIST_OBJECTS]);
	CStreaming::DeleteRwObjectsInSectorList(sect->m_lists[ENTITYLIST_DUMMIES]);
}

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

void
CStreaming::DeleteFarAwayRwObjects(const CVector &pos)
{
	int posx, posy;

	posx = CWorld::GetSectorIndexX(pos.x);
	posy = CWorld::GetSectorIndexY(pos.y);

	// Move oldSectorX/Y to new sector and delete RW objects in its "wake" for every step:
	// O is the old sector, <- is the direction in which we move it,
	// X are the sectors we delete RW objects from (except we go up to 10)
	//            X
	//          X X
	//        X X X
	//        X X X
	// <- O   X X X
	//        X X X
	//        X X X
	//          X X
	//            X

	MoveOldSectorEastOrWest(posx);

	MoveOldSectorNorthOrSouth(posy);
}

static void
DeleteAllRwObjectsInSector(int x, int y)
{
	CSector *sect = CWorld::GetSector(x, y);
	CStreaming::DeleteRwObjectsInSectorList(sect->m_lists[ENTITYLIST_BUILDINGS]);
	CStreaming::DeleteRwObjectsInSectorList(sect->m_lists[ENTITYLIST_BUILDINGS_OVERLAP]);
	CStreaming::DeleteRwObjectsInSectorList(sect->m_lists[ENTITYLIST_OBJECTS]);
	CStreaming::DeleteRwObjectsInSectorList(sect->m_lists[ENTITYLIST_OBJECTS_OVERLAP]);
	CStreaming::DeleteRwObjectsInSectorList(sect->m_lists[ENTITYLIST_DUMMIES]);
	CStreaming::DeleteRwObjectsInSectorList(sect->m_lists[ENTITYLIST_DUMMIES_OVERLAP]);
}

void
CStreaming::DeleteAllRwObjects(void)
{
	int x, y;

	for(x = 0; x < NUMSECTORS_X; x++)
		for(y = 0; y < NUMSECTORS_Y; y++){
			DeleteAllRwObjectsInSector(x, y);
		}
}

void
CStreaming::DeleteRwObjectsAfterDeath(const CVector &pos)
{
	int ix, iy;
	int x, y;
	CSector *sect;

	ix = CWorld::GetSectorIndexX(pos.x);
	iy = CWorld::GetSectorIndexY(pos.y);

	for(x = 0; x < NUMSECTORS_X; x++)
		for(y = 0; y < NUMSECTORS_Y; y++)
			if(Abs(ix - x) > 3.0f &&
			   Abs(iy - y) > 3.0f){
				sect = CWorld::GetSector(x, y);
				DeleteRwObjectsInSectorList(sect->m_lists[ENTITYLIST_BUILDINGS]);
				DeleteRwObjectsInSectorList(sect->m_lists[ENTITYLIST_BUILDINGS_OVERLAP]);
				DeleteRwObjectsInSectorList(sect->m_lists[ENTITYLIST_OBJECTS]);
				DeleteRwObjectsInSectorList(sect->m_lists[ENTITYLIST_OBJECTS_OVERLAP]);
				DeleteRwObjectsInSectorList(sect->m_lists[ENTITYLIST_DUMMIES]);
				DeleteRwObjectsInSectorList(sect->m_lists[ENTITYLIST_DUMMIES_OVERLAP]);
			}
}

void
CStreaming::DeleteRwObjectsInSectorList(CPtrList &list)
{
	CPtrNode *node;
	CEntity *e;

	for(node = list.first; node; node = node->next){
		e = (CEntity*)node->item;
		if(!e->bStreamingDontDelete && !e->bImBeingRendered)
			e->DeleteRwObject();
	}
}

static bool
IsObjectUnused(CEntity *e)
{
	return e->m_rwObject && !e->bStreamingDontDelete && !e->bImBeingRendered;
}

void
CStreaming::DeleteRwObjectsInOverlapSectorList(CPtrList &list, int32 x, int32 y)
{
	CPtrNode *node;
	CEntity *e;

	for(node = list.first; node; node = node->next){
		e = (CEntity*)node->item;
		if(IsObjectUnused(e)){
			// Now this is pretty weird...
			if(Abs(CWorld::GetSectorIndexX(e->GetPosition().x) - x) >= 2.0f)
//			{
				e->DeleteRwObject();
//				return;		// BUG?
//			}
			else	// FIX?
			if(Abs(CWorld::GetSectorIndexY(e->GetPosition().y) - y) >= 2.0f)
				e->DeleteRwObject();
		}
	}
}
}
namespace New {
struct CStreaming{static int32 ms_oldSectorX,ms_oldSectorY;static void DeleteFarAwayRwObjects(const CVector&);static void DeleteAllRwObjects(void);static void DeleteRwObjectsAfterDeath(const CVector&);static void DeleteRwObjectsInSectorList(CPtrList&);static void DeleteRwObjectsInOverlapSectorList(CPtrList&,int32,int32);};int32 CStreaming::ms_oldSectorX,CStreaming::ms_oldSectorY;
// NEW CODE: above stand the stand-ins, below the words of the draft

#ifdef FIX_BUGS
#endif

static void
DeleteFarAwayRwObjectsInSector(int x, int y)
{
	CSector *sect;

	sect = CWorld::GetSector(x, y);
	CStreaming::DeleteRwObjectsInSectorList(sect->m_lists[ENTITYLIST_BUILDINGS]);
	CStreaming::DeleteRwObjectsInOverlapSectorList(sect->m_lists[ENTITYLIST_BUILDINGS_OVERLAP], CStreaming::ms_oldSectorX, CStreaming::ms_oldSectorY);
	CStreaming::DeleteRwObjectsInSectorList(sect->m_lists[ENTITYLIST_OBJECTS]);
	CStreaming::DeleteRwObjectsInSectorList(sect->m_lists[ENTITYLIST_DUMMIES]);
}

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

void
CStreaming::DeleteFarAwayRwObjects(const CVector &pos)
{
	int posx, posy;

	posx = CWorld::GetSectorIndexX(pos.x);
	posy = CWorld::GetSectorIndexY(pos.y);

	// Move oldSectorX/Y to new sector and delete RW objects in its "wake" for every step:
	// O is the old sector, <- is the direction in which we move it,
	// X are the sectors we delete RW objects from (except we go up to 10)
	//            X
	//          X X
	//        X X X
	//        X X X
	// <- O   X X X
	//        X X X
	//        X X X
	//          X X
	//            X

	MoveOldSector(ms_oldSectorX, posx, true);

	MoveOldSector(ms_oldSectorY, posy, false);
}

static void
DeleteAllRwObjectsInSector(int x, int y)
{
	CSector *sect = CWorld::GetSector(x, y);
	CStreaming::DeleteRwObjectsInSectorList(sect->m_lists[ENTITYLIST_BUILDINGS]);
	CStreaming::DeleteRwObjectsInSectorList(sect->m_lists[ENTITYLIST_BUILDINGS_OVERLAP]);
	CStreaming::DeleteRwObjectsInSectorList(sect->m_lists[ENTITYLIST_OBJECTS]);
	CStreaming::DeleteRwObjectsInSectorList(sect->m_lists[ENTITYLIST_OBJECTS_OVERLAP]);
	CStreaming::DeleteRwObjectsInSectorList(sect->m_lists[ENTITYLIST_DUMMIES]);
	CStreaming::DeleteRwObjectsInSectorList(sect->m_lists[ENTITYLIST_DUMMIES_OVERLAP]);
}

void
CStreaming::DeleteAllRwObjects(void)
{
	int x, y;

	for(x = 0; x < NUMSECTORS_X; x++)
		for(y = 0; y < NUMSECTORS_Y; y++){
			DeleteAllRwObjectsInSector(x, y);
		}
}

void
CStreaming::DeleteRwObjectsAfterDeath(const CVector &pos)
{
	int ix, iy;
	int x, y;

	ix = CWorld::GetSectorIndexX(pos.x);
	iy = CWorld::GetSectorIndexY(pos.y);

	for(x = 0; x < NUMSECTORS_X; x++)
		for(y = 0; y < NUMSECTORS_Y; y++)
			if(Abs(ix - x) > 3.0f &&
			   Abs(iy - y) > 3.0f){
				DeleteAllRwObjectsInSector(x, y);
			}
}

void
CStreaming::DeleteRwObjectsInSectorList(CPtrList &list)
{
	CPtrNode *node;
	CEntity *e;

	for(node = list.first; node; node = node->next){
		e = (CEntity*)node->item;
		if(!e->bStreamingDontDelete && !e->bImBeingRendered)
			e->DeleteRwObject();
	}
}

static bool
IsObjectUnused(CEntity *e)
{
	return e->m_rwObject && !e->bStreamingDontDelete && !e->bImBeingRendered;
}

void
CStreaming::DeleteRwObjectsInOverlapSectorList(CPtrList &list, int32 x, int32 y)
{
	CPtrNode *node;
	CEntity *e;

	for(node = list.first; node; node = node->next){
		e = (CEntity*)node->item;
		if(IsObjectUnused(e)){
			// Now this is pretty weird...
			if(Abs(CWorld::GetSectorIndexX(e->GetPosition().x) - x) >= 2.0f)
//			{
				e->DeleteRwObject();
//				return;		// BUG?
//			}
			else	// FIX?
			if(Abs(CWorld::GetSectorIndexY(e->GetPosition().y) - y) >= 2.0f)
				e->DeleteRwObject();
		}
	}
}
}
// END OF NEW
template<class T>void run(int what,int x,int y,const CVector&p){T::ms_oldSectorX=x;T::ms_oldSectorY=y;if(what==0)T::DeleteAllRwObjects();else if(what<4)T::DeleteRwObjectsAfterDeath(p);else T::DeleteFarAwayRwObjects(p);L(T::ms_oldSectorX);L(T::ms_oldSectorY);}
int main(){fill();int n=0;std::vector<uint32>a,b;uint32 sum=0;for(int k=0;k<12000;k++){int x=(int)R(112)-6,y=(int)R(112)-6,far=R(5)?4:40;float px=(x+(int)R(2*far+1)-far)*40.0f-2000;px+=R(40);float py=(y+(int)R(2*far+1)-far)*40.0f-2000;py+=R(40);CVector p(px,py,0);int what=R(300);a.clear();lg=&a;run<Old::CStreaming>(what,x,y,p);b.clear();lg=&b;run<New::CStreaming>(what,x,y,p);sum+=(uint32)a.size()-2;if(a!=b){printf("differs at move %d\n",k);return 1;}n++;}printf("same: %d moves, %u objects deleted\n",n,sum);}
