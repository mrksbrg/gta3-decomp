#include "common.h"
#include "harness.h"
#include "main.h"
#include "Particle.h"
#include "RpAnimBlend.h"
#include "Ped.h"
#include "Wanted.h"
#include "AnimBlendAssociation.h"
#include "DMAudio.h"
#include "General.h"
#include "HandlingMgr.h"
#include "Replay.h"
#include "Camera.h"
#include "PedPlacement.h"
#include "ZoneCull.h"
#include "Pad.h"
#include "Pickups.h"
#include "Train.h"
#include "PedRoutes.h"
#include "CopPed.h"
#include "Script.h"
#include "CarCtrl.h"
#include "WaterLevel.h"
#include "CarAI.h"
#include "Zones.h"
#include "Cranes.h"

struct tKnownFormation
{
	eFormation formation;
};

static const tKnownFormation aKnownFormations[] = {
	{ FORMATION_REAR },
	{ FORMATION_REAR_LEFT },
	{ FORMATION_REAR_RIGHT },
	{ FORMATION_FRONT_LEFT },
	{ FORMATION_FRONT_RIGHT },
	{ FORMATION_LEFT },
	{ FORMATION_RIGHT },
	{ FORMATION_FRONT },
};

static void
CheckFormation(CPed *ped)
{
	for (const tKnownFormation &known : aKnownFormations) {
		if (known.formation == ped->m_pedFormation)
			return;
	}

	Error("Unknown formation type, PedAI.cpp");
}

void
CPed::SetFormation(eFormation type)
{
	// FIX: Formations in GetFormationPosition were in range 1-8, whereas in here it's 0-7.
	//      To not change the behaviour, range in here tweaked by 1 with the use of enum.

	CheckFormation(this);
	m_pedFormation = type;
}

static void
ChooseFormationOffset(CPed *ped, CVector &formationOffset)
{
	switch (ped->m_pedFormation) {
		case FORMATION_REAR:
			formationOffset = CVector(0.0f, -1.5f, 0.0f);
			break;
		case FORMATION_REAR_LEFT:
			formationOffset = CVector(-1.5f, -1.5f, 0.0f);
			break;
		case FORMATION_REAR_RIGHT:
			formationOffset = CVector(1.5f, -1.5f, 0.0f);
			break;
		case FORMATION_FRONT_LEFT:
			formationOffset = CVector(-1.5f, 1.5f, 0.0f);
			break;
		case FORMATION_FRONT_RIGHT:
			formationOffset = CVector(1.5f, 1.5f, 0.0f);
			break;
		case FORMATION_LEFT:
			formationOffset = CVector(-1.5f, 0.0f, 0.0f);
			break;
		case FORMATION_RIGHT:
			formationOffset = CVector(1.5f, 0.0f, 0.0f);
			break;
		case FORMATION_FRONT:
			formationOffset = CVector(0.0f, 1.5f, 0.0f);
			break;
		default:
			formationOffset = CVector(0.0f, 0.0f, 0.0f);
			break;
	}
}

CVector
CPed::GetFormationPosition(void)
{
	if (m_pedInObjective->m_nPedState == PED_DEAD) {
		if (!m_pedInObjective->m_pedInObjective) {
			m_pedInObjective = nil;
			return GetPosition();
		}
		m_pedInObjective = m_pedInObjective->m_pedInObjective;
	}

	CVector formationOffset;
	ChooseFormationOffset(this, formationOffset);
	return formationOffset + m_pedInObjective->GetPosition();
}

static bool
CanAppearAt(CPed *ped, const CVector &appropriatePos, const CVector &warpToPos)
{
	return !TheCamera.IsSphereVisible(appropriatePos, 0.6f)
		&& CWorld::GetIsLineOfSightClear(appropriatePos, warpToPos, true, true, false, true, false, false, false)
		&& !CWorld::TestSphereAgainstWorld(appropriatePos, 0.6f, ped, true, true, false, true, false, false);
}

static bool
MustStayHere(CPed *ped)
{
	return ped->GetIsOnScreen() || ped->m_leaveCarTimer > CTimer::GetTimeInMilliseconds();
}

static bool
IsAtOtherLevel(const CVector &zCorrectedPos, const CVector &warpToPos, const CVector &appropriatePos)
{
	return Abs(zCorrectedPos.z - warpToPos.z) >= 3.0f && Abs(zCorrectedPos.z - appropriatePos.z) >= 3.0f;
}

static void
WaitAfterWarp(CPed *ped)
{
	ped->m_leaveCarTimer = CTimer::GetTimeInMilliseconds() + 3000;
}

static void
TryNextPlace(CVector &appropriatePos, const CVector &halfNormalizedDist, CVector &zCorrectedPos)
{
	appropriatePos += halfNormalizedDist;
	CPedPlacement::FindZCoorForPed(&zCorrectedPos);
}

static void
WarpIfUnseen(CPed *ped, const CVector &appropriatePos, const CVector &warpToPos, bool &teleported)
{
	if (CanAppearAt(ped, appropriatePos, warpToPos)) {
		teleported = true;
		ped->Teleport(appropriatePos);
	}
}

static bool
WarpTowards(CPed *ped, const CVector &warpToPos)
{
	bool teleported = false;
	CVector distVec = warpToPos - ped->GetPosition();
	float halfOfDist = distVec.Magnitude() * 0.5f;
	CVector halfNormalizedDist = distVec / halfOfDist;

	CVector appropriatePos = ped->GetPosition();
	CVector zCorrectedPos = appropriatePos;
	int tryCount = Min(10, halfOfDist);
	for (int i = 0; i < tryCount; ++i) {
		TryNextPlace(appropriatePos, halfNormalizedDist, zCorrectedPos);

		if (IsAtOtherLevel(zCorrectedPos, warpToPos, appropriatePos))
			continue;

		appropriatePos.z = zCorrectedPos.z;
		WarpIfUnseen(ped, appropriatePos, warpToPos, teleported);
	}
	WaitAfterWarp(ped);
	return teleported;
}

bool
CPed::WarpPedToNearLeaderOffScreen(void)
{
	if (MustStayHere(this))
		return false;

	CVector warpToPos = m_leader->GetPosition();
	return WarpTowards(this, warpToPos);
}

bool
CPed::WarpPedToNearEntityOffScreen(CEntity *warpTo)
{
	if (MustStayHere(this))
		return false;

	CVector warpToPos = warpTo->GetPosition();
	return WarpTowards(this, warpToPos);
}
