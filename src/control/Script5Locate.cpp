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
IsStoppedLocatePlayerCommand(int32 command)
{
	switch (command) {
	case COMMAND_LOCATE_STOPPED_PLAYER_ANY_MEANS_2D:
	case COMMAND_LOCATE_STOPPED_PLAYER_ANY_MEANS_3D:
	case COMMAND_LOCATE_STOPPED_PLAYER_IN_CAR_2D:
	case COMMAND_LOCATE_STOPPED_PLAYER_IN_CAR_3D:
	case COMMAND_LOCATE_STOPPED_PLAYER_ON_FOOT_2D:
	case COMMAND_LOCATE_STOPPED_PLAYER_ON_FOOT_3D:
		return true;
	default:
		return false;
	}
}

static const ValueRow<int32, bool> CommandsIn3D[] = {
	{ COMMAND_LOCATE_PLAYER_ANY_MEANS_3D, true },
	{ COMMAND_LOCATE_PLAYER_ON_FOOT_3D, true },
	{ COMMAND_LOCATE_PLAYER_IN_CAR_3D, true },
	{ COMMAND_LOCATE_STOPPED_PLAYER_ANY_MEANS_3D, true },
	{ COMMAND_LOCATE_STOPPED_PLAYER_ON_FOOT_3D, true },
	{ COMMAND_LOCATE_STOPPED_PLAYER_IN_CAR_3D, true },
};

static bool
Is3DLocatePlayerCommand(int32 command)
{
	return FindValue<int32, bool>(CommandsIn3D, command, false);
}

static void
FailIfPlayerHasNotStopped(int32 command, CPlayerInfo* pPlayerInfo, bool &result, bool &decided)
{
	if (IsStoppedLocatePlayerCommand(command)) {
		if (!CTheScripts::IsPlayerStopped(pPlayerInfo)) {
			result = false;
			decided = true;
		}
	}
}

struct AreaForPlayer
{
	float X;
	float Y;
	float dX;
	float dY;
};

static bool
IsWithinRectangle(const CVector &pos, const AreaForPlayer &area)
{
	return area.X - area.dX <= pos.x &&
		area.X + area.dX >= pos.x &&
		area.Y - area.dY <= pos.y &&
		area.Y + area.dY >= pos.y;
}

static bool
IsWithinHeight(const CVector &pos, const float &Z, const float &dZ)
{
	return Z - dZ <= pos.z &&
		Z + dZ >= pos.z;
}

static void
CollectAreaParameters(CRunningScript *script, uint32 *pIp, bool b3D)
{
	script->CollectParameters(pIp, b3D ? 8 : 6);
}

static void
DrawDebugArea(bool b3D, const AreaForPlayer &area, const float &Z, const float &dZ)
{
	if (CTheScripts::DbgFlag) {
		if (b3D)
			CTheScripts::DrawDebugCube({ area.X - area.dX, area.Y - area.dY, Z - dZ, area.X + area.dX, area.Y + area.dY, Z + dZ });
		else
			CTheScripts::DrawDebugSquare(area.X - area.dX, area.Y - area.dY, area.X + area.dX, area.Y + area.dY);
	}
}

void CRunningScript::LocatePlayerCommand(int32 command, uint32* pIp)
{
	bool b3D, result, debug, decided = false;
	float X, Y, Z, dX, dY, dZ;
	b3D = Is3DLocatePlayerCommand(command);
	CollectAreaParameters(this, pIp, b3D);
	CPlayerInfo* pPlayerInfo = &CWorld::Players[ScriptParams[0]];
	FailIfPlayerHasNotStopped(command, pPlayerInfo, result, decided);
	X = *(float*)&ScriptParams[1];
	Y = *(float*)&ScriptParams[2];
	if (b3D) {
		Z = *(float*)&ScriptParams[3];
		dX = *(float*)&ScriptParams[4];
		dY = *(float*)&ScriptParams[5];
		dZ = *(float*)&ScriptParams[6];
		debug = ScriptParams[7];
	} else {
		dX = *(float*)&ScriptParams[3];
		dY = *(float*)&ScriptParams[4];
		debug = ScriptParams[5];
	}
	if (!decided) {
		CVector pos = pPlayerInfo->GetPos();
		result = false;
		bool in_area;
		if (b3D) {
			in_area = IsWithinRectangle(pos, { X, Y, dX, dY }) &&
				IsWithinHeight(pos, Z, dZ);
		} else {
			in_area = IsWithinRectangle(pos, { X, Y, dX, dY });
		}
		if (in_area) {
			JudgeLocatePlayerCommand(command, pPlayerInfo, result);
		}
	}
	UpdateCompareFlag(result);
	if (debug)
		CTheScripts::HighlightImportantArea((uintptr)this + m_nIp, { X - dX, Y - dY, X + dX, Y + dY }, b3D ? Z : MAP_Z_LOW_LIMIT);
	DrawDebugArea(b3D, { X, Y, dX, dY }, Z, dZ);
}

#if GTA_VERSION > GTA3_PS2_160
#endif

#if GTA_VERSION > GTA3_PS2_160
#endif
