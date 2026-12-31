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
		CTheZones::CreateZone(name, (eZoneType)type, { minx, miny, minz, maxx, maxy, maxz }, (eLevelName)level);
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

void
CFileLoader::LoadPickup(const char *line)
{
	int id;
	float x, y, z;

	sscanf(line, "%d %f %f %f", &id, &x, &y, &z);
}
