#include "common.h"
#include "Replay.h"
#include "WaterLevel.h"

#define OBJECT_REPOSITION_OFFSET_Z 2.0f

float
CWorld::FindGroundZForCoord(float x, float y)
{
	CColPoint point;
	CEntity *ent;
	if(ProcessVerticalLine(CVector(x, y, 1000.0f), -1000.0f, { &point, &ent, true, false, false, false, true, false },
	                       nil))
		return point.point.z;
	else
		return 20.0f;
}

static void
SetFound(bool *found, bool value)
{
	if(found) *found = value;
}

static bool
HitsBuilding(const CVector &start, float toZ, CColPoint &point)
{
	CEntity *ent;
	return CWorld::ProcessVerticalLine(start, toZ, { &point, &ent, true, false, false, false, false, false }, nil);
}

float
CWorld::FindGroundZFor3DCoord(float x, float y, float z, bool *found)
{
	CColPoint point;
	if(HitsBuilding(CVector(x, y, z), -1000.0f, point)) {
		SetFound(found, true);
		return point.point.z;
	} else {
		SetFound(found, false);
		return 0.0f;
	}
}

static void
ReportNoMapBelow(bool *found, float x, float y, float z)
{
	if(found == nil)
		printf("THERE IS NO MAP BELOW THE FOLLOWING COORS:%f %f %f. (FindGroundZFor3DCoord)\n", x, y,
		       z);
	SetFound(found, false);
}

float
CWorld::FindRoofZFor3DCoord(float x, float y, float z, bool *found)
{
	CColPoint point;
	CEntity *ent;
	if(ProcessVerticalLine(CVector(x, y, z), 1000.0f, { &point, &ent, true, false, false, false, true, false }, nil)) {
		SetFound(found, true);
		return point.point.z;
	} else {
		ReportNoMapBelow(found, x, y, z);
		return 20.0f;
	}
}

void
CWorld::RepositionCertainDynamicObjects()
{
	int32 i = CPools::GetDummyPool()->GetSize();
	while(--i >= 0) {
		CDummy *dummy = CPools::GetDummyPool()->GetSlot(i);
		if(dummy) { RepositionOneObject(dummy); }
	}
}

static bool
IsPavementFurniture(int16 modelId)
{
	return modelId == MI_PARKINGMETER ||
		modelId == MI_PHONEBOOTH1 ||
		modelId == MI_WASTEBIN ||
		modelId == MI_BIN ||
		modelId == MI_POSTBOX1 ||
		modelId == MI_NEWSSTAND;
}

static bool
IsRoadworkObject(int16 modelId)
{
	return modelId == MI_TRAFFICCONE ||
		modelId == MI_DUMP1 ||
		modelId == MI_ROADWORKBARRIER1;
}

static bool
IsSign(int16 modelId)
{
	return modelId == MI_BUSSIGN1 ||
		modelId == MI_NOPARKINGSIGN1 ||
		modelId == MI_PHONESIGN ||
		modelId == MI_TAXISIGN;
}

static bool
IsStall(int16 modelId)
{
	return modelId == MI_FISHSTALL01 ||
		modelId == MI_FISHSTALL02 ||
		modelId == MI_FISHSTALL03 ||
		modelId == MI_FISHSTALL04 ||
		modelId == MI_BAGELSTAND2;
}

static bool
IsKerbObject(int16 modelId)
{
	return modelId == MI_FIRE_HYDRANT || modelId == MI_BOLLARDLIGHT;
}

static bool
IsStreetObject(int16 modelId)
{
	return IsStreetLight(modelId) || IsTreeModel(modelId) || IsPavementFurniture(modelId) ||
		IsRoadworkObject(modelId) || IsSign(modelId) || IsStall(modelId) ||
		IsKerbObject(modelId) || modelId == MI_PARKTABLE;
}

void
CWorld::RepositionOneObject(CEntity *pEntity)
{
	int16 modelId = pEntity->GetModelIndex();
	if (IsStreetObject(modelId)) {
		CVector &position = pEntity->GetMatrix().GetPosition();
		float fBoundingBoxMinZ = pEntity->GetColModel()->boundingBox.min.z;
		position.z = FindGroundZFor3DCoord(position.x, position.y,
		                                           position.z + OBJECT_REPOSITION_OFFSET_Z, nil) -
		             fBoundingBoxMinZ;
		pEntity->GetMatrix().UpdateRW();
		pEntity->UpdateRwFrame();
	} else if(modelId == MI_BUOY) {
		float fWaterLevel = 0.0f;
		bool bFound = true;
		const CVector &position = pEntity->GetPosition();
		float fGroundZ = FindGroundZFor3DCoord(position.x, position.y,
		                                               position.z + OBJECT_REPOSITION_OFFSET_Z, &bFound);
		if(CWaterLevel::GetWaterLevelNoWaves(position.x, position.y, position.z + OBJECT_REPOSITION_OFFSET_Z,
		                                     &fWaterLevel)) {
			if(!bFound || fWaterLevel > fGroundZ) {
				CColModel *pColModel = pEntity->GetColModel();
				float fHeight = pColModel->boundingBox.max.z - pColModel->boundingBox.min.z;
				pEntity->GetMatrix().GetPosition().z = 0.2f * fHeight + fWaterLevel - 0.5f * fHeight;
			}
		}
	}
}
