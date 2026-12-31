#include "common.h"

#include "Script.h"
#include "ScriptCommands.h"
#include "BulletInfo.h"
#include "Pools.h"
#include "World.h"
#include "main.h"
#include "Script5LocateJudge.h"

static bool
Is3DLocateCharCharCommand(int32 command)
{
	bool b3D;
	switch (command) {
	case COMMAND_LOCATE_CHAR_ANY_MEANS_CHAR_3D:
	case COMMAND_LOCATE_CHAR_ON_FOOT_CHAR_3D:
	case COMMAND_LOCATE_CHAR_IN_CAR_CHAR_3D:
		b3D = true;
		break;
	default:
		b3D = false;
		break;
	}
	return b3D;
}

static void
DecideCharCharByVehicle(int32 command, CPed *pPed, bool &result)
{
	switch (command) {
	case COMMAND_LOCATE_CHAR_ANY_MEANS_CHAR_2D:
	case COMMAND_LOCATE_CHAR_ANY_MEANS_CHAR_3D:
		result = true;
		break;
	case COMMAND_LOCATE_CHAR_ON_FOOT_CHAR_2D:
	case COMMAND_LOCATE_CHAR_ON_FOOT_CHAR_3D:
		result = !pPed->bInVehicle;
		break;
	case COMMAND_LOCATE_CHAR_IN_CAR_CHAR_2D:
	case COMMAND_LOCATE_CHAR_IN_CAR_CHAR_3D:
		result = pPed->bInVehicle;
		break;
	default:
		script_assert(false);
		break;
	}
}

static void
ReadHeightAndDebug(bool b3D, float &dZ, bool &debug)
{
	if (b3D) {
		dZ = *(float*)&ScriptParams[4];
		debug = ScriptParams[5];
	}
	else {
		debug = ScriptParams[4];
	}
}

struct AreaBetweenChars
{
	float X;
	float Y;
	float dX;
	float dY;
};

static bool
IsWithinRectangle(const CVector &pos, const AreaBetweenChars &area)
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

static CVector
GetPositionOfPed(CPed *pPed)
{
	return pPed->bInVehicle ? pPed->m_pMyVehicle->GetPosition() : pPed->GetPosition();
}

static void
JudgeIfInArea(bool in_area, int32 command, CPed *pPed, bool &result)
{
	if (in_area)
		DecideCharCharByVehicle(command, pPed, result);
}

static float
GetHeightToHighlight(bool b3D, const float &Z)
{
	return b3D ? Z : MAP_Z_LOW_LIMIT;
}

void CRunningScript::LocateCharCharCommand(int32 command, uint32* pIp)
{
	bool b3D, result, debug;
	float X, Y, Z, dX, dY, dZ;
	b3D = Is3DLocateCharCharCommand(command);
	CollectParameters(pIp, b3D ? 6 : 5);
	CPed* pPed = CPools::GetPedPool()->GetAt(ScriptParams[0]);
	script_assert(pPed);
	CPed* pTarget = CPools::GetPedPool()->GetAt(ScriptParams[1]);
	script_assert(pTarget);
	CVector pos = GetPositionOfPed(pPed);
	if (pTarget->bInVehicle) {
		X = pTarget->m_pMyVehicle->GetPosition().x;
		Y = pTarget->m_pMyVehicle->GetPosition().y;
		Z = pTarget->m_pMyVehicle->GetPosition().z;
	}
	else {
		X = pTarget->GetPosition().x;
		Y = pTarget->GetPosition().y;
		Z = pTarget->GetPosition().z;
	}
	dX = *(float*)&ScriptParams[2];
	dY = *(float*)&ScriptParams[3];
	ReadHeightAndDebug(b3D, dZ, debug);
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
	UpdateCompareFlag(result);
	if (debug)
#ifdef FIX_BUGS
		CTheScripts::HighlightImportantArea((uintptr)this + m_nIp, { X - dX, Y - dY, X + dX, Y + dY }, GetHeightToHighlight(b3D, Z));
#else
		CTheScripts::HighlightImportantArea((uintptr)this + m_nIp, { X - dX, Y - dY, X + dX, Y + dX }, GetHeightToHighlight(b3D, Z));
#endif
	if (!CTheScripts::DbgFlag)
		return;
	if (b3D)
		CTheScripts::DrawDebugCube({ X - dX, Y - dY, Z - dZ, X + dX, Y + dY, Z + dZ });
	else
		CTheScripts::DrawDebugSquare(X - dX, Y - dY, X + dX, Y + dY);
}
