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
LoadMapZone(char *line, char *name)
{
	int level;
	float minx;
	float miny;
	float minz;
	int type;
	float maxx, maxy, maxz;
	if(sscanf(line, "%s %d %f %f %f %f %f %f %d",
	          name, &type,
	          &minx, &miny, &minz,
	          &maxx, &maxy, &maxz,
	          &level) == 9)
		CTheZones::CreateMapZone(name, (eZoneType)type, { minx, miny, minz, maxx, maxy, maxz }, (eLevelName)level);
}

static void
FindZoneSection(char *line, int zone, int &section)
{
	if(isLine4(line, 'z','o','n','e')) section = zone;
}

static void
LoadLineOfSection(char *line, int section, int zone)
{
	if(section == zone){
		char name[24];
		LoadMapZone(line, name);
	}
}

void
CFileLoader::LoadMapZones(const char *filename)
{
	enum {
		NONE,
		INST,
		ZONE,
		CULL,
		PICK,
		PATH,
	};
	char *line;
	int fd;
	int section;

	section = NONE;
	debug("Creating zones from %s...\n", filename);

	fd = CFileMgr::OpenFile(filename, "rb");
	for(line = CFileLoader::LoadLine(fd); line; line = CFileLoader::LoadLine(fd)){
		if(IsLineSkipped(line))
			continue;

		if(section == NONE){
			FindZoneSection(line, ZONE, section);
		}else if(isLine3(line, 'e','n','d')){
			section = NONE;
		}else
			LoadLineOfSection(line, section, ZONE);
	}
	CFileMgr::CloseFile(fd);

	debug("Finished loading IPL\n");
}
