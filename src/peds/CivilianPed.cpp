#include "common.h"

#include "CivilianPed.h"
#include "Phones.h"
#include "General.h"
#include "PlayerPed.h"
#include "Wanted.h"
#include "DMAudio.h"
#include "World.h"
#include "Vehicle.h"
#include "SurfaceTable.h"

#ifdef PEDS_REPORT_CRIMES_ON_PHONE
eCrimeType
EventTypeToCrimeType(eEventType event)
{
	eCrimeType crime;
	switch (event) {
	case EVENT_ASSAULT: crime = CRIME_HIT_PED; break;
	case EVENT_RUN_REDLIGHT: crime = CRIME_RUN_REDLIGHT; break;
	case EVENT_ASSAULT_POLICE: crime = CRIME_HIT_COP; break;
	case EVENT_GUNSHOT: crime = CRIME_POSSESSION_GUN; break;
	case EVENT_STEAL_CAR: crime = CRIME_STEAL_CAR; break;
	case EVENT_HIT_AND_RUN: crime = CRIME_RUNOVER_PED; break;
	case EVENT_HIT_AND_RUN_COP: crime = CRIME_RUNOVER_COP; break;
	case EVENT_SHOOT_PED: crime = CRIME_SHOOT_PED; break;
	case EVENT_SHOOT_COP: crime = CRIME_SHOOT_COP; break;
	case EVENT_PED_SET_ON_FIRE: crime = CRIME_PED_BURNED; break;
	case EVENT_COP_SET_ON_FIRE: crime = CRIME_COP_BURNED; break;
	case EVENT_CAR_SET_ON_FIRE: crime = CRIME_VEHICLE_BURNED; break;
	default: crime = CRIME_NONE; break;
	}
	return crime;
}
#endif

CCivilianPed::CCivilianPed(ePedType pedtype, uint32 mi) : CPed(pedtype)
{
	SetModelIndex(mi);
	for (int i = 0; i < ARRAY_SIZE(m_nearPeds); i++) {
		m_nearPeds[i] = nil;
	}
}

static bool
IsBusy(CPed *ped)
{
	return CTimer::GetTimeInMilliseconds() <= ped->m_fleeTimer || ped->m_objective != OBJECTIVE_NONE && !ped->bRespondsToThreats
		|| !ped->IsPedInControl();
}

static void
FleeOrReport(CCivilianPed *civilian, CPed *threatPed, float threatDistSqr)
{
	if (!threatPed->IsPlayer() || !civilian->RunToReportCrime(CRIME_POSSESSION_GUN)) {
		if (threatDistSqr < sq(10.0f)) {
			civilian->Say(SOUND_PED_FLEE_SPRINT);
			civilian->SetFindPathAndFlee(civilian->m_threatEntity, 10000);
		} else {
			civilian->SetFindPathAndFlee(civilian->m_threatEntity->GetPosition(), 5000, true);
		}
	}
}

static void
ReactToFarExplosion(CCivilianPed *civilian, const CVector2D &eventDistVec)
{
	if (civilian->bGonnaInvestigateEvent) {
		if (civilian->CharCreatedBy != MISSION_CHAR && !civilian->IsGangMember())
			civilian->SetInvestigateEvent(EVENT_EXPLOSION, civilian->m_eventOrThreat, 6.0f, 30000, 0.0f);

	} else {
		float eventHeading = CGeneral::GetRadianAngleBetweenPoints(eventDistVec.x, eventDistVec.y, 0.0f, 0.0f);
		eventHeading = CGeneral::LimitRadianAngle(eventHeading);
		if (eventHeading < 0.0f)
			eventHeading = eventHeading + TWOPI;

		civilian->SetWanderPath(eventHeading / 8.0f);
	}
}

static void
ReactToExplosion(CCivilianPed *civilian)
{
	CVector2D eventDistVec = civilian->m_eventOrThreat - civilian->GetPosition();
	float eventDistSqr = eventDistVec.MagnitudeSqr();
	if (eventDistSqr < sq(20.0f)) {
		civilian->Say(SOUND_PED_FLEE_SPRINT);
		civilian->SetFlee(civilian->m_eventOrThreat, 2000);
		float angleToFace = CGeneral::GetRadianAngleBetweenPoints(
			civilian->m_eventOrThreat.x, civilian->m_eventOrThreat.y,
			civilian->GetPosition().x, civilian->GetPosition().y);
		civilian->SetLookFlag(angleToFace, true);
		civilian->SetLookTimer(500);
	} else if (eventDistSqr < sq(40.0f)) {
		ReactToFarExplosion(civilian, eventDistVec);
	}
}

static void
LookAroundWhileBusy(CCivilianPed *civilian)
{
	if (civilian->m_objective == OBJECTIVE_GUARD_SPOT)
		return;

	if (civilian->m_objective == OBJECTIVE_KILL_CHAR_ON_FOOT || civilian->m_objective == OBJECTIVE_KILL_CHAR_ANY_MEANS) {
		if (civilian->m_pedInObjective && civilian->m_pedInObjective->IsPlayer())
			return;
	}
	if (CTimer::GetTimeInMilliseconds() <= civilian->m_lookTimer)
		return;

	uint32 closestThreatFlag = civilian->ScanForThreats();
	if (closestThreatFlag == PED_FLAG_EXPLOSION) {
		float angleToFace = CGeneral::GetRadianAngleBetweenPoints(
			civilian->m_eventOrThreat.x,  civilian->m_eventOrThreat.y,
			civilian->GetPosition().x, civilian->GetPosition().y);
		civilian->SetLookFlag(angleToFace, true);
		civilian->SetLookTimer(500);

	} else if (closestThreatFlag == PED_FLAG_GUN) {
		civilian->SetLookFlag(civilian->m_threatEntity, true);
		civilian->SetLookTimer(500);
	}
}

static void
FleeFromGun(CCivilianPed *civilian, float threatDistSqr)
{
	if (threatDistSqr < sq(10.0f)) {
		civilian->Say(SOUND_PED_FLEE_SPRINT);
		civilian->SetFindPathAndFlee(civilian->m_threatEntity, 10000);
		civilian->SetMoveState(PEDMOVE_SPRINT);
	} else {
		civilian->Say(SOUND_PED_FLEE_SPRINT);
		civilian->SetFindPathAndFlee(civilian->m_threatEntity, 5000);
		civilian->SetMoveState(PEDMOVE_RUN);
	}
}

static void
FleeCarefully(CCivilianPed *civilian, float threatDistSqr)
{
	civilian->SetFindPathAndFlee(civilian->m_threatEntity, 5000);
	if (threatDistSqr < sq(20.0f)) {
		civilian->SetMoveState(PEDMOVE_RUN);
		civilian->Say(SOUND_PED_FLEE_SPRINT);
	} else {
		civilian->SetMoveState(PEDMOVE_WALK);
	}
}

static void
FleeOrFight(CCivilianPed *civilian, CPed *threatPed, float threatDistSqr)
{
	if (civilian->m_pedStats->m_temper <= civilian->m_pedStats->m_fear) {
		FleeOrReport(civilian, threatPed, threatDistSqr);
	} else if (civilian->m_objective != OBJECTIVE_NONE || civilian->GetWeapon()->IsTypeMelee()) {
		FleeCarefully(civilian, threatDistSqr);
	} else if (threatPed->IsPlayer() && FindPlayerPed()->m_pWanted->m_CurrentCops != 0)  {
		civilian->SetFindPathAndFlee(civilian->m_threatEntity, 5000);
		if (threatDistSqr < sq(10.0f)) {
			civilian->SetMoveState(PEDMOVE_RUN);
		} else {
			civilian->SetMoveState(PEDMOVE_WALK);
		}
	} else {
		civilian->SetObjective(OBJECTIVE_KILL_CHAR_ON_FOOT, civilian->m_threatEntity);
	}
}

static void
ReactToGun(CCivilianPed *civilian)
{
	CPed *threatPed = (CPed*)civilian->m_threatEntity;
	float threatDistSqr = (civilian->m_threatEntity->GetPosition() - civilian->GetPosition()).MagnitudeSqr2D();
	if (civilian->m_pedStats->m_fear <= civilian->m_pedStats->m_lawfulness) {
		FleeOrFight(civilian, threatPed, threatDistSqr);
	} else {
		FleeFromGun(civilian, threatDistSqr);
	}
	civilian->SetLookFlag(civilian->m_threatEntity, false);
	civilian->SetLookTimer(500);
}

static bool
IsKillerGone(CCivilianPed *civilian)
{
	bool investigateDeadPed = true;
	CEntity *killerOfDeadPed = ((CPed*)civilian->m_pEventEntity)->m_threatEntity;
	if (killerOfDeadPed && killerOfDeadPed->IsPed()) {
		CVector killerPos = killerOfDeadPed->GetPosition();
		CVector deadPedPos = civilian->m_pEventEntity->GetPosition();
		if (CVector2D(killerPos - deadPedPos).MagnitudeSqr() < sq(10.0f))
			investigateDeadPed = false;
	}
	return investigateDeadPed;
}

static void
InvestigateDeadPed(CCivilianPed *civilian)
{
	bool investigateDeadPed = IsKillerGone(civilian);

#ifdef PEDS_REPORT_CRIMES_ON_PHONE
	int32 eventId = civilian->CheckForPlayerCrimes((CPed*)civilian->m_pEventEntity);
	eCrimeType crime = (eventId == -1 ? CRIME_NONE : EventTypeToCrimeType(gaEvent[eventId].type));
	bool eligibleToReport = crime != CRIME_NONE && civilian->m_pedStats->m_fear <= civilian->m_pedStats->m_lawfulness && civilian->m_pedStats->m_temper <= civilian->m_pedStats->m_fear;
	if (civilian->IsGangMember() || !eligibleToReport || !civilian->RunToReportCrime(crime))
#endif
	if (investigateDeadPed)
		civilian->SetInvestigateEvent(EVENT_DEAD_PED, CVector2D(civilian->m_pEventEntity->GetPosition()), 1.0f, 20000, 0.0f);
}

static void
FleeFromDeadPed(CCivilianPed *civilian)
{
#ifdef PEDS_REPORT_CRIMES_ON_PHONE
	int32 eventId = civilian->CheckForPlayerCrimes((CPed*)civilian->m_pEventEntity);
	eCrimeType crime = (eventId == -1 ? CRIME_NONE : EventTypeToCrimeType(gaEvent[eventId].type));
	bool eligibleToReport = crime != CRIME_NONE && civilian->m_pedStats->m_fear <= civilian->m_pedStats->m_lawfulness && civilian->m_pedStats->m_temper <= civilian->m_pedStats->m_fear;
	if(!eligibleToReport || !civilian->RunToReportCrime(crime))
#endif
	{
		civilian->SetFindPathAndFlee(civilian->m_pEventEntity, 5000);
		civilian->SetMoveState(PEDMOVE_RUN);
	}
}

static void
ReactToDeadPed(CCivilianPed *civilian)
{
	float eventDistSqr = (civilian->m_pEventEntity->GetPosition() - civilian->GetPosition()).MagnitudeSqr2D();
	if (civilian->IsGangMember() && civilian->m_nPedType == ((CPed*)civilian->m_pEventEntity)->m_nPedType) {
		if (eventDistSqr < sq(5.0f)) {
			civilian->SetFindPathAndFlee(civilian->m_pEventEntity, 2000);
			civilian->SetMoveState(PEDMOVE_RUN);
		}
	} else if (civilian->IsGangMember() || eventDistSqr > sq(5.0f)) {
		InvestigateDeadPed(civilian);

	} else {
		FleeFromDeadPed(civilian);
	}
}

static bool
DaresToFight(CCivilianPed *civilian, CPed *threatPed)
{
	return civilian->m_pedStats->m_fear <= 100 - threatPed->m_pedStats->m_temper && threatPed->m_nPedType != PEDTYPE_COP;
}

static bool
HasEnoughWeapon(CCivilianPed *civilian, CPed *threatPed)
{
	return threatPed->GetWeapon(civilian->m_currentWeapon).IsTypeMelee() || !civilian->GetWeapon()->IsTypeMelee();
}

static void
ReactToOtherThreat(CCivilianPed *civilian)
{
#ifdef PEDS_REPORT_CRIMES_ON_PHONE
	bool youShouldRunEventually = false;
	bool dontGoToPhone = false;
#endif
	if (civilian->m_threatEntity && civilian->m_threatEntity->IsPed()) {
		CPed *threatPed = (CPed*)civilian->m_threatEntity;
		if (DaresToFight(civilian, threatPed)) {
			if (HasEnoughWeapon(civilian, threatPed)) {
				if (threatPed->IsPlayer() && FindPlayerPed()->m_pWanted->m_CurrentCops != 0) {
					if (civilian->m_objective == OBJECTIVE_KILL_CHAR_ON_FOOT || civilian->m_objective == OBJECTIVE_KILL_CHAR_ANY_MEANS) {
#ifdef PEDS_REPORT_CRIMES_ON_PHONE
						dontGoToPhone = true;
#endif
						civilian->SetFindPathAndFlee(civilian->m_threatEntity, 10000);
					}
				} else {
#ifdef PEDS_REPORT_CRIMES_ON_PHONE
					dontGoToPhone = true;
#endif
					civilian->SetObjective(OBJECTIVE_KILL_CHAR_ON_FOOT, civilian->m_threatEntity);
				}
			}
		} else {
#ifdef PEDS_REPORT_CRIMES_ON_PHONE
			youShouldRunEventually = true;
#else
			civilian->SetFindPathAndFlee(civilian->m_threatEntity, 10000, true);
#endif
		}
	}

#ifdef PEDS_REPORT_CRIMES_ON_PHONE
	if (!dontGoToPhone) {
		int32 eventId = civilian->CheckForPlayerCrimes(nil);
		eCrimeType crime = (eventId == -1 ? CRIME_NONE : EventTypeToCrimeType(gaEvent[eventId].type));
		bool eligibleToReport = crime != CRIME_NONE && civilian->m_pedStats->m_fear <= civilian->m_pedStats->m_lawfulness;

		if ((!eligibleToReport || !civilian->RunToReportCrime(crime)) && youShouldRunEventually) {
			civilian->SetFindPathAndFlee(civilian->m_threatEntity, 10000, true);
		}
	}
#endif
}

void
CCivilianPed::CivilianAI(void)
{
	if (IsBusy(this))  {

		LookAroundWhileBusy(this);
		return;
	}
	uint32 closestThreatFlag = ScanForThreats();
	if (closestThreatFlag == PED_FLAG_GUN) {
		if (!m_threatEntity || !m_threatEntity->IsPed())
			return;

		ReactToGun(this);
	} else if (closestThreatFlag == PED_FLAG_DEADPEDS) {
		ReactToDeadPed(this);
	} else if (closestThreatFlag == PED_FLAG_EXPLOSION) {
		ReactToExplosion(this);
	} else {
		ReactToOtherThreat(this);
	}
}

static void
PayHooker(void)
{
	int playerMoney = CWorld::Players[CWorld::PlayerInFocus].m_nMoney;
	if (playerMoney <= 1) {
		CWorld::Players[CWorld::PlayerInFocus].m_nSexFrequency = 250;
	} else {
		CWorld::Players[CWorld::PlayerInFocus].m_nMoney = Max(0, playerMoney - 1);
	}
	CWorld::Players[CWorld::PlayerInFocus].m_nNextSexMoneyUpdateTime = CTimer::GetTimeInMilliseconds() + 1000;
}

static void
PayOrLeave(CCivilianPed *civilian)
{
	int playerSexFrequency = CWorld::Players[CWorld::PlayerInFocus].m_nSexFrequency;
	if (CWorld::Players[CWorld::PlayerInFocus].m_nMoney >= 10 && playerSexFrequency > 250) {
			CWorld::Players[CWorld::PlayerInFocus].m_nNextSexFrequencyUpdateTime = CTimer::GetTimeInMilliseconds() + playerSexFrequency;
			if (playerSexFrequency >= 350) {
				CWorld::Players[CWorld::PlayerInFocus].m_nSexFrequency = Max(250, playerSexFrequency - 30);
			} else {
				CWorld::Players[CWorld::PlayerInFocus].m_nSexFrequency = Max(250, playerSexFrequency - 10);
			}

			civilian->m_pMyVehicle->pDriver->m_fHealth = Min(125.0f, 1.0f + civilian->m_pMyVehicle->pDriver->m_fHealth);
			if (CWorld::Players[CWorld::PlayerInFocus].m_nSexFrequency == 250)
				CWorld::Players[CWorld::PlayerInFocus].m_nNextSexFrequencyUpdateTime = CTimer::GetTimeInMilliseconds() + 3000;
	} else {
		civilian->bWanderPathAfterExitingCar = true;
		CWorld::Players[CWorld::PlayerInFocus].m_pHooker = nil;
		civilian->SetObjective(OBJECTIVE_LEAVE_CAR, civilian->m_pMyVehicle);
	}
}

static void
FollowInFormation(CCivilianPed *civilian)
{
	if (civilian->m_moved.Magnitude() == 0.0f) {
		if (civilian->m_pedInObjective->m_nMoveState == PEDMOVE_STILL)
			civilian->m_fRotationDest = civilian->m_pedInObjective->m_fRotationCur;
	}
}

static void
ResetSexFrequency(void)
{
	CWorld::Players[CWorld::PlayerInFocus].m_nNextSexFrequencyUpdateTime = CTimer::GetTimeInMilliseconds() + 3000;
	int playerSexFrequency = CWorld::Players[CWorld::PlayerInFocus].m_nSexFrequency;
	if (playerSexFrequency >= 1000 || playerSexFrequency <= 250)
		CWorld::Players[CWorld::PlayerInFocus].m_nSexFrequency = 1200;
	else
		CWorld::Players[CWorld::PlayerInFocus].m_nSexFrequency = 250;
}

static void
StopNearPeds(CCivilianPed *civilian)
{
	for (int j = 0; j < civilian->m_numNearPeds; ++j) {
		CPed *nearPed = civilian->m_nearPeds[j];
		if (nearPed->m_nPedType == civilian->m_nPedType && nearPed->m_nPedState == PED_WANDER_PATH) {
			nearPed->SetPedState(PED_UNKNOWN);
		}
	}
}

static void
StandWithNearPeds(CCivilianPed *civilian)
{
	int pedsInSameState = 0;
	civilian->Idle();
	for (int i = 0; i < civilian->m_numNearPeds; ++i) {
		CPed *nearPed = civilian->m_nearPeds[i];
		if (nearPed->m_nPedType == civilian->m_nPedType && nearPed->m_nPedState == PED_UNKNOWN) {
			++pedsInSameState;
		}
	}
	if (pedsInSameState < 5) {
		StopNearPeds(civilian);
	}
}

static bool
IsGoingToArea(CCivilianPed *civilian)
{
	return civilian->m_objective == OBJECTIVE_GOTO_AREA_ON_FOOT || civilian->m_objective == OBJECTIVE_RUN_TO_AREA;
}

static bool
IsFollowingMovingPed(CCivilianPed *civilian)
{
	return civilian->m_objective == OBJECTIVE_GOTO_CHAR_ON_FOOT
		&& civilian->m_pedInObjective && civilian->m_pedInObjective->m_nMoveState != PEDMOVE_STILL;
}

static void
GoOnWithObjective(CCivilianPed *civilian)
{
	if (civilian->m_objective == OBJECTIVE_FOLLOW_CHAR_IN_FORMATION) {
		FollowInFormation(civilian);
	} else if (IsFollowingMovingPed(civilian)) {
		civilian->SetMoveState(civilian->m_pedInObjective->m_nMoveState);
	} else if (IsGoingToArea(civilian)) {
		civilian->SetIdle();
	} else {
		civilian->RestorePreviousState();
	}
}

static void
ArriveAtSeekPosition(CCivilianPed *civilian)
{
	if (IsGoingToArea(civilian) && civilian->m_pNextPathNode) {
		civilian->m_pNextPathNode = nil;
#ifdef PEDS_REPORT_CRIMES_ON_PHONE
	} else if (civilian->bRunningToPhone && civilian->m_objective < OBJECTIVE_FLEE_ON_FOOT_TILL_SAFE) {
		if (crimeReporters[civilian->m_phoneId] != civilian) {
			civilian->RestorePreviousState();
			civilian->m_phoneId = -1;
			civilian->bRunningToPhone = false;
		} else {
			civilian->m_facePhoneStart = true;
			civilian->SetPedState(PED_FACE_PHONE);
		}
#else
	} else if (civilian->bRunningToPhone) {
		if (gPhoneInfo.m_aPhones[civilian->m_phoneId].m_nState != PHONE_STATE_FREE) {
			civilian->RestorePreviousState();
			civilian->m_phoneId = -1;
		} else {
			gPhoneInfo.m_aPhones[civilian->m_phoneId].m_nState = PHONE_STATE_REPORTING_CRIME;
			civilian->SetPedState(PED_FACE_PHONE);
		}
#endif
	} else if (civilian->m_objective != OBJECTIVE_KILL_CHAR_ANY_MEANS && civilian->m_objective != OBJECTIVE_KILL_CHAR_ON_FOOT) {
		GoOnWithObjective(civilian);
	}
}

static void
LeaveUnsuitedCar(CCivilianPed *civilian)
{
	civilian->bWanderPathAfterExitingCar = true;
	CWorld::Players[CWorld::PlayerInFocus].m_pHooker = nil;
	civilian->SetObjective(OBJECTIVE_LEAVE_CAR, civilian->m_pMyVehicle);
}

static void
LeaveCarHealthy(CCivilianPed *civilian)
{
	civilian->bWanderPathAfterExitingCar = true;
	CWorld::Players[CWorld::PlayerInFocus].m_pHooker = nil;
	civilian->m_pMyVehicle->pDriver->m_fHealth = 125.0f;
	civilian->SetObjective(OBJECTIVE_LEAVE_CAR, civilian->m_pMyVehicle);
}

static bool
IsOffRoad(const CColPoint &foundCol)
{
	return foundCol.surfaceB != SURFACE_DEFAULT && foundCol.surfaceB != SURFACE_TARMAC && foundCol.surfaceB != SURFACE_PAVEMENT;
}

static void
RideInParkedCar(CCivilianPed *civilian)
{
	CColPoint foundCol;
	CEntity* foundEnt;

	CWorld::ProcessVerticalLine(civilian->m_pMyVehicle->GetPosition(), -100.0f,
		foundCol, foundEnt, true, false, false, false, false, false, nil);

	if (civilian->m_pMyVehicle->m_vecMoveSpeed.MagnitudeSqr() < sq(0.01f)
		&& IsOffRoad(foundCol)) {

		if (civilian->m_pMyVehicle->CarHasRoof()) {
			civilian->m_pMyVehicle->ApplyTurnForce(0.0f, 0.0f, CGeneral::GetRandomNumberInRange(-0.8f, -1.2f) * civilian->m_fMass,
				civilian->GetPosition().x - civilian->m_pMyVehicle->GetPosition().x, civilian->GetPosition().y - civilian->m_pMyVehicle->GetPosition().y, 0.0f);

			DMAudio.PlayOneShot(civilian->m_pMyVehicle->m_audioEntityId, SOUND_CAR_JERK, 0.0f);

			PayOrLeave(civilian);
		} else {
			LeaveCarHealthy(civilian);
		}
	} else {
		ResetSexFrequency();
	}
}

static bool
IsPlayerDriving(CCivilianPed *civilian)
{
	return civilian->m_nPedState == PED_DRIVING
		&& civilian->m_pMyVehicle->pDriver && civilian->m_pMyVehicle->pDriver->IsPlayer() && civilian->m_pMyVehicle->pDriver->m_nPedState == PED_DRIVING;
}

static void
RideWithPlayer(CCivilianPed *civilian)
{
	if (CTimer::GetTimeInMilliseconds() > CWorld::Players[CWorld::PlayerInFocus].m_nNextSexFrequencyUpdateTime) {
		if (IsPlayerDriving(civilian)) {
			RideInParkedCar(civilian);
		} else {
			LeaveUnsuitedCar(civilian);
		}
	}
}

void
CCivilianPed::ProcessControl(void)
{
	if (m_nZoneLevel > LEVEL_GENERIC && m_nZoneLevel != CCollision::ms_collisionInMemory)
		return;

	CPed::ProcessControl();

	if (bWasPostponed)
		return;

	if (DyingOrDead())
		return;

	GetWeapon()->Update(m_audioEntityId);
	switch (m_nPedState) {
		case PED_WANDER_RANGE:
		case PED_WANDER_PATH:
			if (IsVisible())
				ScanForInterestingStuff();
			break;
		case PED_SEEK_ENTITY:
			if (!m_pSeekTarget) {
				RestorePreviousState();
				break;
			}
			m_vecSeekPos = m_pSeekTarget->GetPosition();

			// fall through
		case PED_SEEK_POS:
			if (Seek()) {
				ArriveAtSeekPosition(this);
			}
			break;
		case PED_FACE_PHONE:
			if (FacePhone())
				SetPedState(PED_MAKE_CALL);
			break;
		case PED_MAKE_CALL:
			if (MakePhonecall())
				SetWanderPath(CGeneral::GetRandomNumber() & 7);
			break;
		case PED_MUG:
			Mug();
			break;
		case PED_SOLICIT:
			Solicit();
			break;
		case PED_UNKNOWN:
		{
			StandWithNearPeds(this);
			break;
		}
		case PED_DRIVING:
			if (m_nPedType != PEDTYPE_PROSTITUTE)
				break;

			if (CWorld::Players[CWorld::PlayerInFocus].m_pHooker != this)
				break;

			RideWithPlayer(this);

			if (CTimer::GetTimeInMilliseconds() > CWorld::Players[CWorld::PlayerInFocus].m_nNextSexMoneyUpdateTime) {
				PayHooker();
			}
			break;
		default:
			break;
	}
	if (IsPedInControl())
		CivilianAI();

	if (CTimer::GetTimeInMilliseconds() > m_timerUnused) {
		m_stateUnused = 0;
		m_timerUnused = 0;
	}

	if (m_moved.Magnitude() > 0.0f)
		Avoid();
}

// It's "CPhoneInfo::ProcessNearestFreePhone" in PC IDB but that's not true, someone made it up.
bool
CPed::RunToReportCrime(eCrimeType crimeToReport)
{
#ifdef PEDS_REPORT_CRIMES_ON_PHONE
	if (bRunningToPhone) {
		if (!isPhoneAvailable(m_phoneId) && crimeReporters[m_phoneId] != this) {
			crimeReporters[m_phoneId] = nil;
			m_phoneId = -1;
			bIsRunning = false;
			ClearSeek(); // clears bRunningToPhone
			return false;
		}

		return true;
	}
#else
	// They changed true into false to make this function unusable. So running to phone actually starts but first frame after that cancels it.
	if (m_nPedState == PED_SEEK_POS)
		return false;
#endif

	CVector pos = GetPosition();
	int phoneId = gPhoneInfo.FindNearestFreePhone(&pos);

	if (phoneId == -1)
		return false;

	CPhone *phone = &gPhoneInfo.m_aPhones[phoneId];
#ifndef PEDS_REPORT_CRIMES_ON_PHONE
	if (phone->m_nState != PHONE_STATE_FREE)
		return false;
#else
	crimeReporters[phoneId] = this;
#endif

	bRunningToPhone = true;
	SetSeek(phone->m_pEntity->GetMatrix() * -phone->m_pEntity->GetForward(), 1.0f); // original: phone.m_vecPos, 0.3f
	SetMoveState(PEDMOVE_RUN);
	bIsRunning = true; // not there in original
	m_phoneId = phoneId;
	m_crimeToReportOnPhone = crimeToReport;
	return true;
}
