#include "common.h"
#include "main.h"
#include "Pools.h"
#include "Particle.h"
#include "RpAnimBlend.h"
#include "Bones.h"
#include "Ped.h"
#include "AnimBlendAssociation.h"
#include "Fire.h"
#include "DMAudio.h"
#include "General.h"
#include "VisibilityPlugins.h"
#include "HandlingMgr.h"
#include "Replay.h"
#include "Radar.h"
#include "PedPlacement.h"
#include "Shadows.h"
#include "Weather.h"
#include "ZoneCull.h"
#include "Population.h"
#include "Pad.h"
#include "Phones.h"
#include "TrafficLights.h"
#include "CopPed.h"
#include "Script.h"
#include "CarCtrl.h"
#include "Garages.h"
#include "WaterLevel.h"
#include "Timecycle.h"
#include "ParticleObject.h"
#include "Floater.h"
#include "Range2D.h"
#include "Wanted.h"
#include "SaveBuf.h"

static bool
ShouldAvoidPed(CPed *ped, CPed *nearestPed)
{
	return nearestPed && nearestPed->m_nPedState != PED_DEAD && nearestPed != ped->m_pSeekTarget && nearestPed != ped->m_pedInObjective;
}

static void
TurnAwayFromPed(CPed *ped, CPed *nearestPed)
{
	ped->m_nPedStateTimer = CTimer::GetTimeInMilliseconds()
		+ 500 + (ped->m_randomSeed + 3 * CTimer::GetFrameCounter())
		% 1000 / 5;

	ped->m_fRotationDest += DEGTORAD(45.0f);
	if (!ped->bIsLooking) {
		ped->SetLookFlag(nearestPed, false);
		ped->SetLookTimer(CGeneral::GetRandomNumberInRange(500, 800));
	}
}

static void
AvoidPedAhead(CPed *ped, CPed *nearestPed)
{
	// Further codes checks whether the distance between us and ped will be equal or below 1.0, if we walk up to him by 1.25 meters.
	// If so, we want to avoid it, so we turn our body 45 degree and look to somewhere else.

	// Game converts from radians to degress and back again here, doesn't make much sense
	CVector2D forward(-Sin(ped->m_fRotationCur), Cos(ped->m_fRotationCur));
	forward.Normalise();	// this is kinda pointless

	// Move forward 1.25 meters
	CVector2D testPosition = CVector2D(ped->GetPosition()) + forward*1.25f;

	// Get distance to ped we want to avoid
	CVector2D distToPed = CVector2D(nearestPed->GetPosition()) - testPosition;

	if (distToPed.Magnitude() <= 1.0f && ped->OurPedCanSeeThisOne((CEntity*)nearestPed)) {
		TurnAwayFromPed(ped, nearestPed);
	}
}

static void
AvoidNearestPed(CPed *ped)
{
	CPed *nearestPed = ped->m_nearPeds[0];

	if (ShouldAvoidPed(ped, nearestPed)) {

		// Check if ped ped wants to avoid the nearest one
		if (CPedType::GetAvoid(ped->m_nPedType) & CPedType::GetFlag(nearestPed->m_nPedType)) {

			AvoidPedAhead(ped, nearestPed);
		}
	}
}

void
CPed::Avoid(void)
{
	if(m_pedStats->m_temper > m_pedStats->m_fear && m_pedStats->m_temper > 50)
		return;

	if (CTimer::GetTimeInMilliseconds() > m_nPedStateTimer) {

		if (m_nMoveState != PEDMOVE_NONE && m_nMoveState != PEDMOVE_STILL) {
			AvoidNearestPed(this);
		}
	}
}

static bool
CannotStepAway(CPed *ped, uint8 animType)
{
	return ped->m_nPedState == PED_STEP_AWAY || !ped->IsPedInControl() || ((ped->IsPlayer() || !ped->bRespondsToThreats) && animType == 0);
}

static bool
CanSeeDanger(CPhysical *reason, uint8 animType, float neededTurn, bool vehPressedHorn)
{
	return neededTurn <= DEGTORAD(90.0f) || reason->GetModelIndex() == MI_RCBANDIT || vehPressedHorn || animType != 0;
}

static float
GetDirectionAwayFromDanger(CPhysical *reason, float angleToFace)
{
	float dangerDirection = CGeneral::GetRadianAngleBetweenPoints(
		reason->m_vecMoveSpeed.x, reason->m_vecMoveSpeed.y,
		0.0f, 0.0f);

	// Let's turn our back to the "reason"
	angleToFace += PI;

	if (angleToFace > PI)
		angleToFace -=  TWOPI;

	// We don't want to run towards car's direction
	float dangerZone = angleToFace - dangerDirection;
	dangerZone = CGeneral::LimitRadianAngle(dangerZone);

	// So, add or subtract 90deg (jump to left/right) according to that
	if (dangerZone > 0.0f)
		angleToFace = dangerDirection - HALFPI;
	else
		angleToFace = dangerDirection + HALFPI;
	return angleToFace;
}

static bool
IsHonkingCar(CPhysical *reason)
{
	return reason->IsVehicle() && ((CVehicle*)reason)->IsCar() && ((CVehicle*)reason)->m_nCarHornTimer != 0;
}

static bool
IsWavingInstead(CPhysical *reason, uint8 animType)
{
	return (CGeneral::GetRandomNumber() & 1) && reason->GetModelIndex() != MI_RCBANDIT && animType == 0;
}

static void
ChooseEvasiveStep(CPhysical *reason, uint8 animType, float &angleToFace, AnimationId &stepAnim)
{
	if (IsWavingInstead(reason, animType)) {
		stepAnim = ANIM_STD_HAILTAXI;
	} else {

		angleToFace = GetDirectionAwayFromDanger(reason, angleToFace);

		stepAnim = ANIM_STD_NUM;
		if (animType == 0 || animType == 1)
			stepAnim = ANIM_STD_EVADE_STEP;
		else if (animType == 2)
			stepAnim = ANIM_STD_HANDSCOWER;
	}
}

static void
StartEvasiveStep(CPed *ped, AnimationId stepAnim, uint8 animType, float angleToFace)
{
	CAnimBlendAssociation *stepAssoc = CAnimManager::BlendAnimation(ped->GetClump(), ASSOCGRP_STD, stepAnim, 8.0f);
	stepAssoc->flags &= ~ASSOC_DELETEFADEDOUT;
	stepAssoc->SetFinishCallback(CPed::PedEvadeCB, ped);

	if (animType == 0)
		ped->Say(SOUND_PED_EVADE);

	ped->m_fRotationCur = CGeneral::LimitRadianAngle(angleToFace);
	ped->ClearAimFlag();
	ped->SetStoredState();
	ped->SetPedState(PED_STEP_AWAY);
}

void
CPed::SetEvasiveStep(CPhysical *reason, uint8 animType)
{
	AnimationId stepAnim;

	if (CannotStepAway(this, animType))
		return;

	float angleToFace = CGeneral::GetRadianAngleBetweenPoints(
		reason->GetPosition().x, reason->GetPosition().y,
		GetPosition().x, GetPosition().y);
	angleToFace = CGeneral::LimitRadianAngle(angleToFace);
	m_fRotationCur = CGeneral::LimitRadianAngle(m_fRotationCur);
	float neededTurn = Abs(angleToFace - m_fRotationCur);
	bool vehPressedHorn = false;

	if (neededTurn > PI)
		neededTurn = TWOPI - neededTurn;

	if (IsHonkingCar(reason)) {
		vehPressedHorn = true;
		if (!IsPlayer())
			animType = 1;
	}

	if (!CanSeeDanger(reason, animType, neededTurn, vehPressedHorn))
		return;

	SetLookFlag(reason, true);
	ChooseEvasiveStep(reason, animType, angleToFace, stepAnim);
	if (!RpAnimBlendClumpGetAssociation(GetClump(), stepAnim)) {
		StartEvasiveStep(this, stepAnim, animType, angleToFace);
	}
}

static bool
IsCarHonkingAtPed(CPed *ped, CPhysical *reason, CVehicle *veh)
{
	return reason->IsVehicle() && veh->m_vehType == VEHICLE_TYPE_CAR && veh->m_nCarHornTimer != 0 && !ped->IsPlayer();
}

static void
LetPlayerEvade(CPlayerPed *player, CPhysical *reason)
{
	player->m_nEvadeAmount = 5;
	player->m_pEvadingFrom = reason;
	reason->RegisterReference((CEntity**) &player->m_pEvadingFrom);
}

static float
GetRandomDiveDirection(CVehicle *veh)
{
	float vehDirection = CGeneral::GetRadianAngleBetweenPoints(
		veh->m_vecMoveSpeed.x, veh->m_vecMoveSpeed.y,
		0.0f, 0.0f);
	float angleToFace = (CGeneral::GetRandomNumber() & 1) * PI + (-0.5f*PI) + vehDirection;
	angleToFace = CGeneral::LimitRadianAngle(angleToFace);
	return angleToFace;
}

static float
GetTurnTo(CPed *ped, float angle)
{
	float neededTurn = Abs(angle - ped->m_fRotationCur);

	if (neededTurn > PI)
		neededTurn = 2 * PI - neededTurn;
	return neededTurn;
}

static bool
IsStayingOnFeet(CPed *ped, bool handsUp)
{
	return handsUp || !ped->IsPlayer() && ped->m_pedStats->m_flags & STAT_NO_DIVE;
}

static void
StartDive(CPed *ped)
{
	ped->SetPedState(PED_DIVE_AWAY);
	CAnimBlendAssociation *animAssoc = CAnimManager::BlendAnimation(ped->GetClump(), ASSOCGRP_STD, ANIM_STD_EVADE_DIVE, 8.0f);
	animAssoc->SetFinishCallback(CPed::PedEvadeCB, ped);
}

static bool
IsDrivenByPlayer(CVehicle *veh)
{
	return veh->pDriver && veh->pDriver->IsPlayer();
}

static void
RegisterRecklessDriving(CPed *ped, CVehicle *veh)
{
	if (IsDrivenByPlayer(veh)) {
		CWanted *wanted = FindPlayerPed()->m_pWanted;
		wanted->RegisterCrime_Immediately(CRIME_RECKLESS_DRIVING, ped->GetPosition(), (uintptr)ped, false);
		wanted->RegisterCrime_Immediately(CRIME_SPEEDING, ped->GetPosition(), (uintptr)ped, false);
	}
}

static void
ReportRecklessDriving(CPed *ped, CPhysical *reason, CVehicle *veh)
{
	if (reason->IsVehicle() && ped->m_nPedType == PEDTYPE_COP) {
		RegisterRecklessDriving(ped, veh);
	}
#ifdef PEDS_REPORT_CRIMES_ON_PHONE
	else if (reason->IsVehicle()) {
		if (IsDrivenByPlayer(veh)) {
			CWanted* wanted = FindPlayerPed()->m_pWanted;
			wanted->RegisterCrime(CRIME_RECKLESS_DRIVING, ped->GetPosition(), (uintptr)ped, false);
		}
	}
#endif
}

#ifdef FIX_BUGS
static void
TurnAwayFromCar(CVehicle *veh, float &angleToFace)
{
	float vehDirection = CGeneral::GetRadianAngleBetweenPoints(
		veh->m_vecMoveSpeed.x, veh->m_vecMoveSpeed.y,
		0.0f, 0.0f);

	// Let's turn our back to the "reason"
	angleToFace += PI;

	if (angleToFace > PI)
		angleToFace -= 2 * PI;

	// We don't want to dive towards car's direction
	float dangerZone = angleToFace - vehDirection;
	dangerZone = CGeneral::LimitRadianAngle(dangerZone);

	// So, add or subtract 90deg (jump to left/right) according to that
	if (dangerZone > 0.0f)
		angleToFace = 0.5f * PI + vehDirection;
	else
		angleToFace = vehDirection - 0.5f * PI;
}
#endif

static bool
IsTooSurprisedToEvade(float neededTurn, bool &handsUp)
{
	if (neededTurn <= 0.5f*PI) {
		if (CGeneral::GetRandomNumber() & 1)
			handsUp = true;
		return false;
	}
	return (CGeneral::GetRandomNumber() & 7) != 0;
}

static bool
StepAwayWithHandsUp(CPed *ped, CPhysical *reason, float angleToFace)
{
	CAnimBlendAssociation *animAssoc;

	ped->m_fRotationCur = angleToFace;
	ped->ClearLookFlag();
	ped->ClearAimFlag();
	ped->SetLookFlag(reason, true);
	animAssoc = RpAnimBlendClumpGetAssociation(ped->GetClump(), ANIM_STD_HANDSUP);
	if (animAssoc)
		return true;

	animAssoc = CAnimManager::BlendAnimation(ped->GetClump(), ASSOCGRP_STD, ANIM_STD_HANDSUP, 8.0f);
	animAssoc->flags &= ~ASSOC_DELETEFADEDOUT;
	animAssoc->SetFinishCallback(CPed::PedEvadeCB, ped);
	ped->SetStoredState();
	ped->SetPedState(PED_STEP_AWAY);
	return false;
}

static void
DiveAway(CPed *ped, float angleToFace)
{
	ped->m_fRotationCur = angleToFace;
	ped->ClearLookFlag();
	ped->ClearAimFlag();
	ped->SetStoredState();
	StartDive(ped);
}

static bool
EvadeOnFeetOrDive(CPed *ped, CPhysical *reason, float angleToFace, bool handsUp)
{
	if (IsStayingOnFeet(ped, handsUp)) {
		if (StepAwayWithHandsUp(ped, reason, angleToFace))
			return true;
	} else {
		DiveAway(ped, angleToFace);
	}
	return false;
}

static void
ChooseRandomDive(CPhysical *reason, CVehicle *veh, float &angleToFace)
{
	if (reason) {
		// Simple version of my bug fix below. Doesn't calculate "danger zone", selects jump direction randomly.
		// Also doesn't include random hands up, sound etc. Only used on player ped and peds running from gun shots.

		angleToFace = GetRandomDiveDirection(veh);
	}
}

void
CPed::SetEvasiveDive(CPhysical *reason, uint8 onlyRandomJump)
{
	if (!IsPedInControl() || !bRespondsToThreats)
		return;

	float angleToFace, neededTurn;
	bool handsUp = false;

	angleToFace = m_fRotationCur;
	CVehicle *veh = (CVehicle*) reason;
	if (IsCarHonkingAtPed(this, reason, veh)) {
		onlyRandomJump = true;
	}

	if (onlyRandomJump) {
		ChooseRandomDive(reason, veh, angleToFace);
	} else {
		if (IsPlayer()) {
			LetPlayerEvade((CPlayerPed*)this, reason);
			return;
		}

		angleToFace = CGeneral::GetRadianAngleBetweenPoints(
			reason->GetPosition().x, reason->GetPosition().y,
			GetPosition().x, GetPosition().y);
		angleToFace = CGeneral::LimitRadianAngle(angleToFace);
		m_fRotationCur = CGeneral::LimitRadianAngle(m_fRotationCur);

		// FIX: Peds no more dive into cars. Taken from SetEvasiveStep, last if statement inverted
#ifdef FIX_BUGS
		TurnAwayFromCar(veh, angleToFace);
#endif

		neededTurn = GetTurnTo(this, angleToFace);

		if (IsTooSurprisedToEvade(neededTurn, handsUp))
			return;
		Say(SOUND_PED_EVADE);
	}

	if (EvadeOnFeetOrDive(this, reason, angleToFace, handsUp))
		return;

	ReportRecklessDriving(this, reason, veh);
}
