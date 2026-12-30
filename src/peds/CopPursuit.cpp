#include "common.h"
#include "World.h"
#include "PlayerPed.h"
#include "CopPed.h"
#include "Wanted.h"
#include "CarCtrl.h"

static void
ReturnFromPursuit(CCopPed *cop, CWanted *wanted)
{
	if (!cop->m_pMyVehicle || wanted->GetWantedLevel() != 0)  {
		if (cop->m_pMyVehicle && (cop->m_pMyVehicle->GetPosition() - cop->GetPosition()).MagnitudeSqr() < sq(5.0f)) {
			cop->m_nLastPedState = PED_IDLE;
			cop->SetSeek((CEntity*)cop->m_pMyVehicle, 2.5f);
		} else {
			cop->m_nLastPedState = PED_WANDER_PATH;
			cop->SetFindPathAndFlee(FindPlayerPed()->GetPosition(), 10000, true);
		}
	} else {
		cop->SetObjective(OBJECTIVE_ENTER_CAR_AS_DRIVER, cop->m_pMyVehicle);
	}
}

static void
NoteCopInList(CWanted *wanted, int i, int &biggestCopId)
{
	if (wanted->m_pCops[i])
		biggestCopId = i;
}

static void
LeavePursuitList(CCopPed *cop, CWanted *wanted)
{
	int ourCopId = 0;
	bool foundMyself = false;
	int biggestCopId = 0;
	for (int i = 0; i < Max(wanted->m_MaxCops, wanted->m_CurrentCops); ++i)  {
		if (!foundMyself && wanted->m_pCops[i] == cop) {
			wanted->m_pCops[i] = nil;
			--wanted->m_CurrentCops;
			foundMyself = true;
			ourCopId = i;
			biggestCopId = i;
		} else {
			NoteCopInList(wanted, i, biggestCopId);
		}
	}
	if (foundMyself && biggestCopId > ourCopId) {
		wanted->m_pCops[ourCopId] = wanted->m_pCops[biggestCopId];
		wanted->m_pCops[biggestCopId] = nil;
	}
}

void
CCopPed::ClearPursuit(void)
{
	CPlayerPed *player = FindPlayerPed();
	if (!player)
		return;

	CWanted *wanted = player->m_pWanted;
	if (!m_bIsInPursuit)
		return;

	m_bIsInPursuit = false;
	LeavePursuitList(this, wanted);
	m_objective = OBJECTIVE_NONE;
	m_prevObjective = OBJECTIVE_NONE;
	m_nLastPedState = PED_NONE;
	bIsRunning = false;
	bNotAllowedToDuck = false;
	bKindaStayInSamePlace = false;
	m_bStopAndShootDisabledZone = false;
	m_bZoneDisabled = false;
	ClearObjective();
	if (IsPedInControl()) {
		ReturnFromPursuit(this, wanted);
	}
}

// TODO: I don't know why they needed that parameter.
void
CCopPed::SetPursuit(bool ignoreCopLimit)
{
	CWanted *wanted = FindPlayerPed()->m_pWanted;
	if (m_bIsInPursuit || !IsPedInControl())
		return;

	if (wanted->m_CurrentCops < wanted->m_MaxCops || ignoreCopLimit) {
		for (int i = 0; i < wanted->m_MaxCops; ++i) {
			if (!wanted->m_pCops[i]) {
				m_bIsInPursuit = true;
				++wanted->m_CurrentCops;
				wanted->m_pCops[i] = this;
				break;
			}
		}
		if (m_bIsInPursuit) {
			ClearObjective();
			m_prevObjective = OBJECTIVE_NONE;
			SetObjective(OBJECTIVE_KILL_CHAR_ON_FOOT, FindPlayerPed());
			SetObjectiveTimer(0);
			bNotAllowedToDuck = true;
			bIsRunning = true;
			m_bStopAndShootDisabledZone = false;
		}
	}
}
