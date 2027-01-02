// The old and the new mover of model memory side by side: every block that is moved, in order, also when only one may move
// settings: GTA_VERSION
// not compared under: USE_CUSTOM_ALLOCATOR, without it the file holds none of these functions
// not compared under: THIS_IS_COMPATIBLE_WITH_GTA3_RW31, without it MoveArraysOfGeometry is not there, and the other changed functions do not ask for it
// drawn: src/core/GameTidyModels.cpp c4e241ee7 7f8576277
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
#define THIS_IS_COMPATIBLE_WITH_GTA3_RW31 1
#ifndef GTA_VERSION
#define GTA_VERSION 2
#endif
#define GTA3_PS2_160 1
typedef uintptr_t uintptr;struct RpTriangle;struct RwV3d{float x,y,z;};struct RxV{};typedef uint16 RxVertexIndex;struct RpMesh{RxVertexIndex*indices;uint32 numIndices;};struct RpMeshHeader{uint32 flags;uint16 numMeshes,serial;uint32 a,b;};struct RpMorph{RwV3d*verts,*normals;};struct RpGeometry{void*triangles;struct{void**materials;}matList;void*preLitLum;void*texCoords[8];RpMorph*morphTarget;RpMeshHeader*mesh;};struct RpAtomic{int type;RpGeometry*geometry;};
RpGeometry*RpAtomicGetGeometry(RpAtomic*a){return a->geometry;}struct RpClump{int type;RpAtomic*atomics[3];};typedef int RwObject;enum{rpATOMIC=1,rpCLUMP=2,MITYPE_PED=7};int RwObjectGetType(RwObject*o){return*o;}typedef RpAtomic*(*CB)(RpAtomic*,void*);void RpClumpForAllAtomics(RpClump*c,CB f,void*d){for(RpAtomic*a:c->atomics)if(a&&!f(a,d))break;}
struct CColModel{void*spheres,*lines,*boxes,*vertices,*triangles,*trianglePlanes;bool ownsCollisionVolumes;};struct CBaseModelInfo{RwObject*o;CColModel*c;bool own;int type;RwObject*GetRwObject(){return o;}CColModel*GetColModel(){return c;}bool DoesOwnColModel(){return own;}int GetModelType(){return type;}};struct CPedModelInfo:CBaseModelInfo{CColModel*m_hitColModel;};
int32 gNumMemMoved;uint32 moves;int nth;char*base;struct Heap{void*MoveMemory(void*p){L(1);L((char*)p-base);nth++;if(moves>>(nth%32)&1){memcpy((char*)p+64,p,64);return(char*)p+64;}return p;}}gMainHeap;
namespace Old {


bool
MoveMem(void **ptr)
{
	if(*ptr){
		gNumMemMoved++;
		void *newPtr = gMainHeap.MoveMemory(*ptr);
		if(*ptr != newPtr){
			*ptr = newPtr;
			return true;
		}
	}
	return false;
}

static bool
MoveMemAndStop(void **ptr, bool onlyOne)
{
	return MoveMem(ptr) && onlyOne;
}

#if THIS_IS_COMPATIBLE_WITH_GTA3_RW31
static bool
MoveArraysOfGeometry(RpGeometry *geo, bool onlyOne)
{
	if(MoveMemAndStop((void**)&geo->triangles, onlyOne))
		return true;
	if(MoveMemAndStop((void**)&geo->matList.materials, onlyOne))
		return true;
	if(MoveMemAndStop((void**)&geo->preLitLum, onlyOne))
		return true;
	if(MoveMemAndStop((void**)&geo->texCoords[0], onlyOne))
		return true;
	if(MoveMemAndStop((void**)&geo->texCoords[1], onlyOne))
		return true;
	return false;
}
#endif

#if THIS_IS_COMPATIBLE_WITH_GTA3_RW31
static bool
MoveMorphTarget(RpGeometry *geo, bool onlyOne)
{
	// verts and normals of morph target are allocated together
	int vertDiff;
	if(geo->morphTarget->normals)
		vertDiff = geo->morphTarget->normals - geo->morphTarget->verts;
	if(MoveMem((void**)&geo->morphTarget->verts)){
		if(geo->morphTarget->normals)
			geo->morphTarget->normals = geo->morphTarget->verts + vertDiff;
		if(onlyOne)
			return true;
	}
	return false;
}
#endif

bool
MoveAtomicMemory(RpAtomic *atomic, bool onlyOne)
{
	RpGeometry *geo = RpAtomicGetGeometry(atomic);

#if THIS_IS_COMPATIBLE_WITH_GTA3_RW31
	if(MoveArraysOfGeometry(geo, onlyOne))
		return true;

	if(MoveMorphTarget(geo, onlyOne))
		return true;

	RpMeshHeader *oldmesh = geo->mesh;
	if(MoveMem((void**)&geo->mesh)){
		// index pointers are allocated together with meshes,
		// have to relocate those too
		RpMesh *mesh = (RpMesh*)(geo->mesh+1);
		uintptr reloc = (uintptr)geo->mesh - (uintptr)oldmesh;
		for(int i = 0; i < geo->mesh->numMeshes; i++)
			mesh[i].indices = (RxVertexIndex*)((uintptr)mesh[i].indices + reloc);
		if(onlyOne)
			return true;
	}
#else
	// we could do something in librw here
#endif
	return false;
}

bool
MoveColModelMemory(CColModel &colModel, bool onlyOne)
{
#if GTA_VERSION >= GTA3_PS2_160
	// hm...should probably only do this if ownsCollisionVolumes
	// but it doesn't exist on PS2...
	if(!colModel.ownsCollisionVolumes)
		return false;
#endif

	if(MoveMemAndStop((void**)&colModel.spheres, onlyOne))
		return true;
	if(MoveMemAndStop((void**)&colModel.lines, onlyOne))
		return true;
	if(MoveMemAndStop((void**)&colModel.boxes, onlyOne))
		return true;
	if(MoveMemAndStop((void**)&colModel.vertices, onlyOne))
		return true;
	if(MoveMemAndStop((void**)&colModel.triangles, onlyOne))
		return true;
	if(MoveMemAndStop((void**)&colModel.trianglePlanes, onlyOne))
		return true;
	return false;
}

RpAtomic*
MoveAtomicMemoryCB(RpAtomic *atomic, void *pData)
{
	bool *pRet = (bool*)pData;
	if(pRet == nil)
		MoveAtomicMemory(atomic, false);
	else if(MoveAtomicMemory(atomic, true)){
		*pRet = true;
		return nil;
	}
	return atomic;
}

static bool
MoveRwObjectMemory(CBaseModelInfo *modelInfo, bool onlyone)
{
	RwObject *rwobj = modelInfo->GetRwObject();
	if(!rwobj)
		return false;
	if(RwObjectGetType(rwobj) == rpATOMIC && MoveAtomicMemory((RpAtomic*)rwobj, onlyone))
		return true;
	if(RwObjectGetType(rwobj) == rpCLUMP){
		bool ret = false;
		if(onlyone)
			RpClumpForAllAtomics((RpClump*)rwobj, MoveAtomicMemoryCB, &ret);
		else
			RpClumpForAllAtomics((RpClump*)rwobj, MoveAtomicMemoryCB, nil);
		if(ret)
			return true;
	}
	return false;
}

static bool
MoveOwnColModel(CBaseModelInfo *modelInfo, bool onlyone)
{
	if(modelInfo->GetColModel() && modelInfo->DoesOwnColModel())
		if(MoveColModelMemory(*modelInfo->GetColModel(), onlyone))
			return true;
	return false;
}

bool
TidyUpModelInfo(CBaseModelInfo *modelInfo, bool onlyone)
{
	if(MoveOwnColModel(modelInfo, onlyone))
		return true;

	if(MoveRwObjectMemory(modelInfo, onlyone))
		return true;

	if(modelInfo->GetModelType() == MITYPE_PED && ((CPedModelInfo*)modelInfo)->m_hitColModel)
		if(MoveColModelMemory(*((CPedModelInfo*)modelInfo)->m_hitColModel, onlyone))
			return true;

	return false;
}
}
namespace New {
// NEW CODE: above stand the stand-ins, below the words of the draft


bool
MoveMem(void **ptr)
{
	if(*ptr){
		gNumMemMoved++;
		void *newPtr = gMainHeap.MoveMemory(*ptr);
		if(*ptr != newPtr){
			*ptr = newPtr;
			return true;
		}
	}
	return false;
}

static bool
MoveMemAndStop(void **ptr, bool onlyOne)
{
	return MoveMem(ptr) && onlyOne;
}

// true: one array was moved, and only one is wanted
static bool
MoveRowOfArrays(void **const *arrays, int numArrays, bool onlyOne)
{
	for(int i = 0; i < numArrays; i++)
		if(MoveMemAndStop(arrays[i], onlyOne))
			return true;
	return false;
}

#if THIS_IS_COMPATIBLE_WITH_GTA3_RW31
static bool
MoveArraysOfGeometry(RpGeometry *geo, bool onlyOne)
{
	void **const arrays[] = {
		(void**)&geo->triangles,
		(void**)&geo->matList.materials,
		(void**)&geo->preLitLum,
		(void**)&geo->texCoords[0],
		(void**)&geo->texCoords[1],
	};
	return MoveRowOfArrays(arrays, ARRAY_SIZE(arrays), onlyOne);
}
#endif

#if THIS_IS_COMPATIBLE_WITH_GTA3_RW31
static bool
MoveMorphTarget(RpGeometry *geo, bool onlyOne)
{
	// verts and normals of morph target are allocated together
	int vertDiff;
	if(geo->morphTarget->normals)
		vertDiff = geo->morphTarget->normals - geo->morphTarget->verts;
	if(MoveMem((void**)&geo->morphTarget->verts)){
		if(geo->morphTarget->normals)
			geo->morphTarget->normals = geo->morphTarget->verts + vertDiff;
		if(onlyOne)
			return true;
	}
	return false;
}
#endif

bool
MoveAtomicMemory(RpAtomic *atomic, bool onlyOne)
{
	RpGeometry *geo = RpAtomicGetGeometry(atomic);

#if THIS_IS_COMPATIBLE_WITH_GTA3_RW31
	if(MoveArraysOfGeometry(geo, onlyOne))
		return true;

	if(MoveMorphTarget(geo, onlyOne))
		return true;

	RpMeshHeader *oldmesh = geo->mesh;
	if(MoveMem((void**)&geo->mesh)){
		// index pointers are allocated together with meshes,
		// have to relocate those too
		RpMesh *mesh = (RpMesh*)(geo->mesh+1);
		uintptr reloc = (uintptr)geo->mesh - (uintptr)oldmesh;
		for(int i = 0; i < geo->mesh->numMeshes; i++)
			mesh[i].indices = (RxVertexIndex*)((uintptr)mesh[i].indices + reloc);
		if(onlyOne)
			return true;
	}
#else
	// we could do something in librw here
#endif
	return false;
}

bool
MoveColModelMemory(CColModel &colModel, bool onlyOne)
{
#if GTA_VERSION >= GTA3_PS2_160
	// hm...should probably only do this if ownsCollisionVolumes
	// but it doesn't exist on PS2...
	if(!colModel.ownsCollisionVolumes)
		return false;
#endif

	void **const arrays[] = {
		(void**)&colModel.spheres,
		(void**)&colModel.lines,
		(void**)&colModel.boxes,
		(void**)&colModel.vertices,
		(void**)&colModel.triangles,
		(void**)&colModel.trianglePlanes,
	};
	return MoveRowOfArrays(arrays, ARRAY_SIZE(arrays), onlyOne);
}

RpAtomic*
MoveAtomicMemoryCB(RpAtomic *atomic, void *pData)
{
	bool *pRet = (bool*)pData;
	if(pRet == nil)
		MoveAtomicMemory(atomic, false);
	else if(MoveAtomicMemory(atomic, true)){
		*pRet = true;
		return nil;
	}
	return atomic;
}

static bool
MoveRwObjectMemory(CBaseModelInfo *modelInfo, bool onlyone)
{
	RwObject *rwobj = modelInfo->GetRwObject();
	if(!rwobj)
		return false;
	if(RwObjectGetType(rwobj) == rpATOMIC && MoveAtomicMemory((RpAtomic*)rwobj, onlyone))
		return true;
	if(RwObjectGetType(rwobj) == rpCLUMP){
		bool ret = false;
		if(onlyone)
			RpClumpForAllAtomics((RpClump*)rwobj, MoveAtomicMemoryCB, &ret);
		else
			RpClumpForAllAtomics((RpClump*)rwobj, MoveAtomicMemoryCB, nil);
		if(ret)
			return true;
	}
	return false;
}

static bool
MoveOwnColModel(CBaseModelInfo *modelInfo, bool onlyone)
{
	if(modelInfo->GetColModel() && modelInfo->DoesOwnColModel())
		if(MoveColModelMemory(*modelInfo->GetColModel(), onlyone))
			return true;
	return false;
}

bool
TidyUpModelInfo(CBaseModelInfo *modelInfo, bool onlyone)
{
	if(MoveOwnColModel(modelInfo, onlyone))
		return true;

	if(MoveRwObjectMemory(modelInfo, onlyone))
		return true;

	if(modelInfo->GetModelType() == MITYPE_PED && ((CPedModelInfo*)modelInfo)->m_hitColModel)
		if(MoveColModelMemory(*((CPedModelInfo*)modelInfo)->m_hitColModel, onlyone))
			return true;

	return false;
}
}
// END OF NEW
struct World_{char mem[40][256];RpGeometry g[3];RpAtomic a[3];RpClump cl;RpMorph m[3];CColModel c,hit;CPedModelInfo i;};
int main(){const int n=2000000;static World_ q,z;std::vector<uint32>a,b;long moved=0;for(int k=0;k<n;k++){uint32 s=sd;moves=R(1<<16);moves|=R(1<<16)<<16;if(R(3)==0)moves&=R(1<<16);uint32 sdn=0,mv=moves;bool one=R(2);sdn=sd;bool r[2];
 for(int h=0;h<2;h++){std::vector<uint32>&l=h?b:a;l.clear();lg=&l;sd=sdn;World_&w=q;memset((void*)&w,0,sizeof w);base=&w.mem[0][0];int u=0;auto p=[&]()->void*{u++;return R(5)?w.mem[u-1]:nil;};for(int j=0;j<3;j++){RpGeometry&g=w.g[j];g.triangles=p();g.matList.materials=(void**)p();g.preLitLum=p();g.texCoords[0]=p();g.texCoords[1]=p();g.morphTarget=&w.m[j];w.m[j].verts=(RwV3d*)w.mem[u++];w.m[j].normals=R(2)?w.m[j].verts+2:nil;g.mesh=(RpMeshHeader*)w.mem[u++];g.mesh->numMeshes=R(3);for(int t=0;t<g.mesh->numMeshes;t++)((RpMesh*)(g.mesh+1))[t].indices=(RxVertexIndex*)((char*)g.mesh+50+t);w.a[j]={rpATOMIC,&g};w.cl.atomics[j]=R(6)?&w.a[j]:nil;}w.cl.type=rpCLUMP;
  for(CColModel*c:{&w.c,&w.hit}){c->spheres=p();c->lines=p();c->boxes=p();c->vertices=p();c->triangles=p();c->trianglePlanes=p();c->ownsCollisionVolumes=R(4);}int o=R(3);w.i.o=o==0?nil:o==1?(RwObject*)&w.a[0]:(RwObject*)&w.cl;w.i.c=R(4)?&w.c:nil;w.i.own=R(3);w.i.type=R(2)?7:3;w.i.m_hitColModel=R(3)?&w.hit:nil;
  nth=0;moves=mv;gNumMemMoved=0;r[h]=h?New::TidyUpModelInfo(&w.i,one):Old::TidyUpModelInfo(&w.i,one);L(r[h]);L(gNumMemMoved);if(h)moved+=gNumMemMoved;else memcpy((void*)&z,(void*)&w,sizeof w);}
 if(a!=b||memcmp((void*)&z,(void*)&q,sizeof q)){printf("differs at model %d\n",k);return 1;}}printf("same: %d models, %ld blocks asked for\n",n,moved);}
