// The old and the new FixSave side by side: save files of blocks by chance, every kind of save, every write that may fail; every read, write and repair compared
// Only with FIX_INCOMPATIBLE_SAVES, so it is set here
// not compared under: FIX_INCOMPATIBLE_SAVES, without it the file holds none of these functions
// drawn: src/save/GenericGameStorageFix.cpp a8da82ee6 694621946
// missed: GenericGameStorageFix.cpp:365 `>` -> `>=` if (size > sizeof(work_buff)), equal sizes give the same
// missed: GenericGameStorageFix.cpp:328 `0` -> `1` reserved = 0;, nobody reads it
// missed: GenericGameStorageFix.cpp:367 `4` -> `5` if (size > 4 && !WriteBlock(out, work_buff, size)), the sizes are multiples of 4
// missed: GenericGameStorageFix.cpp:328 `reserved = 0;` -> `nothing` reserved = 0;, nobody reads it
// missed: FillRestOfSave: ` >= ` for ` > ` in `if (size > sizeof(work_buff))`, equal sizes give the same
#include <cstdio>
#include <cstdint>
#include <cstring>
#include <cmath>
#include <vector>
typedef uint8_t uint8; typedef uint32_t uint32; typedef int32_t int32; typedef int8_t int8; typedef uint16_t uint16; typedef int16_t int16; typedef uint16_t wchar; typedef uint8 bool8;
#define nil nullptr
#define ARRAY_SIZE(a) (sizeof(a)/sizeof(*(a)))
#define Min(a,b) ((a) < (b) ? (a) : (b))
#define Max(a,b) ((a) > (b) ? (a) : (b))
std::vector<uint32>*lg; void L(uint32 v){lg->push_back(v);} void F(float f){uint32 u;memcpy(&u,&f,4);L(u);} void S(const char*s){uint32 h=5;for(;*s;s++)h=h*33+*s;L(h);}
uint32 sd=1; uint32 R(uint32 n){sd^=sd<<13;sd^=sd>>17;sd^=sd<<5;return (sd*2654435769u>>7)%n;}
#include <ctime>
#define FIX_INCOMPATIBLE_SAVES
#define MAX_PATH 260
#define assert(x) do{if(!(x))L(999);}while(0)
enum{SAVE_TYPE_32_BIT=1,SAVE_TYPE_64_BIT=2,SAVE_TYPE_MSVC=4,SAVE_TYPE_ITANIUM=8};
uint8 work_buff[55000]; uint32 CheckSum; const char*DefaultPCSaveFileName="x"; 
inline uint32 align4bytes(int32 s){return (s+3)&~3u;}
std::vector<uint8> in; size_t ip; int left; std::vector<uint32> wrote;
uint32 h(const uint8*d,uint32 n){uint32 r=1;for(uint32 i=0;i<n;i++)r=r*31+d[i];return r;}
void N(const char*n){while(*n&&*n!='.')L(*n++);L(strlen(n));if(*n)L(n[1]);} // a name without its clock
struct CFileMgr{static int OpenFile(const char*n,const char*){L(1);N(n);return 5;}static int OpenFileForWriting(const char*n){L(2);N(n);return 6;}static int Read(int f,char*d,int n){L(3);L(f);L(n);for(int i=0;i<n;i++)d[i]=ip<in.size()?in[ip++]:0;return n;}static int Write(int f,const char*d,int n){L(4);L(f);L(h((uint8*)d,n));return left-- >0?n:0;}static void CloseFile(int f){L(5);L(f);}};
struct{bool PcClassSaveRoutine(int f,uint8*d,uint32 n){L(6);L(f);L(n);wrote.push_back(n);L(h(d,n));CheckSum+=n;return left-- >0;}}PcSaveHelper;
int caserename(const char*a,const char*b){L(7);N(a);N(b);return 0;}
void MakeSpaceForSizeInBufferPointer(uint8*&p,uint8*&b,uint8*&q){p=b;b+=4;q=b;}
void CopySizeAndPreparePointer(uint8*&b,uint8*&p,uint8*&q,uint32&u,uint32&s){memcpy(b,&s,4);b+=align4bytes(s);p=q+align4bytes(s);}
#define FIX(name,k) void name(uint8 t,uint8*b,uint8*c,uint32*s){L(k);L(t);L(*s);uint32 n=*s%2000;for(uint32 i=0;i<n;i++)c[i]=b[i]+k;*s=n;}
FIX(FixGarages,11) FIX(FixCranes,12) FIX(FixPickups,13) FIX(FixPhoneInfo,14) FIX(FixZones,15) FIX(FixParticles,16)
namespace Old {
#define WITHWINDOWS



const uint32 SIZE_OF_ONE_GAME_IN_BYTES = 201729;
#define ReadDataFromBufferPointer(buf, to) memcpy(&to, buf, sizeof(to)); buf += align4bytes(sizeof(to));
#ifdef FIX_INCOMPATIBLE_SAVES
#define LoadSaveDataBlockNoCheck(buf, file, size) \
do { \
	CFileMgr::Read(file, (char *)&size, sizeof(size)); \
	size = align4bytes(size); \
	CFileMgr::Read(file, (char *)work_buff, size); \
	buf = work_buff; \
} while(0)

#define WriteSavaDataBlockNoFunc(buf, file, size) \
do { \
	if (!PcSaveHelper.PcClassSaveRoutine(file, buf, size)) \
		goto fail; \
	totalSize += size; \
} while(0)

#define FixSaveDataBlock(fix_func, file, size) \
do { \
	ReadDataFromBufferPointer(buf, size); \
	memset(work_buff2, 0, sizeof(work_buff2)); \
	buf2 = work_buff2; \
	reserved = 0; \
	MakeSpaceForSizeInBufferPointer(presize, buf2, postsize); \
	fix_func(save_type, buf, buf2, &size); \
	CopySizeAndPreparePointer(presize, buf2, postsize, reserved, size); \
	if (!PcSaveHelper.PcClassSaveRoutine(file, work_buff2, buf2 - work_buff2)) \
		goto fail; \
	totalSize += buf2 - work_buff2; \
} while(0)

#define ReadDataFromBufferPointerWithSize(buf, to, size) memcpy(&to, buf, size); buf += align4bytes(size)

#define ReadBuf(buf, to) memcpy(&to, buf, sizeof(to)); buf += sizeof(to)
#define WriteBuf(buf, from) memcpy(buf, &from, sizeof(from)); buf += sizeof(from)
#define CopyBuf(from, to, size) memcpy(to, from, size); to += (size); from += (size)
#define CopyPtr(from, to) memcpy(to, from, 4); to += 4; from += 8
#define SkipBuf(buf, size) buf += (size)
#define SkipBoth(from, to, size) to += (size); from += (size)
#define SkipPtr(from, to) to += 4; from += 8

// unfortunately we need a 2nd buffer of the same size to store the fixed output ...
static uint8 work_buff2[sizeof(work_buff)];



bool
FixSave(int32 slot, uint8 save_type)
{
	if (save_type & SAVE_TYPE_32_BIT && save_type & SAVE_TYPE_MSVC)
		return true;

	bool success = false;

	uint8 *buf, *presize, *postsize, *buf2;
	uint32 size;
	uint32 reserved;

	uint32 totalSize;

	char savename[MAX_PATH];
	char savename_bak[MAX_PATH];

	sprintf(savename, "%s%i%s", DefaultPCSaveFileName, slot + 1, ".b");
	sprintf(savename_bak, "%s%i%s.%lld.bak", DefaultPCSaveFileName, slot + 1, ".b", time(nil));

	assert(caserename(savename, savename_bak) == 0);

	int file_in = CFileMgr::OpenFile(savename_bak, "rb");
	int file_out = CFileMgr::OpenFileForWriting(savename);

	CheckSum = 0;
	totalSize = 0;

	CFileMgr::Read(file_in, (char *)&size, sizeof(size));
	size = align4bytes(size);

	buf = work_buff;
	CFileMgr::Read(file_in, (char *)work_buff, size); // simple vars + scripts

	WriteSavaDataBlockNoFunc(buf, file_out, size);

	LoadSaveDataBlockNoCheck(buf, file_in, size); // ped pool
	WriteSavaDataBlockNoFunc(buf, file_out, size);

	LoadSaveDataBlockNoCheck(buf, file_in, size); // garages
	FixSaveDataBlock(FixGarages, file_out, size); // garages need to be fixed in either case

	LoadSaveDataBlockNoCheck(buf, file_in, size); // vehicle pool
	WriteSavaDataBlockNoFunc(buf, file_out, size);

	LoadSaveDataBlockNoCheck(buf, file_in, size); // object pool
	WriteSavaDataBlockNoFunc(buf, file_out, size);

	LoadSaveDataBlockNoCheck(buf, file_in, size); // paths
	WriteSavaDataBlockNoFunc(buf, file_out, size);

	LoadSaveDataBlockNoCheck(buf, file_in, size); // cranes
	if (save_type & SAVE_TYPE_64_BIT)
		FixSaveDataBlock(FixCranes, file_out, size);
	else
		WriteSavaDataBlockNoFunc(buf, file_out, size);

	LoadSaveDataBlockNoCheck(buf, file_in, size); // pickups
	if (save_type & SAVE_TYPE_64_BIT)
		FixSaveDataBlock(FixPickups, file_out, size);
	else
		WriteSavaDataBlockNoFunc(buf, file_out, size);

	LoadSaveDataBlockNoCheck(buf, file_in, size); // phoneinfo
	if (save_type & SAVE_TYPE_64_BIT)
		FixSaveDataBlock(FixPhoneInfo, file_out, size);
	else
		WriteSavaDataBlockNoFunc(buf, file_out, size);

	LoadSaveDataBlockNoCheck(buf, file_in, size); // restart
	WriteSavaDataBlockNoFunc(buf, file_out, size);

	LoadSaveDataBlockNoCheck(buf, file_in, size); // radar blips
	WriteSavaDataBlockNoFunc(buf, file_out, size);

	LoadSaveDataBlockNoCheck(buf, file_in, size); // zones
	if (save_type & SAVE_TYPE_64_BIT)
		FixSaveDataBlock(FixZones, file_out, size);
	else
		WriteSavaDataBlockNoFunc(buf, file_out, size);

	LoadSaveDataBlockNoCheck(buf, file_in, size); // gang data
	WriteSavaDataBlockNoFunc(buf, file_out, size);

	LoadSaveDataBlockNoCheck(buf, file_in, size); // car generators
	WriteSavaDataBlockNoFunc(buf, file_out, size);

	LoadSaveDataBlockNoCheck(buf, file_in, size); // particles
	if (save_type & SAVE_TYPE_64_BIT)
		FixSaveDataBlock(FixParticles, file_out, size);
	else
		WriteSavaDataBlockNoFunc(buf, file_out, size);

	LoadSaveDataBlockNoCheck(buf, file_in, size); // audio script objects
	WriteSavaDataBlockNoFunc(buf, file_out, size);

	LoadSaveDataBlockNoCheck(buf, file_in, size); // player info
	WriteSavaDataBlockNoFunc(buf, file_out, size);

	LoadSaveDataBlockNoCheck(buf, file_in, size); // stats
	WriteSavaDataBlockNoFunc(buf, file_out, size);

	LoadSaveDataBlockNoCheck(buf, file_in, size); // streaming
	WriteSavaDataBlockNoFunc(buf, file_out, size);

	LoadSaveDataBlockNoCheck(buf, file_in, size); // ped type
	WriteSavaDataBlockNoFunc(buf, file_out, size);

	memset(work_buff, 0, sizeof(work_buff));

	for (int i = 0; i < 4; i++) {
		size = align4bytes(SIZE_OF_ONE_GAME_IN_BYTES - totalSize - 4);
		if (size > sizeof(work_buff))
			size = sizeof(work_buff);
		if (!(size > 4))
			continue;

		if (!PcSaveHelper.PcClassSaveRoutine(file_out, work_buff, size))
			goto fail;
		totalSize += size;
	}

	if (!CFileMgr::Write(file_out, (const char *)&CheckSum, sizeof(CheckSum)))
		goto fail;

	success = true;

fail:;
	CFileMgr::CloseFile(file_in);
	CFileMgr::CloseFile(file_out);

	return success;
}

#undef LoadSaveDataBlockNoCheck
#undef WriteSavaDataBlockNoFunc
#undef FixSaveDataBlock
#undef ReadDataFromBufferPointerWithSize
#undef ReadBuf
#undef WriteBuf
#undef CopyBuf
#undef CopyPtr
#undef SkipBuf
#undef SkipBoth
#undef SkipPtr

#endif
}
namespace New {
// NEW CODE: above stand the stand-ins, below the words of the draft
#define WITHWINDOWS



const uint32 SIZE_OF_ONE_GAME_IN_BYTES = 201729;
#define ReadDataFromBufferPointer(buf, to) memcpy(&to, buf, sizeof(to)); buf += align4bytes(sizeof(to));
#ifdef FIX_INCOMPATIBLE_SAVES
#define LoadSaveDataBlockNoCheck(buf, file, size) \
do { \
	CFileMgr::Read(file, (char *)&size, sizeof(size)); \
	size = align4bytes(size); \
	CFileMgr::Read(file, (char *)work_buff, size); \
	buf = work_buff; \
} while(0)

#define ReadDataFromBufferPointerWithSize(buf, to, size) memcpy(&to, buf, size); buf += align4bytes(size)

#define ReadBuf(buf, to) memcpy(&to, buf, sizeof(to)); buf += sizeof(to)
#define WriteBuf(buf, from) memcpy(buf, &from, sizeof(from)); buf += sizeof(from)
#define CopyBuf(from, to, size) memcpy(to, from, size); to += (size); from += (size)
#define CopyPtr(from, to) memcpy(to, from, 4); to += 4; from += 8
#define SkipBuf(buf, size) buf += (size)
#define SkipBoth(from, to, size) to += (size); from += (size)
#define SkipPtr(from, to) to += 4; from += 8

// unfortunately we need a 2nd buffer of the same size to store the fixed output ...
static uint8 work_buff2[sizeof(work_buff)];



// A block of the save file and what puts it right; most blocks are written as they are
struct BlockToFix
{
	void (*fix)(uint8 save_type, uint8 *buf, uint8 *buf2, uint32 *size);
	bool isAlwaysFixed;
};

// In the order of the file, after the simple vars and the scripts
static const BlockToFix aBlocksToFix[] = {
	{ nil, false },	// ped pool
	{ FixGarages, true },	// garages, need to be fixed in either case
	{ nil, false },	// vehicle pool
	{ nil, false },	// object pool
	{ nil, false },	// paths
	{ FixCranes, false },	// cranes
	{ FixPickups, false },	// pickups
	{ FixPhoneInfo, false },	// phoneinfo
	{ nil, false },	// restart
	{ nil, false },	// radar blips
	{ FixZones, false },	// zones
	{ nil, false },	// gang data
	{ nil, false },	// car generators
	{ FixParticles, false },	// particles
	{ nil, false },	// audio script objects
	{ nil, false },	// player info
	{ nil, false },	// stats
	{ nil, false },	// streaming
	{ nil, false },	// ped type
};

// The new file and how much is in it
struct FixedSave
{
	int file;
	uint32 totalSize;
};

static bool
WriteBlock(FixedSave &out, uint8 *data, uint32 size)
{
	if (!PcSaveHelper.PcClassSaveRoutine(out.file, data, size))
		return false;
	out.totalSize += size;
	return true;
}

static bool
WriteFixedBlock(const BlockToFix &block, uint8 save_type, FixedSave &out)
{
	uint8 *buf = work_buff;
	uint8 *presize, *postsize, *buf2;
	uint32 size;
	uint32 reserved;

	ReadDataFromBufferPointer(buf, size);
	memset(work_buff2, 0, sizeof(work_buff2));
	buf2 = work_buff2;
	reserved = 0;
	MakeSpaceForSizeInBufferPointer(presize, buf2, postsize);
	block.fix(save_type, buf, buf2, &size);
	CopySizeAndPreparePointer(presize, buf2, postsize, reserved, size);
	return WriteBlock(out, work_buff2, buf2 - work_buff2);
}

static bool
MustBlockBeFixed(const BlockToFix &block, uint8 save_type)
{
	if (save_type & SAVE_TYPE_64_BIT)
		return block.fix != nil;
	return block.isAlwaysFixed;
}

static bool
CopyBlock(const BlockToFix &block, uint8 save_type, int file_in, FixedSave &out)
{
	uint32 size;

	CFileMgr::Read(file_in, (char *)&size, sizeof(size));
	size = align4bytes(size);
	CFileMgr::Read(file_in, (char *)work_buff, size);

	if (MustBlockBeFixed(block, save_type))
		return WriteFixedBlock(block, save_type, out);
	return WriteBlock(out, work_buff, size);
}

// The file is as long as one that the game itself writes
static bool
FillRestOfSave(FixedSave &out)
{
	memset(work_buff, 0, sizeof(work_buff));

	for (int i = 0; i < 4; i++) {
		uint32 size = align4bytes(SIZE_OF_ONE_GAME_IN_BYTES - out.totalSize - 4);
		if (size > sizeof(work_buff))
			size = sizeof(work_buff);
		if (size > 4 && !WriteBlock(out, work_buff, size))
			return false;
	}
	return true;
}

static bool
CopyFixedSave(int file_in, int file_out, uint8 save_type)
{
	uint32 size;
	FixedSave out = { file_out, 0 };

	CheckSum = 0;

	CFileMgr::Read(file_in, (char *)&size, sizeof(size));
	size = align4bytes(size);

	CFileMgr::Read(file_in, (char *)work_buff, size); // simple vars + scripts

	if (!WriteBlock(out, work_buff, size))
		return false;

	for (uint32 i = 0; i < ARRAY_SIZE(aBlocksToFix); i++) {
		if (!CopyBlock(aBlocksToFix[i], save_type, file_in, out))
			return false;
	}

	if (!FillRestOfSave(out))
		return false;

	return CFileMgr::Write(file_out, (const char *)&CheckSum, sizeof(CheckSum)) != 0;
}

bool
FixSave(int32 slot, uint8 save_type)
{
	if (save_type & SAVE_TYPE_32_BIT && save_type & SAVE_TYPE_MSVC)
		return true;

	char savename[MAX_PATH];
	char savename_bak[MAX_PATH];

	sprintf(savename, "%s%i%s", DefaultPCSaveFileName, slot + 1, ".b");
	sprintf(savename_bak, "%s%i%s.%lld.bak", DefaultPCSaveFileName, slot + 1, ".b", time(nil));

	assert(caserename(savename, savename_bak) == 0);

	int file_in = CFileMgr::OpenFile(savename_bak, "rb");
	int file_out = CFileMgr::OpenFileForWriting(savename);

	bool success = CopyFixedSave(file_in, file_out, save_type);

	CFileMgr::CloseFile(file_in);
	CFileMgr::CloseFile(file_out);

	return success;
}

#undef LoadSaveDataBlockNoCheck
#undef ReadDataFromBufferPointerWithSize
#undef ReadBuf
#undef WriteBuf
#undef CopyBuf
#undef CopyPtr
#undef SkipBuf
#undef SkipBoth
#undef SkipPtr

#endif
}
// END OF NEW
// the rest of a save may be just 4 bytes: the last block grows until it is
bool tries(uint32 t,int w){std::vector<uint32>a,b;bool r[2];for(int q=0;q<2;q++){lg=q?&b:&a;ip=0;left=w;CheckSum=77;memset(work_buff,0,sizeof work_buff);r[q]=q?New::FixSave(1,t):Old::FixSave(1,t);L(CheckSum);L(h(work_buff,sizeof work_buff));}return a==b&&r[0]==r[1];}
static std::vector<uint32> first_;
int main(){lg=&first_;uint32 s=1;int n=0;
for(int t=0;t<16;t++){auto fill=[](uint32 last){in.clear();for(int b=0;b<22;b++){uint32 z=b==19?last:9000;for(int i=0;i<4;i++)in.push_back(z>>(8*i));in.resize(in.size()+z,(uint8)b);}wrote.clear();};
 uint32 last=11000;fill(last);lg=&first_;ip=0;left=99;New::FixSave(1,t);if(wrote.empty())continue;uint32 sum=0;for(uint32 z:wrote){if(sum>150000&&z==align4bytes(201725-sum))break;sum+=z;}uint32 best=last+201724-sum; // now 4 bytes are left
 if(best>50000){printf("no save of type %d leaves 4 bytes\n",t);return 1;}
 for(int d=-40;d<=40;d+=4){fill(best+d);if(!tries(t,99)){printf("differs type %d last block %u\n",t,best+d);return 1;}n++;}}
for(int t=0;t<16;t++)for(int w=0;w<30;w++)for(int k=0;k<12;k++){in.clear();for(int b=0;b<22;b++){s=s*1103515245+12345;uint32 z=(s>>8)%(k%3?4000:16000);for(int i=0;i<4;i++)in.push_back(z>>(8*i));z=align4bytes(z);for(uint32 i=0;i<z;i++){s=s*1103515245+12345;in.push_back(s>>16);}}
std::vector<uint32>a,b;bool r[2];for(int q=0;q<2;q++){lg=q?&b:&a;ip=0;left=w;CheckSum=77;memset(work_buff,0,sizeof work_buff);r[q]=q?New::FixSave(1,t):Old::FixSave(1,t);L(CheckSum);L(h(work_buff,sizeof work_buff));}
if(a!=b||r[0]!=r[1]){printf("differs type %d writes %d\n",t,w);return 1;}n++;}printf("same: %d saves\n",n);}
