#include "common.h"
#include "main.h"
#include "FileMgr.h"
#include "FileLoader.h"
#include "TxdStore.h"
#include "Timer.h"
#include "Weather.h"
#include "Camera.h"
#include "Vehicle.h"
#include "Boat.h"
#include "World.h"
#include "General.h"
#include "Timecycle.h"
#include "ZoneCull.h"
#include "Clock.h"
#include "Particle.h"
#include "ParticleMgr.h"
#include "RwHelper.h"
#include "Streaming.h"
#include "CdStream.h"
#include "Pad.h"
#include "RenderBuffer.h"
#include <rpworld.h>
#include "WaterLevel.h"
#include "MemoryHeap.h"

extern bool gbDontRenderWater;

//RwTexture *gpWaterTex;
//RwRaster *gpWaterRaster;

extern RwTexture *gpWaterTex;
extern RwRaster *gpWaterRaster;

static bool
IsWaterPointInsideMap(const CVector &worldPos)
{
	return (worldPos.x > WORLD_MIN_X && worldPos.x < WORLD_MAX_X) && (worldPos.y > WORLD_MIN_Y && worldPos.y < WORLD_MAX_Y);
}

static void
LoadWaterTexture(void)
{
	CTxdStore::PushCurrentTxd();

	int32 slot = CTxdStore::FindTxdSlot("particle");
	CTxdStore::SetCurrentTxd(slot);
	
	if ( gpWaterTex == nil )
		gpWaterTex = RwTextureRead("water_old", nil);
	gpWaterRaster = RwTextureGetRaster(gpWaterTex);
	
	CTxdStore::PopCurrentTxd();
}

static bool
IsWaterPointBlocked(const CVector &worldPos)
{
	return IsWaterPointInsideMap(worldPos) &&
	       (!CWaterLevel::WaterLevelAccordingToRectangles(worldPos.x, worldPos.y) || CWaterLevel::TestVisibilityForFineWaterBlocks(worldPos));
}

#ifndef MASTER
static void
ReadWaterLevels(int32 hFile)
{
	char *line;

	while ((line = CFileLoader::LoadLine(hFile)))
	{
#ifdef FIX_BUGS
		if (*line && *line != ';' && !strstr(line, "* ;end of file"))
#else
		if (*line && *line != ';')
#endif
		{
			float z, l, b, r, t;
			sscanf(line, "%f %f %f %f %f", &z, &l, &b, &r, &t);
			CWaterLevel::AddWaterLevel(l, b, r, t, z);
		}
	}
}
#endif

#ifndef MASTER
static void
RemoveTilesUnderLand(int8 (*aWaterFineBlockList)[MAX_SMALL_SECTORS], const float *ms_aWaterZs)
{
	for (int32 x = 0; x < MAX_SMALL_SECTORS; x++)
	{
		float worldX = WATER_START_X + x * SMALL_SECTOR_SIZE;

		for (int32 y = 0; y < MAX_SMALL_SECTORS; y++)
		{
			if (!(aWaterFineBlockList[x][y] >= 0))
				continue;
			float worldY = WATER_START_Y + y * SMALL_SECTOR_SIZE;

			int32 i;
			for (i = 0; i <= 8; i++)
			{
				for (int32 j = 0; j <= 8; j++)
				{
					CVector worldPos = CVector(worldX + i * (SMALL_SECTOR_SIZE / 8), worldY + j * (SMALL_SECTOR_SIZE / 8), ms_aWaterZs[aWaterFineBlockList[x][y]]);

					if (IsWaterPointBlocked(worldPos))
						continue;

					// at least one point in the tile wasn't blocked, so don't remove water
					i = 1000;
					break;
				}
			}

			if (i < 1000)
				aWaterFineBlockList[x][y] = NO_WATER;
		}
	}
}
#endif

#ifndef MASTER
static void
FindLargeTiles(int8 (*aWaterBlockList)[MAX_LARGE_SECTORS], int8 (*aWaterFineBlockList)[MAX_SMALL_SECTORS])
{
	for (int32 x = 0; x < MAX_LARGE_SECTORS; x++)
	{
		for (int32 y = 0; y < MAX_LARGE_SECTORS; y++)
		{
			if (aWaterFineBlockList[x * 2][y * 2] >= 0)
			{
				aWaterBlockList[x][y] = aWaterFineBlockList[x * 2][y * 2];
			}
			else if (aWaterFineBlockList[x * 2 + 1][y * 2] >= 0)
			{
				aWaterBlockList[x][y] = aWaterFineBlockList[x * 2 + 1][y * 2];
			}
			else if (aWaterFineBlockList[x * 2][y * 2 + 1] >= 0)
			{
				aWaterBlockList[x][y] = aWaterFineBlockList[x * 2][y * 2 + 1];
			}
			else if (aWaterFineBlockList[x * 2 + 1][y * 2 + 1] >= 0)
			{
				aWaterBlockList[x][y] = aWaterFineBlockList[x * 2 + 1][y * 2 + 1];
			}
			else
			{
				aWaterBlockList[x][y] = NO_WATER;
			}
		}
	}
}
#endif

#ifndef MASTER
static void
MarkTilesOfWaterRects(int8 (*aWaterFineBlockList)[MAX_SMALL_SECTORS], const CRect *ms_aWaterRects, int32 ms_nNoOfWaterLevels)
{
	for (int32 i = 0; i < ms_nNoOfWaterLevels; i++)
	{
		int32 l = WATER_HUGE_X(ms_aWaterRects[i].left);
		int32 r = WATER_HUGE_X(ms_aWaterRects[i].right) + 1.0f;
		int32 t = WATER_HUGE_Y(ms_aWaterRects[i].top);
		int32 b = WATER_HUGE_Y(ms_aWaterRects[i].bottom) + 1.0f;

#ifdef FIX_BUGS
		// water.dat has rects that go out of bounds
		// which causes memory corruption
		l = Clamp(l, 0, MAX_SMALL_SECTORS - 1);
		r = Clamp(r, 0, MAX_SMALL_SECTORS - 1);
		t = Clamp(t, 0, MAX_SMALL_SECTORS - 1);
		b = Clamp(b, 0, MAX_SMALL_SECTORS - 1);
#endif

		for (int32 x = l; x <= r; x++)
		{
			for (int32 y = t; y <= b; y++)
			{
				aWaterFineBlockList[x][y] = i;
			}
		}
	}
}
#endif

void
CWaterLevel::Initialise(Const char *pWaterDat)
{
	ms_nNoOfWaterLevels = 0;

#ifdef MASTER
	int32 hFile = -1;

	do
	{
		hFile = CFileMgr::OpenFile("DATA\\waterpro.dat", "rb");
	}
	while ( hFile < 0 );
#else
	int32 hFile = CFileMgr::OpenFile("DATA\\waterpro.dat", "rb");
#endif

	if (hFile > 0)
	{
		CFileMgr::Read(hFile, (char *)&ms_nNoOfWaterLevels, sizeof(ms_nNoOfWaterLevels));
		CFileMgr::Read(hFile, (char *)ms_aWaterZs, sizeof(ms_aWaterZs));
		CFileMgr::Read(hFile, (char *)ms_aWaterRects, sizeof(ms_aWaterRects));
		CFileMgr::Read(hFile, (char *)aWaterBlockList, sizeof(aWaterBlockList));
		CFileMgr::Read(hFile, (char *)aWaterFineBlockList, sizeof(aWaterFineBlockList));

		CFileMgr::CloseFile(hFile);
	}
#ifndef MASTER
	else
	{
		printf("Init waterlevels\n");

		CFileMgr::SetDir("");
		hFile = CFileMgr::OpenFile(pWaterDat, "r");

		ReadWaterLevels(hFile);

		CFileMgr::CloseFile(hFile);

		for (int32 x = 0; x < MAX_SMALL_SECTORS; x++)
		{
			for (int32 y = 0; y < MAX_SMALL_SECTORS; y++)
			{
				aWaterFineBlockList[x][y] = NO_WATER;
			}
		}

		// rasterize water rects read from file
		MarkTilesOfWaterRects(aWaterFineBlockList, ms_aWaterRects, ms_nNoOfWaterLevels);

		// remove tiles that are obscured by land
		RemoveTilesUnderLand(aWaterFineBlockList, ms_aWaterZs);

		RemoveIsolatedWater();

		// calculate coarse tiles from fine tiles
		FindLargeTiles(aWaterBlockList, aWaterFineBlockList);

		hFile = CFileMgr::OpenFileForWriting("data\\waterpro.dat");

		if (hFile > 0)
		{
			CFileMgr::Write(hFile, (char *)&ms_nNoOfWaterLevels, sizeof(ms_nNoOfWaterLevels));
			CFileMgr::Write(hFile, (char *)ms_aWaterZs,	sizeof(ms_aWaterZs));
			CFileMgr::Write(hFile, (char *)ms_aWaterRects, sizeof(ms_aWaterRects));
			CFileMgr::Write(hFile, (char *)aWaterBlockList, sizeof(aWaterBlockList));
			CFileMgr::Write(hFile, (char *)aWaterFineBlockList, sizeof(aWaterFineBlockList));

			CFileMgr::CloseFile(hFile);
		}
	}
#endif
	
	LoadWaterTexture();

	CreateWavyAtomic();
	FreeBoatWakeArray();
	
	printf("Done Initing waterlevels\n");
}
