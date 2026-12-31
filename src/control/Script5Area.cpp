#include "common.h"

#include "Script.h"
#include "ScriptCommands.h"
#include "General.h"
#include "Pools.h"
#include "Shadows.h"
#include "World.h"
#include "main.h"
#include "Script5AreaChecks.h"

static void
SwapIfReversed(float &inf, float &sup)
{
	if (inf > sup) {
		float tmp = inf;
		inf = sup;
		sup = tmp;
	}
}

static bool
IsWithinArea2D(const CVector &pos, const CVector2D &inf, const CVector2D &sup)
{
	return inf.x <= pos.x &&
		sup.x >= pos.x &&
		inf.y <= pos.y &&
		sup.y >= pos.y;
}

static void
SwapHeightsIfReversed(float &infZ, float &supZ)
{
	if (infZ > supZ) {
		infZ = *(float*)&ScriptParams[6];
		supZ = *(float*)&ScriptParams[3];
	}
}

static bool
IsWithinHeight(const CVector &pos, const float &infZ, const float &supZ)
{
	return infZ <= pos.z &&
		supZ >= pos.z;
}

struct CheckedCarArea
{
	bool b3D;
	bool debug;
	float infX;
	float infY;
	float supX;
	float supY;
};

static void
ShowCheckedArea(uintptr id, const CheckedCarArea &area, const float &infZ, const float &supZ)
{
	if (area.debug)
		CTheScripts::HighlightImportantArea(id, { area.infX, area.infY, area.supX, area.supY }, area.b3D ? (infZ + supZ) / 2 : MAP_Z_LOW_LIMIT);
	if (!CTheScripts::DbgFlag)
		return;
	if (area.b3D)
		CTheScripts::DrawDebugCube({ area.infX, area.infY, infZ, area.supX, area.supY, supZ });
	else
		CTheScripts::DrawDebugSquare(area.infX, area.infY, area.supX, area.supY);
}

void CRunningScript::CarInAreaCheckCommand(int32 command, uint32* pIp)
{
	bool b3D, result, debug, decided = false;
	float infX, infY, infZ, supX, supY, supZ;
	CheckIfCarInAreaIs3D(command, b3D);
	CollectParameters(pIp, b3D ? 8 : 6);
	CVehicle* pVehicle = CPools::GetVehiclePool()->GetAt(ScriptParams[0]);
	script_assert(pVehicle);
	CVector pos = pVehicle->GetPosition();
	RequireCarToStop(command, pVehicle, result, decided);
	infX = *(float*)&ScriptParams[1];
	infY = *(float*)&ScriptParams[2];
	if (b3D) {
		infZ = *(float*)&ScriptParams[3];
		supX = *(float*)&ScriptParams[4];
		supY = *(float*)&ScriptParams[5];
		supZ = *(float*)&ScriptParams[6];
		SwapHeightsIfReversed(infZ, supZ);
		debug = ScriptParams[7];
	}
	else {
		supX = *(float*)&ScriptParams[3];
		supY = *(float*)&ScriptParams[4];
		debug = ScriptParams[5];
	}
	SwapIfReversed(infX, supX);
	SwapIfReversed(infY, supY);
	if (!decided) {
		result = false;
		bool in_area;
		if (b3D) {
			in_area = IsWithinArea2D(pos, CVector2D(infX, infY), CVector2D(supX, supY)) &&
				IsWithinHeight(pos, infZ, supZ);
		}
		else {
			in_area = IsWithinArea2D(pos, CVector2D(infX, infY), CVector2D(supX, supY));
		}
		if (in_area) {
			JudgeCarInAreaCommand(command, result);
		}
	}
	UpdateCompareFlag(result);
	ShowCheckedArea((uintptr)this + m_nIp, { b3D, debug, infX, infY, supX, supY }, infZ, supZ);
}

void CTheScripts::HighlightImportantArea(uint32 id, const CAreaCorners &corners, float z)
{
	float infX, infY, supX, supY;
	if (corners.x1 < corners.x2) {
		infX = corners.x1;
		supX = corners.x2;
	} else {
		infX = corners.x2;
		supX = corners.x1;
	}
	if (corners.y1 < corners.y2) {
		infY = corners.y1;
		supY = corners.y2;
	}
	else {
		infY = corners.y2;
		supY = corners.y1;
	}
	CVector center;
	center.x = (infX + supX) / 2;
	center.y = (infY + supY) / 2;
	center.z = (z <= MAP_Z_LOW_LIMIT) ? CWorld::FindGroundZForCoord(center.x, center.y) : z;
	CShadows::RenderIndicatorShadow(id, &center, { 2, gpGoalTex, supX - center.x, 0.0f, 0.0f, center.y - supY, 0 });
}

void CTheScripts::HighlightImportantAngledArea(uint32 id, const CAngledAreaCorners &corners, float z)
{
	float infX, infY, supX, supY, X, Y;
	X = (corners.x1 + corners.x2) / 2;
	Y = (corners.y1 + corners.y2) / 2;
	supX = infX = X;
	supY = infY = Y;
	X = (corners.x2 + corners.x3) / 2;
	Y = (corners.y2 + corners.y3) / 2;
	infX = Min(infX, X);
	supX = Max(supX, X);
	infY = Min(infY, Y);
	supY = Max(supY, Y);
	X = (corners.x3 + corners.x4) / 2;
	Y = (corners.y3 + corners.y4) / 2;
	infX = Min(infX, X);
	supX = Max(supX, X);
	infY = Min(infY, Y);
	supY = Max(supY, Y);
	X = (corners.x4 + corners.x1) / 2;
	Y = (corners.y4 + corners.y1) / 2;
	infX = Min(infX, X);
	supX = Max(supX, X);
	infY = Min(infY, Y);
	supY = Max(supY, Y);
	CVector center;
	center.x = (infX + supX) / 2;
	center.y = (infY + supY) / 2;
	center.z = (z <= MAP_Z_LOW_LIMIT) ? CWorld::FindGroundZForCoord(center.x, center.y) : z;
	CShadows::RenderIndicatorShadow(id, &center, { 2, gpGoalTex, supX - center.x, 0.0f, 0.0f, center.y - supY, 0 });
}
