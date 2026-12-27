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

static void
SetBuildingFlags(CEntity *entity, CSimpleModelInfo *mi)
{
	if(mi->IsSimple()){
		if(mi->m_isBigBuilding)
			entity->SetupBigBuilding();
		if(mi->m_isSubway)
			entity->bIsSubway = true;
	}
}

static void
AddBuilding(int id, CSimpleModelInfo *mi, RwMatrix *xform)
{
	CEntity *entity;

	if(ThePaths.IsPathObject(id)){
		entity = new CTreadable;
		ThePaths.RegisterMapObject((CTreadable*)entity);
	}else
		entity = new CBuilding;
	entity->SetModelIndexNoCreate(id);
	entity->GetMatrix() = CMatrix(xform);
	entity->m_level = CTheZones::GetLevelFromPosition(&entity->GetPosition());
	SetBuildingFlags(entity, mi);
	if(mi->GetLargestLodDistance() < 2.0f)
		entity->bIsVisible = false;
	CWorld::Add(entity);
}

static void
AddDummyObject(int id, RwMatrix *xform)
{
	CEntity *entity;

	entity = new CDummyObject;
	entity->SetModelIndexNoCreate(id);
	entity->GetMatrix() = CMatrix(xform);
	CWorld::Add(entity);
	if(IsGlass(entity->GetModelIndex()))
		entity->bIsVisible = false;
	entity->m_level = CTheZones::GetLevelFromPosition(&entity->GetPosition());
}

void
CFileLoader::LoadObjectInstance(const char *line)
{
	int id;
	char name[24];
	RwV3d trans, scale, axis;
	float angle;
	CSimpleModelInfo *mi;
	RwMatrix *xform;
	if(sscanf(line, "%d %s %f %f %f %f %f %f %f %f %f %f",
	          &id, name,
	          &trans.x, &trans.y, &trans.z,
	          &scale.x, &scale.y, &scale.z,
	          &axis.x, &axis.y, &axis.z, &angle) != 12)
		return;

	mi = (CSimpleModelInfo*)CModelInfo::GetModelInfo(id);
	if(mi == nil)
		return;
	assert(mi->IsSimple());

	angle = -RADTODEG(2.0f * acosf(angle));
	xform = RwMatrixCreate();
	RwMatrixRotate(xform, &axis, angle, rwCOMBINEREPLACE);
	RwMatrixTranslate(xform, &trans, rwCOMBINEPOSTCONCAT);

	if(mi->GetObjectID() == -1)
		AddBuilding(id, mi, xform);
	else
		AddDummyObject(id, xform);

	RwMatrixDestroy(xform);
}

void
CFileLoader::LoadZone(const char *line)
{
	char name[24];
	int type, level;
	float minx, miny, minz;
	float maxx, maxy, maxz;

	if(sscanf(line, "%s %d %f %f %f %f %f %f %d", name, &type, &minx, &miny, &minz, &maxx, &maxy, &maxz, &level) == 9)
		CTheZones::CreateZone(name, (eZoneType)type, minx, miny, minz, maxx, maxy, maxz, (eLevelName)level);
}

void
CFileLoader::LoadCullZone(const char *line)
{
	CVector pos;
	float minx, miny, minz;
	float maxx, maxy, maxz;
	int flags;
	int wantedLevelDrop = 0;

	sscanf(line, "%f %f %f %f %f %f %f %f %f %d %d",
		&pos.x, &pos.y, &pos.z,
		&minx, &miny, &minz,
		&maxx, &maxy, &maxz,
		&flags, &wantedLevelDrop);
	CCullZones::AddCullZone(pos, { minx, maxx, miny, maxy, minz, maxz }, flags, wantedLevelDrop);
}

// unused
void
CFileLoader::LoadPickup(const char *line)
{
	int id;
	float x, y, z;

	sscanf(line, "%d %f %f %f", &id, &x, &y, &z);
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
		CTheZones::CreateMapZone(name, (eZoneType)type, minx, miny, minz, maxx, maxy, maxz, (eLevelName)level);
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
			if(isLine4(line, 'z','o','n','e')) section = ZONE;
		}else if(isLine3(line, 'e','n','d')){
			section = NONE;
		}else switch(section){
		case ZONE: {
			char name[24];
			LoadMapZone(line, name);
			}
			break;
		}
	}
	CFileMgr::CloseFile(fd);

	debug("Finished loading IPL\n");
}
