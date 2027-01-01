#include "common.h"

#include "Script.h"
#include "ScriptCommands.h"
#include "Pools.h"
#include "World.h"
#include "main.h"

#ifdef GTA_SCRIPT_COLLECTIVE
static void
ForgetCollectiveMember(int i)
{
	CTheScripts::CollectiveArray[i].colIndex = -1;
	CTheScripts::CollectiveArray[i].pedIndex = 0;
}
#endif

#ifdef GTA_SCRIPT_COLLECTIVE
static CVector
GetPositionOfMember(CPed* pPed)
{
	return pPed->bInVehicle ? pPed->m_pMyVehicle->GetPosition() : pPed->GetPosition();
}
#endif

#ifdef GTA_SCRIPT_COLLECTIVE
static bool
IsWithinDistance2D(const CVector &pos, const CVector2D &centre, const CVector2D &distance)
{
	return centre.x - distance.x <= pos.x &&
		centre.x + distance.x >= pos.x &&
		centre.y - distance.y <= pos.y &&
		centre.y + distance.y >= pos.y;
}
#endif

#ifdef GTA_SCRIPT_COLLECTIVE
static bool
Is3DLocateCollectiveCharCommand(int32 command)
{
	bool b3D;
	switch (command) {
	case COMMAND_LOCATE_COLL_ANY_MEANS_CHAR_2D:
	case COMMAND_LOCATE_COLL_ON_FOOT_CHAR_2D:
	case COMMAND_LOCATE_COLL_IN_CAR_CHAR_2D:
		b3D = false;
		break;
	default:
		b3D = true;
		break;
	}
	return b3D;
}
#endif

#ifdef GTA_SCRIPT_COLLECTIVE
// What the last parameters are read into; the height is there for 3D commands only
struct tHeightAndDebugNearChar
{
	bool b3D;
	float *dZ;
	bool *debug;
};

static void
ReadHeightAndDebug(const tHeightAndDebugNearChar &read)
{
	if (read.b3D) {
		*read.dZ = *(float*)&ScriptParams[4];
		*read.debug = ScriptParams[5];
	}
	else {
		*read.debug = ScriptParams[4];
	}
}
#endif

#ifdef GTA_SCRIPT_COLLECTIVE
static void
DecideByVehicleNearChar(CPed* pPed, int32 command, bool &result)
{
	switch (command) {
	case COMMAND_LOCATE_COLL_ANY_MEANS_CHAR_2D:
		result = true;
		break;
	case COMMAND_LOCATE_COLL_ON_FOOT_CHAR_2D:
		result = !pPed->bInVehicle;
		break;
	case COMMAND_LOCATE_COLL_IN_CAR_CHAR_2D:
		result = pPed->bInVehicle;
		break;
	default:
		script_assert(false);
		break;
	}
}
#endif

#ifdef GTA_SCRIPT_COLLECTIVE
// The height where the members of a collective have to be, and how far above or below it
struct tHeightOfCollectiveNearChar
{
	float Z;
	float dZ;
};

static bool
IsWithinHeight(const CVector &pos, const tHeightOfCollectiveNearChar &height)
{
	return height.Z - height.dZ <= pos.z &&
		height.Z + height.dZ >= pos.z;
}

static void
JudgeIfInArea(bool in_area, CPed* pPed, int32 command, bool &result)
{
	if (in_area)
		DecideByVehicleNearChar(pPed, command, result);
}

static int16
GetNumberOfParameters(bool b3D)
{
	return b3D ? 6 : 5;
}

// Where the members of a collective have to be, and how far from there
struct tPlaceOfCollective
{
	bool b3D;
	float X;
	float Y;
	float dX;
	float dY;
};

static bool
IsInPlace(const CVector &pos, const tPlaceOfCollective &place, const float &Z, const float &dZ)
{
	bool in_area;
	if (place.b3D) {
		in_area = IsWithinDistance2D(pos, CVector2D(place.X, place.Y), CVector2D(place.dX, place.dY)) &&
			IsWithinHeight(pos, { Z, dZ });
	}
	else {
		in_area = IsWithinDistance2D(pos, CVector2D(place.X, place.Y), CVector2D(place.dX, place.dY));
	}
	return in_area;
}

static bool
AreMembersInPlace(int32 command, const tPlaceOfCollective &place, const float &Z, const float &dZ)
{
	bool result;
	result = true;
	for (int i = 0; i < MAX_NUM_COLLECTIVES && result; i++) {
		if (ScriptParams[0] != CTheScripts::CollectiveArray[i].colIndex)
			continue;
		CPed* pPed = CPools::GetPedPool()->GetAt(CTheScripts::CollectiveArray[i].pedIndex);
		if (!pPed) {
			ForgetCollectiveMember(i);
			continue;
		}
		CVector pos = GetPositionOfMember(pPed);
		bool in_area = IsInPlace(pos, place, Z, dZ);
		result = false;
		JudgeIfInArea(in_area, pPed, command, result);
	}
	return result;
}

void CRunningScript::LocateCollectiveCharCommand(int32 command, uint32* pIp)
{
	bool b3D, result, debug;
	float X, Y, Z, dX, dY, dZ;
	b3D = Is3DLocateCollectiveCharCommand(command);
	CollectParameters(pIp, GetNumberOfParameters(b3D));
	CPed* pTarget = CPools::GetPedPool()->GetAt(ScriptParams[1]);
	script_assert(pTarget);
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
	ReadHeightAndDebug({ b3D, &dZ, &debug });
	result = AreMembersInPlace(command, { b3D, X, Y, dX, dY }, Z, dZ);
	UpdateCompareFlag(result);
	if (debug)
		CTheScripts::HighlightImportantArea((uintptr)this + m_nIp, { X - dX, Y - dY, X + dX, Y + dY }, b3D ? Z : MAP_Z_LOW_LIMIT);
	if (!CTheScripts::DbgFlag)
		return;
	if (b3D)
		CTheScripts::DrawDebugCube({ X - dX, Y - dY, Z - dZ, X + dX, Y + dY, Z + dZ });
	else
		CTheScripts::DrawDebugSquare(X - dX, Y - dY, X + dX, Y + dY);
}
#endif
