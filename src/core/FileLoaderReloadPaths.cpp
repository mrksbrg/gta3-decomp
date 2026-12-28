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
FindPathType(const char *pathTypeStr, int &pathType)
{
	if(strcmp(pathTypeStr, "ped") == 0)
		pathType = 1;
	else if(strcmp(pathTypeStr, "car") == 0)
		pathType = 0;
}

static void
LoadPathNode(char *line, int id, int pathType, int &pathIndex)
{
	if (pathType == 1)
		CFileLoader::LoadPedPathNode(line, id, pathIndex);
	else if (pathType == 0)
		CFileLoader::LoadCarPathNode(line, id, pathIndex);
	pathIndex++;
	if (pathIndex == 12)
		pathIndex = -1;
}

static void
LoadPathLine(char *line, int &id, int &pathType, int &pathIndex)
{
	char pathTypeStr[20];

	if (pathIndex == -1) {
		id = CFileLoader::LoadPathHeader(line, pathTypeStr);
		FindPathType(pathTypeStr, pathType);
		pathIndex = 0;
	} else {
		LoadPathNode(line, id, pathType, pathIndex);
	}
}

enum {
	NONE,
	PATH,
};

static void
FindPathSection(const char *line, int &section)
{
	if (isLine4(line, 'p','a','t','h')) {
		section = PATH;
		ThePaths.AllocatePathFindInfoMem(4500);
	}
}

void
CFileLoader::ReloadPaths(const char *filename)
{
	char *line;
	int section = NONE;
	int id, pathType, pathIndex = -1;
	debug("Reloading paths from %s...\n", filename);

	int fd = CFileMgr::OpenFile(filename, "r");
	for (line = CFileLoader::LoadLine(fd); line; line = CFileLoader::LoadLine(fd)) {
		if (IsLineSkipped(line))
			continue;

		if (section == NONE) {
			FindPathSection(line, section);
		} else if (isLine3(line, 'e','n','d')) {
			section = NONE;
		} else {
			switch (section) {
				case PATH:
					LoadPathLine(line, id, pathType, pathIndex);
					break;
				default:
					break;
			}
		}
	}
	CFileMgr::CloseFile(fd);
}
