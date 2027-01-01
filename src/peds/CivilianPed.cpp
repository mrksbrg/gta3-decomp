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

CCivilianPed::CCivilianPed(ePedType pedtype, uint32 mi) : CPed(pedtype)
{
	SetModelIndex(mi);
	for (int i = 0; i < ARRAY_SIZE(m_nearPeds); i++) {
		m_nearPeds[i] = nil;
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

#ifndef PEDS_REPORT_CRIMES_ON_PHONE
static void
UsePhoneIfFree(CCivilianPed *civilian)
{
	if (gPhoneInfo.m_aPhones[civilian->m_phoneId].m_nState != PHONE_STATE_FREE) {
		civilian->RestorePreviousState();
		civilian->m_phoneId = -1;
	} else {
		gPhoneInfo.m_aPhones[civilian->m_phoneId].m_nState = PHONE_STATE_REPORTING_CRIME;
		civilian->SetPedState(PED_FACE_PHONE);
	}
}
#endif

#ifdef PEDS_REPORT_CRIMES_ON_PHONE
static void
UsePhoneIfReporter(CCivilianPed *civilian)
{
	if (crimeReporters[civilian->m_phoneId] != civilian) {
		civilian->RestorePreviousState();
		civilian->m_phoneId = -1;
		civilian->bRunningToPhone = false;
	} else {
		civilian->m_facePhoneStart = true;
		civilian->SetPedState(PED_FACE_PHONE);
	}
}
#endif

static void
ArriveAtSeekPosition(CCivilianPed *civilian)
{
	if (IsGoingToArea(civilian) && civilian->m_pNextPathNode) {
		civilian->m_pNextPathNode = nil;
#ifdef PEDS_REPORT_CRIMES_ON_PHONE
	} else if (civilian->bRunningToPhone && civilian->m_objective < OBJECTIVE_FLEE_ON_FOOT_TILL_SAFE) {
		UsePhoneIfReporter(civilian);
#else
	} else if (civilian->bRunningToPhone) {
		UsePhoneIfFree(civilian);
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
		{ &foundCol, &foundEnt, true, false, false, false, false, false }, nil);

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

static void
PayForRide(CCivilianPed *civilian)
{
	RideWithPlayer(civilian);

	if (CTimer::GetTimeInMilliseconds() > CWorld::Players[CWorld::PlayerInFocus].m_nNextSexMoneyUpdateTime) {
		PayHooker();
	}
}

static void
UsePhone(CCivilianPed *ped)
{
	switch (ped->m_nPedState) {
		case PED_FACE_PHONE:
			if (ped->FacePhone())
				ped->SetPedState(PED_MAKE_CALL);
			break;
		case PED_MAKE_CALL:
			if (ped->MakePhonecall())
				ped->SetWanderPath(CGeneral::GetRandomNumber() & 7);
			break;
		default:
			break;
	}
}

static void
MeetOtherPeds(CCivilianPed *ped)
{
	switch (ped->m_nPedState) {
		case PED_MUG:
			ped->Mug();
			break;
		case PED_SOLICIT:
			ped->Solicit();
			break;
		case PED_UNKNOWN:
		{
			StandWithNearPeds(ped);
			break;
		}
		case PED_DRIVING:
			if (ped->m_nPedType != PEDTYPE_PROSTITUTE)
				break;

			if (CWorld::Players[CWorld::PlayerInFocus].m_pHooker != ped)
				break;

			PayForRide(ped);
			break;
		default:
			UsePhone(ped);
			break;
	}
}

static void
SeekOrMeetOthers(CCivilianPed *ped)
{
	switch (ped->m_nPedState) {
		case PED_SEEK_ENTITY:
			if (!ped->m_pSeekTarget) {
				ped->RestorePreviousState();
				break;
			}
			ped->m_vecSeekPos = ped->m_pSeekTarget->GetPosition();

			// fall through
		case PED_SEEK_POS:
			if (ped->Seek()) {
				ArriveAtSeekPosition(ped);
			}
			break;
		default:
			MeetOtherPeds(ped);
			break;
	}
}

static void
ActByPedState(CCivilianPed *ped)
{
	switch (ped->m_nPedState) {
		case PED_WANDER_RANGE:
		case PED_WANDER_PATH:
			if (ped->IsVisible())
				ped->ScanForInterestingStuff();
			break;
		default:
			SeekOrMeetOthers(ped);
			break;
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
	ActByPedState(this);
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
