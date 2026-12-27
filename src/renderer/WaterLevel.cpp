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

float TEXTURE_ADDU;
float TEXTURE_ADDV;

int32 CWaterLevel::ms_nNoOfWaterLevels;
float CWaterLevel::ms_aWaterZs[48];
CRect CWaterLevel::ms_aWaterRects[48];
int8 CWaterLevel::aWaterBlockList[MAX_LARGE_SECTORS][MAX_LARGE_SECTORS];
int8 CWaterLevel::aWaterFineBlockList[MAX_SMALL_SECTORS][MAX_SMALL_SECTORS];
bool CWaterLevel::WavesCalculatedThisFrame;
RpAtomic *CWaterLevel::ms_pWavyAtomic;
RpGeometry *CWaterLevel::apGeomArray[8];
int16 CWaterLevel::nGeomUsed;
//"Custom" Don't Render Water Toggle
bool gbDontRenderWater;

//RwTexture *gpWaterTex;
//RwRaster *gpWaterRaster;

RwTexture *gpWaterTex;
RwRaster *gpWaterRaster;

void
CWaterLevel::Shutdown()
{
	FreeBoatWakeArray();
	DestroyWavyAtomic();

	if ( gpWaterTex != nil )
	{
		RwTextureDestroy(gpWaterTex);
		gpWaterTex = nil;
	}
}

#ifndef MASTER
void
CWaterLevel::AddWaterLevel(float fXLeft, float fYBottom, float fXRight, float fYTop, float fLevel)
{
	ms_aWaterRects[ms_nNoOfWaterLevels] = CRect(fXLeft, fYBottom, fXRight, fYTop);
	ms_aWaterZs[ms_nNoOfWaterLevels] = fLevel;
	ms_nNoOfWaterLevels++;
}

static bool
IsInsideWaterRect(float fX, int32 i, float fY, CRect *waterRects)
{
	return fX >= waterRects[i].left && fX <= waterRects[i].right
		&& fY >= waterRects[i].top && fY <= waterRects[i].bottom;
}

bool
CWaterLevel::WaterLevelAccordingToRectangles(float fX, float fY, float *pfOutLevel)
{
	if (ms_nNoOfWaterLevels <= 0) return false;

	for (int32 i = 0; i < ms_nNoOfWaterLevels; i++)
	{
		if (IsInsideWaterRect(fX, i, fY, ms_aWaterRects))
		{
			if (pfOutLevel) *pfOutLevel = ms_aWaterZs[i];

			return true;
		}
	}

	return false;
}

static bool
IsWestTileConnected(bool (*isConnected)[MAX_SMALL_SECTORS], int32 x, int32 y)
{
	return x > 0 && isConnected[x - 1][y];
}

static void
ConnectTile(bool (*isConnected)[MAX_SMALL_SECTORS], int32 x, int32 y, bool &keepGoing)
{
	if (IsWestTileConnected(isConnected, x, y))
	{
		isConnected[x][y] = true;
		keepGoing = true;
	}

	if (y > 0 && isConnected[x][y - 1])
	{
		isConnected[x][y] = true;
		keepGoing = true;
	}

	if (x + 1 < MAX_SMALL_SECTORS && isConnected[x + 1][y])
	{
		isConnected[x][y] = true;
		keepGoing = true;
	}

	if (y + 1 < MAX_SMALL_SECTORS && isConnected[x][y + 1])
	{
		isConnected[x][y] = true;
		keepGoing = true;
	}
}

static void
ConnectNeighbours(int8 (*waterBlocks)[MAX_SMALL_SECTORS], bool (*isConnected)[MAX_SMALL_SECTORS], bool &keepGoing)
{
	for (int32 x = 0; x < MAX_SMALL_SECTORS; x++)
	{
		for (int32 y = 0; y < MAX_SMALL_SECTORS; y++)
		{
			if (waterBlocks[x][y] < 0 || isConnected[x][y])
				continue;

			ConnectTile(isConnected, x, y, keepGoing);
		}
	}
}

static bool
IsIsolatedWater(int8 waterBlock, bool isConnected, const float *waterZs)
{
	return waterBlock >= 0 && !isConnected && waterZs[waterBlock] == 0.0f;
}

static void
ClearConnectedBlocks(bool (*isConnected)[MAX_SMALL_SECTORS])
{
	for (int32 x = 0; x < MAX_SMALL_SECTORS; x++)
	{
		for (int32 y = 0; y < MAX_SMALL_SECTORS; y++)
		{
			isConnected[x][y] = false;
		}
	}
}

void
CWaterLevel::RemoveIsolatedWater()
{
	bool (*isConnected)[MAX_SMALL_SECTORS] = new bool[MAX_SMALL_SECTORS][MAX_SMALL_SECTORS];

	ClearConnectedBlocks(isConnected);

	isConnected[0][0] = true;
	bool keepGoing;

	do
	{
		keepGoing = false;

		ConnectNeighbours(aWaterFineBlockList, isConnected, keepGoing);
	}
	while (keepGoing);

	int32 numRemoved = 0;

	for (int32 x = 0; x < MAX_SMALL_SECTORS; x++)
	{
		for (int32 y = 0; y < MAX_SMALL_SECTORS; y++)
		{
			if (IsIsolatedWater(aWaterFineBlockList[x][y], isConnected[x][y], ms_aWaterZs))
			{
				numRemoved++;
				aWaterFineBlockList[x][y] = NO_WATER;
			}
		}
	}

	printf("Removed %d isolated patches of water\n", numRemoved);

	delete[] isConnected;
}
#endif

