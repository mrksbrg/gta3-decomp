#include "common.h"
#include "CivilianPed.h"
#include "General.h"
#include "PlayerPed.h"
#include "Wanted.h"
#include "DMAudio.h"
#include "World.h"
#include "ValueTable.h"

#ifdef PEDS_REPORT_CRIMES_ON_PHONE
static const ValueRow<eEventType, eCrimeType> CrimesForEvents[] = {
	{ EVENT_ASSAULT, CRIME_HIT_PED },
	{ EVENT_RUN_REDLIGHT, CRIME_RUN_REDLIGHT },
	{ EVENT_ASSAULT_POLICE, CRIME_HIT_COP },
	{ EVENT_GUNSHOT, CRIME_POSSESSION_GUN },
	{ EVENT_STEAL_CAR, CRIME_STEAL_CAR },
	{ EVENT_HIT_AND_RUN, CRIME_RUNOVER_PED },
	{ EVENT_HIT_AND_RUN_COP, CRIME_RUNOVER_COP },
	{ EVENT_SHOOT_PED, CRIME_SHOOT_PED },
	{ EVENT_SHOOT_COP, CRIME_SHOOT_COP },
	{ EVENT_PED_SET_ON_FIRE, CRIME_PED_BURNED },
	{ EVENT_COP_SET_ON_FIRE, CRIME_COP_BURNED },
	{ EVENT_CAR_SET_ON_FIRE, CRIME_VEHICLE_BURNED },
};

eCrimeType
EventTypeToCrimeType(eEventType event)
{
	eCrimeType crime;
	crime = FindValue<eEventType, eCrimeType>(CrimesForEvents, event, CRIME_NONE);
	return crime;
}
#endif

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
WalkAwayFromExplosion(CCivilianPed *civilian, const CVector2D &eventDistVec)
{
	float eventHeading = CGeneral::GetRadianAngleBetweenPoints(eventDistVec.x, eventDistVec.y, 0.0f, 0.0f);
	eventHeading = CGeneral::LimitRadianAngle(eventHeading);
	if (eventHeading < 0.0f)
		eventHeading = eventHeading + TWOPI;

	civilian->SetWanderPath(eventHeading / 8.0f);
}

static void
ReactToFarExplosion(CCivilianPed *civilian, const CVector2D &eventDistVec)
{
	if (civilian->bGonnaInvestigateEvent) {
		if (civilian->CharCreatedBy != MISSION_CHAR && !civilian->IsGangMember())
			civilian->SetInvestigateEvent(EVENT_EXPLOSION, civilian->m_eventOrThreat, { 6.0f, 30000 }, 0.0f);

	} else {
		WalkAwayFromExplosion(civilian, eventDistVec);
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

static bool
IsAttackingSomeone(CCivilianPed *civilian)
{
	return civilian->m_objective == OBJECTIVE_KILL_CHAR_ON_FOOT || civilian->m_objective == OBJECTIVE_KILL_CHAR_ANY_MEANS;
}

static void
LookAroundWhileBusy(CCivilianPed *civilian)
{
	if (civilian->m_objective == OBJECTIVE_GUARD_SPOT)
		return;

	if (IsAttackingSomeone(civilian)) {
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

static bool
IsPlayerChasedByPolice(CPed *threatPed)
{
	return threatPed->IsPlayer() && FindPlayerPed()->m_pWanted->m_CurrentCops != 0;
}

static void
FleeOrFight(CCivilianPed *civilian, CPed *threatPed, float threatDistSqr)
{
	if (civilian->m_pedStats->m_temper <= civilian->m_pedStats->m_fear) {
		FleeOrReport(civilian, threatPed, threatDistSqr);
	} else if (civilian->m_objective != OBJECTIVE_NONE || civilian->GetWeapon()->IsTypeMelee()) {
		FleeCarefully(civilian, threatDistSqr);
	} else if (IsPlayerChasedByPolice(threatPed))  {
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

#ifdef PEDS_REPORT_CRIMES_ON_PHONE
static bool
DoesNotReport(CCivilianPed *civilian, eCrimeType crime, bool eligibleToReport)
{
	return !eligibleToReport || !civilian->RunToReportCrime(crime);
}
#endif

static void
InvestigateDeadPed(CCivilianPed *civilian)
{
	bool investigateDeadPed = IsKillerGone(civilian);

#ifdef PEDS_REPORT_CRIMES_ON_PHONE
	int32 eventId = civilian->CheckForPlayerCrimes((CPed*)civilian->m_pEventEntity);
	eCrimeType crime = (eventId == -1 ? CRIME_NONE : EventTypeToCrimeType(gaEvent[eventId].type));
	bool eligibleToReport = crime != CRIME_NONE && civilian->m_pedStats->m_fear <= civilian->m_pedStats->m_lawfulness && civilian->m_pedStats->m_temper <= civilian->m_pedStats->m_fear;
	if (civilian->IsGangMember() || DoesNotReport(civilian, crime, eligibleToReport))
#endif
	if (investigateDeadPed)
		civilian->SetInvestigateEvent(EVENT_DEAD_PED, CVector2D(civilian->m_pEventEntity->GetPosition()), { 1.0f, 20000 }, 0.0f);
}

static void
FleeFromDeadPed(CCivilianPed *civilian)
{
#ifdef PEDS_REPORT_CRIMES_ON_PHONE
	int32 eventId = civilian->CheckForPlayerCrimes((CPed*)civilian->m_pEventEntity);
	eCrimeType crime = (eventId == -1 ? CRIME_NONE : EventTypeToCrimeType(gaEvent[eventId].type));
	bool eligibleToReport = crime != CRIME_NONE && civilian->m_pedStats->m_fear <= civilian->m_pedStats->m_lawfulness && civilian->m_pedStats->m_temper <= civilian->m_pedStats->m_fear;
	if(DoesNotReport(civilian, crime, eligibleToReport))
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

#ifdef PEDS_REPORT_CRIMES_ON_PHONE
static void
ReportCrimeOrFlee(CCivilianPed *civilian, bool youShouldRunEventually)
{
	int32 eventId = civilian->CheckForPlayerCrimes(nil);
	eCrimeType crime = (eventId == -1 ? CRIME_NONE : EventTypeToCrimeType(gaEvent[eventId].type));
	bool eligibleToReport = crime != CRIME_NONE && civilian->m_pedStats->m_fear <= civilian->m_pedStats->m_lawfulness;

	if (DoesNotReport(civilian, crime, eligibleToReport) && youShouldRunEventually) {
		civilian->SetFindPathAndFlee(civilian->m_threatEntity, 10000, true);
	}
}
#endif

static bool
FightOrFlee(CCivilianPed *civilian, CPed *threatPed)
{
	bool dontGoToPhone = false;
	if (IsPlayerChasedByPolice(threatPed)) {
		if (IsAttackingSomeone(civilian)) {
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
	return dontGoToPhone;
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
#ifdef PEDS_REPORT_CRIMES_ON_PHONE
				dontGoToPhone = FightOrFlee(civilian, threatPed);
#else
				FightOrFlee(civilian, threatPed);
#endif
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
		ReportCrimeOrFlee(civilian, youShouldRunEventually);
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
