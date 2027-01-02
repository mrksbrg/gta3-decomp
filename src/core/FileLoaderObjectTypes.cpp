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

enum {
	NONE,
	OBJS,
	MLO,
	TOBJ,
	HIER,
	CARS,
	PEDS,
	PATH,
	TWODFX
};

static bool
IsLineSkipped(const char *line)
{
	return *line == '\0' || *line == '#';
}

static void
SetupBigBuildings()
{
	int id;

	for(id = 0; id < MODELINFOSIZE; id++){
		CSimpleModelInfo *mi = (CSimpleModelInfo*)CModelInfo::GetModelInfo(id);
		if(mi && mi->IsSimple())
			mi->SetupBigBuilding();
	}
}

// How far the reading of a file of object types has come
struct ObjectTypeReader
{
	const char *line;
	int section;
	int mlo;
	int pathIndex;	// -1: the next line is the header of a path
	int pathId, pathType;	// set by the header
};

static void
LoadPathHeaderLine(ObjectTypeReader &reader)
{
	char pathTypeStr[20];
	reader.pathId = CFileLoader::LoadPathHeader(reader.line, pathTypeStr);
	if(strcmp(pathTypeStr, "ped") == 0)
		reader.pathType = 1;
	else if(strcmp(pathTypeStr, "car") == 0)
		reader.pathType = 0;
	reader.pathIndex = 0;
}

static void
LoadPathNode(ObjectTypeReader &reader)
{
	if(reader.pathType == 1)
		CFileLoader::LoadPedPathNode(reader.line, reader.pathId, reader.pathIndex);
	else if(reader.pathType == 0)
		CFileLoader::LoadCarPathNode(reader.line, reader.pathId, reader.pathIndex);
	reader.pathIndex++;
	if(reader.pathIndex == 12)
		reader.pathIndex = -1;
}

struct ObjectTypeSection
{
	const char *name;
	int section;
	void (*loadLine)(const char *line);	// nil: see LoadLineOfSection
};

static const ObjectTypeSection aSections[] = {
	{ "objs", OBJS, nil },
	{ "tobj", TOBJ, CFileLoader::LoadTimeObject },
	{ "hier", HIER, CFileLoader::LoadClumpObject },
	{ "cars", CARS, CFileLoader::LoadVehicleObject },
	{ "peds", PEDS, CFileLoader::LoadPedObject },
	{ "path", PATH, nil },
	{ "2dfx", TWODFX, CFileLoader::Load2dEffect },
};

static void
FindSection(ObjectTypeReader &reader)
{
	for(const ObjectTypeSection &row : aSections)
		if(strncmp(reader.line, row.name, 4) == 0)
			reader.section = row.section;
}

static void
LoadLineOfTable(const ObjectTypeReader &reader)
{
	for(const ObjectTypeSection &row : aSections)
		if(row.section == reader.section)
			row.loadLine(reader.line);
}

static void
LoadLineOfSection(ObjectTypeReader &reader)
{
	switch(reader.section){
	case OBJS:
		if(isLine3(reader.line, 's','t','a'))
			reader.mlo = CFileLoader::LoadMLO(reader.line);
		else
			CFileLoader::LoadObject(reader.line);
		break;
	case MLO:
		CFileLoader::LoadMLOInstance(reader.mlo, reader.line);
		break;
	case PATH:
		if(reader.pathIndex == -1)
			LoadPathHeaderLine(reader);
		else
			LoadPathNode(reader);
		break;
	default:
		LoadLineOfTable(reader);
		break;
	}
}

static void
ReadObjectTypeLine(ObjectTypeReader &reader)
{
	if(reader.section == NONE)
		FindSection(reader);
	else if(isLine3(reader.line, 'e','n','d'))
		reader.section = reader.section == MLO ? OBJS : NONE;
	else
		LoadLineOfSection(reader);
}

void
CFileLoader::LoadObjectTypes(const char *filename)
{
	int fd;
	ObjectTypeReader reader;

	reader.section = NONE;
	reader.pathIndex = -1;
	reader.mlo = 0;
	debug("Loading object types from %s...\n", filename);

	fd = CFileMgr::OpenFile(filename, "rb");
	while((reader.line = CFileLoader::LoadLine(fd)) != nil){
		if(!IsLineSkipped(reader.line))
			ReadObjectTypeLine(reader);
	}
	CFileMgr::CloseFile(fd);

	SetupBigBuildings();
}
