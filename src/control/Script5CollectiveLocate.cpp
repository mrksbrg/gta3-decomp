#include "common.h"

#include "Script.h"
#include "ScriptCommands.h"
#include "Pools.h"
#include "World.h"
#include "main.h"
#include "ValueTable.h"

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
// Where the members have to be
struct tCentreOfMembers
{
	float X;
	float Y;
};

static bool
IsWithinDistance2D(const CVector &pos, const tCentreOfMembers &centre, const CVector2D &distance)
{
	return centre.X - distance.x <= pos.x &&
		centre.X + distance.x >= pos.x &&
		centre.Y - distance.y <= pos.y &&
		centre.Y + distance.y >= pos.y;
}
#endif

#ifdef GTA_SCRIPT_COLLECTIVE
static const ValueRow<int32, bool> CommandsIn2D[] = {
	{ COMMAND_LOCATE_COLL_ANY_MEANS_2D, false },
	{ COMMAND_LOCATE_COLL_ON_FOOT_2D, false },
	{ COMMAND_LOCATE_COLL_IN_CAR_2D, false },
	{ COMMAND_LOCATE_STOPPED_COLL_ANY_MEANS_2D, false },
	{ COMMAND_LOCATE_STOPPED_COLL_ON_FOOT_2D, false },
	{ COMMAND_LOCATE_STOPPED_COLL_IN_CAR_2D, false },
};

static bool
Is3DLocateCollectiveCommand(int32 command)
{
	return FindValue<int32, bool>(CommandsIn2D, command, true);
}
#endif

#ifdef GTA_SCRIPT_COLLECTIVE
// What has been found out about the members, and whether that is final
struct tDecisionOnMembers
{
	bool *result;
	bool *decided;
};

static void
DecideByStoppedPed(CPed* pPed, const tDecisionOnMembers &decision)
{
	if (!CTheScripts::IsPedStopped(pPed)) {
		*decision.result = false;
		*decision.decided = true;
	}
}
#endif

#ifdef GTA_SCRIPT_COLLECTIVE
static void
DecideByVehicleOfMember(CPed* pPed, int32 command, bool &result)
{
	switch (command) {
	case COMMAND_LOCATE_COLL_ANY_MEANS_2D:
	case COMMAND_LOCATE_STOPPED_COLL_ANY_MEANS_2D:
		result = true;
		break;
	case COMMAND_LOCATE_COLL_ON_FOOT_2D:
	case COMMAND_LOCATE_STOPPED_COLL_ON_FOOT_2D:
		result = !pPed->bInVehicle;
		break;
	case COMMAND_LOCATE_COLL_IN_CAR_2D:
	case COMMAND_LOCATE_STOPPED_COLL_IN_CAR_2D:
		result = pPed->bInVehicle;
		break;
	default:
		script_assert(false);
		break;
	}
}
#endif

#ifdef GTA_SCRIPT_COLLECTIVE
static void
DecideByStopCommand(CPed* pPed, int32 command, const tDecisionOnMembers &decision)
{
	switch (command) {
	case COMMAND_LOCATE_STOPPED_COLL_ANY_MEANS_2D:
	case COMMAND_LOCATE_STOPPED_COLL_ON_FOOT_2D:
	case COMMAND_LOCATE_STOPPED_COLL_IN_CAR_2D:
		DecideByStoppedPed(pPed, decision);
		break;
	default:
		break;
	}
}
#endif

#ifdef GTA_SCRIPT_COLLECTIVE
// At which height the members have to be, and how far from it they may be
struct tHeightOfMembers
{
	const float *Z;
	const float *dZ;
};

static bool
IsWithinHeight(const CVector &pos, const tHeightOfMembers &height)
{
	return *height.Z - *height.dZ <= pos.z &&
		*height.Z + *height.dZ >= pos.z;
}

static void
JudgeIfInArea(bool in_area, CPed* pPed, int32 command, bool &result)
{
	if (in_area)
		DecideByVehicleOfMember(pPed, command, result);
}

static float
GetHeightToHighlight(bool b3D, const float &Z)
{
	return b3D ? Z : MAP_Z_LOW_LIMIT;
}

static void
CollectAreaParameters(CRunningScript *script, uint32 *pIp, bool b3D)
{
	script->CollectParameters(pIp, b3D ? 8 : 6);
}

struct MemberPlace
{
	CVector pos;
	float X;
	float Y;
	float dX;
	float dY;
};

// At which height the members have to be, which counts for 3D commands only
struct tHeightToCheck
{
	bool b3D;
	const float *Z;
	const float *dZ;
};

static bool
IsMemberInArea(const MemberPlace &place, const tHeightToCheck &height)
{
	bool in_area;
	if (height.b3D) {
		in_area = IsWithinDistance2D(place.pos, { place.X, place.Y }, CVector2D(place.dX, place.dY)) &&
			IsWithinHeight(place.pos, { height.Z, height.dZ });
	}
	else {
		in_area = IsWithinDistance2D(place.pos, { place.X, place.Y }, CVector2D(place.dX, place.dY));
	}
	return in_area;
}

struct AreaForCollective
{
	float X;
	float Y;
	float dX;
	float dY;
};

static void
DrawDebugArea(const AreaForCollective &area, const tHeightToCheck &height)
{
	if (CTheScripts::DbgFlag) {
		if (height.b3D)
			CTheScripts::DrawDebugCube({ area.X - area.dX, area.Y - area.dY, *height.Z - *height.dZ, area.X + area.dX, area.Y + area.dY, *height.Z + *height.dZ });
		else
			CTheScripts::DrawDebugSquare(area.X - area.dX, area.Y - area.dY, area.X + area.dX, area.Y + area.dY);
	}
}

// Where the members of a collective have to be, and how far from there
struct tPlaceToLocateCollective
{
	bool b3D;
	float X;
	float Y;
	float dX;
	float dY;
};

static bool
IsCollectiveInPlace(int32 command, const tPlaceToLocateCollective &place, const tHeightOfMembers &height)
{
	bool result, decided = false;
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
		DecideByStopCommand(pPed, command, { &result, &decided });
		if (!decided) {
			bool in_area = IsMemberInArea({ pos, place.X, place.Y, place.dX, place.dY }, { place.b3D, height.Z, height.dZ });
			result = false;
			JudgeIfInArea(in_area, pPed, command, result);
		}
	}
	return result;
}

void CRunningScript::LocateCollectiveCommand(int32 command, uint32* pIp)
{
	bool b3D, result, debug;
	float X, Y, Z, dX, dY, dZ;
	b3D = Is3DLocateCollectiveCommand(command);
	CollectAreaParameters(this, pIp, b3D);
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
	result = IsCollectiveInPlace(command, { b3D, X, Y, dX, dY }, { &Z, &dZ });
	UpdateCompareFlag(result);
	if (debug)
		CTheScripts::HighlightImportantArea((uintptr)this + m_nIp, { X - dX, Y - dY, X + dX, Y + dY }, GetHeightToHighlight(b3D, Z));
	DrawDebugArea({ X, Y, dX, dY }, { b3D, &Z, &dZ });
}
#endif

#ifdef GTA_SCRIPT_COLLECTIVE
static void
ReadHeightAndDebug(bool b3D, float& dZ, bool& debug)
{
	if (b3D) {
		dZ = *(float*)&ScriptParams[4];
		debug = ScriptParams[5];
	}
	else {
		debug = ScriptParams[4];
	}
}
#endif

