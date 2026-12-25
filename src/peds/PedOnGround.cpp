#include "common.h"
#include "main.h"
#include "General.h"
#include "Ped.h"
#include "PedOnGround.h"

bool
IsInReachOfKick(float angleDiff, float distance)
{
	return (distance < 0.8f && angleDiff < DEGTORAD(75.0f))
		|| (distance < 1.3f && angleDiff < DEGTORAD(55.0f))
		|| (distance < 1.7f && angleDiff < DEGTORAD(35.0f))
		|| (distance < 2.0f && angleDiff < DEGTORAD(30.0f));
}

void
GetAngleFromAttackerTo(CPed *attacker, CPed *currentPed, float &angleDiff)
{
	float angleToFace;

	angleToFace = CGeneral::GetRadianAngleBetweenPoints(
		currentPed->GetPosition().x, currentPed->GetPosition().y,
		attacker->GetPosition().x, attacker->GetPosition().y);

	angleToFace = CGeneral::LimitRadianAngle(angleToFace);
	attacker->m_fRotationCur = CGeneral::LimitRadianAngle(attacker->m_fRotationCur);

	angleDiff = Abs(angleToFace - attacker->m_fRotationCur);

	if (angleDiff > PI)
		angleDiff = 2 * PI - angleDiff;
}

bool
LiesInReach(float angleDiff, float distance)
{
	return distance < 2.0f && angleDiff < DEGTORAD(65.0f);
}

void
RememberFirst(bool &found, CPed *&firstPed, CPed *currentPed)
{
	found = 1;
	if (!firstPed)
		firstPed = currentPed;
}

void
RememberPedInFront(CPed *currentPed, float angleDiff, bool &foundBelow, CPed *&pedBelow)
{
	if (angleDiff < DEGTORAD(75.0f)) {
		RememberFirst(foundBelow, pedBelow, currentPed);
	}
}

PedOnGroundState
CheckForPedsOnGroundToAttack(CPed *attacker, CPed **pedOnGround)
{
	PedOnGroundState stateToReturn;
	CPed *currentPed = nil;
	PedState currentPedState;
	CPed *pedOnTheFloor = nil;
	CPed *deadPed = nil;
	CPed *pedBelow = nil;
	bool foundDead = false;
	bool foundOnTheFloor = false;
	bool foundBelow = false;
	float angleDiff;
	float distance;

	if (!CGame::nastyGame)
		return NO_PED;

	for (int currentPedId = 0; currentPedId < attacker->m_numNearPeds; currentPedId++) {

		currentPed = attacker->m_nearPeds[currentPedId];

		CVector posDifference = currentPed->GetPosition() - attacker->GetPosition();
		distance = posDifference.Magnitude();

		if (!(distance < 2.0f))
			continue;

		GetAngleFromAttackerTo(attacker, currentPed, angleDiff);

		currentPedState = currentPed->m_nPedState;

		if (currentPed->OnGroundOrGettingUp()) {
			if (LiesInReach(angleDiff, distance)) {
				if (currentPedState == PED_DEAD) {
					RememberFirst(foundDead, deadPed, currentPed);
				} else if (!currentPed->IsPedHeadAbovePos(-0.6f)) {
					RememberFirst(foundOnTheFloor, pedOnTheFloor, currentPed);
				}
			}
		} else if (IsInReachOfKick(angleDiff, distance)) {

			// Either this condition or below one was probably returning 4 early in development. See Fight().
			foundBelow = 1;
			pedBelow = currentPed;
			break;
		} else {
			RememberPedInFront(currentPed, angleDiff, foundBelow, pedBelow);
		}
	}

	if (foundOnTheFloor) {
		currentPed = pedOnTheFloor;
		stateToReturn = PED_ON_THE_FLOOR;
	} else if (foundDead) {
		currentPed = deadPed;
		stateToReturn = PED_DEAD_ON_THE_FLOOR;
	} else if (foundBelow) {
		currentPed = pedBelow;
		stateToReturn = PED_IN_FRONT_OF_ATTACKER;
	} else {
		currentPed = nil;
		stateToReturn = NO_PED;
	}

	if (pedOnGround)
		*pedOnGround = currentPed;

	return stateToReturn;
}
