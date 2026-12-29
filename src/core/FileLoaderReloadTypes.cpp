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

enum {
	NONE,
	OBJS,
	TOBJ,
	TWODFX
};

static void
FindSection(const char *line, int &section)
{
	if (isLine4(line, 'o','b','j','s')) section = OBJS;
	else if (isLine4(line, 't','o','b','j')) section = TOBJ;
	else if (isLine4(line, '2','d','f','x')) section = TWODFX;
}

static void
ReloadLine(char *line, int section)
{
	switch (section) {
		case OBJS:
		case TOBJ:
			CFileLoader::ReloadObject(line);
			break;
		case TWODFX:
			CFileLoader::Load2dEffect(line);
			break;
		default:
			break;
	}
}

void
CFileLoader::ReloadObjectTypes(const char *filename)
{
	char *line;
	int section = NONE;
	CModelInfo::ReInit2dEffects();
	debug("Reloading object types from %s...\n", filename);

	CFileMgr::ChangeDir("\\DATA\\MAPS\\");
	int fd = CFileMgr::OpenFile(filename, "r");
	CFileMgr::ChangeDir("\\");
	for (line = CFileLoader::LoadLine(fd); line; line = CFileLoader::LoadLine(fd)) {
		if (IsLineSkipped(line))
			continue;

		if (section == NONE) {
			FindSection(line, section);
		} else if (isLine3(line, 'e','n','d')) {
			section = NONE;
		} else {
			ReloadLine(line, section);
		}
	}
	CFileMgr::CloseFile(fd);
}
