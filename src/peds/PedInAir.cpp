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
#include "PedInAir.h"

static void
TurnToPad(CPed *ped, CPad *pad0)
{
	int16 padWalkX = pad0->GetPedWalkLeftRight();
	int16 padWalkY = pad0->GetPedWalkUpDown();
	if (Abs(padWalkX) > 0.0f || Abs(padWalkY) > 0.0f) {
		ped->m_fRotationDest = CGeneral::GetRadianAngleBetweenPoints(0.0f, 0.0f, -padWalkX, padWalkY);
		ped->m_fRotationDest -= TheCamera.Orientation;
		ped->m_fRotationDest = CGeneral::LimitRadianAngle(ped->m_fRotationDest);
		ped->m_fRotationCur = ped->m_fRotationDest;
		ped->SetHeading(ped->m_fRotationCur);
	}
}

static void
StopGliding(CPed *ped)
{
	CAnimBlendAssociation *jumpAssoc = RpAnimBlendClumpGetAssociation(ped->GetClump(), ANIM_STD_JUMP_GLIDE);

	if (!jumpAssoc)
		jumpAssoc = RpAnimBlendClumpGetAssociation(ped->GetClump(), ANIM_STD_FALL_GLIDE);

	if (jumpAssoc) {
		jumpAssoc->blendDelta = -3.0f;
		jumpAssoc->flags |= ASSOC_DELETEFADEDOUT;
	}
}

static void
SlideOffSlope(CPed *ped, CVector &forceDir)
{
#ifndef VC_PED_PORTS
			forceDir = ped->m_vecDamageNormal;
			forceDir.z = 0.0f;
			forceDir.Normalise();
			ped->ApplyMoveForce(2.0f * forceDir);
#else
			if (ped->m_nPedState == PED_JUMP) {
				if (ped->m_nWaitTimer <= 2000) {
					if (ped->m_nWaitTimer < 1000)
						ped->m_nWaitTimer += CTimer::GetTimeStepInMilliseconds();
				} else {
					ped->m_nWaitTimer = 0;
				}
			}
			forceDir = ped->m_vecDamageNormal;
			forceDir.z = 0.0f;
			forceDir.Normalise();
			if (ped->m_nPedState != PED_JUMP || ped->m_nWaitTimer >= 300) {
				ped->ApplyMoveForce(2.0f * forceDir);
			} else {
				ped->ApplyMoveForce(-4.0f * forceDir);
			}
#endif
}

static void
FallOnBack(CPed *ped, const CVector &direction)
{
	ped->m_fRotationCur = CGeneral::GetRadianAngleBetweenPoints(direction.x, direction.y, 0.0f, 0.0f);
	ped->m_fRotationCur = CGeneral::LimitRadianAngle(ped->m_fRotationCur);
	ped->m_fRotationDest = ped->m_fRotationCur;
	ped->SetHeading(ped->m_fRotationCur);

	if (ped->m_nPedState != PED_FALL && !ped->bIsPedDieAnimPlaying) {
		ped->SetFall(1000, ANIM_STD_HIGHIMPACT_BACK, true);
	}
	ped->bIsInTheAir = false;
}

#ifdef VC_PED_PORTS
#ifndef FIX_BUGS
static bool
IsWayOfFlyingBlocked(float obstacleForFlyingZ, float obstacleForFlyingOtherDirZ, float feetZ)
{
	return (obstacleForFlyingZ > feetZ && obstacleForFlyingOtherDirZ < 500.0f) || (obstacleForFlyingZ > feetZ && obstacleForFlyingOtherDirZ > feetZ);
}
#endif
#endif

#ifdef VC_PED_PORTS
static int16
GetFlyDirection(CPed *ped, float obstacleForFlyingZ, float obstacleForFlyingOtherDirZ)
{
	int16 flyDir = 0;
	float feetZ = ped->GetPosition().z - FEET_OFFSET;
#ifdef FIX_BUGS
	if (obstacleForFlyingZ > feetZ && obstacleForFlyingZ < 500.0f)
		flyDir = 1;
	else if (obstacleForFlyingOtherDirZ > feetZ && obstacleForFlyingOtherDirZ < 501.0f)
		flyDir = 2;
#else
	if (IsWayOfFlyingBlocked(obstacleForFlyingZ, obstacleForFlyingOtherDirZ, feetZ))
		flyDir = 1;
	else if (obstacleForFlyingOtherDirZ > feetZ && obstacleForFlyingZ < 499.0f)
		flyDir = 2;
#endif
	return flyDir;
}
#endif

#ifdef VC_PED_PORTS
static void
LandAt(CPed *ped, const CVector &landingPoint)
{
	ped->GetMatrix().SetTranslateOnly(landingPoint);
	ped->GetMatrix().GetPosition().z += FEET_OFFSET;
	ped->GetMatrix().UpdateRW();
	ped->SetLanding();
	ped->bIsStanding = true;
}
#endif

static void
SetOffsetAcrossForce(CVector &offsetToCheck, const CVector &forceDir)
{
	offsetToCheck.x = -forceDir.y;
#ifdef VC_PED_PORTS
	offsetToCheck.z = 1.0f;
#else
	offsetToCheck.z = 0.0f;
#endif
	offsetToCheck.y = forceDir.x;
	offsetToCheck.Normalise();
}

static void
ThrowOffBuilding(CPed *ped, CVector &offsetToCheck, CVector &forceDir)
{
	offsetToCheck.z = 1.0f;
	forceDir = 4.0f * offsetToCheck;
	forceDir.z = 4.0f;
	ped->ApplyMoveForce(forceDir);
}

static void
PushAwayFromBuilding(CPed *ped, const CVector &offsetToCheck)
{
	// What was that for?? It pushes player inside of collision sometimes and kills him.
#ifdef FIX_BUGS
	if (!ped->IsPlayer())
#endif
	ped->GetMatrix().GetPosition() += 0.25f * offsetToCheck;
}

static void
BounceOffBuilding(CPed *ped, CVector &forceDir, CEntity *&foundEnt)
{
	CVector offsetToCheck;

	SetOffsetAcrossForce(offsetToCheck, forceDir);

	CVector posToCheck = ped->GetPosition() + offsetToCheck;

	// These are either obstacle or ground to land, I don't know which one.
	float obstacleForFlyingZ, obstacleForFlyingOtherDirZ;
	CColPoint obstacleForFlying, obstacleForFlyingOtherDir;

	// Check is there any room for being knocked up in reverse direction of force
	if (CWorld::ProcessVerticalLine(posToCheck, -20.0f, { &obstacleForFlying, &foundEnt, true, false, false, false, false, false }, nil)) {
		obstacleForFlyingZ = obstacleForFlying.point.z;
	} else {
		obstacleForFlyingZ = 500.0f;
	}
	
	posToCheck = ped->GetPosition() - offsetToCheck;

	// Now check for direction of force ped time
	if (CWorld::ProcessVerticalLine(posToCheck, -20.0f, { &obstacleForFlyingOtherDir, &foundEnt, true, false, false, false, false, false }, nil)) {
		obstacleForFlyingOtherDirZ = obstacleForFlyingOtherDir.point.z;
	} else {
		obstacleForFlyingOtherDirZ = 501.0f;
	}
#ifdef VC_PED_PORTS
	int16 flyDir = GetFlyDirection(ped, obstacleForFlyingZ, obstacleForFlyingOtherDirZ);

	if (flyDir > 0 && !ped->bSomeVCflag1) {
		LandAt(ped, (flyDir == 2 ? obstacleForFlyingOtherDir.point : obstacleForFlying.point));
	}
#endif
	if (obstacleForFlyingZ < obstacleForFlyingOtherDirZ) {
		offsetToCheck *= -1.0f;
	}
	ThrowOffBuilding(ped, offsetToCheck, forceDir);

	PushAwayFromBuilding(ped, offsetToCheck);

	FallOnBack(ped, offsetToCheck);
}

static void
LandOnGround(CPed *ped, CColPoint &foundCol, CEntity *&foundEnt)
{
	CVector offsetToCheck;

	offsetToCheck = ped->GetPosition();
	offsetToCheck.z += 0.5f;

	if (CWorld::ProcessVerticalLine(offsetToCheck, ped->GetPosition().z - FEET_OFFSET, { &foundCol, &foundEnt, true, true, false, true, false, false }, nil)) {
#ifdef VC_PED_PORTS
		if (!ped->bSomeVCflag1 || FEET_OFFSET + foundCol.point.z < ped->GetPosition().z) {
			ped->GetMatrix().GetPosition().z = FEET_OFFSET + foundCol.point.z;
			ped->GetMatrix().UpdateRW();
			if (ped->bSomeVCflag1)
				ped->bSomeVCflag1 = false;
		}
#else
		ped->GetMatrix().GetPosition().z = FEET_OFFSET + foundCol.point.z;
		ped->GetMatrix().UpdateRW();
#endif
		ped->SetLanding();
		ped->bIsStanding = true;
	}
}

static bool
IsStillFlying(CPed *ped, const CVector &forceDir, float adjustedTs)
{
	return (ped->m_nPedStateTimer <= 50.0f / (4.0f * adjustedTs) || ped->m_nPedStateTimer * 0.01f <= forceDir.MagnitudeSqr())
		&& (ped->m_nCollisionRecords <= 1 || ped->m_nPedStateTimer <= 50.0f / (2.0f * adjustedTs) || ped->m_nPedStateTimer * 1.0f / 250.0f <= Abs(forceDir.z));
}

static bool
IsStuckAtBuilding(CPed *ped, const CVector &forceDir, float adjustedTs)
{
	return ped->m_nCollisionRecords == 1 && ped->m_aCollisionRecords[0] != nil && ped->m_aCollisionRecords[0]->IsBuilding()
		&& ped->m_nPedStateTimer > 50.0f / (2.0f * adjustedTs) && ped->m_nPedStateTimer * 1.0f / 250.0f > Abs(forceDir.z);
}

static bool
IsJumpWanted(CPed *ped, CPad *pad0)
{
	return ped->IsPlayer() && ped->m_nPedState != PED_JUMP && pad0->JumpJustDown();
}

static void
JumpOrLand(CPed *ped, CPad *pad0, CVector &forceDir)
{
	if (IsJumpWanted(ped, pad0)) {
		TurnToPad(ped, pad0);
		ped->SetJump();
		ped->m_nPedStateTimer = 0;
		ped->m_vecHitLastPos = ped->GetPosition();

		// Why? forceDir is unused after ped point.
		forceDir = CVector(0.0f, 0.0f, 0.0f);
	} else if (ped->IsPlayer()) {
		TurnToPad(ped, pad0);
		StopGliding(ped);
		if (ped->m_nPedState == PED_JUMP)
			ped->m_nPedState = PED_IDLE;
	} else {
		StopGliding(ped);
	}
}

void
ProcessInTheAir(CPed *ped)
{
	CColPoint foundCol;
	CEntity *foundEnt = nil;
	CVector forceDir;

	if (ped->m_nPedStateTimer > 0 && ped->m_nPedStateTimer <= 1000) {
		forceDir = ped->GetPosition() - ped->m_vecHitLastPos;
	} else {
		ped->m_nPedStateTimer = 0;
		ped->m_vecHitLastPos = ped->GetPosition();
		forceDir = CVector(0.0f, 0.0f, 0.0f);
	}

	CVector offsetToCheck;
	ped->m_nPedStateTimer++;

	float adjustedTs = Max(CTimer::GetTimeStep(), 0.01f);

	CPad *pad0 = CPad::GetPad(0);
	if (IsStillFlying(ped, forceDir, adjustedTs)) {

		if (IsStuckAtBuilding(ped, forceDir, adjustedTs)) {
			BounceOffBuilding(ped, forceDir, foundEnt);
		} else if (ped->m_vecDamageNormal.z > 0.4f) {
SlideOffSlope(ped, forceDir);
		}
	} else if ((CTimer::GetFrameCounter() + ped->m_randomSeed % 256 + 3) & 7) {
		JumpOrLand(ped, pad0, forceDir);
	} else {
		LandOnGround(ped, foundCol, foundEnt);
	}
}
