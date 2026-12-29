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
IsNotStrafingPlayer(CPed *ped)
{
	return (!TheCamera.Cams[TheCamera.ActiveCam].GetWeaponFirstPersonOn() && !TheCamera.Cams[0].Using3rdPersonMouseCam())
		|| FindPlayerPed() != ped || !ped->CanStrafeOrMouseControl();
}

static void
TurnBy(CPed *ped, float neededTurn, float headAmount)
{
	if (neededTurn <= headAmount) {
		if (neededTurn > (-headAmount))
			ped->m_fRotationCur += neededTurn;
		else
			ped->m_fRotationCur -= headAmount;
	} else {
		ped->m_fRotationCur += headAmount;
	}
}

static void
TurnTowardsDestination(CPed *ped)
{
	float headAmount = DEGTORAD(ped->m_headingRate) * CTimer::GetTimeStep();
	ped->m_fRotationCur = CGeneral::LimitRadianAngle(ped->m_fRotationCur);
	float limitedRotDest = CGeneral::LimitRadianAngle(ped->m_fRotationDest);

	if (ped->m_fRotationCur - PI > limitedRotDest) {
			limitedRotDest += 2 * PI;
	} else if(PI + ped->m_fRotationCur < limitedRotDest) {
		limitedRotDest -= 2 * PI;
	}

#ifdef FREE_CAM
	if (!CCamera::bFreeCam || !TheCamera.Cams[0].Using3rdPersonMouseCam())
#endif
	if (ped->IsPlayer() && ped->m_nPedState == PED_ATTACK)
		headAmount /= 4.0f;

	float neededTurn = limitedRotDest - ped->m_fRotationCur;
	TurnBy(ped, neededTurn, headAmount);
}

static bool
IsDiagonalAngle(float angle)
{
	return angle > -DEGTORAD(50.0f) && angle < DEGTORAD(50.0f);
}

static void
DivideByTimeStep(CPed *ped)
{
	if (CTimer::GetTimeStep() >= 0.01f) {
		ped->m_moved = ped->m_moved * (1 / CTimer::GetTimeStep());
	} else {
		ped->m_moved = ped->m_moved * (1 / 100.0f);
	}
}

static void
FoldAngle(float &angle, float limit)
{
	if (angle < -limit) {
		angle += PI;
	} else if (angle > limit) {
		angle -= PI;
	}
}

static void
TurnUpperLegs(CPed *ped, float localWalkAngle)
{
	LimbOrientation newUpperLegs;
	newUpperLegs.yaw = localWalkAngle;

	FoldAngle(newUpperLegs.yaw, DEGTORAD(100.0f));

	if (IsDiagonalAngle(newUpperLegs.yaw)) {
#ifdef PED_SKIN
		if(IsClumpSkinned(ped->GetClump())){
/*
			// this looks shit
			newUpperLegs.pitch = 0.0f;
			RwV3d axis = { -1.0f, 0.0f, 0.0f };
			RtQuatRotate(&ped->m_pFrames[PED_UPPERLEGL]->hanimFrame->q, &axis, RADTODEG(newUpperLegs.yaw), rwCOMBINEPRECONCAT);
			RtQuatRotate(&ped->m_pFrames[PED_UPPERLEGR]->hanimFrame->q, &axis, RADTODEG(newUpperLegs.yaw), rwCOMBINEPRECONCAT);
*/
			newUpperLegs.pitch = 0.1f;
			RwV3d Xaxis = { 1.0f, 0.0f, 0.0f };
			RwV3d Zaxis = { 0.0f, 0.0f, 1.0f };
			RtQuatRotate(&ped->m_pFrames[PED_UPPERLEGL]->hanimFrame->q, &Zaxis, RADTODEG(newUpperLegs.pitch), rwCOMBINEPOSTCONCAT);
			RtQuatRotate(&ped->m_pFrames[PED_UPPERLEGL]->hanimFrame->q, &Xaxis, RADTODEG(newUpperLegs.yaw), rwCOMBINEPOSTCONCAT);
			RtQuatRotate(&ped->m_pFrames[PED_UPPERLEGR]->hanimFrame->q, &Zaxis, RADTODEG(newUpperLegs.pitch), rwCOMBINEPOSTCONCAT);
			RtQuatRotate(&ped->m_pFrames[PED_UPPERLEGR]->hanimFrame->q, &Xaxis, RADTODEG(newUpperLegs.yaw), rwCOMBINEPOSTCONCAT);

			ped->bDontAcceptIKLookAts = true;
		}else
#endif
		{
			newUpperLegs.pitch = 0.0f;
			ped->m_pedIK.RotateTorso(ped->m_pFrames[PED_UPPERLEGL], &newUpperLegs, false);
			ped->m_pedIK.RotateTorso(ped->m_pFrames[PED_UPPERLEGR], &newUpperLegs, false);
		}
	}
}

static bool
MayTurnUpperLegs(CPed *ped, CAnimBlendAssociation *idleAssoc, CAnimBlendAssociation *fightAssoc)
{
#ifdef VC_PED_PORTS
	return (!idleAssoc || idleAssoc->blendAmount < 0.5f) && !fightAssoc && !ped->bIsDucking;
#else
	return (!idleAssoc || idleAssoc->blendAmount < 0.5f) && !fightAssoc;
#endif
}

void
CPed::CalculateNewVelocity(void)
{
	if (IsPedInControl()) {
		TurnTowardsDestination(this);
	}

	CVector2D forward(Sin(m_fRotationCur), Cos(m_fRotationCur));

	m_moved.x = CrossProduct2D(m_vecAnimMoveDelta, forward); // (m_vecAnimMoveDelta.x * Cos(m_fRotationCur)) + -Sin(m_fRotationCur) * m_vecAnimMoveDelta.y;
	m_moved.y = DotProduct2D(m_vecAnimMoveDelta, forward);  // m_vecAnimMoveDelta.y* Cos(m_fRotationCur) + (m_vecAnimMoveDelta.x * Sin(m_fRotationCur));

	DivideByTimeStep(this);

	if (IsNotStrafingPlayer(this))
		return;

	float walkAngle = WorkOutHeadingForMovingFirstPerson(m_fRotationCur);
	float pedSpeed = m_moved.Magnitude();
	float localWalkAngle = CGeneral::LimitRadianAngle(walkAngle - m_fRotationCur);

	FoldAngle(localWalkAngle, 0.5f * PI);

	// Interestingly this part is responsible for diagonal walking.
	if (IsDiagonalAngle(localWalkAngle)) {
		TheCamera.Cams[TheCamera.ActiveCam].m_fPlayerVelocity = pedSpeed;
		m_moved = CVector2D(-Sin(walkAngle), Cos(walkAngle)) * pedSpeed;
	}

	CAnimBlendAssociation *idleAssoc = RpAnimBlendClumpGetAssociation(GetClump(), ANIM_STD_IDLE);
	CAnimBlendAssociation *fightAssoc = RpAnimBlendClumpGetAssociation(GetClump(), ANIM_STD_FIGHT_IDLE);
	if (MayTurnUpperLegs(this, idleAssoc, fightAssoc)) {
		TurnUpperLegs(this, localWalkAngle);
	}
}

float
CPed::WorkOutHeadingForMovingFirstPerson(float offset)
{
	if (!IsPlayer())
		return 0.0f;

	CPad *pad0 = CPad::GetPad(0);
	float leftRight = pad0->GetPedWalkLeftRight();
	float upDown = pad0->GetPedWalkUpDown();
	float &angle = ((CPlayerPed*)this)->m_fWalkAngle;

	if (upDown != 0.0f) {
		angle = CGeneral::GetRadianAngleBetweenPoints(0.0f, 0.0f, -leftRight, upDown);
	} else {
		if (leftRight < 0.0f)
			angle = 0.5f * PI;
		else if (leftRight > 0.0f)
			angle = -0.5f * PI;
	}

	return CGeneral::LimitRadianAngle(offset + angle);
}

static bool
IsStandingOnBoat(CPed *ped)
{
	return ped->m_pCurrentPhysSurface->IsVehicle() && ((CVehicle*)ped->m_pCurrentPhysSurface)->IsBoat();
}

static bool
IsOnSteepCliff(CPed *ped)
{
	return ped->m_nSurfaceTouched == SURFACE_STEEP_CLIFF && (ped->m_vecDamageNormal.x != 0.0f || ped->m_vecDamageNormal.y != 0.0f);
}

static void
MoveWithBoat(CPed *ped, CVector2D &velocityOfSurface)
{
	// It seems R* didn't like m_vecOffsetFromPhysSurface for boats
	CVector offsetToSurface = ped->GetPosition() - ped->m_pCurrentPhysSurface->GetPosition();
	offsetToSurface.z -= FEET_OFFSET;

	CVector surfaceMoveVelocity = ped->m_pCurrentPhysSurface->m_vecMoveSpeed;
	CVector surfaceTurnVelocity = CrossProduct(ped->m_pCurrentPhysSurface->m_vecTurnSpeed, offsetToSurface);

	// Also we use that weird formula instead of friction if it's boat
	float slideMult = -ped->m_pCurrentPhysSurface->m_vecTurnSpeed.MagnitudeSqr();
	velocityOfSurface = slideMult * offsetToSurface * CTimer::GetTimeStep() + (surfaceTurnVelocity + surfaceMoveVelocity);
	ped->m_vecMoveSpeed.z = slideMult * offsetToSurface.z * CTimer::GetTimeStep() + (surfaceTurnVelocity.z + surfaceMoveVelocity.z);
}

static void
SlideDownCliff(CPed *ped, CVector2D &velocityChange)
{
	// Ped got damaged by steep slope
	ped->m_vecMoveSpeed = CVector(0.0f, 0.0f, -0.001f);
	// some kind of
	CVector2D reactionForce = ped->m_vecDamageNormal;
	reactionForce.Normalise();

	velocityChange = 0.02f * reactionForce + ped->m_moved;

	float reactionAndVelocityDotProd = DotProduct2D(reactionForce, velocityChange);
	// they're in same direction
	if (reactionAndVelocityDotProd < 0.0f) {
		velocityChange -= reactionAndVelocityDotProd * reactionForce;
	}
}

static void
LimitVelocityChange(CPed *ped, CVector2D &velocityChange)
{
	if (ped->m_pCurrentPhysSurface) {
		float speedChange = velocityChange.Magnitude();
		float changeMult = speedChange;
		if (ped->m_nPedState == PED_DIE && ped->m_pCurrentPhysSurface->IsVehicle()) {
			changeMult = 0.002f * CTimer::GetTimeStep();
		} else if (!(IsStandingOnBoat(ped))) {
			changeMult = 0.01f * CTimer::GetTimeStep();
		}

		if (speedChange > changeMult) {
			velocityChange = velocityChange * (changeMult / speedChange);
		}
	}
}

void
CPed::UpdatePosition(void)
{
	if (CReplay::IsPlayingBack() || !bIsStanding)
		return;

	CVector2D velocityChange;

	SetHeading(m_fRotationCur);
	if (m_pCurrentPhysSurface) {
		CVector2D velocityOfSurface;
		if (!IsPlayer() && IsStandingOnBoat(this)) {

			MoveWithBoat(this, velocityOfSurface);
		} else {
			velocityOfSurface = m_pCurrentPhysSurface->GetSpeed(m_vecOffsetFromPhysSurface);
		}
		// Reminder: m_moved is displacement from walking/running.
		velocityChange = m_moved + velocityOfSurface - m_vecMoveSpeed;
		m_fRotationCur += m_pCurrentPhysSurface->m_vecTurnSpeed.z * CTimer::GetTimeStep();
		m_fRotationDest += m_pCurrentPhysSurface->m_vecTurnSpeed.z * CTimer::GetTimeStep();
	} else if (IsOnSteepCliff(this)) {
		SlideDownCliff(this, velocityChange);
	} else {
		velocityChange = m_moved - m_vecMoveSpeed;
	}
	
	// Take time step into account
	LimitVelocityChange(this, velocityChange);
	m_vecMoveSpeed.x += velocityChange.x;
	m_vecMoveSpeed.y += velocityChange.y;
}

void
CPed::CalculateNewOrientation(void)
{
	if (CReplay::IsPlayingBack() || !IsPedInControl())
		return;

	SetHeading(m_fRotationCur);
}
