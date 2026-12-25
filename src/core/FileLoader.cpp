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

char CFileLoader::ms_line[256];

const char*
GetFilename(const char *filename)
{
	char *s = strrchr((char*)filename, '\\');
	return s ? s+1 : filename;
}

void
LoadingScreenLoadingFile(const char *filename)
{
	sprintf(gString, "Loading %s", GetFilename(filename));
	LoadingScreen("Loading the Game", gString, nil);
}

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
	}else if(strncmp(line, "IPL", 3) == 0){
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

void
CFileLoader::LoadCollisionFromDatFile(int currlevel)
{
#if GTA_VERSION <= GTA3_PS2_160
	// actually not wrapped in this function, but what the hell
	LoadCollisionFile(CCollision::ms_pColFiles[currlevel]);
#else
	int fd;
	char *line;

	fd = CFileMgr::OpenFile(CGame::aDatFile, "r");
	assert(fd > 0);

	for(line = LoadLine(fd); line; line = LoadLine(fd)){
		if(*line == '#')
			continue;

		if(strncmp(line, "COLFILE", 7) == 0){
			int level;
			sscanf(line+8, "%d", &level);
			if(currlevel == level)
				LoadCollisionFile(line+10);
		}
	}

	CFileMgr::CloseFile(fd);
#endif 
}

char*
CFileLoader::LoadLine(int fd)
{
	int i;
	char *line;

	if(CFileMgr::ReadLine(fd, ms_line, 256) == false)
		return nil;
	for(i = 0; ms_line[i] != '\0'; i++)
		if(ms_line[i] < ' ' || ms_line[i] == ',')
			ms_line[i] = ' ';
	for(line = ms_line; *line <= ' ' && *line != '\0'; line++);
	return line;
}

struct ColHeader
{
	uint32 ident;
	uint32 size;
};

void
CFileLoader::LoadCollisionFile(const char *filename)
{
	int fd;
	char modelname[24];
	CBaseModelInfo *mi;
	ColHeader header;

	PUSH_MEMID(MEMID_COLLISION);

	debug("Loading collision file %s\n", filename);
	fd = CFileMgr::OpenFile(filename, "rb");

	while(CFileMgr::Read(fd, (char*)&header, sizeof(header))){
		assert(header.ident == 'LLOC');
		CFileMgr::Read(fd, (char*)work_buff, header.size);
		memcpy(modelname, work_buff, 24);

		mi = CModelInfo::GetModelInfo(modelname, nil);
		if(mi){
			if(mi->GetColModel()){
				LoadCollisionModel(work_buff+24, *mi->GetColModel(), modelname);
			}else{
				CColModel *model = new CColModel;
				LoadCollisionModel(work_buff+24, *model, modelname);
				mi->SetColModel(model, true);
			}
		}else{
			debug("colmodel %s can't find a modelinfo\n", modelname);
		}
	}

	CFileMgr::CloseFile(fd);

	POP_MEMID();
}

static void
LoadColSpheres(uint8 *&buf, CColModel &model)
{
	if(model.numSpheres > 0){
		model.spheres = (CColSphere*)RwMalloc(model.numSpheres*sizeof(CColSphere));
		REGISTER_MEMPTR(&model.spheres);
		for(int i = 0; i < model.numSpheres; i++){
			model.spheres[i].Set(*(float*)buf, *(CVector*)(buf+4), buf[16], buf[17]);
			buf += 20;
		}
	}else
		model.spheres = nil;
}

static void
LoadColLines(uint8 *&buf, CColModel &model)
{
	if(model.numLines > 0){
		model.lines = (CColLine*)RwMalloc(model.numLines*sizeof(CColLine));
		REGISTER_MEMPTR(&model.lines);
		for(int i = 0; i < model.numLines; i++){
			model.lines[i].Set(*(CVector*)buf, *(CVector*)(buf+12));
			buf += 24;
		}
	}else
		model.lines = nil;
}

static void
LoadColBoxes(uint8 *&buf, CColModel &model)
{
	if(model.numBoxes > 0){
		model.boxes = (CColBox*)RwMalloc(model.numBoxes*sizeof(CColBox));
		REGISTER_MEMPTR(&model.boxes);
		for(int i = 0; i < model.numBoxes; i++){
			model.boxes[i].Set(*(CVector*)buf, *(CVector*)(buf+12), buf[24], buf[25]);
			buf += 28;
		}
	}else
		model.boxes = nil;
}

static bool
IsVertexTooFar(uint8 *buf)
{
	return Abs(*(float*)buf) >= 256.0f ||
	       Abs(*(float*)(buf+4)) >= 256.0f ||
	       Abs(*(float*)(buf+8)) >= 256.0f;
}

static void
LoadColVertices(uint8 *&buf, CColModel &model, int32 numVertices, char *modelname)
{
	if(numVertices > 0){
		model.vertices = (CompressedVector*)RwMalloc(numVertices*sizeof(CompressedVector));
		REGISTER_MEMPTR(&model.vertices);
		for(int i = 0; i < numVertices; i++){
			model.vertices[i].Set(*(float*)buf, *(float*)(buf+4), *(float*)(buf+8));
			if(IsVertexTooFar(buf))
				printf("%s:Collision volume too big\n", modelname);
			buf += 12;
		}
	}else
		model.vertices = nil;
}

void
CFileLoader::LoadCollisionModel(uint8 *buf, CColModel &model, char *modelname)
{
	int i;

	model.boundingSphere.radius = *(float*)(buf);
	model.boundingSphere.center.x = *(float*)(buf+4);
	model.boundingSphere.center.y = *(float*)(buf+8);
	model.boundingSphere.center.z = *(float*)(buf+12);
	model.boundingBox.min.x = *(float*)(buf+16);
	model.boundingBox.min.y = *(float*)(buf+20);
	model.boundingBox.min.z = *(float*)(buf+24);
	model.boundingBox.max.x = *(float*)(buf+28);
	model.boundingBox.max.y = *(float*)(buf+32);
	model.boundingBox.max.z = *(float*)(buf+36);
	model.numSpheres = *(int16*)(buf+40);
	buf += 44;
	LoadColSpheres(buf, model);

	model.numLines = *(int16*)buf;
	buf += 4;
	LoadColLines(buf, model);

	model.numBoxes = *(int16*)buf;
	buf += 4;
	LoadColBoxes(buf, model);

	int32 numVertices = *(int16*)buf;
	buf += 4;
	LoadColVertices(buf, model, numVertices, modelname);

	model.numTriangles = *(int16*)buf;
	buf += 4;
	if(model.numTriangles > 0){
		model.triangles = (CColTriangle*)RwMalloc(model.numTriangles*sizeof(CColTriangle));
		REGISTER_MEMPTR(&model.triangles);
		for(i = 0; i < model.numTriangles; i++){
			model.triangles[i].Set(model.vertices, *(int32*)buf, *(int32*)(buf+4), *(int32*)(buf+8), buf[12], buf[13]);
			buf += 16;
		}
	}else
		model.triangles = nil;
}

#ifdef LIBRW
#else
#define InitClump(clump)
#endif

#define isLine3(l, a, b, c) ((l[0] == a) && (l[1] == b) && (l[2] == c))
#define isLine4(l, a, b, c, d) ((l[0] == a) && (l[1] == b) && (l[2] == c) && (l[3] == d))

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
