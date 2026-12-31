#include "common.h"
#include "RwHelper.h"
#include "PlayerPed.h"
#include "Wanted.h"
#include "Fire.h"
#include "DMAudio.h"
#include "Pad.h"
#include "Camera.h"
#include "WeaponEffects.h"
#include "ModelIndices.h"
#include "World.h"
#include "RpAnimBlend.h"
#include "AnimBlendAssociation.h"
#include "General.h"
#include "Pools.h"
#include "Darkel.h"
#include "CarCtrl.h"
#include "SaveBuf.h"

static void
SendPedAway(CPlayerPed *player, CPed *nearPed)
{
	if (nearPed->m_objective == OBJECTIVE_NONE) {
		nearPed->SetFindPathAndFlee(player, 5000, true);
	} else {
		if (nearPed->EnteringCar())
			nearPed->QuitEnteringCar();

		nearPed->ClearObjective();
	}
}

static bool
IsRandomAndAlive(CPed *ped)
{
	return ped->CharCreatedBy == RANDOM_CHAR && !ped->DyingOrDead();
}

static void
MakePedLeaveArea(CPlayerPed *player, CPed *nearPed)
{
	if (IsRandomAndAlive(nearPed)) {
		if (nearPed->GetIsOnScreen()) {
			SendPedAway(player, nearPed);
		} else {
			nearPed->FlagToDestroyWhenNextProcessed();
		}
	}
}

static void
DriveAwayFromPlayer(CVehicle *veh, const CVector &playerPos)
{
	if (DotProduct2D(playerPos - veh->GetPosition(), veh->GetForward()) > 0.0f)
		veh->AutoPilot.m_nTempAction = TEMPACT_REVERSE;
	else
		veh->AutoPilot.m_nTempAction = TEMPACT_GOFORWARD;

	veh->AutoPilot.m_nTimeTempAction = CTimer::GetTimeInMilliseconds() + 2000;
}

static bool
IsNotOfPlayer(CVehicle *veh)
{
	return veh->GetStatus() != STATUS_PLAYER && veh->GetStatus() != STATUS_PLAYER_DISABLED;
}

static void
MakeVehicleLeaveArea(CVehicle *veh, const CVector &playerPos)
{
	if (veh->VehicleCreatedBy != MISSION_VEHICLE) {
		if (IsNotOfPlayer(veh)) {
			if ((veh->GetPosition() - playerPos).MagnitudeSqr() > 25.0f) {
				veh->AutoPilot.m_nTempAction = TEMPACT_WAIT;
				veh->AutoPilot.m_nTimeTempAction = CTimer::GetTimeInMilliseconds() + 5000;
			} else {
				DriveAwayFromPlayer(veh, playerPos);
			}
			CCarCtrl::PossiblyRemoveVehicle(veh);
		}
	}
}

void
CPlayerPed::KeepAreaAroundPlayerClear(void)
{
	BuildPedLists();
	for (int i = 0; i < m_numNearPeds; ++i) {
		CPed *nearPed = m_nearPeds[i];
		MakePedLeaveArea(this, nearPed);
	}
	CVector playerPos = (InVehicle() ? m_pMyVehicle->GetPosition() : GetPosition());

	CVector pos = GetPosition();
	int16 lastVehicle;
	CEntity *vehicles[8];
	CWorld::FindObjectsInRange(pos, { CHECK_NEARBY_THINGS_MAX_DIST, true, &lastVehicle, 6, vehicles }, { false, true, false, false, false });

	for (int i = 0; i < lastVehicle; i++) {
		CVehicle *veh = (CVehicle*)vehicles[i];
		MakeVehicleLeaveArea(veh, playerPos);
	}
}
