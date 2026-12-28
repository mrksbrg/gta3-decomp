#include "common.h"
#include "World.h"
#include "PlayerPed.h"
#include "CopPed.h"
#include "General.h"
#include "CarCtrl.h"
#include "CopPatrol.h"

static void
GetIntoPoliceCar(CCopPed *cop)
{
	if (cop->m_pMyVehicle->pDriver) {
		if (cop->m_pMyVehicle->pDriver->m_nPedType == PEDTYPE_COP) {
			if (cop->m_objective != OBJECTIVE_ENTER_CAR_AS_PASSENGER)
				cop->SetObjective(OBJECTIVE_ENTER_CAR_AS_PASSENGER, cop->m_pMyVehicle);
		} else if (cop->m_pMyVehicle->pDriver->IsPlayer()) {
			FindPlayerPed()->SetWantedLevelNoDrop(1);
		}
	} else if (cop->m_objective != OBJECTIVE_ENTER_CAR_AS_DRIVER) {
		cop->SetObjective(OBJECTIVE_ENTER_CAR_AS_DRIVER, cop->m_pMyVehicle);
	}
}

static void
GoBackToPoliceCar(CCopPed *cop)
{
	if (cop->m_pMyVehicle->IsLawEnforcementVehicle()) {
		GetIntoPoliceCar(cop);
	} else {
		cop->m_pMyVehicle = nil;
		cop->ClearObjective();
		cop->SetWanderPath(CGeneral::GetRandomNumber() & 7);
	}
}

static void
GoBackToDuty(CCopPed *cop)
{
	if (cop->m_bIsInPursuit && cop->m_nPedState != PED_AIM_GUN)
		cop->ClearPursuit();

	cop->m_bIsDisabledCop = false;
	cop->bKindaStayInSamePlace = false;
	cop->bNotAllowedToDuck = false;
	cop->bCrouchWhenShooting = false;
	cop->bIsDucking = false;
	cop->bDuckAndCover = false;
	if (cop->m_pMyVehicle)
		cop->SetObjective(OBJECTIVE_ENTER_CAR_AS_DRIVER, cop->m_pMyVehicle);
}

static bool
IsCriminalInControl(CPed *nearPed)
{
	return (nearPed->m_nPedType == PEDTYPE_CRIMINAL || nearPed->IsGangMember())
		&& nearPed->IsPedInControl();
}

static bool
IsFleeingFromCop(CPed *nearPed)
{
	return nearPed->m_fleeFrom && nearPed->m_fleeFrom->IsPed() &&
		((CPed*)nearPed->m_fleeFrom)->m_nPedType == PEDTYPE_COP;
}

#ifdef VC_PED_PORTS
static void
CheckForOtherCop(CPed *nearPed, bool &anotherCopChasesHim)
{
	if (nearPed->m_nPedState == PED_FLEE_ENTITY) {
		if (IsFleeingFromCop(nearPed)) {
			anotherCopChasesHim = true;
		}
	}
}
#endif

#ifdef VC_PED_PORTS
static void
ChaseFirstCriminal(CCopPed *cop)
{
	for (int i = 0; i < cop->m_numNearPeds; i++) {
		CPed *nearPed = cop->m_nearPeds[i];
		if (nearPed->CharCreatedBy == RANDOM_CHAR) {
			if (IsCriminalInControl(nearPed)) {

				bool anotherCopChasesHim = false;
				CheckForOtherCop(nearPed, anotherCopChasesHim);
				if (!anotherCopChasesHim) {
					cop->SetObjective(OBJECTIVE_KILL_CHAR_ON_FOOT, nearPed);
					nearPed->SetObjective(OBJECTIVE_FLEE_CHAR_ON_FOOT_TILL_SAFE, cop);
					nearPed->bBeingChasedByPolice = true;
					return;
				}
			}
		}
	}
}
#endif

#ifdef VC_PED_PORTS
static void
ChaseNearCriminal(CCopPed *cop)
{
	if (cop->m_objective != OBJECTIVE_KILL_CHAR_ON_FOOT && cop->CharCreatedBy == RANDOM_CHAR) {
		ChaseFirstCriminal(cop);
	}
}
#endif

static void
PatrolAfterPursuit(CCopPed *cop)
{
	if (cop->m_bIsInPursuit)
		cop->ClearPursuit();

	if (cop->IsPedInControl()) {
		// Entering the vehicle
		if (cop->m_pMyVehicle && !cop->bInVehicle) {
			GoBackToPoliceCar(cop);
		}
#ifdef VC_PED_PORTS
		else {
			ChaseNearCriminal(cop);
		}
#endif
	}
}

void
GoOnPatrol(CCopPed *cop)
{
	if (!cop->m_bIsDisabledCop || cop->m_bZoneDisabled) {
		if (cop->m_nPedState != PED_AIM_GUN) {
			PatrolAfterPursuit(cop);
		}
	} else {
		GoBackToDuty(cop);
	}
}
