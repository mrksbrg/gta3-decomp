#define WITHWINDOWS
#include "common.h"
#include "crossplatform.h"
#include "main.h"

#include "DMAudio.h"
#include "AudioScriptObject.h"
#include "Camera.h"
#include "CarGen.h"
#include "Cranes.h"
#include "Clock.h"
#include "Date.h"
#include "FileMgr.h"
#include "Font.h"
#include "Frontend.h"
#include "GameLogic.h"
#include "Gangs.h"
#include "Garages.h"
#include "GenericGameStorage.h"
#include "Pad.h"
#include "Particle.h"
#include "ParticleObject.h"
#include "PathFind.h"
#include "PCSave.h"
#include "Phones.h"
#include "Pickups.h"
#include "PlayerPed.h"
#include "ProjectileInfo.h"
#include "Pools.h"
#include "Radar.h"
#include "Restart.h"
#include "Script.h"
#include "Stats.h"
#include "Streaming.h"
#include "Timer.h"
#include "TimeStep.h"
#include "Weather.h"
#include "World.h"
#include "Zones.h"
#include "GenericGameStorageHelpers.h"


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
static bool
IsCrusherGarageArea(float fX1, float fX2, float fY1, float fY2)
{
	return fX1 == CRUSHER_GARAGE_X1 && fX2 == CRUSHER_GARAGE_X2 &&
		fY1 == CRUSHER_GARAGE_Y1 && fY2 == CRUSHER_GARAGE_Y2;
}

static bool
IsCrusherGarageHeight(float fZ1, float fZ2)
{
	return fZ1 == CRUSHER_GARAGE_Z1 && fZ2 == CRUSHER_GARAGE_Z2;
}

uint8
GetSaveType(char *savename)
{
	uint8 save_type = SAVE_TYPE_NONE;
	int file = CFileMgr::OpenFile(savename, "rb");

	uint32 size;
	CFileMgr::Read(file, (char *)&size, sizeof(size));

	uint8 *buf = work_buff;
	CFileMgr::Read(file, (char *)work_buff, size); // simple vars + scripts

	LoadSaveDataBlockNoCheck(buf, file, size); // ped pool

	LoadSaveDataBlockNoCheck(buf, file, size); // garages
	ReadDataFromBufferPointer(buf, size);

	// store for later after we know how much data we need to skip
	ReadDataFromBufferPointerWithSize(buf, work_buff2, size);

	LoadSaveDataBlockNoCheck(buf, file, size); // vehicle pool
	LoadSaveDataBlockNoCheck(buf, file, size); // object pool
	LoadSaveDataBlockNoCheck(buf, file, size); // paths

	LoadSaveDataBlockNoCheck(buf, file, size); // cranes

	CFileMgr::CloseFile(file);

	ReadDataFromBufferPointer(buf, size);

	if (size == 1032)
		save_type |= SAVE_TYPE_32_BIT;
	else if (size == 1160)
		save_type |= SAVE_TYPE_64_BIT;
	else
		assert(0); // this should never happen

	buf = work_buff2;

	buf += 760; // skip everything before the first garage
	buf += save_type & SAVE_TYPE_32_BIT ? 28 : 40; // skip first garage up to m_fX1

	// now the values we want to verify
	float fX1, fX2, fY1, fY2, fZ1, fZ2;

	ReadBuf(buf, fX1);
	ReadBuf(buf, fX2);
	ReadBuf(buf, fY1);
	ReadBuf(buf, fY2);
	ReadBuf(buf, fZ1);
	ReadBuf(buf, fZ2);

	if (IsCrusherGarageArea(fX1, fX2, fY1, fY2) &&
		IsCrusherGarageHeight(fZ1, fZ2))
		save_type |= SAVE_TYPE_MSVC;
	else
		save_type |= SAVE_TYPE_GCC;

	return save_type;
}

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
