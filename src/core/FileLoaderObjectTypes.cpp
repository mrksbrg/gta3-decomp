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

static void
FindPathType(const char *pathTypeStr, int &pathType)
{
	if(strcmp(pathTypeStr, "ped") == 0)
		pathType = 1;
	else if(strcmp(pathTypeStr, "car") == 0)
		pathType = 0;
}

static void
LoadPathNode(const char *line, int id, int pathType, int &pathIndex)
{
	if(pathType == 1)
		CFileLoader::LoadPedPathNode(line, id, pathIndex);
	else if(pathType == 0)
		CFileLoader::LoadCarPathNode(line, id, pathIndex);
	pathIndex++;
	if(pathIndex == 12)
		pathIndex = -1;
}

static void
FindSection(const char *line, int &section)
{
	if(isLine4(line, 'o','b','j','s')) section = OBJS;
	else if(isLine4(line, 't','o','b','j')) section = TOBJ;
	else if(isLine4(line, 'h','i','e','r')) section = HIER;
	else if(isLine4(line, 'c','a','r','s')) section = CARS;
	else if(isLine4(line, 'p','e','d','s')) section = PEDS;
	else if(isLine4(line, 'p','a','t','h')) section = PATH;
	else if(isLine4(line, '2','d','f','x')) section = TWODFX;
}

void
CFileLoader::LoadObjectTypes(const char *filename)
{
	char *line;
	int fd;
	int section;
	int pathIndex;
	char pathTypeStr[20];
	int id, pathType;
	int mlo;

	section = NONE;
	pathIndex = -1;
	mlo = 0;
	debug("Loading object types from %s...\n", filename);

	fd = CFileMgr::OpenFile(filename, "rb");
	for(line = CFileLoader::LoadLine(fd); line; line = CFileLoader::LoadLine(fd)){
		if(IsLineSkipped(line))
			continue;

		if(section == NONE){
			FindSection(line, section);
		}else if(isLine3(line, 'e','n','d')){
			section = section == MLO ? OBJS : NONE;
		}else switch(section){
		case OBJS:
			if(isLine3(line, 's','t','a'))
				mlo = LoadMLO(line);
			else
				LoadObject(line);
			break;
		case MLO:
			LoadMLOInstance(mlo, line);
			break;
		case TOBJ:
			LoadTimeObject(line);
			break;
		case HIER:
			LoadClumpObject(line);
			break;
		case CARS:
			LoadVehicleObject(line);
			break;
		case PEDS:
			LoadPedObject(line);
			break;
		case PATH:
			if(pathIndex == -1){
				id = LoadPathHeader(line, pathTypeStr);
				FindPathType(pathTypeStr, pathType);
				pathIndex = 0;
			}else{
				LoadPathNode(line, id, pathType, pathIndex);
			}
			break;
		case TWODFX:
			Load2dEffect(line);
			break;
		}
	}
	CFileMgr::CloseFile(fd);

	SetupBigBuildings();
}
