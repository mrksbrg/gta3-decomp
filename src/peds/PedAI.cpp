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

void
CPed::ClearLeader(void)
{
	if (!m_leader)
		return;

	m_leader = nil;
	if (IsPedInControl()) {
		SetObjective(OBJECTIVE_NONE);
		if (CharCreatedBy == MISSION_CHAR) {
			SetIdle();
		} else {
			SetWanderPath(CGeneral::GetRandomNumberInRange(0,8));
		}
	} else if (m_objective != OBJECTIVE_NONE) {
		bClearObjective = true;
	}
}

static bool
IsLeaderDrivingAway(CPed *ped)
{
	return !ped->bInVehicle && ped->m_leader->bInVehicle && ped->m_leader->m_nPedState == PED_DRIVING;
}

static bool
CanKeepObjective(CPed *ped)
{
	return ped->m_leader->m_objective == OBJECTIVE_NONE || (ped->m_leader->IsPlayer() && ped->m_leader->m_objective == OBJECTIVE_WAIT_ON_FOOT)
		|| ped->m_objective == ped->m_leader->m_objective;
}

static bool
HasLeaderLeftCar(CPed *ped)
{
	return (!ped->m_leader->bInVehicle || ped->m_leader->m_nPedState == PED_EXIT_CAR) && ped->m_objective != OBJECTIVE_WAIT_IN_CAR_THEN_GET_OUT;
}

static bool
CanLookAtTargetOfLeader(CPed *ped, CEntity *lookTargetOfLeader)
{
	return lookTargetOfLeader && ped->m_objective != OBJECTIVE_KILL_CHAR_ON_FOOT
		&& lookTargetOfLeader->IsPed() && lookTargetOfLeader != ped;
}

void
CPed::UpdateFromLeader(void)
{
	if (CTimer::GetTimeInMilliseconds() <= m_objectiveTimer)
		return;

	if (!m_leader)
		return;

	CVector leaderDist;
	if (m_leader->InVehicle())
		leaderDist = m_leader->m_pMyVehicle->GetPosition() - GetPosition();
	else
		leaderDist = m_leader->GetPosition() - GetPosition();

	if (leaderDist.Magnitude() > 30.0f) {
		if (IsPedInControl()) {
			SetObjective(OBJECTIVE_NONE);
			SetIdle();
			SetMoveState(PEDMOVE_STILL);
		}
		SetLeader(nil);
		return;
	}

	if (IsPedInControl()) {
		if (m_nWaitState == WAITSTATE_PLAYANIM_TAXI)
			WarpPedToNearLeaderOffScreen();

		if (m_leader->m_nPedState == PED_DEAD) {
			SetLeader(nil);
			SetObjective(OBJECTIVE_FLEE_ON_FOOT_TILL_SAFE);
			return;
		}
		if (!m_leader->bInVehicle) {
			if (m_leader->m_objective != OBJECTIVE_ENTER_CAR_AS_DRIVER) {
				if (bInVehicle) {
					if (m_objective != OBJECTIVE_WAIT_IN_CAR_THEN_GET_OUT && m_objective != OBJECTIVE_LEAVE_CAR)
						SetObjective(OBJECTIVE_LEAVE_CAR, m_pMyVehicle);

					return;
				}
				if (m_objective == OBJECTIVE_ENTER_CAR_AS_PASSENGER) {
					RestorePreviousObjective();
					RestorePreviousState();
				}
			}
			if (m_nPedType == PEDTYPE_PROSTITUTE && CharCreatedBy == RANDOM_CHAR) {
				SetLeader(nil);
				return;
			}
		}
		if (IsLeaderDrivingAway(this)) {
			if (m_objective != OBJECTIVE_ENTER_CAR_AS_PASSENGER && m_objective != OBJECTIVE_ENTER_CAR_AS_DRIVER) {
				if (m_leader->m_pMyVehicle->m_nNumPassengers < m_leader->m_pMyVehicle->m_nNumMaxPassengers)
					SetObjective(OBJECTIVE_ENTER_CAR_AS_PASSENGER, m_leader->m_pMyVehicle);
			}
		} else if (CanKeepObjective(this)) {

			if (m_leader->m_nPedState == PED_ATTACK) {
				CEntity *lookTargetOfLeader = m_leader->m_pLookTarget;
				if (CanLookAtTargetOfLeader(this, lookTargetOfLeader)) {

					SetObjective(OBJECTIVE_KILL_CHAR_ON_FOOT, lookTargetOfLeader);
					SetObjectiveTimer(8000);
					SetLookFlag(m_leader->m_pLookTarget, false);
					SetLookTimer(500);
				}
			} else {
				if (IsPedInControl() && m_nPedState != PED_ATTACK) {
#ifndef VC_PED_PORTS
					SetObjective(OBJECTIVE_GOTO_CHAR_ON_FOOT, m_leader);
					SetObjectiveTimer(0);
#else
					if (m_leader->m_objective == OBJECTIVE_NONE && m_objective == OBJECTIVE_NONE
						&& m_leader->m_nPedState == PED_CHAT && m_nPedState == PED_CHAT) {

						SetObjective(OBJECTIVE_NONE);
					} else {
						SetObjective(OBJECTIVE_GOTO_CHAR_ON_FOOT, m_leader);
						SetObjectiveTimer(0);
					}
#endif
				}
				if (m_nPedState == PED_IDLE && m_leader->IsPlayer()) {
					if (ScanForThreats() && m_threatEntity) {
						m_pLookTarget = m_threatEntity;
						m_pLookTarget->RegisterReference((CEntity **) &m_pLookTarget);
						TurnBody();
						if (m_attackTimer < CTimer::GetTimeInMilliseconds() && !GetWeapon()->IsTypeMelee()) {
							SetWeaponLockOnTarget(m_threatEntity);
							SetAttack(m_threatEntity);
						}
					}
				}
			}
		} else {
			switch (m_leader->m_objective) {
				case OBJECTIVE_WAIT_ON_FOOT:
				case OBJECTIVE_FLEE_ON_FOOT_TILL_SAFE:
				case OBJECTIVE_WAIT_IN_CAR:
				case OBJECTIVE_FOLLOW_ROUTE:
					SetObjective(m_leader->m_objective);
					m_objectiveTimer = m_leader->m_objectiveTimer;
					break;
				case OBJECTIVE_GUARD_SPOT:
					SetObjective(OBJECTIVE_GUARD_SPOT, m_leader->m_vecSeekPosEx);
					m_objectiveTimer = m_leader->m_objectiveTimer;
					break;
				case OBJECTIVE_KILL_CHAR_ON_FOOT:
				case OBJECTIVE_KILL_CHAR_ANY_MEANS:
				case OBJECTIVE_GOTO_CHAR_ON_FOOT:
					if (m_leader->m_pedInObjective) {
						SetObjective(m_leader->m_objective, m_leader->m_pedInObjective);
						m_objectiveTimer = m_leader->m_objectiveTimer;
					}
					break;
				case OBJECTIVE_ENTER_CAR_AS_PASSENGER:
				case OBJECTIVE_ENTER_CAR_AS_DRIVER:
					if (m_leader->m_carInObjective) {
						SetObjective(OBJECTIVE_ENTER_CAR_AS_PASSENGER, m_leader->m_carInObjective);
						return;
					}
					break;
				case OBJECTIVE_GUARD_ATTACK:
					return;
				case OBJECTIVE_HAIL_TAXI:
					m_leader = nil;
					SetObjective(OBJECTIVE_NONE);
					break;
				default:
					SetObjective(OBJECTIVE_GOTO_CHAR_ON_FOOT, m_leader);
					SetObjectiveTimer(0);
					break;
			}
		}
	} else if (bInVehicle) {
		if (HasLeaderLeftCar(this)) {

			switch (m_leader->m_objective) {
				case OBJECTIVE_ENTER_CAR_AS_PASSENGER:
				case OBJECTIVE_ENTER_CAR_AS_DRIVER:
					if (m_pMyVehicle == m_leader->m_pMyVehicle || m_pMyVehicle == m_leader->m_carInObjective)
						break;

					// fall through
				default:
					if (m_pMyVehicle && m_objective != OBJECTIVE_LEAVE_CAR) {
#ifdef VC_PED_PORTS
						m_leaveCarTimer = CTimer::GetTimeInMilliseconds() + 250;
#endif
						SetObjective(OBJECTIVE_LEAVE_CAR, m_pMyVehicle);
					}

					break;
			}
		}
	}
}

bool
CPed::CanSeeEntity(CEntity *entity, float threshold)
{
	float neededAngle = CGeneral::GetRadianAngleBetweenPoints(
		entity->GetPosition().x,
		entity->GetPosition().y,
		GetPosition().x,
		GetPosition().y);

	if (neededAngle < 0.0f)
		neededAngle += TWOPI;
	else if (neededAngle > TWOPI)
		neededAngle -= TWOPI;

	float ourAngle = m_fRotationCur;
	if (ourAngle < 0.0f)
		ourAngle += TWOPI;
	else if (ourAngle > TWOPI)
		ourAngle -= TWOPI;

	float neededTurn = Abs(neededAngle - ourAngle);

	return neededTurn < threshold || TWOPI - threshold < neededTurn;
}

static bool
IsWeaponToSelect(eWeaponType weaponType)
{
	return weaponType == WEAPONTYPE_BASEBALLBAT || weaponType == WEAPONTYPE_COLT45 || weaponType == WEAPONTYPE_UZI || weaponType == WEAPONTYPE_SHOTGUN ||
		weaponType == WEAPONTYPE_M16 || weaponType == WEAPONTYPE_SNIPERRIFLE || weaponType == WEAPONTYPE_ROCKETLAUNCHER;
}

// Only used while deciding which gun ped should switch to, if no ammo left.
bool
CPed::SelectGunIfArmed(void)
{
	for (int i = 0; i < m_maxWeaponTypeAllowed; i++) {
		if (GetWeapon(i).m_nAmmoTotal > 0) {
			eWeaponType weaponType = GetWeapon(i).m_eWeaponType;
			if (IsWeaponToSelect(weaponType)) {
				SetCurrentWeapon(i);
				return true;
			}
		}
	}
	SetCurrentWeapon(WEAPONTYPE_UNARMED);
	return false;
}

static bool
IsIndifferentToGuns(CPed *ped)
{
	return ped->IsPlayer() || !ped->IsPedInControl() || ped->CharCreatedBy == MISSION_CHAR;
}

static bool
WillCower(CPed *ped)
{
	return ped->m_pedStats->m_flags & STAT_GUN_PANIC
		&& (ped->m_nPedState != PED_ATTACK || ped->GetWeapon()->IsTypeMelee())
		&& ped->m_nPedState != PED_FLEE_ENTITY && ped->m_nPedState != PED_AIM_GUN;
}

static bool
HasReactedOrIsTooFar(CPed *ped, CPed *pedWithGun)
{
	return ped->m_nWaitState == WAITSTATE_PLAYANIM_HANDSUP || ped->m_nWaitState == WAITSTATE_PLAYANIM_HANDSCOWER ||
		(ped->GetPosition() - pedWithGun->GetPosition()).MagnitudeSqr2D() > 225.0f;
}

void
CPed::ReactToPointGun(CEntity *entWithGun)
{
	CPed *pedWithGun = (CPed*)entWithGun;
	int waitTime;

	if (IsIndifferentToGuns(this))
		return;

	if (m_leader == pedWithGun)
		return;

	if (HasReactedOrIsTooFar(this, pedWithGun))
		return;

	if (m_leader) {
		if (FindPlayerPed() == m_leader)
			return;

		ClearLeader();
	}
	if (WillCower(this)) {

		waitTime = CGeneral::GetRandomNumberInRange(3000, 6000);
		SetWaitState(WAITSTATE_PLAYANIM_HANDSCOWER, &waitTime);
		Say(SOUND_PED_HANDS_COWER);
		m_pLookTarget = pedWithGun;
		m_pLookTarget->RegisterReference((CEntity **) &m_pLookTarget);
		SetMoveState(PEDMOVE_NONE);

	} else if (m_nPedType != pedWithGun->m_nPedType) {
		if (IsGangMember() || m_nPedType == PEDTYPE_EMERGENCY || m_nPedType == PEDTYPE_FIREMAN) {
			RegisterThreatWithGangPeds(pedWithGun);
		}

		if (m_nPedType == PEDTYPE_COP) {
			if (pedWithGun->IsPlayer()) {
				((CPlayerPed*)pedWithGun)->m_pWanted->SetWantedLevelNoDrop(2);
				if (bCrouchWhenShooting || bKindaStayInSamePlace) {
					SetDuck(CGeneral::GetRandomNumberInRange(1000, 3000));
					return;
				}
			}
		}

		if (m_nPedType != PEDTYPE_COP
			&& (m_nPedState != PED_ATTACK || GetWeapon()->IsTypeMelee())
			&& (m_nPedState != PED_FLEE_ENTITY || pedWithGun->IsPlayer() && m_fleeFrom != pedWithGun)
			&& m_nPedState != PED_AIM_GUN && m_objective != OBJECTIVE_KILL_CHAR_ON_FOOT) {

			waitTime = CGeneral::GetRandomNumberInRange(3000, 6000);
			SetWaitState(WAITSTATE_PLAYANIM_HANDSUP, &waitTime);
			Say(SOUND_PED_HANDS_UP);
			m_pLookTarget = pedWithGun;
			m_pLookTarget->RegisterReference((CEntity **) &m_pLookTarget);
			SetMoveState(PEDMOVE_NONE);
			if (m_nPedState == PED_FLEE_ENTITY) {
				m_fleeFrom = pedWithGun;
				m_fleeFrom->RegisterReference((CEntity **) &m_fleeFrom);
			}

			if (FindPlayerPed() == pedWithGun && bRichFromMugging) {
				int money = CGeneral::GetRandomNumberInRange(100, 300);
				int pickupCount = money / 40 + 1;
				int moneyPerPickup = money / pickupCount;

				for (int i = 0; i < pickupCount; i++) {
					float pickupX = 1.5f * Sin((CGeneral::GetRandomNumber() % 256)/256.0f * TWOPI) + GetPosition().x;
					float pickupY = 1.5f * Cos((CGeneral::GetRandomNumber() % 256)/256.0f * TWOPI) + GetPosition().y;
					bool found = false;
					float groundZ = CWorld::FindGroundZFor3DCoord(pickupX, pickupY, GetPosition().z, &found) + 0.5f;
					if (found) {
						CPickups::GenerateNewOne(CVector(pickupX, pickupY, groundZ), MI_MONEY, PICKUP_MONEY, moneyPerPickup + (CGeneral::GetRandomNumber() & 7));
					}
				}
				bRichFromMugging = false;
			}
		}
	}
}

#ifdef VC_PED_PORTS
static bool
IsInCarBeingDriven(CPed *ped)
{
	return ped->m_nPedState == PED_DRIVING && ped->InVehicle()
	       && (ped->m_pMyVehicle->pDriver == ped || ped->m_pMyVehicle->pDriver && ped->m_pMyVehicle->pDriver->m_nPedState == PED_DRIVING && ped->m_pMyVehicle->pDriver->m_objective != OBJECTIVE_LEAVE_CAR_AND_DIE);
}
#endif

#ifdef VC_PED_PORTS
static bool
IsRandomCarCruising(CVehicle *veh)
{
	return veh->VehicleCreatedBy == RANDOM_VEHICLE
	       && (veh->GetStatus() == STATUS_SIMPLE || veh->GetStatus() == STATUS_PHYSICS)
	       && veh->AutoPilot.m_nCarMission == MISSION_CRUISE;
}
#endif

static bool
CanReactToAttacker(CPed *ourLeader, CEntity *attacker)
{
	return ourLeader != attacker && (!ourLeader || FindPlayerPed() != ourLeader)
	       && attacker->IsPed();
}

static bool
ShouldRegisterThreatWithGang(CPed *ped)
{
	return ped->IsGangMember() || ped->m_nPedType == PEDTYPE_EMERGENCY || ped->m_nPedType == PEDTYPE_FIREMAN;
}

static void
FleeFromAttacker(CPed *ped, CPed *attackerPed)
{
	ped->SetObjective(OBJECTIVE_FLEE_CHAR_ON_FOOT_TILL_SAFE, attackerPed);
	ped->SetMoveState(PEDMOVE_RUN);
	if (attackerPed->GetWeapon()->IsTypeMelee())
		ped->Say(SOUND_PED_FLEE_RUN);
}

static void
FightOrFleeAttacker(CPed *ped, CEntity *attacker, CPed *attackerPed)
{
	if (!attackerPed->GetWeapon()->IsTypeMelee() && ped->GetWeapon()->IsTypeMelee()) {
		ped->SetObjective(OBJECTIVE_FLEE_CHAR_ON_FOOT_TILL_SAFE, attacker);
		ped->SetMoveState(PEDMOVE_RUN);
	} else {
		ped->SetObjective(OBJECTIVE_KILL_CHAR_ON_FOOT, attacker);
		ped->SetObjectiveTimer(20000);
	}
}

static void
FaceOrFleeAttacker(CPed *ped, CEntity *attacker, CPed *attackerPed)
{
	if (ped->m_pedStats->m_fear <= 100 - attackerPed->m_pedStats->m_temper) {
		if (ped->m_pedStats != attackerPed->m_pedStats) {
			if (ShouldRegisterThreatWithGang(ped)) {
				ped->RegisterThreatWithGangPeds(attackerPed);
			}
			FightOrFleeAttacker(ped, attacker, attackerPed);
		}
	} else {
		FleeFromAttacker(ped, attackerPed);
	}
}

void
CPed::ReactToAttack(CEntity *attacker)
{
	if (IsPlayer() && attacker->IsPed()) {
		InformMyGangOfAttack(attacker);
		SetLookFlag(attacker, true);
		SetLookTimer(700);
		return;
	}

#ifdef VC_PED_PORTS
	if (IsInCarBeingDriven(this)) {

		if (IsRandomCarCruising(m_pMyVehicle)) {

			CCarCtrl::SwitchVehicleToRealPhysics(m_pMyVehicle);
			m_pMyVehicle->AutoPilot.m_nDrivingStyle = DRIVINGSTYLE_AVOID_CARS;
			m_pMyVehicle->AutoPilot.m_nCruiseSpeed = GAME_SPEED_TO_CARAI_SPEED * m_pMyVehicle->pHandling->Transmission.fMaxCruiseVelocity;
			m_pMyVehicle->SetStatus(STATUS_PHYSICS);
		}
	} else
#endif
	if (IsPedInControl() && (CharCreatedBy != MISSION_CHAR || bRespondsToThreats)) {
		CPed *ourLeader = m_leader;
		if (CanReactToAttacker(ourLeader, attacker)) {

			CPed *attackerPed = (CPed*)attacker; 
			if (bNotAllowedToDuck) {
				if (!attackerPed->GetWeapon()->IsTypeMelee()) {
					m_duckAndCoverTimer = CTimer::GetTimeInMilliseconds();
					return;
				}
			} else if (bCrouchWhenShooting || bKindaStayInSamePlace) {
				SetDuck(CGeneral::GetRandomNumberInRange(1000, 3000));
				return;
			}

			FaceOrFleeAttacker(this, attacker, attackerPed);
		}
	}
}

void
CPed::SetFormation(eFormation type)
{
	// FIX: Formations in GetFormationPosition were in range 1-8, whereas in here it's 0-7.
	//      To not change the behaviour, range in here tweaked by 1 with the use of enum.

	switch (m_pedFormation) {
		case FORMATION_REAR:
		case FORMATION_REAR_LEFT:
		case FORMATION_REAR_RIGHT:
		case FORMATION_FRONT_LEFT:
		case FORMATION_FRONT_RIGHT:
		case FORMATION_LEFT:
		case FORMATION_RIGHT:
		case FORMATION_FRONT:
			break;
		default:
			Error("Unknown formation type, PedAI.cpp");
			break;
	}
	m_pedFormation = type;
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
	switch (m_pedFormation) {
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
	return formationOffset + m_pedInObjective->GetPosition();
}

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
	CWorld::FindObjectsInRange(ped->GetPosition(), ENTER_CAR_MAX_DIST, true, &lastVehicle, 6, vehicles, false, true, false, false, false);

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

void
CPed::RegisterThreatWithGangPeds(CEntity *attacker)
{
	CPed *attackerPed = nil;
	if (attacker) {
		if (IsNotKillingAnyone(this)) {
			if (attacker->IsPed()) {
				attackerPed = (CPed*)attacker;
			} else {
				if (!attacker->IsVehicle())
					return;

				attackerPed = ((CVehicle*)attacker)->pDriver;
				if (!attackerPed)
					return;
			}

			if (IsPlayerOrGangMember(attackerPed)) {
				WarnNearbyGangPeds(this, attackerPed);
			}
		}
	}

	if (IsPlayerWithCar(attackerPed)) {
		if (IsNotInToyzVan(attackerPed)) {
			ChaseWithNearbyCars(this);
		}
	}
}

static bool
IsNewNode(CPathNode *testNode, CPathNode *closeNode, CPathNode *closeNode2)
{
	return testNode && testNode != closeNode && testNode != closeNode2;
}

// Some helper function which doesn't exist in og game.
inline void
SelectClosestNodeForSeek(CPed *ped, CPathNode *node, CVector2D closeDist, CVector2D farDist, CPathNode *closeNode, CPathNode *closeNode2, int runCount = 3)
{
	for (int i = 0; i < node->numLinks; i++) {

		CPathNode *testNode = &ThePaths.m_pathNodes[ThePaths.ConnectedNode(i + node->firstLink)];

		if (IsNewNode(testNode, closeNode, closeNode2)) {
			CVector2D posDiff(ped->m_vecSeekPos - testNode->GetPosition());
			float dist = posDiff.MagnitudeSqr();

			if (farDist.MagnitudeSqr() > dist) {

				if (closeDist.MagnitudeSqr() <= dist) {
					ped->m_pNextPathNode = closeNode;
					closeDist = posDiff;
				} else {
					ped->m_pNextPathNode = (closeNode2 ? closeNode2 : testNode);
					farDist = posDiff;
				}
			}

			if (--runCount > 0)
				SelectClosestNodeForSeek(ped, testNode, closeDist, farDist, closeNode, (closeNode2 ? closeNode2 : testNode), runCount);
		}
	}
}

bool
CPed::FindBestCoordsFromNodes(CVector unused, CVector *bestCoords)
{
	if (m_pNextPathNode || !bUsePedNodeSeek)
		return false;

	CVector ourPos = GetPosition();

	int closestNodeId = ThePaths.FindNodeClosestToCoors(GetPosition(), 1, 999999.9f);

	CVector seekObjPos = m_vecSeekPos;
	seekObjPos.z += 1.0f;

	if (CWorld::GetIsLineOfSightClear(ourPos, seekObjPos, true, false, false, true, false, false, false))
		return false;

	m_pNextPathNode = nil;

	CVector2D seekPosDist (m_vecSeekPos - ourPos);

	CPathNode *closestNode = &ThePaths.m_pathNodes[closestNodeId];
	CVector2D closeDist(m_vecSeekPos - closestNode->GetPosition());

	SelectClosestNodeForSeek(this, closestNode, closeDist, seekPosDist, closestNode, nil);

	// Above function decided that going to the next node is more logical than seeking the object.
	if (m_pNextPathNode) {

		CVector pathToNextNode = m_pNextPathNode->GetPosition() - ourPos;
		if (pathToNextNode.MagnitudeSqr2D() < seekPosDist.MagnitudeSqr()) {
			*bestCoords = m_pNextPathNode->GetPosition();
			return true;
		}
		m_pNextPathNode = nil;
	}

	return false;
}

static bool
CanBeUsedAsCover(CVehicle *veh)
{
	return veh->m_vecMoveSpeed.Magnitude() <= 0.02f
	       && !veh->bIsBus
	       && !veh->bIsVan
	       && !veh->bIsBig
	       && veh->m_numPedsUseItAsCover < 3;
}

static void
LookAtPedInObjective(CPed *ped)
{
	if (!ped->m_pLookTarget || ped->m_pLookTarget != ped->m_pedInObjective) {
		ped->m_pLookTarget = ped->m_pedInObjective;
		ped->m_pLookTarget->RegisterReference((CEntity **) &ped->m_pLookTarget);
	}
}

static CVehicle*
FindCarForCover(CPed *ped)
{
	CVehicle *foundVeh = nil;
	float maxDist = 225.0f;
	CVector pos = ped->GetPosition();
	int16 lastVehicle;
	CEntity *vehicles[8];
	CWorld::FindObjectsInRange(pos, CHECK_NEARBY_THINGS_MAX_DIST, true, &lastVehicle, 6, vehicles, false, true, false, false, false);

	for (int i = 0; i < lastVehicle; i++) {
		CVehicle *veh = (CVehicle*) vehicles[i];
		if (CanBeUsedAsCover(veh)) {
			float dist = (ped->GetPosition() - veh->GetPosition()).MagnitudeSqr();
			if (dist < maxDist) {
				maxDist = dist;
				foundVeh = veh;
			}
		}
	}

	return foundVeh;
}

static CVector
ChooseCoverPosition(CPed *ped, CVehicle *foundVeh)
{
	// Unused.
	// CVector lfWheelPos, rfWheelPos;
	// foundVeh->GetComponentWorldPosition(CAR_WHEEL_RF, rfWheelPos);
	// foundVeh->GetComponentWorldPosition(CAR_WHEEL_LF, lfWheelPos);
	CVector rightSide, leftSide;

	// 3 persons can use the car as cover. Found the correct position for us.
	if (foundVeh->m_numPedsUseItAsCover == 2) {
		rightSide = CVector(1.5f, -0.5f, 0.0f);
		leftSide = CVector(-1.5f, -0.5f, 0.0f);
	} else if (foundVeh->m_numPedsUseItAsCover == 1) {
		rightSide = CVector(1.5f, 0.5f, 0.0f);
		leftSide = CVector(-1.5f, 0.5f, 0.0f);
	} else if (foundVeh->m_numPedsUseItAsCover == 0) {
		rightSide = CVector(1.5f, 0.0f, 0.0f);
		leftSide = CVector(-1.5f, 0.0f, 0.0f);
	}

	CMatrix vehMatrix(foundVeh->GetMatrix());
	CVector duckAtRightSide = Multiply3x3(vehMatrix, rightSide) + foundVeh->GetPosition();

	CVector duckAtLeftSide = Multiply3x3(vehMatrix, leftSide) + foundVeh->GetPosition();

	CVector distWithPedRightSide = ped->m_pedInObjective->GetPosition() - duckAtRightSide;
	CVector distWithPedLeftSide = ped->m_pedInObjective->GetPosition() - duckAtLeftSide;

	CVector duckPos;
	if (distWithPedRightSide.MagnitudeSqr() <= distWithPedLeftSide.MagnitudeSqr())
		duckPos = duckAtLeftSide;
	else
		duckPos = duckAtRightSide;

	return duckPos;
}

static bool
CanTakeCoverAt(CPed *ped, CVector &duckPos)
{
	return CWorld::TestSphereAgainstWorld(duckPos, 0.5f, nil, true, true, true, false, false, false)
		&& CWorld::GetIsLineOfSightClear(ped->GetPosition(), duckPos, 1, 0, 0, 1, 0, 0, 0);
}

static bool
IsSeekingVehicle(CPed *ped)
{
	return ped->m_pSeekTarget && ped->m_pSeekTarget->IsVehicle();
}

static void
LeaveCover(CPed *ped)
{
	ped->bCrouchWhenShooting = false;
	ped->bKindaStayInSamePlace = false;
	ped->bIsDucking = false;
	ped->bDuckAndCover = false;
	ped->m_headingRate = 10.0f;
	ped->m_duckAndCoverTimer = CTimer::GetTimeInMilliseconds() + CGeneral::GetRandomNumberInRange(20000,30000);
	if (IsSeekingVehicle(ped))
		((CVehicle*)ped->m_pSeekTarget)->m_numPedsUseItAsCover--;
}

static void
StayInCover(CPed *ped)
{
	if (CTimer::GetTimeInMilliseconds() <= ped->m_leaveCarTimer) {
		LookAtPedInObjective(ped);
		if (!ped->bIsAimingGun)
			ped->SetAimFlag(ped->m_pedInObjective);

	} else {
		LeaveCover(ped);
	}
}

static bool
GoToCover(CPed *ped)
{
	bool justDucked = false;
	CVehicle *foundVeh = FindCarForCover(ped);
	if (foundVeh) {
		CVector duckPos = ChooseCoverPosition(ped, foundVeh);

		if (CanTakeCoverAt(ped, duckPos)) {
			ped->SetSeek(duckPos, 1.0f);
			ped->m_headingRate = 15.0f;
			ped->bIsRunning = true;
			ped->bDuckAndCover = true;
			justDucked = true;
			ped->m_leaveCarTimer = CTimer::GetTimeInMilliseconds() + 500;
			if (foundVeh->bIsLawEnforcer)
				ped->m_carInObjective = foundVeh;

			// BUG? Shouldn't we register the reference?
			ped->m_pSeekTarget = foundVeh;
			ped->ClearPointGunAt();
		} else {
			ped->m_duckAndCoverTimer = CTimer::GetTimeInMilliseconds() + CGeneral::GetRandomNumberInRange(10000, 15000);
			ped->bDuckAndCover = false;
		}
	} else {
		ped->bDuckAndCover = false;
	}
	return justDucked;
}

bool
CPed::DuckAndCover(void)
{
	if (!m_pedInObjective || CTimer::GetTimeInMilliseconds() <= m_duckAndCoverTimer)
		return false;

	if (bKindaStayInSamePlace){

		StayInCover(this);
		return false;
	}

	bool justDucked = false;
	bIsDucking = false;
	bCrouchWhenShooting = false;
	if (CTimer::GetTimeInMilliseconds() > m_leaveCarTimer) {
		justDucked = GoToCover(this);
	}

	if (!justDucked && !bDuckAndCover)
		return false;
	
	if (!Seek())
		return true;

	bKindaStayInSamePlace = true;
	bDuckAndCover = false;
	m_vecSeekPos = CVector(0.0f, 0.0f, 0.0f);
	if (IsSeekingVehicle(this))
		((CVehicle*)m_pSeekTarget)->m_numPedsUseItAsCover++;
	
	SetIdle();
	SetMoveState(PEDMOVE_STILL);
	SetMoveAnim();
	LookAtPedInObjective(this);

	m_leaveCarTimer = CTimer::GetTimeInMilliseconds() + CGeneral::GetRandomNumberInRange(3000, 6000);
	return false;
}

void
CPed::SetDuck(uint32 time)
{
	if (bIsDucking || CTimer::GetTimeInMilliseconds() <= m_duckTimer)
		return;

	if (bCrouchWhenShooting && (m_nPedState == PED_ATTACK || m_nPedState == PED_AIM_GUN)) {
		CAnimBlendAssociation *duckAssoc = RpAnimBlendClumpGetAssociation(GetClump(), ANIM_STD_DUCK_LOW);
		if (!duckAssoc || duckAssoc->blendDelta < 0.0f) {
			CAnimManager::BlendAnimation(GetClump(), ASSOCGRP_STD, ANIM_STD_DUCK_LOW, 4.0f);
			bIsDucking = true;
			m_duckTimer = CTimer::GetTimeInMilliseconds() + time;
		}
	} else {
		CAnimBlendAssociation *duckAssoc = RpAnimBlendClumpGetAssociation(GetClump(), ANIM_STD_DUCK_DOWN);
		if (!duckAssoc || duckAssoc->blendDelta < 0.0f) {
			CAnimManager::BlendAnimation(GetClump(), ASSOCGRP_STD, ANIM_STD_DUCK_DOWN, 4.0f);
			bIsDucking = true;
			m_duckTimer = CTimer::GetTimeInMilliseconds() + time;
		}
	}
}

void
CPed::Duck(void)
{
	if (CTimer::GetTimeInMilliseconds() > m_duckTimer)
		ClearDuck();
}

void
CPed::ClearDuck(void)
{
	CAnimBlendAssociation *animAssoc = RpAnimBlendClumpGetAssociation(GetClump(), ANIM_STD_DUCK_DOWN);
	if (!animAssoc) {
		animAssoc = RpAnimBlendClumpGetAssociation(GetClump(), ANIM_STD_DUCK_LOW);

		if (!animAssoc) {
			bIsDucking = false;
			return;
		}
	}

	if (!bCrouchWhenShooting)
		return;

	if (m_nPedState != PED_ATTACK && m_nPedState != PED_AIM_GUN)
		return;

	animAssoc = RpAnimBlendClumpGetAssociation(GetClump(), ANIM_STD_RBLOCK_SHOOT);
	if (!animAssoc || animAssoc->blendDelta < 0.0f) {
		CAnimManager::BlendAnimation(GetClump(), ASSOCGRP_STD, ANIM_STD_RBLOCK_SHOOT, 4.0f);
	}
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

	for (int i = 0; i < m_numNearPeds; i++)	{
		CPed *nearPed = m_nearPeds[i];
		if (nearPed && nearPed != this) {
			AskToHelpAgainst(nearPed, this, attackerPed);
		}
	}
}

static bool
CanAppearAt(CPed *ped, const CVector &appropriatePos, const CVector &warpToPos)
{
	return !TheCamera.IsSphereVisible(appropriatePos, 0.6f)
		&& CWorld::GetIsLineOfSightClear(appropriatePos, warpToPos, true, true, false, true, false, false, false)
		&& !CWorld::TestSphereAgainstWorld(appropriatePos, 0.6f, ped, true, true, false, true, false, false);
}

bool
CPed::WarpPedToNearLeaderOffScreen(void)
{
	bool teleported = false;
	if (GetIsOnScreen() || m_leaveCarTimer > CTimer::GetTimeInMilliseconds())
		return false;

	CVector warpToPos = m_leader->GetPosition();
	CVector distVec = warpToPos - GetPosition();
	float halfOfDist = distVec.Magnitude() * 0.5f;
	CVector halfNormalizedDist = distVec / halfOfDist;

	CVector appropriatePos = GetPosition();
	CVector zCorrectedPos = appropriatePos;
	int tryCount = Min(10, halfOfDist);
	for (int i = 0; i < tryCount; ++i) {
		appropriatePos += halfNormalizedDist;
		CPedPlacement::FindZCoorForPed(&zCorrectedPos);

		if (Abs(zCorrectedPos.z - warpToPos.z) >= 3.0f && Abs(zCorrectedPos.z - appropriatePos.z) >= 3.0f)
			continue;

		appropriatePos.z = zCorrectedPos.z;
		if (CanAppearAt(this, appropriatePos, warpToPos)) {
			teleported = true;
			Teleport(appropriatePos);
		}
	}
	m_leaveCarTimer = CTimer::GetTimeInMilliseconds() + 3000;
	return teleported;
}

bool
CPed::WarpPedToNearEntityOffScreen(CEntity *warpTo)
{
	bool teleported = false;
	if (GetIsOnScreen() || m_leaveCarTimer > CTimer::GetTimeInMilliseconds())
		return false;

	CVector warpToPos = warpTo->GetPosition();
	CVector distVec = warpToPos - GetPosition();
	float halfOfDist = distVec.Magnitude() * 0.5f;
	CVector halfNormalizedDist = distVec / halfOfDist;

	CVector appropriatePos = GetPosition();
	CVector zCorrectedPos = appropriatePos;
	int tryCount = Min(10, halfOfDist);
	for (int i = 0; i < tryCount; ++i) {
		appropriatePos += halfNormalizedDist;
		CPedPlacement::FindZCoorForPed(&zCorrectedPos);

		if (Abs(zCorrectedPos.z - warpToPos.z) >= 3.0f && Abs(zCorrectedPos.z - appropriatePos.z) >= 3.0f)
			continue;

		appropriatePos.z = zCorrectedPos.z;
		if (CanAppearAt(this, appropriatePos, warpToPos)) {
			teleported = true;
			Teleport(appropriatePos);
		}
	}
	m_leaveCarTimer = CTimer::GetTimeInMilliseconds() + 3000;
	return teleported;
}
