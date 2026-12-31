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

static bool
IsPlayerOrGangMember(CPed *attackerPed)
{
	return attackerPed && (attackerPed->IsPlayer() || attackerPed->IsGangMember());
}

static void
WarnNearbyGangPeds(CPed *ped, CPed *attackerPed)
{
	for (int i = 0; i < ped->m_numNearPeds; ++i) {
		CPed *nearPed = ped->m_nearPeds[i];
		if (nearPed->IsPointerValid()) {
			if (nearPed != ped && nearPed->m_nPedType == ped->m_nPedType)
				nearPed->m_fearFlags |= CPedType::GetFlag(attackerPed->m_nPedType);
		}
	}
}

static void
ChaseWithCar(CVehicle *nearVeh)
{
	if (nearVeh->IsVehicleNormal() && nearVeh->IsCar()) {
		nearVeh->AutoPilot.m_nCruiseSpeed = GAME_SPEED_TO_CARAI_SPEED * nearVeh->pHandling->Transmission.fMaxCruiseVelocity * 0.8f;
		nearVeh->AutoPilot.m_nCarMission = MISSION_RAMPLAYER_FARAWAY;
		nearVeh->SetStatus(STATUS_PHYSICS);
		nearVeh->AutoPilot.m_nTempAction = TEMPACT_NONE;
		nearVeh->AutoPilot.m_nDrivingStyle = DRIVINGSTYLE_AVOID_CARS;
	}
}

static bool
IsOtherPedOfSameType(CPed *ped, CPed *nearVehDriver)
{
	return nearVehDriver && nearVehDriver != ped && nearVehDriver->m_nPedType == ped->m_nPedType;
}

static bool
IsPlayerWithCar(CPed *attackerPed)
{
	return attackerPed && attackerPed->IsPlayer() && (attackerPed->m_nPedState == PED_CARJACK || attackerPed->bInVehicle);
}

static bool
IsNotKillingAnyone(CPed *ped)
{
	return ped->m_objective != OBJECTIVE_KILL_CHAR_ON_FOOT && ped->m_objective != OBJECTIVE_KILL_CHAR_ANY_MEANS;
}

static bool
IsNotInToyzVan(CPed *attackerPed)
{
	return !attackerPed->m_pMyVehicle || attackerPed->m_pMyVehicle->GetModelIndex() != MI_TOYZ;
}

static void
ChaseWithNearbyCars(CPed *ped)
{
	int16 lastVehicle;
	CEntity *vehicles[8];
	CWorld::FindObjectsInRange(ped->GetPosition(), { ENTER_CAR_MAX_DIST, true, &lastVehicle, 6, vehicles }, { false, true, false, false, false });

	if (lastVehicle > 8)
		lastVehicle = 8;

	for (int j = 0; j < lastVehicle; ++j) {
		CVehicle *nearVeh = (CVehicle*) vehicles[j];

		if (!(nearVeh->VehicleCreatedBy != MISSION_VEHICLE))
			continue;

		CPed *nearVehDriver = nearVeh->pDriver;

		if (IsOtherPedOfSameType(ped, nearVehDriver)) {

			ChaseWithCar(nearVeh);
		}
	}
}

static void
ChaseCarOfPlayer(CPed *ped, CPed *attackerPed)
{
	if (IsPlayerWithCar(attackerPed)) {
		if (IsNotInToyzVan(attackerPed)) {
			ChaseWithNearbyCars(ped);
		}
	}
}

static bool
IsNobodyAttacking(CEntity *attacker, CPed *&attackerPed)
{
	if (attacker->IsPed()) {
		attackerPed = (CPed*)attacker;
	} else {
		if (!attacker->IsVehicle())
			return true;

		attackerPed = ((CVehicle*)attacker)->pDriver;
		if (!attackerPed)
			return true;
	}
	return false;
}

static bool
IsAttackIgnored(CPed *ped, CEntity *attacker, CPed *&attackerPed)
{
	if (IsNotKillingAnyone(ped)) {
		if (IsNobodyAttacking(attacker, attackerPed))
			return true;


		if (IsPlayerOrGangMember(attackerPed)) {
			WarnNearbyGangPeds(ped, attackerPed);
		}
	}
	return false;
}

void
CPed::RegisterThreatWithGangPeds(CEntity *attacker)
{
	CPed *attackerPed = nil;
	if (attacker) {
		if (IsAttackIgnored(this, attacker, attackerPed))
			return;
	}

	ChaseCarOfPlayer(this, attackerPed);
}

static bool
IsKillingSomeone(CPed *ped)
{
	return ped->m_objective == OBJECTIVE_KILL_CHAR_ON_FOOT || ped->m_objective == OBJECTIVE_KILL_CHAR_ANY_MEANS;
}

static bool
WillHelpLeader(CPed *nearPed, CPed *leader, CPed *attacked)
{
	return leader && leader == attacked && nearPed->m_pedStats->m_fear < nearPed->m_pedStats->m_temper;
}

static void
AskToHelpAgainst(CPed *nearPed, CPed *ped, CPed *attackerPed)
{
	CPed *leader = nearPed->m_leader;
	if (WillHelpLeader(nearPed, leader, ped))
	{
		nearPed->SetObjective(OBJECTIVE_KILL_CHAR_ON_FOOT, attackerPed);
		nearPed->SetObjectiveTimer(30000);
	}
}

static void
AskNearPedsToHelp(CPed *ped, CPed *attackerPed)
{
	for (int i = 0; i < ped->m_numNearPeds; i++)	{
		CPed *nearPed = ped->m_nearPeds[i];
		if (nearPed && nearPed != ped) {
			AskToHelpAgainst(nearPed, ped, attackerPed);
		}
	}
}

void
CPed::InformMyGangOfAttack(CEntity *attacker)
{
	CPed *attackerPed;

	if (IsKillingSomeone(this))
		return;

	if (attacker->IsPed()) {
		attackerPed = (CPed*)attacker;
	} else {
		if (!attacker->IsVehicle())
			return;

		attackerPed = ((CVehicle*)attacker)->pDriver;
		if (!attackerPed)
			return;
	}

	if (attackerPed->m_nPedType == PEDTYPE_COP)
		return;

	AskNearPedsToHelp(this, attackerPed);
}
