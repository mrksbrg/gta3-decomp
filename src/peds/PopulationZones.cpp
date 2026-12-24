#include "common.h"
#include "Game.h"
#include "General.h"
#include "World.h"
#include "Population.h"
#include "CopPed.h"
#include "Wanted.h"
#include "FileMgr.h"
#include "Gangs.h"
#include "ModelIndices.h"
#include "Zones.h"
#include "CivilianPed.h"
#include "EmergencyPed.h"
#include "Replay.h"
#include "Camera.h"
#include "CutsceneMgr.h"
#include "CarCtrl.h"
#include "IniFile.h"
#include "VisibilityPlugins.h"
#include "PedPlacement.h"
#include "DummyObject.h"
#include "Script.h"
#include "Shadows.h"
#include "Bike.h"

// Transition areas between zones
const RegenerationPoint aSafeZones[] = {
	LEVEL_INDUSTRIAL, LEVEL_COMMERCIAL, 400.0f, 814.0f, -954.0f, -903.0f, 30.0f, 100.0f,
		790.0f, -917.0f, 39.0f, 775.0f, -921.0f, 39.0f, 424.0f, -942.0f, 38.0f, 439.0f, -938.0f, 38.0f,
	LEVEL_INDUSTRIAL, LEVEL_COMMERCIAL, 555.0f, 711.0f, 118.0f, 186.0f, -30.0f, -10.0f,
		CVector(698.0f,  182.0f, -20.0f), CVector(681.0f,  178.0f, -20.0f), CVector(586.0f,  144.0f, -20.0f), CVector(577.0f,  135.0f, -20.0f),
	LEVEL_INDUSTRIAL, LEVEL_COMMERCIAL, 626.0f, 744.0f, -124.0f, -87.0f, -20.0f, -6.0f,
		CVector(736.0f, -117.0f, -13.0f), CVector(730.0f, -115.0f, -13.0f), CVector(635.0f, -93.0f, -12.5f), CVector(650.0f, -89.0f, -12.5f),
	LEVEL_INDUSTRIAL, LEVEL_COMMERCIAL, 645.0f, 734.0f, -780.0f, -750.0f, -25.0f, -6.0f,
		CVector(729.0f, -764.0f, -18.0f), CVector(720.0f, -769.0f, -17.0f), CVector(652.0f, -774.0f, -10.5f), CVector(659.0f, -770.0f, -10.5f),
	LEVEL_COMMERCIAL, LEVEL_SUBURBAN, -532.0f, -136.0f, -668.0f, -599.0f, 34.0f, 60.0f,
		CVector(-172.0f, -619.0f,  44.0f), CVector(-183.0f, -623.0f,  44.0f), CVector(-511.0f, -645.0f,  41.0f), CVector(-493.0f, -639.0f,  41.5f),
	LEVEL_COMMERCIAL, LEVEL_SUBURBAN, -325.0f, -175.0f, 27.0f, 75.0f, -30.0f, -10.0f,
		CVector(-185.0f,  40.8f, -20.5f), CVector(-202.0f,  37.0f, -20.5f), CVector(-315.0f,  65.5f, -20.5f), CVector(-306.0f,  62.4f, -20.5f),
	LEVEL_COMMERCIAL, LEVEL_SUBURBAN, -410.0f, -310.0f, -1055.0f, -1030.0f, -20.0f, -6.0f,
		CVector(-321.0f, -1043.0f, -13.2f), CVector(-328.0f, -1045.0f, -13.2f), CVector(-398.0f, -1044.0f, -13.5f), CVector(-390.0f, -1040.5f, -13.5f),
	LEVEL_COMMERCIAL, LEVEL_SUBURBAN, -425.0f, -280.0f, -471.0f, -447.0f, -20.0f, -5.0f,
		CVector(-292.0f, -457.0f, -11.6f), CVector(-310.0f, -461.0f, -11.6f), CVector(-413.0f, -461.0f, -11.5f), CVector(-399.0f, -457.0f, -11.3f)
};

void
CPopulation::UpdatePedCount(ePedType pedType, bool decrease)
{
	if (decrease) {
		switch (pedType) {
			case PEDTYPE_PLAYER1:
			case PEDTYPE_PLAYER2:
			case PEDTYPE_PLAYER3:
			case PEDTYPE_PLAYER4:
			case PEDTYPE_UNUSED1:
			case PEDTYPE_SPECIAL:
				return;
			case PEDTYPE_CIVMALE:
				--ms_nNumCivMale;
				break;
			case PEDTYPE_CIVFEMALE:
				--ms_nNumCivFemale;
				break;
			case PEDTYPE_COP:
				--ms_nNumCop;
				break;
			case PEDTYPE_GANG1:
				--ms_nNumGang1;
				break;
			case PEDTYPE_GANG2:
				--ms_nNumGang2;
				break;
			case PEDTYPE_GANG3:
				--ms_nNumGang3;
				break;
			case PEDTYPE_GANG4:
				--ms_nNumGang4;
				break;
			case PEDTYPE_GANG5:
				--ms_nNumGang5;
				break;
			case PEDTYPE_GANG6:
				--ms_nNumGang6;
				break;
			case PEDTYPE_GANG7:
				--ms_nNumGang7;
				break;
			case PEDTYPE_GANG8:
				--ms_nNumGang8;
				break;
			case PEDTYPE_GANG9:
				--ms_nNumGang9;
				break;
			case PEDTYPE_EMERGENCY:
			case PEDTYPE_FIREMAN:
				--ms_nNumEmergency;
				break;
			case PEDTYPE_CRIMINAL:
				--ms_nNumCivMale;
				break;
			case PEDTYPE_PROSTITUTE:
				--ms_nNumCivFemale;
				break;
			case PEDTYPE_UNUSED2:
				--ms_nNumDummy;
				break;
			default:
				Error("Unknown ped type, UpdatePedCount, Population.cpp");
				break;
		}
	} else {
		switch (pedType) {
			case PEDTYPE_PLAYER1:
			case PEDTYPE_PLAYER2:
			case PEDTYPE_PLAYER3:
			case PEDTYPE_PLAYER4:
			case PEDTYPE_UNUSED1:
			case PEDTYPE_SPECIAL:
				return;
			case PEDTYPE_CIVMALE:
				++ms_nNumCivMale;
				break;
			case PEDTYPE_CIVFEMALE:
				++ms_nNumCivFemale;
				break;
			case PEDTYPE_COP:
				++ms_nNumCop;
				break;
			case PEDTYPE_GANG1:
				++ms_nNumGang1;
				break;
			case PEDTYPE_GANG2:
				++ms_nNumGang2;
				break;
			case PEDTYPE_GANG3:
				++ms_nNumGang3;
				break;
			case PEDTYPE_GANG4:
				++ms_nNumGang4;
				break;
			case PEDTYPE_GANG5:
				++ms_nNumGang5;
				break;
			case PEDTYPE_GANG6:
				++ms_nNumGang6;
				break;
			case PEDTYPE_GANG7:
				++ms_nNumGang7;
				break;
			case PEDTYPE_GANG8:
				++ms_nNumGang8;
				break;
			case PEDTYPE_GANG9:
				++ms_nNumGang9;
				break;
			case PEDTYPE_EMERGENCY:
			case PEDTYPE_FIREMAN:
				++ms_nNumEmergency;
				break;
			case PEDTYPE_CRIMINAL:
				++ms_nNumCivMale;
				break;
			case PEDTYPE_PROSTITUTE:
				++ms_nNumCivFemale;
				break;
			case PEDTYPE_UNUSED2:
				++ms_nNumDummy;
				break;
			default:
				Error("Unknown ped type, UpdatePedCount, Population.cpp");
				break;
		}
	}
}

static void
GuessSafeZone(eLevelName newLevel, int &safeZone)
{
	if (newLevel == LEVEL_INDUSTRIAL) {
		safeZone = 0;
	} else if (newLevel == LEVEL_SUBURBAN) {
		safeZone = 4;
	}
}

static void
RegenerateAtSource(int safeZone)
{
	CPopulation::RegenerationPoint_a = aSafeZones[safeZone].srcPosA;
	CPopulation::RegenerationPoint_b = aSafeZones[safeZone].srcPosB;
	CPopulation::RegenerationFront = aSafeZones[safeZone].destPosA - aSafeZones[safeZone].srcPosA;
	CPopulation::RegenerationFront.Normalise();
}

static void
RegenerateAtDestination(int safeZone)
{
	CPopulation::RegenerationPoint_a = aSafeZones[safeZone].destPosA;
	CPopulation::RegenerationPoint_b = aSafeZones[safeZone].destPosB;
	CPopulation::RegenerationFront = aSafeZones[safeZone].srcPosA - aSafeZones[safeZone].destPosA;
	CPopulation::RegenerationFront.Normalise();
}

static void
FindPlaceOfChange(CVector &findSafeZoneAround, bool forceIndustrialZone)
{
	if (forceIndustrialZone) {
		// Commercial to industrial transition area on Callahan Bridge
		findSafeZoneAround.x = 690.0f;
		findSafeZoneAround.y = -920.0f;
		findSafeZoneAround.z = 42.0f;
	} else {
		findSafeZoneAround = FindPlayerCoors();
	}
}

void
CPopulation::DealWithZoneChange(eLevelName oldLevel, eLevelName newLevel, bool forceIndustrialZone)
{
	bZoneChangeHasHappened = true;

	CVector findSafeZoneAround;
	int safeZone;

	FindPlaceOfChange(findSafeZoneAround, forceIndustrialZone);
	eLevelName level;
	FindCollisionZoneForCoors(&findSafeZoneAround, &safeZone, &level);

	// We aren't in a "safe zone", find closest one
	if (safeZone < 0)
		FindClosestZoneForCoors(&findSafeZoneAround, &safeZone, oldLevel, newLevel);

	// No, there should be one!
	if (safeZone < 0) {
		GuessSafeZone(newLevel, safeZone);
	}

	if (aSafeZones[safeZone].srcLevel == newLevel) {
		RegenerateAtSource(safeZone);
	} else if (aSafeZones[safeZone].destLevel == newLevel) {
		RegenerateAtDestination(safeZone);
	}
}

static bool
IsInSafeZone(CVector *coors, int i)
{
	return coors->x > aSafeZones[i].x1 && coors->x < aSafeZones[i].x2
		&& coors->y > aSafeZones[i].y1 && coors->y < aSafeZones[i].y2
		&& coors->z > aSafeZones[i].z1 && coors->z < aSafeZones[i].z2;
}

void
CPopulation::FindCollisionZoneForCoors(CVector *coors, int *safeZoneOut, eLevelName *levelOut)
{
	*safeZoneOut = -1;
	for (int i = 0; i < ARRAY_SIZE(aSafeZones); i++) {
		if (IsInSafeZone(coors, i))
			*safeZoneOut = i;
	}
	// Then it's transition area
	if (*safeZoneOut >= 0)
		*levelOut = LEVEL_GENERIC;
	else
		*levelOut = CTheZones::GetLevelFromPosition(coors);
}

void
CPopulation::FindClosestZoneForCoors(CVector *coors, int *safeZoneOut, eLevelName level1, eLevelName level2)
{
	float minDist = 10000000.0f;
	int closestSafeZone = -1;
	for (int i = 0; i < ARRAY_SIZE(aSafeZones); i++) {
		if ((level1 == aSafeZones[i].srcLevel || level1 == aSafeZones[i].destLevel) && (level2 == aSafeZones[i].srcLevel || level2 == aSafeZones[i].destLevel)) {
			CVector2D safeZoneDistVec(coors->x - (aSafeZones[i].x1 + aSafeZones[i].x2) * 0.5f, coors->y - (aSafeZones[i].y1 + aSafeZones[i].y2) * 0.5f);
			float safeZoneDist = safeZoneDistVec.Magnitude();
			if (safeZoneDist < minDist) {
				minDist = safeZoneDist;
				closestSafeZone = i;
			}
		}
	}
	*safeZoneOut = closestSafeZone;
}

bool
CPopulation::IsPointInSafeZone(CVector *coors)
{
	for (int i = 0; i < ARRAY_SIZE(aSafeZones); i++) {
		if (IsInSafeZone(coors, i))
			return true;
	}
	return false;
}

static void
MoveVehicleToRegenerationPoint(CVehicle *veh, int movedVehicleCount)
{
	switch (movedVehicleCount & 3) {
		case 0:
			veh->SetPosition(CPopulation::RegenerationPoint_a);
			break;
		case 1:
			veh->SetPosition(CPopulation::RegenerationPoint_b);
			break;
		case 2:
			veh->SetPosition(CPopulation::RegenerationPoint_a.x, CPopulation::RegenerationPoint_b.y, CPopulation::RegenerationPoint_a.z);
			break;
		case 3:
			veh->SetPosition(CPopulation::RegenerationPoint_b.x, CPopulation::RegenerationPoint_a.y, CPopulation::RegenerationPoint_a.z);
			break;
		default:
			break;
	}
	veh->GetMatrix().GetPosition().z += (movedVehicleCount / 4) * 7.0f;
	veh->GetMatrix().GetForward() = CPopulation::RegenerationFront;
	((CAutomobile*)veh)->PlaceOnRoadProperly();
	CCarCtrl::JoinCarWithRoadSystem(veh);
	CTheScripts::ClearSpaceForMissionEntity(veh->GetPosition(), veh);
}

static bool
IsDrivenByRandomPed(CVehicle *veh)
{
	return veh->GetStatus() != STATUS_ABANDONED && veh->GetStatus() != STATUS_WRECKED && veh->GetStatus() != STATUS_PLAYER &&
		veh->GetStatus() != STATUS_PLAYER_REMOTE;
}

static bool
IsInAbandonedZone(eLevelName level, const CVector &pos)
{
	return level != LEVEL_GENERIC && level != CCollision::ms_collisionInMemory && pos.z > -4.0f;
}

static bool
IsCarOutsideZones(CVehicle *veh)
{
	return veh && veh->m_nZoneLevel == LEVEL_GENERIC && veh->IsCar();
}

static bool
IsPedOutsideZones(CPed *ped)
{
	return ped && ped->m_nZoneLevel == LEVEL_GENERIC && !ped->bInVehicle;
}

static void
MoveOrRemoveCar(const CVector &vehPos, CVehicle *veh, int &movedVehicleCount, eLevelName level)
{
	if (IsInAbandonedZone(level, vehPos)) {
		if (veh->bIsLocked || !veh->CanBeDeleted()) {
			MoveVehicleToRegenerationPoint(veh, movedVehicleCount);
			++movedVehicleCount;
		} else {
			CWorld::Remove(veh);
			delete veh;
		}
	}
}

static void
PlaceOnGround(CPed *ped)
{
	bool foundGround;
	float groundZ = CWorld::FindGroundZFor3DCoord(ped->GetPosition().x, ped->GetPosition().y,
		ped->GetPosition().z + 2.0f, &foundGround);

	if (foundGround) {
		ped->GetMatrix().GetPosition().z = 1.0f + groundZ;
		//ped->GetPosition().z += 0.0f;
		CTheScripts::ClearSpaceForMissionEntity(ped->GetPosition(), ped);
	}
}

static bool
IsNoPlayer(CPed *ped)
{
	return ped->m_nPedType != PEDTYPE_PLAYER1 && ped->m_nPedType != PEDTYPE_PLAYER2;
}

void
CPopulation::MoveCarsAndPedsOutOfAbandonedZones()
{
	eLevelName level;
	int zone;
	int frame = CTimer::GetFrameCounter() & 7;
	if (frame == 1) {
		int movedVehicleCount = 0;
		int poolSize = CPools::GetVehiclePool()->GetSize();
		for (int poolIndex = poolSize - 1; poolIndex >= 0; poolIndex--) {

			CVehicle* veh = CPools::GetVehiclePool()->GetSlot(poolIndex);
			if (IsCarOutsideZones(veh)) {

				if(IsDrivenByRandomPed(veh)) {

					CVector vehPos(veh->GetPosition());
					CPopulation::FindCollisionZoneForCoors(&vehPos, &zone, &level);

					// Level 0 is transition zones, and we don't wanna touch cars on transition zones.
					MoveOrRemoveCar(vehPos, veh, movedVehicleCount, level);
				}
			}
		}
	} else if (frame == 5) {
		int poolSize = CPools::GetPedPool()->GetSize();
		for (int poolIndex = poolSize - 1; poolIndex >= 0; poolIndex--) {

			CPed *ped = CPools::GetPedPool()->GetSlot(poolIndex);
			if (IsPedOutsideZones(ped)) {

				CVector pedPos(ped->GetPosition());
				CPopulation::FindCollisionZoneForCoors(&pedPos, &zone, &level);

				// Level 0 is transition zones, and we don't wanna touch peds on transition zones.
				if (IsInAbandonedZone(level, pedPos)) {
					if (ped->CanBeDeleted()) {
						CWorld::Remove(ped);
						delete ped;
					} else if (IsNoPlayer(ped)) {
						ped->SetPosition(RegenerationPoint_a);

						PlaceOnGround(ped);
					}
				}
			}
		}
	}
}
