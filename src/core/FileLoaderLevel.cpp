#include "common.h"
#include "main.h"

#include "General.h"
#include "Quaternion.h"
#include "ModelInfo.h"
#include "ModelIndices.h"
#include "TempColModels.h"
#include "VisibilityPlugins.h"
#include "FileMgr.h"
#include "HandlingMgr.h"
#include "CarCtrl.h"
#include "PedType.h"
#include "AnimManager.h"
#include "Game.h"
#include "RwHelper.h"
#include "NodeName.h"
#include "TxdStore.h"
#include "PathFind.h"
#include "ObjectData.h"
#include "DummyObject.h"
#include "World.h"
#include "Zones.h"
#include "ZoneCull.h"
#include "CdStream.h"
#include "FileLoader.h"
#include "MemoryHeap.h"
#include "FileLoaderCollision.h"

void LoadingScreenLoadingFile(const char *filename);

static void
LoadObjectsOnce(bool &objectsLoaded)
{
	if(!objectsLoaded){
		PUSH_MEMID(MEMID_DEF_MODELS);
		CModelInfo::ConstructMloClumps();
		POP_MEMID();
		CObjectData::Initialise("DATA\\OBJECT.DAT");
		objectsLoaded = true;
	}
}

static void
LoadTextureFile(char *line, RwTexDictionary *savedTxd)
{
	char txdname[64];

	PUSH_MEMID(MEMID_TEXTURES);
	strcpy(txdname, line+11);
	LoadingScreenLoadingFile(txdname);
	RwTexDictionary *txd = CFileLoader::LoadTexDictionary(txdname);
	CFileLoader::AddTexDictionaries(savedTxd, txd);
	RwTexDictionaryDestroy(txd);
	POP_MEMID();
}

static void
LoadLevelCollision(char *line, eLevelName savedLevel)
{
	int level;
	sscanf(line+8, "%d", &level);
	CGame::currLevel = (eLevelName)level;
	LoadingScreenLoadingFile(line+10);
	CFileLoader::LoadCollisionFile(line+10);
	CGame::currLevel = savedLevel;
}

static void
LoadNamedMapFile(char *line, bool &objectsLoaded)
{
	if(strncmp(line, "IPL", 3) == 0){
		LoadObjectsOnce(objectsLoaded);
		PUSH_MEMID(MEMID_WORLD);
		LoadingScreenLoadingFile(line + 4);
		CFileLoader::LoadScene(line + 4);
		POP_MEMID();
	}else if(strncmp(line, "MAPZONE", 7) == 0){
		LoadingScreenLoadingFile(line + 8);
		CFileLoader::LoadMapZones(line + 8);
	}else if(strncmp(line, "SPLASH", 6) == 0){
#ifndef DISABLE_LOADING_SCREEN
		LoadSplash(GetRandomSplashScreen());
#endif
#ifndef GTA_PS2
	}else if(strncmp(line, "CDIMAGE", 7) == 0){
		CdStreamAddImage(line + 8);
#endif
	}
}

static void
LoadNamedFile(char *line, RwTexDictionary *savedTxd, eLevelName savedLevel, bool &objectsLoaded)
{
	if(strncmp(line, "IMAGEPATH", 9) == 0){
		RwImageSetPath(line + 10);
	}else if(strncmp(line, "TEXDICTION", 10) == 0){
		LoadTextureFile(line, savedTxd);
	}else if(strncmp(line, "COLFILE", 7) == 0){
		LoadLevelCollision(line, savedLevel);
	}else if(strncmp(line, "MODELFILE", 9) == 0){
		LoadingScreenLoadingFile(line + 10);
		CFileLoader::LoadModelFile(line + 10);
	}else if(strncmp(line, "HIERFILE", 8) == 0){
		LoadingScreenLoadingFile(line + 9);
		CFileLoader::LoadClumpFile(line + 9);
	}else if(strncmp(line, "IDE", 3) == 0){
		LoadingScreenLoadingFile(line + 4);
		CFileLoader::LoadObjectTypes(line + 4);
	}else{
		LoadNamedMapFile(line, objectsLoaded);
	}
}

void
CFileLoader::LoadLevel(const char *filename)
{
	int fd;
	RwTexDictionary *savedTxd;
	eLevelName savedLevel;
	bool objectsLoaded;
	char *line;

	savedTxd = RwTexDictionaryGetCurrent();
	objectsLoaded = false;
	savedLevel = CGame::currLevel;
	if(savedTxd == nil){
		savedTxd = RwTexDictionaryCreate();
		RwTexDictionarySetCurrent(savedTxd);
	}
#if GTA_VERSION <= GTA3_PS2_160
	CFileMgr::ChangeDir("\\DATA\\");
	fd = CFileMgr::OpenFile(filename, "r");
	CFileMgr::ChangeDir("\\");
#else
	fd = CFileMgr::OpenFile(filename, "r");
#endif
	assert(fd > 0);

	for(line = LoadLine(fd); line; line = LoadLine(fd)){
		if(*line == '#')
			continue;

#ifdef FIX_BUGS
		if(strncmp(line, "EXIT", 4) == 0)
#else
		if(strncmp(line, "EXIT", 9) == 0)
#endif
			break;

		LoadNamedFile(line, savedTxd, savedLevel, objectsLoaded);
	}

	CFileMgr::CloseFile(fd);
	RwTexDictionarySetCurrent(savedTxd);
}
