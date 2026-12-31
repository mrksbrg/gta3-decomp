#include "common.h"
#include "harness.h"
#include "platform.h"

#include "Game.h"
#include "main.h"
#include "RwHelper.h"
#include "Accident.h"
#include "Antennas.h"
#include "Bridge.h"
#include "CarCtrl.h"
#include "CarGen.h"
#include "CdStream.h"
#include "Clock.h"
#include "Clouds.h"
#include "Collision.h"
#include "Console.h"
#include "Coronas.h"
#include "Cranes.h"
#include "Credits.h"
#include "CutsceneMgr.h"
#include "DMAudio.h"
#include "Darkel.h"
#include "Debug.h"
#include "EventList.h"
#include "FileLoader.h"
#include "FileMgr.h"
#include "Fire.h"
#include "Fluff.h"
#include "Font.h"
#include "Frontend.h"
#include "frontendoption.h"
#include "GameLogic.h"
#include "Garages.h"
#include "GenericGameStorage.h"
#include "Glass.h"
#include "HandlingMgr.h"
#include "Heli.h"
#include "Hud.h"
#include "IniFile.h"
#include "Lights.h"
#include "MBlur.h"
#include "Messages.h"
#include "MemoryCard.h"
#include "Pad.h"
#include "Particle.h"
#include "ParticleObject.h"
#include "PedRoutes.h"
#include "Phones.h"
#include "Pickups.h"
#include "Plane.h"
#include "PlayerSkin.h"
#include "Population.h"
#include "Radar.h"
#include "Record.h"
#include "References.h"
#include "Renderer.h"
#include "Replay.h"
#include "Restart.h"
#include "RoadBlocks.h"
#include "Rubbish.h"
#include "SceneEdit.h"
#include "Script.h"
#include "Shadows.h"
#include "Skidmarks.h"
#include "SpecialFX.h"
#include "Stats.h"
#include "Streaming.h"
#include "SurfaceTable.h"
#include "TempColModels.h"
#include "Timecycle.h"
#include "TrafficLights.h"
#include "Train.h"
#include "TxdStore.h"
#include "User.h"
#include "VisibilityPlugins.h"
#include "WaterCannon.h"
#include "WaterLevel.h"
#include "Weapon.h"
#include "WeaponEffects.h"
#include "Weather.h"
#include "World.h"
#include "ZoneCull.h"
#include "Zones.h"
#include "debugmenu.h"
#include "postfx.h"
#include "custompipes.h"
#include "screendroplets.h"
#include "crossplatform.h"
#include "MemoryHeap.h"
#ifdef USE_TEXTURE_POOL
#include "TexturePools.h"
#endif

#ifdef USE_CUSTOM_ALLOCATOR

extern int32 gNumMemMoved;

bool TidyUpModelInfo(CBaseModelInfo *modelInfo, bool onlyone);

// Some convenience structs
struct SkyDataPrefix
{
	uint32 pktSize1;
	uint32 data;	// pointer to data as read from TXD
	uint32 pktSize2;
	uint32 unused;
};

struct DMAGIFUpload
{
	uint32 tag1_qwc, tag1_addr;	// dmaref
	uint32 nop1, vif_direct1;

	uint32 giftag[4];
	uint32 gs_bitbltbuf[4];

	uint32 tag2_qwc, tag2_addr;	// dmaref
	uint32 nop2, vif_direct2;
};

#ifdef GTA_PS2
static bool
IsRasterFixed(RwRaster *raster, _SkyRasterExt *rasterExt)
{
	return raster->originalPixels == nil ||	// the raw data
	   raster->cpPixels == raster->originalPixels ||	// old format, can't handle it
	   rasterExt->dmaRefCount != 0 && rasterExt->dmaClrCount != 0;
}
#endif

// This is very scary. it depends on the exact memory layout of the DMA chains and whatnot
RwTexture *
MoveTextureMemoryCB(RwTexture *texture, void *pData)
{
#ifdef GTA_PS2
	bool *pRet = (bool*)pData;
	RwRaster *raster = RwTextureGetRaster(texture);
	_SkyRasterExt *rasterExt = RASTEREXTFROMRASTER(raster);
	if(IsRasterFixed(raster, rasterExt))
		return texture;

	// this is the allocated pointer we will move
	SkyDataPrefix *prefix = (SkyDataPrefix*)raster->originalPixels;
	DMAGIFUpload *uploads = (DMAGIFUpload*)(prefix+1);

	// We have 4qw for each upload,
	// i.e. for each buffer width of mip levels,
	// and the palette if there is one.
	// NB: this code does NOT support mipmaps!
	// so we assume two uploads (pixels and palette)
	//
	// each upload looks like this:
	//    (DMAcnt; NOP; VIF DIRECT(2))
	//     giftag (1, A+D)
	//      GS_BITBLTBUF
	//    (DMAref->pixel data; NOP; VIF DIRECT(5))
	// the DMArefs are what we have to adjust
	uintptr dataDiff, upload1Diff, upload2Diff, pixelDiff, paletteDiff;
	dataDiff = prefix->data - (uintptr)raster->originalPixels;
	upload1Diff = uploads[0].tag2_addr - (uintptr)raster->originalPixels;
	if(raster->palette)
		upload2Diff = uploads[1].tag2_addr - (uintptr)raster->originalPixels;
	pixelDiff = (uintptr)raster->cpPixels - (uintptr)raster->originalPixels;
	if(raster->palette)
		paletteDiff = (uintptr)raster->palette - (uintptr)raster->originalPixels;
	uint8 *newptr = (uint8*)gMainHeap.MoveMemory(raster->originalPixels);
	if(newptr != raster->originalPixels){
		// adjust everything
		prefix->data = (uintptr)newptr + dataDiff;
		uploads[0].tag2_addr = (uintptr)newptr + upload1Diff;
		if(raster->palette)
			uploads[1].tag2_addr = (uintptr)newptr + upload2Diff;
		raster->originalPixels = newptr;
		raster->cpPixels = newptr + pixelDiff;
		if(raster->palette)
			raster->palette = newptr + paletteDiff;

		if(pRet){
			*pRet = true;
			return nil;
		}
	}
#else
	// nothing to do here really, everything should be in videomemory
#endif
	return texture;
}

static bool
IsMemoryTight(void)
{
	return gMainHeap.GetLargestFreeBlock() < 200000 && !CGame::playingIntro;
}

static void
RemoveUnusedIslands(void)
{
	CStreaming::RemoveIslandsNotUsed(LEVEL_INDUSTRIAL);
	CStreaming::RemoveIslandsNotUsed(LEVEL_COMMERCIAL);
	CStreaming::RemoveIslandsNotUsed(LEVEL_SUBURBAN);
}

static void
RemoveBigBuildingsOfAllIslands(void)
{
	CStreaming::RemoveBigBuildings(LEVEL_INDUSTRIAL);
	CStreaming::RemoveBigBuildings(LEVEL_COMMERCIAL);
	CStreaming::RemoveBigBuildings(LEVEL_SUBURBAN);
}
#endif

void CGame::DrasticTidyUpMemory(bool flushDraw)
{
#ifdef USE_CUSTOM_ALLOCATOR
	bool removedCol = false;

	TidyUpMemory(true, flushDraw);

	if(IsMemoryTight()){
		RemoveUnusedIslands();
		TidyUpMemory(true, flushDraw);
	}

	if(IsMemoryTight()){
		CModelInfo::RemoveColModelsFromOtherLevels(LEVEL_GENERIC);
		TidyUpMemory(true, flushDraw);
		removedCol = true;
	}

	if(IsMemoryTight()){
		RemoveBigBuildingsOfAllIslands();
		TidyUpMemory(true, flushDraw);
	}

	if(removedCol){
		// different on PS2
		CFileLoader::LoadCollisionFromDatFile(CCollision::ms_collisionInMemory);
	}

	if(!playingIntro)
		CStreaming::RequestBigBuildings(currLevel);

	CStreaming::LoadAllRequestedModels(true);
#endif
}

#ifdef USE_CUSTOM_ALLOCATOR
static void
FlushDrawing(void)
{
#ifdef GTA_PS2
	for(int i = 0; i < sweMaxFlips+1; i++){
#else
	for(int i = 0; i < 5; i++){	// probably more than needed
#endif
		RwCameraBeginUpdate(Scene.camera);
		RwCameraEndUpdate(Scene.camera);
		RwCameraShowRaster(Scene.camera, nil, 0);
	}
}
#endif

#ifdef USE_CUSTOM_ALLOCATOR
static void
TidyUpTextures(void)
{
	int fontSlot = CTxdStore::FindTxdSlot("fonts");

	for(int i = 0; i < TXDSTORESIZE; i++){
		if(i == fontSlot ||
		   CTxdStore::GetSlot(i) == nil)
			continue;
		RwTexDictionary *txd = CTxdStore::GetSlot(i)->texDict;
		if(txd)
			RwTexDictionaryForAllTextures(txd, MoveTextureMemoryCB, nil);
	}
}
#endif

#ifdef USE_CUSTOM_ALLOCATOR
static void
TidyUpAnimations(void)
{
	for(int i = 0; i < NUMANIMATIONS; i++){
		CAnimBlendHierarchy *anim = CAnimManager::GetAnimation(i);
		if(anim == nil)
			continue;	// cannot happen
		anim->MoveMemory();
	}
}
#endif

#ifdef USE_CUSTOM_ALLOCATOR
static void
TidyUpModelInfos(void)
{
	for(int i = 0; i < MODELINFOSIZE; i++){
		CBaseModelInfo *mi = CModelInfo::GetModelInfo(i);
		if(mi == nil)
			continue;
		TidyUpModelInfo(mi, false);
	}
}
#endif

void CGame::TidyUpMemory(bool moveTextures, bool flushDraw)
{
#ifdef USE_CUSTOM_ALLOCATOR
	printf("Largest free block before tidy %d\n", gMainHeap.GetLargestFreeBlock());

	if(moveTextures){
		if(flushDraw){
			FlushDrawing();
		}
		TidyUpTextures();
	}

	// animations
	TidyUpAnimations();

	// model info
	TidyUpModelInfos();

	printf("Largest free block after tidy %d\n", gMainHeap.GetLargestFreeBlock());
#endif
}

#ifdef USE_CUSTOM_ALLOCATOR
static CBaseModelInfo*
FindNextModelInfo(int32 &modelIndex)
{
	CBaseModelInfo *mi;
	do{
		mi = CModelInfo::GetModelInfo(modelIndex);
		modelIndex++;
		if(modelIndex >= MODELINFOSIZE)
			modelIndex = 0;
	}while(mi == nil);
	return mi;
}
#endif

#ifdef USE_CUSTOM_ALLOCATOR
static void
FindNextTxd(RwTexDictionary *&txd, int32 &txdIndex)
{
	do{
#ifdef FIX_BUGS
		txd = nil;
#endif
		if(CTxdStore::GetSlot(txdIndex))
			txd = CTxdStore::GetSlot(txdIndex)->texDict;
		txdIndex++;
		if(txdIndex >= TXDSTORESIZE)
			txdIndex = 0;
	}while(txd == nil);
}

static void
TidyUpNextAnimation(int32 &animIndex)
{
	CAnimBlendHierarchy *anim;
	do{
		anim = CAnimManager::GetAnimation(animIndex);
		animIndex++;
		if(animIndex >= NUMANIMATIONS)
			animIndex = 0;
	}while(anim == nil);	// always != nil
	anim->MoveMemory(true);
}
#endif

#ifdef USE_CUSTOM_ALLOCATOR
static bool
TidyUpNextModelInfos(int32 &modelIndex)
{
	for(int numCleanedUp = 0; numCleanedUp < 10; numCleanedUp++){
		CBaseModelInfo *mi = FindNextModelInfo(modelIndex);

		if(TidyUpModelInfo(mi, true))
			return true;
	}
	return false;
}
#endif

void CGame::ProcessTidyUpMemory(void)
{
#ifdef USE_CUSTOM_ALLOCATOR
	static int32 modelIndex = 0;
	static int32 animIndex = 0;
	static int32 txdIndex = 0;
	bool txdReturn = false;
	RwTexDictionary *txd = nil;
	gNumMemMoved = 0;

	// model infos
	if(TidyUpNextModelInfos(modelIndex))
		return;

	// tex dicts
	for(int numCleanedUp = 0; numCleanedUp < 3; numCleanedUp++){
		if(gNumMemMoved > 80)
			break;

		FindNextTxd(txd, txdIndex);

		RwTexDictionaryForAllTextures(txd, MoveTextureMemoryCB, &txdReturn);
		if(txdReturn)
			return;
	}

	// animations
	TidyUpNextAnimation(animIndex);
#endif
}
