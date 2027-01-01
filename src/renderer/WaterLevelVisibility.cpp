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

#ifndef MASTER
static bool
IsInsideWorld(const CVector &lineEnd)
{
	return (lineEnd.x > WORLD_MIN_X && lineEnd.x < WORLD_MAX_X) && (lineEnd.y > WORLD_MIN_Y && lineEnd.y < WORLD_MAX_Y);
}
#endif

#ifndef MASTER
static bool
IsHiddenTowards(const CVector &worldPos, const RwV2d &offset)
{
	CEntity *entity;
	CColPoint col;
	CVector lineStart, lineEnd;

	lineStart = worldPos;
	lineEnd = worldPos;

	lineEnd.x += offset.x;
	lineEnd.y += offset.y;
	lineEnd.z += 100.0f;

	if (!IsInsideWorld(lineEnd))
		return true;
	if (!CWorld::ProcessLineOfSight(lineStart, lineEnd, col, entity, true, false, false, false, true, false))
	{
		lineStart.x += 0.4f;
		lineStart.y += 0.4f;
		lineEnd.x += 0.4f;
		lineEnd.y += 0.4f;

		if (!CWorld::ProcessLineOfSight(lineStart, lineEnd, col, entity, true, false, false, false, true, false))
		{
			return false;
		}
	}

	return true;
}
#endif

#ifndef MASTER
static bool
IsCoveredFromAbove(const CVector &worldPos)
{
	CEntity *entity;
	CColPoint col;
	CVector lineStart;

	lineStart = worldPos;

	if (!CWorld::ProcessVerticalLine(lineStart, lineStart.z + 100.0f, col, entity, true, false, false, false, true, false, nil))
	{
		lineStart.x += 0.4f;
		lineStart.y += 0.4f;

		if (!CWorld::ProcessVerticalLine(lineStart, lineStart.z + 100.0f, col, entity, true, false, false, false, true, false, nil))
		{
			return false;
		}
	}

	return true;
}
#endif

#ifndef MASTER
bool
CWaterLevel::TestVisibilityForFineWaterBlocks(const CVector &worldPos)
{
	static RwV2d tab[] =
	{
		{ 50.0f, 50.0f },
		{ -50.0f, 50.0f },
		{ -50.0f, -50.0f },
		{ 50.0f, -50.0f },
		{ 50.0f, 0.0f },
		{ -50.0f, 0.0f },
		{ 0.0f, -50.0f },
		{ 0.0f, 50.0f },
	};

	if (!IsCoveredFromAbove(worldPos))
		return false;

	for (int32 i = 0; i < ARRAY_SIZE(tab); i++)
	{
		if (!IsHiddenTowards(worldPos, tab[i]))
			return false;
	}

	return true;
}
#endif
