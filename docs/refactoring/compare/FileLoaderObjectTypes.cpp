// The old and the new CFileLoader::LoadObjectTypes side by side: made-up files of sections, paths and broken lines; every line handed on is compared, in order
// drawn: src/core/FileLoaderObjectTypes.cpp a8da82ee6 293626563
// missed: FileLoaderObjectTypes.cpp:293 `break;` -> `nothing` break;, the last case, or the section MLO that no line ever sets
// missed: FileLoaderObjectTypes.cpp:316 `0` -> `1` reader.mlo = 0;, no line ever sets the section MLO
// missed: FileLoaderObjectTypes.cpp:283 `CFileLoader::LoadMLOInstance(reader.mlo, reader.line);` -> `nothing` CFileLoader::LoadMLOInstance(reader.mlo, reader.line);, no line ever sets the section MLO
// missed: FileLoaderObjectTypes.cpp:316 `reader.mlo = 0;` -> `nothing` reader.mlo = 0;, no line ever sets the section MLO
// missed: FileLoaderObjectTypes.cpp:284 `break;` -> `nothing` break;, the last case, or the section MLO that no line ever sets
// missed: LoadLineOfSection: `;` for `break;` in `break;`, the last case, or the section MLO that no line ever sets
#include <cstdio>
#include <cstdint>
#include <cstring>
#include <vector>
typedef uint32_t uint32; typedef int32_t int32;
#define nil NULL
#define MODELINFOSIZE 12
uint32 sd=1; uint32 R(uint32 n){sd^=sd<<13;sd^=sd>>17;sd^=sd<<5;return (sd*2654435769u>>7)%n;}
std::vector<uint32>*lg; void L(uint32 v){lg->push_back(v);} void S(const char*s){uint32 h=5;for(;*s;s++)h=h*33+*s;L(h);}
struct File{std::vector<const char*> lines; std::vector<int> types;} file; size_t at,headers;
void debug(const char*f,const char*n){L(1);S(f);S(n);}
struct CFileMgr{static int OpenFile(const char*n,const char*m){L(2);S(n);S(m);at=headers=0;return 7;}static void CloseFile(int fd){L(3);L(fd);}};
struct CSimpleModelInfo{int id;bool simple;bool IsSimple(){return simple;}void SetupBigBuilding(){L(4);L(id);}}; typedef CSimpleModelInfo CBaseModelInfo; CSimpleModelInfo infos[MODELINFOSIZE];
struct CModelInfo{static CSimpleModelInfo*GetModelInfo(int i){L(5);L(i);return i%3?&infos[i]:nil;}};
const char*const typeNames[]={"ped","car","pedx","boat","","carx"};
namespace Old {
struct CFileLoader{static void LoadObjectTypes(const char*);static char*LoadLine(int fd){L(10);L(fd);return at<file.lines.size()?(char*)file.lines[at++]:nil;}
static int LoadMLO(const char*l){L(11);S(l);return (int)at;}static void LoadMLOInstance(int m,const char*l){L(12);L(m);S(l);}
static int LoadPathHeader(const char*l,char*t){L(13);S(l);strcpy(t,typeNames[file.types[headers++]]);return 100+(int)at;}
static void LoadPedPathNode(const char*l,int id,int node){L(14);S(l);L(id);L(node);}static void LoadCarPathNode(const char*l,int id,int node){L(15);S(l);L(id);L(node);}
static void LoadObject(const char*l){L(20);S(l);}static void LoadTimeObject(const char*l){L(21);S(l);}static void LoadClumpObject(const char*l){L(22);S(l);}static void LoadVehicleObject(const char*l){L(23);S(l);}static void LoadPedObject(const char*l){L(24);S(l);}static void Load2dEffect(const char*l){L(25);S(l);}};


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
}
namespace New {
struct CFileLoader{static void LoadObjectTypes(const char*);static char*LoadLine(int fd){L(10);L(fd);return at<file.lines.size()?(char*)file.lines[at++]:nil;}
static int LoadMLO(const char*l){L(11);S(l);return (int)at;}static void LoadMLOInstance(int m,const char*l){L(12);L(m);S(l);}
static int LoadPathHeader(const char*l,char*t){L(13);S(l);strcpy(t,typeNames[file.types[headers++]]);return 100+(int)at;}
static void LoadPedPathNode(const char*l,int id,int node){L(14);S(l);L(id);L(node);}static void LoadCarPathNode(const char*l,int id,int node){L(15);S(l);L(id);L(node);}
static void LoadObject(const char*l){L(20);S(l);}static void LoadTimeObject(const char*l){L(21);S(l);}static void LoadClumpObject(const char*l){L(22);S(l);}static void LoadVehicleObject(const char*l){L(23);S(l);}static void LoadPedObject(const char*l){L(24);S(l);}static void Load2dEffect(const char*l){L(25);S(l);}};
// NEW CODE: above stand the stand-ins, below the words of the draft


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
}
// END OF NEW
const char*const text[]={"end","endx","en","objs","tobj","hier","cars","peds","path","2dfx","objsx","pat","tob","sta","stand","st","#end","# x","","mlo","1, 2, 3","ped, 4","xobjs","e","2df","OBJS","zzz, 5, 6","inst"};
int main(){const int n=300000;std::vector<uint32>a,b;size_t lines=0;for(int i=0;i<MODELINFOSIZE;i++){infos[i].id=i;infos[i].simple=i%2;}
 for(int k=0;k<n;k++){file.lines.clear();file.types.clear();int len=R(60),run=0;for(int i=0;i<len;i++){if(run>0){run--;file.lines.push_back(R(12)?"9, 8, 7":text[R(28)]);}else{int w=R(28);file.lines.push_back(text[w]);if(w>=3&&w<10)run=R(w==8?30:6);}}
  for(int i=0;i<=len;i++)file.types.push_back(i?R(6):R(2)); // the first path of a file is for peds or cars; the type is not set before
  a.clear();lg=&a;Old::CFileLoader::LoadObjectTypes("f");b.clear();lg=&b;New::CFileLoader::LoadObjectTypes("f");lines+=len;if(a!=b){printf("differs at file %d\n",k);return 1;}}
 printf("same: %d files, %zu lines\n",n,lines);}
