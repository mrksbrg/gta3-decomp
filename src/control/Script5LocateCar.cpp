#include "common.h"

#include "Script.h"
#include "ScriptCommands.h"
#include "BulletInfo.h"
#include "Pools.h"
#include "World.h"
#include "main.h"
#include "Script5LocateJudge.h"

#if GTA_VERSION > GTA3_PS2_160
static bool
Is3DLocateSniperBulletCommand(int32 command)
{
	bool b3D;
	switch (command) {
	case COMMAND_LOCATE_SNIPER_BULLET_3D:
		b3D = true;
		break;
	default:
		b3D = false;
		break;
	}
	return b3D;
}
#endif

#if GTA_VERSION > GTA3_PS2_160
static float
GetHeightToHighlight(bool b3D, const float &Z)
{
	return b3D ? Z : MAP_Z_LOW_LIMIT;
}

void CRunningScript::LocateSniperBulletCommand(int32 command, uint32* pIp)
{
	bool b3D, result, debug;
	float X, Y, Z, dX, dY, dZ;
	b3D = Is3DLocateSniperBulletCommand(command);
	CollectParameters(pIp, b3D ? 7 : 5);
	X = *(float*)&ScriptParams[0];
	Y = *(float*)&ScriptParams[1];
	if (b3D) {
		Z = *(float*)&ScriptParams[2];
		dX = *(float*)&ScriptParams[3];
		dY = *(float*)&ScriptParams[4];
		dZ = *(float*)&ScriptParams[5];
		debug = ScriptParams[6];
	}
	else {
		dX = *(float*)&ScriptParams[2];
		dY = *(float*)&ScriptParams[3];
		debug = ScriptParams[4];
	}
	result = CBulletInfo::TestForSniperBullet({ X - dX, X + dX, Y - dY, Y + dY, b3D ? Z - dZ : -1000.0f, b3D ? Z + dZ : 1000.0f });
	UpdateCompareFlag(result);
	if (debug)
		CTheScripts::HighlightImportantArea((uintptr)this + m_nIp, { X - dX, Y - dY, X + dX, Y + dY }, GetHeightToHighlight(b3D, Z));
	if (CTheScripts::DbgFlag) {
		if (b3D)
			CTheScripts::DrawDebugCube({ X - dX, Y - dY, Z - dZ, X + dX, Y + dY, Z + dZ });
		else
			CTheScripts::DrawDebugSquare(X - dX, Y - dY, X + dX, Y + dY);
	}
}
#endif
