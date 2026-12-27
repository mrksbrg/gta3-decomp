#include "common.h"

#include "General.h"
#include "Building.h"
#include "Treadable.h"
#include "Train.h"
#include "Pools.h"
#include "Timer.h"
#include "Camera.h"
#include "World.h"
#include "FileMgr.h"
#include "ZoneCull.h"
#include "Zones.h"

#include "Debug.h"
#include "Renderer.h"

void
CCullZones::AddCullZone(CVector const &position, const CZoneBox &box, uint16 flag, int16 wantedLevel)
{
	CCullZone *cull;
	CAttributeZone *attrib;

	CVector v;
	if((flag & ATTRZONE_NOTCULLZONE) == 0){
		cull = &aZones[NumCullZones++];
		v = position;
		// reposition start point to the start/end of the
		// alley next to the big building in the industrial district.
		// probably isn't analyzed correctly otherwise?s
		if((v-CVector(1032.14f, -624.255f, 24.93f)).Magnitude() < 1.0f)
			v = CVector(1061.7f, -613.0f, 19.0f);
		if((v-CVector(1029.48f, -495.757f, 21.98f)).Magnitude() < 1.0f)
			v = CVector(1061.4f, -506.0f, 18.5f);
		cull->position.x = Clamp(v.x, box.minx, box.maxx);
		cull->position.y = Clamp(v.y, box.miny, box.maxy);
		cull->position.z = Clamp(v.z, box.minz, box.maxz);
		cull->minx = box.minx;
		cull->maxx = box.maxx;
		cull->miny = box.miny;
		cull->maxy = box.maxy;
		cull->minz = box.minz;
		cull->maxz = box.maxz;
		cull->m_groupIndexCount[0] = 0;
		cull->m_groupIndexCount[1] = 0;
		cull->m_groupIndexCount[2] = 0;
		cull->m_indexStart = 0;
	}
	if(flag & ~ATTRZONE_NOTCULLZONE){
		attrib = &aAttributeZones[NumAttributeZones++];
		attrib->minx = box.minx;
		attrib->maxx = box.maxx;
		attrib->miny = box.miny;
		attrib->maxy = box.maxy;
		attrib->minz = box.minz;
		attrib->maxz = box.maxz;
		attrib->attributes = flag;
		attrib->wantedLevel = wantedLevel;
	}
}
