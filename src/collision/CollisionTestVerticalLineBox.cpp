#include "common.h"
#include "VuVector.h"
#include "main.h"
#include "Lists.h"
#include "Game.h"
#include "Zones.h"
#include "General.h"
#include "ZoneCull.h"
#include "World.h"
#include "Entity.h"
#include "Train.h"
#include "Streaming.h"
#include "Pad.h"
#include "DMAudio.h"
#include "Population.h"
#include "FileLoader.h"
#include "Replay.h"
#include "CutsceneMgr.h"
#include "RenderBuffer.h"
#include "SurfaceTable.h"
#include "Lines.h"
#include "Collision.h"
#include "Frontend.h"

static bool
IsVerticalLineBesideBox(const CColLine &line, const CColBox &box)
{
	if(line.p0.x <= box.min.x) return true;
	if(line.p0.y <= box.min.y) return true;
	if(line.p0.x >= box.max.x) return true;
	if(line.p0.y >= box.max.y) return true;
	return false;
}

static bool
IsBetweenTopAndBottom(float low, float high, const CColBox &box)
{
	if(low > box.max.z) return false;
	if(high < box.min.z) return false;
	return true;
}

bool
CCollision::TestVerticalLineBox(const CColLine &line, const CColBox &box)
{
	if(IsVerticalLineBesideBox(line, box))
		return false;
	if(line.p0.z < line.p1.z){
		return IsBetweenTopAndBottom(line.p0.z, line.p1.z, box);
	}else{
		return IsBetweenTopAndBottom(line.p1.z, line.p0.z, box);
	}
}
