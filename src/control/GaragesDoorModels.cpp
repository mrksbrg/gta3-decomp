#include "common.h"

#include "Garages.h"
#include "main.h"
#include "ModelIndices.h"
#include "Replay.h"
#include "Vehicle.h"
#include "World.h"

float CGarages::FindDoorHeightForMI(int32 mi)
{
	return CModelInfo::GetColModel(mi)->boundingBox.max.z - CModelInfo::GetColModel(mi)->boundingBox.min.z - 0.1f;
}

static bool
IsCrusherPart(uint32 id)
{
	return id == MI_CRUSHERBODY ||
		id == MI_CRUSHERLID;
}

static bool
IsTowerGarageDoor(uint32 id)
{
	return IsOneOf(id, MI_GARAGEDOOR25, MI_GARAGEDOOR26, MI_GARAGEDOOR27);
}

static bool
IsCompoundDoor(uint32 id)
{
	return IsOneOf(id, MI_GARAGEDOOR14, MI_GARAGEDOOR15, MI_GARAGEDOOR16, MI_GARAGEDOOR17, MI_GARAGEDOOR18);
}

bool
CGarages::IsModelIndexADoor(uint32 id)
{
	return IsOneOf(id, MI_GARAGEDOOR1, MI_GARAGEDOOR2, MI_GARAGEDOOR3, MI_GARAGEDOOR4, MI_GARAGEDOOR5, MI_GARAGEDOOR6, MI_GARAGEDOOR7, MI_GARAGEDOOR9, MI_GARAGEDOOR10, MI_GARAGEDOOR11, MI_GARAGEDOOR12, MI_GARAGEDOOR13) ||
		IsCompoundDoor(id) ||
		IsOneOf(id, MI_GARAGEDOOR19, MI_GARAGEDOOR20, MI_GARAGEDOOR21, MI_GARAGEDOOR22, MI_GARAGEDOOR23, MI_GARAGEDOOR24) ||
		IsTowerGarageDoor(id) ||
		IsOneOf(id, MI_GARAGEDOOR28, MI_GARAGEDOOR29, MI_GARAGEDOOR30, MI_GARAGEDOOR31, MI_GARAGEDOOR32) ||
		IsCrusherPart(id);
}
