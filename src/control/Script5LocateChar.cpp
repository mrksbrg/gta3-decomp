#include "common.h"

#include "Script.h"
#include "ScriptCommands.h"
#include "BulletInfo.h"
#include "Pools.h"
#include "World.h"
#include "main.h"
#include "Script5LocateJudge.h"
#include "ValueTable.h"

static bool
IsStoppedLocateCharCommand(int32 command)
{
	switch (command) {
	case COMMAND_LOCATE_STOPPED_CHAR_ANY_MEANS_2D:
	case COMMAND_LOCATE_STOPPED_CHAR_ANY_MEANS_3D:
	case COMMAND_LOCATE_STOPPED_CHAR_IN_CAR_2D:
	case COMMAND_LOCATE_STOPPED_CHAR_IN_CAR_3D:
	case COMMAND_LOCATE_STOPPED_CHAR_ON_FOOT_2D:
	case COMMAND_LOCATE_STOPPED_CHAR_ON_FOOT_3D:
		return true;
	default:
		return false;
	}
}

static const ValueRow<int32, bool> CommandsIn3D[] = {
	{ COMMAND_LOCATE_CHAR_ANY_MEANS_3D, true },
	{ COMMAND_LOCATE_CHAR_ON_FOOT_3D, true },
	{ COMMAND_LOCATE_CHAR_IN_CAR_3D, true },
	{ COMMAND_LOCATE_STOPPED_CHAR_ANY_MEANS_3D, true },
	{ COMMAND_LOCATE_STOPPED_CHAR_ON_FOOT_3D, true },
	{ COMMAND_LOCATE_STOPPED_CHAR_IN_CAR_3D, true },
};

static bool
Is3DLocateCharCommand(int32 command)
{
	return FindValue<int32, bool>(CommandsIn3D, command, false);
}

static void
DecideByStoppedPed(CPed* pPed, bool& result, bool& decided)
{
	if (!CTheScripts::IsPedStopped(pPed)) {
		result = false;
		decided = true;
	}
}

struct AreaForChar
{
	float X;
	float Y;
	float dX;
	float dY;
};

static bool
IsWithinRectangle(const CVector &pos, const AreaForChar &area)
{
	return area.X - area.dX <= pos.x &&
		area.X + area.dX >= pos.x &&
		area.Y - area.dY <= pos.y &&
		area.Y + area.dY >= pos.y;
}

static CVector
GetPositionOfPed(CPed *pPed)
{
	return pPed->bInVehicle ? pPed->m_pMyVehicle->GetPosition() : pPed->GetPosition();
}

static bool
IsWithinHeight(const CVector &pos, const float &Z, const float &dZ)
{
	return Z - dZ <= pos.z &&
		Z + dZ >= pos.z;
}

static void
JudgeIfInArea(bool in_area, int32 command, CPed *pPed, bool &result)
{
	if (in_area)
		JudgeLocateCharCommand(command, pPed, result);
}

static void
CollectAreaParameters(CRunningScript *script, uint32 *pIp, bool b3D)
{
	script->CollectParameters(pIp, b3D ? 8 : 6);
}

static void
DrawDebugArea(bool b3D, const AreaForChar &area, const float &Z, const float &dZ)
{
	if (CTheScripts::DbgFlag) {
		if (b3D)
			CTheScripts::DrawDebugCube({ area.X - area.dX, area.Y - area.dY, Z - dZ, area.X + area.dX, area.Y + area.dY, Z + dZ });
		else
			CTheScripts::DrawDebugSquare(area.X - area.dX, area.Y - area.dY, area.X + area.dX, area.Y + area.dY);
	}
}

void CRunningScript::LocateCharCommand(int32 command, uint32* pIp)
{
	bool b3D, result, debug, decided = false;
	float X, Y, Z, dX, dY, dZ;
	b3D = Is3DLocateCharCommand(command);
	CollectAreaParameters(this, pIp, b3D);
	CPed* pPed = CPools::GetPedPool()->GetAt(ScriptParams[0]);
	script_assert(pPed);
	CVector pos = GetPositionOfPed(pPed);
	if (IsStoppedLocateCharCommand(command)) {
		DecideByStoppedPed(pPed, result, decided);
	}
	X = *(float*)&ScriptParams[1];
	Y = *(float*)&ScriptParams[2];
	if (b3D) {
		Z = *(float*)&ScriptParams[3];
		dX = *(float*)&ScriptParams[4];
		dY = *(float*)&ScriptParams[5];
		dZ = *(float*)&ScriptParams[6];
		debug = ScriptParams[7];
	}
	else {
		dX = *(float*)&ScriptParams[3];
		dY = *(float*)&ScriptParams[4];
		debug = ScriptParams[5];
	}
	if (!decided) {
		result = false;
		bool in_area;
		if (b3D) {
			in_area = IsWithinRectangle(pos, { X, Y, dX, dY }) &&
				IsWithinHeight(pos, Z, dZ);
		}
		else {
			in_area = IsWithinRectangle(pos, { X, Y, dX, dY });
		}
		JudgeIfInArea(in_area, command, pPed, result);
	}
	UpdateCompareFlag(result);
	if (debug)
		CTheScripts::HighlightImportantArea((uintptr)this + m_nIp, { X - dX, Y - dY, X + dX, Y + dY }, b3D ? Z : MAP_Z_LOW_LIMIT);
	DrawDebugArea(b3D, { X, Y, dX, dY }, Z, dZ);
}

