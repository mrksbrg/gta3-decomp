#include "common.h"
#include "main.h"
#include "World.h"
#include "WaterLevel.h"
#include "WaterLevelTiles.h"

static bool
IsWaterPointInsideMap(const CVector &worldPos)
{
	return (worldPos.x > WORLD_MIN_X && worldPos.x < WORLD_MAX_X) && (worldPos.y > WORLD_MIN_Y && worldPos.y < WORLD_MAX_Y);
}

static bool
IsWaterPointBlocked(const CVector &worldPos)
{
	return IsWaterPointInsideMap(worldPos) &&
	       (!CWaterLevel::WaterLevelAccordingToRectangles(worldPos.x, worldPos.y) || CWaterLevel::TestVisibilityForFineWaterBlocks(worldPos));
}

#ifndef MASTER
void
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

#ifndef MASTER
static void
FindOpenWaterPoint(float worldX, float worldY, float waterZ, int32 &i)
{
	for (i = 0; i <= 8; i++)
	{
		for (int32 j = 0; j <= 8; j++)
		{
			CVector worldPos = CVector(worldX + i * (SMALL_SECTOR_SIZE / 8), worldY + j * (SMALL_SECTOR_SIZE / 8), waterZ);

			if (IsWaterPointBlocked(worldPos))
				continue;

			// at least one point in the tile wasn't blocked, so don't remove water
			i = 1000;
			break;
		}
	}
}
#endif

#ifndef MASTER
void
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
			FindOpenWaterPoint(worldX, worldY, ms_aWaterZs[aWaterFineBlockList[x][y]], i);

			if (i < 1000)
				aWaterFineBlockList[x][y] = NO_WATER;
		}
	}
}
#endif

#ifndef MASTER
void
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
