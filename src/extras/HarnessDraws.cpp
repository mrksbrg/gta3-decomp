#define WITHWINDOWS
#include "common.h"

#ifdef REPLAY_HARNESS

#include "HarnessShared.h"

namespace harness {

// <trace>.draws.csv: what the draw2d column cannot see. For every immediate-mode draw, in 2D and in
// 3D (shadows, particles, glass, water, coronas), the texture by its name and the render states that
// are set at that moment, and the vertices of the 3D ones. The file is separate, so that traces stay
// comparable with older ones. The engine's own function pointers are wrapped; no game file knows.
FILE *gDraws;

#ifdef LIBRW
static Hasher gState2D, gState3D, gVerts3D, gBatch3D;
static int32 gBatchSize;
static int32 gCalls3D, gCallsState;
static rw::Device gRealDevice;
typedef std::pair<void*, std::string> RasterName;
static std::vector<RasterName> gRasterNames; // sorted; of this frame, as the game loads and frees
static bool gRasterNamesNew;
static int32 gTxdSlot;

static RwTexture*
AddRasterName(RwTexture *texture, void*)
{
	char name[80];
	snprintf(name, sizeof(name), "%s/%s", CTxdStore::GetTxdName(gTxdSlot), RwTextureGetName(texture));
	gRasterNames.push_back(RasterName(RwTextureGetRaster(texture), name));
	return texture;
}

static void
FindRasterNames(void)
{
	gRasterNames.clear();
	for(gTxdSlot = 0; gTxdSlot < TXDSTORESIZE; gTxdSlot++){
		TxdDef *def = CTxdStore::GetSlot(gTxdSlot);
		if(def && def->texDict)
			RwTexDictionaryForAllTextures(def->texDict, AddRasterName, nil);
	}
	std::sort(gRasterNames.begin(), gRasterNames.end());
	gRasterNamesNew = true;
}

static const RasterName*
FindRasterName(RwRaster *raster)
{
	std::vector<RasterName>::iterator it = std::lower_bound(gRasterNames.begin(), gRasterNames.end(), RasterName(raster, ""));
	return it != gRasterNames.end() && it->first == raster ? &*it : nil;
}

static std::string
NameOfRaster(RwRaster *raster)
{
	if(raster == nil)
		return "none";
	const RasterName *known = FindRasterName(raster);
	if(known == nil && !gRasterNamesNew){
		FindRasterNames();
		known = FindRasterName(raster);
	}
	if(known)
		return known->second;
	char name[64]; // not from a texture dictionary, for example a copy of the screen
	snprintf(name, sizeof(name), "%dx%dx%d", RwRasterGetWidth(raster), RwRasterGetHeight(raster), RwRasterGetDepth(raster));
	return name;
}

static void
HashDrawState(Hasher &hash, char kind)
{
	static const int32 states[] = {
		rw::TEXTUREADDRESSU, rw::TEXTUREADDRESSV, rw::TEXTUREFILTER, rw::VERTEXALPHA, rw::SRCBLEND, rw::DESTBLEND,
		rw::ZTESTENABLE, rw::ZWRITEENABLE, rw::FOGENABLE, rw::FOGCOLOR, rw::CULLMODE, rw::STENCILENABLE,
		rw::ALPHATESTFUNC, rw::ALPHATESTREF
	};
	std::string name = NameOfRaster((RwRaster*)gRealDevice.getRenderState(rw::TEXTURERASTER));
	hash.Bytes(name.c_str(), name.size() + 1);
	if(gDetail)
		fprintf(gDetail, "%d T%c %d %s", gFrame, kind, gCallsState, name.c_str());
	for(int32 i = 0; i < ARRAY_SIZE(states); i++){
		uint32 value = (uint32)(uintptr)gRealDevice.getRenderState(states[i]);
		hash.U32(value);
		if(gDetail)
			fprintf(gDetail, " %x", value);
	}
	if(gDetail)
		fputc('\n', gDetail);
	gCallsState++;
}

// The menu for debugging prints its text past the game's own functions for drawing, so only here its letters can be seen.
static void
HashMenuShapes(void *verts, int32 n)
{
	if(gDebugMenu)
		gDrawHash.Bytes(verts, (size_t)n * sizeof(RwIm2DVertex));
}

static void
Draw2DLine(void *verts, int32 n, int32 a, int32 b)
{
	HashDrawState(gState2D, '2');
	gRealDevice.im2DRenderLine(verts, n, a, b);
}

static void
Draw2DPrimitive(rw::PrimitiveType type, void *verts, int32 n)
{
	HashDrawState(gState2D, '2');
	HashMenuShapes(verts, n);
	gRealDevice.im2DRenderPrimitive(type, verts, n);
}

static void
Transform3D(void *verts, int32 n, rw::Matrix *world, uint32 flags)
{
	gBatch3D = gVerts3D; // counts when it is drawn
	gBatchSize = n;
	gBatch3D.I32(n);
	gBatch3D.U32(flags);
	gBatch3D.Bytes(verts, (size_t)n * sizeof(RwIm3DVertex));
	if(gDetail){
		Hasher one;
		one.Bytes(verts, (size_t)n * sizeof(RwIm3DVertex));
		const RwIm3DVertex *v = (const RwIm3DVertex*)verts;
		fprintf(gDetail, "%d V3 %d n=%d flags=%x hash=%016llx v0=%.4f,%.4f,%.4f col=%08x uv=%.4f,%.4f\n", gFrame, gCallsState, n, flags,
			(unsigned long long)one.h, v->position.x, v->position.y, v->position.z, v->color, v->u, v->v);
	}
	if(world){
		gBatch3D.Bytes(&world->right, sizeof(world->right));
		gBatch3D.Bytes(&world->up, sizeof(world->up));
		gBatch3D.Bytes(&world->at, sizeof(world->at));
		gBatch3D.Bytes(&world->pos, sizeof(world->pos));
	}
	gRealDevice.im3DTransform(verts, n, world, flags);
}

// The trail of a bullet (CBulletTraces) that hits nothing ends at a point that the game never sets
// (CWeapon::FireInstantHit), so it differs from run to run: left out.
static bool
IsBulletTrail(int32 numIndices)
{
	return gBatchSize == 6 && numIndices == 12 &&
		NameOfRaster((RwRaster*)gRealDevice.getRenderState(rw::TEXTURERASTER)) == "particle/shad_exp";
}

static void
Draw3DPrimitive(rw::PrimitiveType type)
{
	gCalls3D++;
	gBatch3D.I32(type);
	gVerts3D = gBatch3D;
	HashDrawState(gState3D, '3');
	gRealDevice.im3DRenderPrimitive(type);
}

static void
Draw3DIndexed(rw::PrimitiveType type, void *indices, int32 numIndices)
{
	if(!IsBulletTrail(numIndices)){
		gCalls3D++;
		gBatch3D.I32(type);
		gBatch3D.Bytes(indices, (size_t)numIndices * sizeof(uint16));
		gVerts3D = gBatch3D;
		HashDrawState(gState3D, '3');
	}
	gRealDevice.im3DRenderIndexedPrimitive(type, indices, numIndices);
}

static void
HeldLine(void*, int32, int32, int32)
{
	HashDrawState(gState2D, '2');
}

static void
HeldTriangle(void*, int32, int32, int32, int32)
{
	HashDrawState(gState2D, '2');
}

static void
HeldPrimitive(rw::PrimitiveType, void*, int32)
{
	HashDrawState(gState2D, '2');
}

static void
HeldIndexed(rw::PrimitiveType, void*, int32, void*, int32)
{
	HashDrawState(gState2D, '2');
}

#endif

// after pictures were loaded in the middle of a frame: a new one may lie where another one was
void
ForgetPictures(void)
{
#ifdef LIBRW
	gRasterNames.clear();
	gRasterNamesNew = false;
#endif
}

// While it is held, what is drawn in 2D goes into the hashes, but not to the screen: there is no camera to draw with.
void
HoldDrawing(bool hold)
{
#ifdef LIBRW
	static rw::Device before;
	rw::Device &device = rw::engine->device;
	if(!hold){
		device = before;
		return;
	}
	before = device;
	device.im2DRenderLine = HeldLine;
	device.im2DRenderTriangle = HeldTriangle;
	device.im2DRenderPrimitive = HeldPrimitive;
	device.im2DRenderIndexedPrimitive = HeldIndexed;
#endif
}

void
OpenDraws(void)
{
#ifdef LIBRW
	char path[280];
	snprintf(path, sizeof(path), "%s.draws.csv", gTracePath);
	gDraws = fopen(path, "w");
	if(gDraws)
		fprintf(gDraws, "frame,state2d,state3d,vertices3d,n_draw3d\n");
	rw::Device &device = rw::engine->device;
	gRealDevice = device;
	device.im2DRenderLine = Draw2DLine;
	device.im2DRenderTriangle = [](void *verts, int32 n, int32 a, int32 b, int32 c) {
		HashDrawState(gState2D, '2');
		gRealDevice.im2DRenderTriangle(verts, n, a, b, c);
	};
	device.im2DRenderPrimitive = Draw2DPrimitive;
	device.im2DRenderIndexedPrimitive = [](rw::PrimitiveType type, void *verts, int32 n, void *indices, int32 numIndices) {
		HashDrawState(gState2D, '2');
		HashMenuShapes(verts, n);
		gRealDevice.im2DRenderIndexedPrimitive(type, verts, n, indices, numIndices);
	};
	device.im3DTransform = Transform3D;
	device.im3DRenderPrimitive = Draw3DPrimitive;
	device.im3DRenderIndexedPrimitive = Draw3DIndexed;
#endif
}

void
WriteDraws(void)
{
#ifdef LIBRW
	if(gDraws){
		fprintf(gDraws, "%d,%016llx,%016llx,%016llx,%d\n", gFrame, (unsigned long long)gState2D.h,
			(unsigned long long)gState3D.h, (unsigned long long)gVerts3D.h, gCalls3D);
		fflush(gDraws);
	}
	gState2D = gState3D = gVerts3D = Hasher();
	gCalls3D = gCallsState = 0;
	gRasterNames.clear();
	gRasterNamesNew = false;
#endif
}

} // namespace harness

#endif
