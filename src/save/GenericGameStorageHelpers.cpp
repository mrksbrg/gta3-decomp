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

#ifdef FIX_INCOMPATIBLE_SAVES
#define ReadBuf(buf, to) memcpy(&to, buf, sizeof(to)); buf += sizeof(to)
#define WriteBuf(buf, from) memcpy(buf, &from, sizeof(from)); buf += sizeof(from)
#define CopyBuf(from, to, size) memcpy(to, from, size); to += (size); from += (size)
#define CopyPtr(from, to) memcpy(to, from, 4); to += 4; from += 8
#define SkipBuf(buf, size) buf += (size)
#define SkipBoth(from, to, size) to += (size); from += (size)
#define SkipPtr(from, to) to += 4; from += 8

static uint32
FindGaragesBlockSize(uint8 save_type)
{
	if (save_type & SAVE_TYPE_32_BIT && save_type & SAVE_TYPE_GCC)
		return 5040;
	if (save_type & SAVE_TYPE_64_BIT && save_type & SAVE_TYPE_GCC)
		return 5808;
	return 5880;
}

static void
FixStoredCars(uint8 *&buf, uint8 *&buf2)
{
	for (int32 i = 0; i < NUM_GARAGE_STORED_CARS; i++)
	{
#define FixStoredCar(buf, buf2) \
do { \
	CopyBuf(buf, buf2, 4 + sizeof(CVector) + sizeof(CVector)); \
	uint8 nFlags8; \
	ReadBuf(buf, nFlags8); \
	int32 nFlags32 = nFlags8; \
	WriteBuf(buf2, nFlags32); \
	CopyBuf(buf, buf2, 1 * 6); \
	SkipBuf(buf, 1); \
	SkipBuf(buf2, 2); \
} while(0)

		FixStoredCar(buf, buf2);
		FixStoredCar(buf, buf2);
		FixStoredCar(buf, buf2);

#undef FixStoredCar
	}
}

static void
FixGarage(uint8 save_type, uint32 ptrsize, uint8 *&buf, uint8 *&buf2)
{
	CopyBuf(buf, buf2, 1 * 6);
	SkipBoth(buf, buf2, 2);
	CopyBuf(buf, buf2, 4);
	SkipBuf(buf, ptrsize - 4); // write 4 bytes padding if 8 byte pointer, if not, write 0
	SkipBuf(buf, ptrsize * 2);
	SkipBuf(buf2, 4 * 2);
	CopyBuf(buf, buf2, 1 * 7);
	SkipBoth(buf, buf2, 1);
	CopyBuf(buf, buf2, 4 * 15 + 1);
	SkipBoth(buf, buf2, 3);
	SkipBuf(buf, ptrsize * 2);
	SkipBuf(buf2, 4 * 2);

	if (save_type & SAVE_TYPE_GCC)
		SkipBuf(buf, save_type & SAVE_TYPE_64_BIT ? 36 + 4 : 36); // sizeof(CStoredCar) on gcc 64/32 before fix
	else
		SkipBuf(buf, sizeof(CStoredCar));

	SkipBuf(buf2, sizeof(CStoredCar));
}

static bool
IsGarageMissing(uint8 save_type, uint32 size, int32 i)
{
	return save_type & SAVE_TYPE_64_BIT && size == 5484 && i >= NUM_GARAGES - 5;
}

void
FixGarages(uint8 save_type, uint8 *buf, uint8 *buf2, uint32 *size)
{
	// hardcoded: 5484
	// x86 msvc: 5240
	// x86 gcc: 5040
	// amd64 msvc: 5880
	// amd64 gcc: 5808

	uint8 *buf_start = buf;
	uint8 *buf2_start = buf2;
	uint32 read;
	uint32 written = 5240;

	read = FindGaragesBlockSize(save_type);

	uint32 ptrsize = save_type & SAVE_TYPE_32_BIT ? 4 : 8;

	CopyBuf(buf, buf2, 4 * 6);
	CopyBuf(buf, buf2, 4 * TOTAL_COLLECTCARS_GARAGES);
	CopyBuf(buf, buf2, 4);

	if (save_type & SAVE_TYPE_GCC)
	{
		FixStoredCars(buf, buf2);
	}
	else
	{
		CopyBuf(buf, buf2, sizeof(CStoredCar) * NUM_GARAGE_STORED_CARS);
		CopyBuf(buf, buf2, sizeof(CStoredCar) * NUM_GARAGE_STORED_CARS);
		CopyBuf(buf, buf2, sizeof(CStoredCar) * NUM_GARAGE_STORED_CARS);
	}

	for (int32 i = 0; i < NUM_GARAGES; i++)
	{
		// skip the last 5 garages in 64bit builds without FIX_GARAGE_SIZE since they weren't actually saved and are unused
		if (IsGarageMissing(save_type, *size, i))
		{
			SkipBuf(buf, 160); // sizeof(CGarage) on x64
			SkipBuf(buf2, 140); // sizeof(CGarage) on x86
		}
		else
		{
			FixGarage(save_type, ptrsize, buf, buf2);
		}
	}

	*size = 0;

	assert(buf - buf_start == read);
	assert(buf2 - buf2_start == written);

#ifdef FIX_GARAGE_SIZE
	*size = (6 * sizeof(uint32) + TOTAL_COLLECTCARS_GARAGES * sizeof(*CGarages::CarTypesCollected) + sizeof(uint32) + 3 * NUM_GARAGE_STORED_CARS * sizeof(CStoredCar) + NUM_GARAGES * sizeof(CGarage));
#else
	*size = 5484;
#endif
}

void
FixCranes(uint8 save_type, uint8 *buf, uint8 *buf2, uint32 *size)
{
	uint8 *buf_start = buf;
	uint8 *buf2_start = buf2;
	uint32 read = 2 * sizeof(uint32) + 0x480; // sizeof(aCranes)
	uint32 written = 2 * sizeof(uint32) + 0x400; // see CRANES_SAVE_SIZE

	CopyBuf(buf, buf2, 4 + 4);

	for (int32 i = 0; i < NUM_CRANES; i++)
	{
		CopyPtr(buf, buf2);
		CopyPtr(buf, buf2);
		CopyBuf(buf, buf2, 15 * 4 + sizeof(CVector) * 3 + sizeof(CVector2D));
		CopyPtr(buf, buf2);
		CopyBuf(buf, buf2, 4 + 7 * 1);
		SkipBuf(buf, 5);
		SkipBuf(buf2, 1);
	}

	*size = 0;

	assert(buf - buf_start == read);
	assert(buf2 - buf2_start == written);

	*size = written;
}

void
FixPickups(uint8 save_type, uint8 *buf, uint8 *buf2, uint32 *size)
{
	uint8 *buf_start = buf;
	uint8 *buf2_start = buf2;
	uint32 read = 0x3480 + sizeof(uint16) + sizeof(uint16) + sizeof(int32) * NUMCOLLECTEDPICKUPS; // sizeof(aPickUps)
	uint32 written = 0x24C0 + sizeof(uint16) + sizeof(uint16) + sizeof(int32) * NUMCOLLECTEDPICKUPS; // see PICKUPS_SAVE_SIZE

	for (int32 i = 0; i < NUMPICKUPS; i++)
	{
		CopyBuf(buf, buf2, 1 + 1 + 2);
		SkipBuf(buf, 4);
		CopyPtr(buf, buf2);
		CopyBuf(buf, buf2, 4 + 2 + 2 + sizeof(CVector));
		SkipBuf(buf, 4);
	}

	CopyBuf(buf, buf2, 2);
	SkipBoth(buf, buf2, 2);

	CopyBuf(buf, buf2, NUMCOLLECTEDPICKUPS * 4);

	*size = 0;

	assert(buf - buf_start == read);
	assert(buf2 - buf2_start == written);

	*size = written;
}

void
FixPhoneInfo(uint8 save_type, uint8 *buf, uint8 *buf2, uint32 *size)
{
	uint8 *buf_start = buf;
	uint8 *buf2_start = buf2;
	uint32 read = 0x1138; // sizeof(CPhoneInfo)
	uint32 written = 0xA30; // see PHONEINFO_SAVE_SIZE

	CopyBuf(buf, buf2, 4 + 4);

	for (int32 i = 0; i < NUMPHONES; i++)
	{
		CopyBuf(buf, buf2, sizeof(CVector));
		SkipBuf(buf, 4);
		SkipPtr(buf, buf2);
		SkipPtr(buf, buf2);
		SkipPtr(buf, buf2);
		SkipPtr(buf, buf2);
		SkipPtr(buf, buf2);
		SkipPtr(buf, buf2);
		CopyBuf(buf, buf2, 4);
		SkipBuf(buf, 4);
		CopyPtr(buf, buf2);
		CopyBuf(buf, buf2, 4 + 1);
		SkipBoth(buf, buf2, 3);
	}

	*size = 0;

	assert(buf - buf_start == read);
	assert(buf2 - buf2_start == written);

	*size = written;
}

void
FixZones(uint8 save_type, uint8 *buf, uint8 *buf2, uint32 *size)
{
	uint8 *buf_start = buf;
	uint8 *buf2_start = buf2;
	uint32 read = 11300; // see SaveAllZones
	uint32 written = 10100; // see SaveAllZones

	CopyBuf(buf, buf2, 1 * 4);

	SkipBuf(buf, 4);
	uint32 hdr_size = 10100 - (1 * 4 + 4); // see SaveAllZones
	WriteBuf(buf2, hdr_size);

	CopyBuf(buf, buf2, 4 * 2 + 2);
	SkipBoth(buf, buf2, 2);

#define FixOneZone(buf, buf2) \
do { \
	CopyBuf(buf, buf2, 8 + 8 * 4 + 2 * 2); \
	SkipBuf(buf, 4); \
	CopyPtr(buf, buf2); \
	CopyPtr(buf, buf2); \
	CopyPtr(buf, buf2); \
} while(0)

	for (int32 i = 0; i < NUMZONES; i++)
		FixOneZone(buf, buf2);

	CopyBuf(buf, buf2, sizeof(CZoneInfo) * NUMZONES * 2);
	CopyBuf(buf, buf2, 2 + 2);

	for (int32 i = 0; i < NUMMAPZONES; i++)
		FixOneZone(buf, buf2);

	CopyBuf(buf, buf2, 2 * NUMAUDIOZONES);
	CopyBuf(buf, buf2, 2 + 2);

#undef FixOneZone

	*size = 0;

	assert(buf - buf_start == read);
	assert(buf2 - buf2_start == written);

	*size = written;
}

void
FixParticles(uint8 save_type, uint8 *buf, uint8 *buf2, uint32 *size)
{
	uint8 *buf_start = buf;
	uint8 *buf2_start = buf2;

	int32 numObjects;
	ReadBuf(buf, numObjects);
	WriteBuf(buf2, numObjects);

	uint32 read = 0xA0 * (numObjects + 1) + 4; // sizeof(CParticleObject)
	uint32 written = 0x88 * (numObjects + 1) + 4; // see PARTICLE_OBJECT_SIZEOF

	for (int32 i = 0; i < numObjects; i++)
	{
		// CPlaceable
		SkipPtr(buf, buf2);
		CopyBuf(buf, buf2, 4 * 4 * 4);
		SkipPtr(buf, buf2);
		CopyBuf(buf, buf2, 1);
		SkipBuf(buf, 7);
		SkipBuf(buf2, 3);

		// CParticleObject
		SkipPtr(buf, buf2);
		SkipPtr(buf, buf2);
		SkipPtr(buf, buf2);
		CopyBuf(buf, buf2, 4 * 3 + 2 * 1 + 2 * 2);
		SkipBoth(buf, buf2, 2);
		CopyBuf(buf, buf2, sizeof(CVector) + 2 * 4 + sizeof(CRGBA) + 2 * 1);
		SkipBoth(buf, buf2, 2);
	}

	SkipBuf(buf, 0xA0); // sizeof(CParticleObject)
	SkipBuf(buf2, 0x88); // see PARTICLE_OBJECT_SIZEOF

	*size = 0;

	assert(buf - buf_start == read);
	assert(buf2 - buf2_start == written);

	*size = written;
}
#endif
