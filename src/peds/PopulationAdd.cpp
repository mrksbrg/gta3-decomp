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

#define MIN_CREATION_DIST		40.0f // not for start of the game (look at the GeneratePedsAtStartOfGame)
#define CREATION_RANGE			10.0f // added over the MIN_CREATION_DIST.

static int
GetGangSize(int randVal)
{
	int pedAmount;

	if (randVal < 57) {
		pedAmount = 1;
	} else if (randVal >= 74) {
		if (randVal >= 85)
			pedAmount = 4;
		else
			pedAmount = 3;
	} else {
		pedAmount = 2;
	}

	return pedAmount;
}

static void
PlaceNearGangLeader(CPed *gangLeader, int i, CVector &generatedCoors)
{
	// Align gang members in formation. (btw i can't be 0 in here)
	float offsetMin = i * 0.75f;
	float offsetMax = (i + 1.0f) * 0.75f - offsetMin;
	float xOffset = CGeneral::GetRandomNumberInRange(offsetMin, offsetMin + offsetMax);
	float yOffset = CGeneral::GetRandomNumberInRange(offsetMin, offsetMin + offsetMax);
	if (CGeneral::GetRandomNumber() & 1)
		xOffset = -xOffset;
	if (CGeneral::GetRandomNumber() & 1)
		yOffset = -yOffset;
	generatedCoors.x = xOffset + gangLeader->GetPosition().x;
	generatedCoors.y = yOffset + gangLeader->GetPosition().y;
}

static bool
IsCopOnFootNeeded(CWanted *wantedInfo, CPlayerInfo *playerInfo)
{
	return CPopulation::ms_nNumCop < wantedInfo->m_MaxCops && !playerInfo->m_pPed->bInVehicle
		&& (CCarCtrl::NumLawEnforcerCars >= wantedInfo->m_MaximumLawEnforcerVehicles
		|| CCarCtrl::NumRandomCars >= playerInfo->m_nTrafficMultiplier * CCarCtrl::CarDensityMultiplier
		|| CCarCtrl::NumFiretrucksOnDuty + CCarCtrl::NumAmbulancesOnDuty + CCarCtrl::NumParkedCars
		+ CCarCtrl::NumMissionCars + CCarCtrl::NumLawEnforcerCars + CCarCtrl::NumRandomCars >= CCarCtrl::MaxNumberOfCarsInUse);
}

static bool
IsGangPedType(uint32 pedType)
{
	return pedType >= PEDTYPE_GANG1 && pedType <= PEDTYPE_GANG9;
}

static void
CheckDistanceWhenVisible(bool &farEnoughToAdd, const CVector &generatedCoors, const CVector &playerCentreOfWorld)
{
	if (TheCamera.IsSphereVisible(generatedCoors, 2.0f)) {
		if (CPopulation::PedCreationDistMultiplier() * MIN_CREATION_DIST > (generatedCoors - playerCentreOfWorld).Magnitude2D())
			farEnoughToAdd = false;
	}
}

static bool
ChooseGangOrCivilian(const CZoneInfo &zoneInfo, int decisionThreshold, uint32 &pedTypeToAdd, int32 &modelToAdd)
{
	int16 density = zoneInfo.copDensity;
	for (int i = 0; i < NUM_GANGS; i++) {
		density += zoneInfo.gangDensity[i];
		if (decisionThreshold < density) {
			pedTypeToAdd = PEDTYPE_GANG1 + i;
			break;
		}

		if (i != NUM_GANGS - 1)
			continue;

		modelToAdd = CPopulation::ChooseCivilianOccupation(zoneInfo.pedGroup);
		if (modelToAdd == -1)
			return true;
		pedTypeToAdd = ((CPedModelInfo*)CModelInfo::GetModelInfo(modelToAdd))->m_pedType;

	}
	return false;
}

static bool
IsGangLeftOut(uint32 pedTypeToAdd, int &pedAmount)
{
	if (IsGangPedType(pedTypeToAdd)) {
		int randVal = CGeneral::GetRandomNumber() % 100;
		if (randVal < 50)
			return true;

		pedAmount = GetGangSize(randVal);
	} else
		pedAmount = 1;
	return false;
}

struct tPlaceInGang
{
	int i;
	int pedAmount;
};

static void
PlaceNearLeaderIfAny(CPed *gangLeader, const tPlaceInGang &place, CVector &generatedCoors)
{
	if (place.i < place.pedAmount) {
		//rand()
		if (gangLeader) {
			PlaceNearGangLeader(gangLeader, place.i, generatedCoors);
		}
	}
}

static void
JoinGang(CPed *newPed, int i, CPed *&gangLeader)
{
	if (i != 0) {
		// Gang member
		newPed->SetLeader(gangLeader);
#if !defined(FIX_BUGS) && GTA_VERSION >= GTA3_PC_10
		// seems to be a miami leftover (this code is not on PS2) but gang peds end up just being frozen
		newPed->SetPedState(PED_UNKNOWN);
		gangLeader->SetPedState(PED_UNKNOWN);
		newPed->m_fRotationCur = CGeneral::GetRadianAngleBetweenPoints(
			gangLeader->GetPosition().x, gangLeader->GetPosition().y,
			newPed->GetPosition().x, newPed->GetPosition().y);
		newPed->m_fRotationDest = newPed->m_fRotationCur;
#endif
	} else {
		gangLeader = newPed;
	}
}

static bool
ChoosePed(const CZoneInfo &zoneInfo, bool addCop, uint32 &pedTypeToAdd, int32 &modelToAdd)
{
	int decisionThreshold = CGeneral::GetRandomNumberInRange(0, 1000);
	if (decisionThreshold < zoneInfo.copDensity || addCop) {
		pedTypeToAdd = PEDTYPE_COP;
		modelToAdd = CPopulation::ChoosePolicePedOccupation();
	} else {
		if (ChooseGangOrCivilian(zoneInfo, decisionThreshold, pedTypeToAdd, modelToAdd))
			return true;
	}
	return false;
}

static bool
IsCopOnFootWanted(CWanted *wantedInfo, CPlayerInfo *playerInfo)
{
	return wantedInfo->GetWantedLevel() > 2 && IsCopOnFootNeeded(wantedInfo, playerInfo);
}

static void
UseOnlyPedType(bool addCop, uint32 &pedTypeToAdd)
{
	if (!addCop && CPopulation::m_AllRandomPedsThisType > PEDTYPE_PLAYER1)
		pedTypeToAdd = CPopulation::m_AllRandomPedsThisType;
}

static bool
IsRoomForPed(float maxPossiblePedsForArea, bool addCop)
{
	return CPopulation::ms_nTotalPeds < maxPossiblePedsForArea || addCop;
}

static bool
HasNoModel(const int32 &modelId)
{
	return !CModelInfo::GetModelInfo(modelId)->GetRwObject();
}

static bool
IsPoliceModelMissing(const int32 &modelToAdd)
{
	// Unused code, ChoosePolicePedOccupation returns COP_STREET. Spawning FBI/SWAT/Army done in somewhere else.
	if (modelToAdd == COP_STREET)
		return HasNoModel(MI_COP);
	if (modelToAdd == COP_FBI)
		return HasNoModel(MI_FBI);
	if (modelToAdd == COP_SWAT)
		return HasNoModel(MI_SWAT);
	if (modelToAdd == COP_ARMY)
		return HasNoModel(MI_ARMY);
	return false;
}

static bool
IsModelMissing(uint32 pedTypeToAdd, const int32 &modelToAdd)
{
	if (pedTypeToAdd == PEDTYPE_COP) {
		if (IsPoliceModelMissing(modelToAdd))
			return true;
	} else if (HasNoModel(modelToAdd)) {
		return true;
	}
	return false;
}

static bool
HasNoGroundNearby(CVector &generatedCoors)
{
	bool foundGround;
	float groundZ = CWorld::FindGroundZFor3DCoord(generatedCoors.x, generatedCoors.y, 2.0f + generatedCoors.z, &foundGround) + 0.7f;
	if (!foundGround)
		return true;

	generatedCoors.z = Max(generatedCoors.z, groundZ);
	return false;
}

static bool
HasNoModelToAdd(uint32 pedTypeToAdd, int32 &modelToAdd)
{
	if (IsGangPedType(pedTypeToAdd))
		modelToAdd = CPopulation::ChooseGangOccupation(pedTypeToAdd - PEDTYPE_GANG1);

	if (IsModelMissing(pedTypeToAdd, modelToAdd))
		return true;
	return false;
}

// Which peds are added, how many, and around whom
struct NewPeds
{
	uint32 pedTypeToAdd;
	int pedAmount;
	CVector playerCentreOfWorld;
};

static void
AddPedsAt(const NewPeds &newPeds, int32 &modelToAdd, CVector &generatedCoors, CPed *&gangLeader)
{
	for (int i = 0; i < newPeds.pedAmount; ++i) {
		if (HasNoModelToAdd(newPeds.pedTypeToAdd, modelToAdd))
			return;
		generatedCoors.z += 0.7f;

		// What? How can this not be met?
		PlaceNearLeaderIfAny(gangLeader, { i, newPeds.pedAmount }, generatedCoors);
		if (!CPedPlacement::IsPositionClearForPed(&generatedCoors))
			break;

		// Why no love for last gang member?!
		if (i + 1 < newPeds.pedAmount && HasNoGroundNearby(generatedCoors))
			return;
		bool farEnoughToAdd = true;
		CheckDistanceWhenVisible(farEnoughToAdd, generatedCoors, newPeds.playerCentreOfWorld);
		if (!farEnoughToAdd)
			break;
		CPed *newPed = CPopulation::AddPed((ePedType)newPeds.pedTypeToAdd, modelToAdd, generatedCoors);
		newPed->SetWanderPath(CGeneral::GetRandomNumberInRange(0, 8));

		JoinGang(newPed, i, gangLeader);
		CVisibilityPlugins::SetClumpAlpha(newPed->GetClump(), 0);
		/*
		// Pointless, this is already a for loop
		if (i + 1 > newPeds.pedAmount)
			break;
		if (newPeds.pedAmount <= 1)
			break; */
	}
}

void
CPopulation::AddToPopulation(float minDist, float maxDist, float minDistOffScreen, float maxDistOffScreen)
{
	uint32 pedTypeToAdd;
	int32 modelToAdd;
	int pedAmount;

	CZoneInfo zoneInfo;
	CPed *gangLeader = nil;
	bool addCop = false;
	CPlayerInfo *playerInfo = &CWorld::Players[CWorld::PlayerInFocus];
	CVector playerCentreOfWorld = FindPlayerCentreOfWorld(CWorld::PlayerInFocus);
	CTheZones::GetZoneInfoForTimeOfDay(&playerCentreOfWorld, &zoneInfo);
	CWanted *wantedInfo = playerInfo->m_pPed->m_pWanted;
	if (IsCopOnFootWanted(wantedInfo, playerInfo)) {
		addCop = true;
		minDist = PedCreationDistMultiplier() * MIN_CREATION_DIST;
		maxDist = PedCreationDistMultiplier() * (MIN_CREATION_DIST + CREATION_RANGE);
	}
	// Yeah, float
	float maxPossiblePedsForArea = (zoneInfo.pedDensity + zoneInfo.carDensity) * playerInfo->m_fRoadDensity * PedDensityMultiplier * CIniFile::PedNumberMultiplier;
	maxPossiblePedsForArea = Min(maxPossiblePedsForArea, MaxNumberOfPedsInUse);

	if (!IsRoomForPed(maxPossiblePedsForArea, addCop))
		return;

	if (ChoosePed(zoneInfo, addCop, pedTypeToAdd, modelToAdd))
		return;
	UseOnlyPedType(addCop, pedTypeToAdd);

	if (IsGangLeftOut(pedTypeToAdd, pedAmount))
		return;

	CVector generatedCoors;
	int node1, node2;
	float randomPos;
	bool foundCoors = !!ThePaths.GeneratePedCreationCoors({ playerCentreOfWorld.x, playerCentreOfWorld.y, minDist, maxDist, minDistOffScreen, maxDistOffScreen },
		{ &generatedCoors, &node1, &node2, &randomPos }, nil);

	if (!foundCoors)
		return;

	AddPedsAt({ pedTypeToAdd, pedAmount, playerCentreOfWorld }, modelToAdd, generatedCoors, gangLeader);
}
