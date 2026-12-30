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

#define isLine3(l, a, b, c) ((l[0] == a) && (l[1] == b) && (l[2] == c))
#define isLine4(l, a, b, c, d) ((l[0] == a) && (l[1] == b) && (l[2] == c) && (l[3] == d))

static bool
IsLineSkipped(const char *line)
{
	return *line == '\0' || *line == '#';
}

static void
SkipPathNode(int &pathIndex)
{
	// nodes not loaded
	pathIndex++;
	if(pathIndex == 12)
		pathIndex = -1;
}

enum {
	NONE,
	INST,
	ZONE,
	CULL,
	PICK,
	PATH,
};

static void
FindSection(const char *line, int &section)
{
	if(isLine4(line, 'i','n','s','t')) section = INST;
	else if(isLine4(line, 'z','o','n','e')) section = ZONE;
	else if(isLine4(line, 'c','u','l','l')) section = CULL;
	else if(isLine4(line, 'p','i','c','k')) section = PICK;
	else if(isLine4(line, 'p','a','t','h')) section = PATH;
}

static void
LoadPathLine(const char *line, int &pathIndex, char *pathTypeStr)
{
	if(pathIndex == -1){
		CFileLoader::LoadPathHeader(line, pathTypeStr);
		strcmp(pathTypeStr, "ped");
		// type not set
		pathIndex = 0;
	}else{
		SkipPathNode(pathIndex);
	}
}

static void
LoadSceneLine(const char *line, int section, int &pathIndex, char *pathTypeStr)
{
	switch(section){
	case INST:
		CFileLoader::LoadObjectInstance(line);
		break;
	case ZONE:
		CFileLoader::LoadZone(line);
		break;
	case CULL:
		CFileLoader::LoadCullZone(line);
		break;
	case PICK:
		// unused
		CFileLoader::LoadPickup(line);
		break;
	case PATH:
		// unfinished in the game
		LoadPathLine(line, pathIndex, pathTypeStr);
		break;
	}}

void
CFileLoader::LoadScene(const char *filename)
{
	char *line;
	int fd;
	int section;
	int pathIndex;
	char pathTypeStr[20];

	section = NONE;
	pathIndex = -1;
	debug("Creating objects from %s...\n", filename);

	fd = CFileMgr::OpenFile(filename, "rb");
	for(line = CFileLoader::LoadLine(fd); line; line = CFileLoader::LoadLine(fd)){
		if(IsLineSkipped(line))
			continue;

		if(section == NONE){
			FindSection(line, section);
		}else if(isLine3(line, 'e','n','d')){
			section = NONE;
		}else
			LoadSceneLine(line, section, pathIndex, pathTypeStr);

	}
	CFileMgr::CloseFile(fd);

	debug("Finished loading IPL\n");
}

// unused
