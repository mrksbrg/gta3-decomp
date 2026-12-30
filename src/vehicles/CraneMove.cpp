#include "common.h"
#include "Cranes.h"
#include "Camera.h"
#include "DMAudio.h"
#include "Garages.h"
#include "General.h"
#include "Entity.h"
#include "ModelIndices.h"
#include "Replay.h"
#include "Object.h"
#include "World.h"
#include "SaveBuf.h"

#define CAR_ROTATION_SPEED (0.0035f)
#define HOOK_ANGLE_MOVEMENT_SPEED (0.004f)
#define HOOK_OFFSET_MOVEMENT_SPEED (0.1f)
#define HOOK_HEIGHT_MOVEMENT_SPEED (0.06f)

static void
KeepHookAnglePositive(CCrane *crane)
{
	if (crane->m_fHookAngle < 0.0f)
		crane->m_fHookAngle += TWOPI;
}

static void
TurnHookForwards(CCrane *crane, float angle)
{
	crane->m_fHookAngle += angle;
	if (crane->m_fHookAngle > TWOPI)
		crane->m_fHookAngle -= TWOPI;
}

static float
LimitToQuarterTurn(float fAngleDelta)
{
	while (fAngleDelta < -HALFPI)
		fAngleDelta += PI;
	while (fAngleDelta > HALFPI)
		fAngleDelta -= PI;
	return fAngleDelta;
}

bool CCrane::RotateCarriedCarProperly()
{
	if (m_fDropoffHeading <= 0.0f)
		return true;
	if (!m_pVehiclePickedUp)
		return true;
	float fAngleDelta = m_fDropoffHeading - CGeneral::GetATanOfXY(m_pVehiclePickedUp->GetForward().x, m_pVehiclePickedUp->GetForward().y);
	fAngleDelta = LimitToQuarterTurn(fAngleDelta);
	float fDeltaThisFrame = CAR_ROTATION_SPEED * CTimer::GetTimeStep();
	if (Abs(fAngleDelta) <= fDeltaThisFrame) // no rotation is actually applied?
		return true;
	m_pVehiclePickedUp->GetMatrix().RotateZ(fAngleDelta < 0 ? -fDeltaThisFrame : fDeltaThisFrame);
	return false;
}

static float
LimitToHalfTurn(float fHookAngleDelta)
{
	while (fHookAngleDelta > PI)
		fHookAngleDelta -= TWOPI;
	while (fHookAngleDelta < -PI)
		fHookAngleDelta += TWOPI;
	return fHookAngleDelta;
}

static bool
TurnHook(CCrane *crane, float fAngleToTarget, float fSpeedMultiplier)
{
	bool bAngleMovementFinished;
	float fHookAngleDelta = fAngleToTarget - crane->m_fHookAngle;
	fHookAngleDelta = LimitToHalfTurn(fHookAngleDelta);
	float fHookAngleChangeThisFrame = fSpeedMultiplier * CTimer::GetTimeStep() * HOOK_ANGLE_MOVEMENT_SPEED;
	if (Abs(fHookAngleDelta) < fHookAngleChangeThisFrame) {
		crane->m_fHookAngle = fAngleToTarget;
		bAngleMovementFinished = true;
	} else {
		if (fHookAngleDelta < 0.0f) {
			crane->m_fHookAngle -= fHookAngleChangeThisFrame;
			KeepHookAnglePositive(crane);
		}
		else {
			TurnHookForwards(crane, fHookAngleChangeThisFrame);
		}
		bAngleMovementFinished = false;
	}

	return bAngleMovementFinished;
}

struct HookOffsetMove
{
	float fHookOffsetDelta;
	float fHookOffsetChangeThisFrame;
};

static void
MoveHookOffset(CCrane *crane, const HookOffsetMove &move)
{
	if (move.fHookOffsetDelta < 0.0f)
		crane->m_fHookOffset -= move.fHookOffsetChangeThisFrame;
	else
		crane->m_fHookOffset += move.fHookOffsetChangeThisFrame;
}

bool CCrane::GoTowardsTarget(const HookPosition &target, float fSpeedMultiplier)
{
	bool bAngleMovementFinished, bOffsetMovementFinished, bHeightMovementFinished;
	bAngleMovementFinished = TurnHook(this, target.fAngleToTarget, fSpeedMultiplier);
	float fHookOffsetDelta = target.fDistanceToTarget - m_fHookOffset;
	float fHookOffsetChangeThisFrame = fSpeedMultiplier * CTimer::GetTimeStep() * HOOK_OFFSET_MOVEMENT_SPEED;
	if (Abs(fHookOffsetDelta) < fHookOffsetChangeThisFrame) {
		m_fHookOffset = target.fDistanceToTarget;
		bOffsetMovementFinished = true;
	} else {
		MoveHookOffset(this, { fHookOffsetDelta, fHookOffsetChangeThisFrame });
		bOffsetMovementFinished = false;
	}
	bHeightMovementFinished = GoTowardsHeightTarget(target.fTargetHeight, fSpeedMultiplier);
	return bAngleMovementFinished && bOffsetMovementFinished && bHeightMovementFinished;
}

static void
MoveHookHeight(CCrane *crane, float fHookHeightDelta, float fHookHeightChangeThisFrame)
{
	if (fHookHeightDelta < 0.0f)
		crane->m_fHookHeight -= fHookHeightChangeThisFrame;
	else
		crane->m_fHookHeight += fHookHeightChangeThisFrame;
}

bool CCrane::GoTowardsHeightTarget(float fTargetHeight, float fSpeedMultiplier)
{
	bool bHeightMovementFinished;
	float fHookHeightDelta = fTargetHeight - m_fHookHeight;
	float fHookHeightChangeThisFrame = fSpeedMultiplier * CTimer::GetTimeStep() * HOOK_HEIGHT_MOVEMENT_SPEED;
	if (Abs(fHookHeightDelta) < fHookHeightChangeThisFrame) {
		m_fHookHeight = fTargetHeight;
		bHeightMovementFinished = true;
	} else {
		MoveHookHeight(this, fHookHeightDelta, fHookHeightChangeThisFrame);
		bHeightMovementFinished = false;
	}
	return bHeightMovementFinished;
}

void CCrane::FindParametersForTarget(const HookTarget &target, const HookParameters &found)
{
	*found.pAngle = CGeneral::GetATanOfXY(target.X - m_pCraneEntity->GetPosition().x, target.Y - m_pCraneEntity->GetPosition().y);
	*found.pDistance = ((CVector2D(target.X, target.Y) - (CVector2D)m_pCraneEntity->GetPosition())).Magnitude();
	*found.pHeight = target.Z;
}

void CCrane::CalcHookCoordinates(const HookCoordinates &found)
{
	*found.pX = Cos(m_fHookAngle) * m_fHookOffset + m_pCraneEntity->GetPosition().x;
	*found.pY = Sin(m_fHookAngle) * m_fHookOffset + m_pCraneEntity->GetPosition().y;
	*found.pZ = m_fHookHeight;
}

void CCrane::SetHookMatrix()
{
	if (m_pHook == nil)
		return;
	m_pHook->SetPosition(m_vecHookCurPos);
	CVector up(m_vecHookInitPos.x - m_vecHookCurPos.x, m_vecHookInitPos.y - m_vecHookCurPos.y, 20.0f);
	up.Normalise();
	m_pHook->GetRight() = CrossProduct(CVector(0.0f, 1.0f, 0.0f), up);
	m_pHook->GetForward() = CrossProduct(up, m_pHook->GetRight());
	m_pHook->GetUp() = up;
	m_pHook->SetOrientation(0.0f, 0.0f, -HALFPI);
	m_pHook->GetMatrix().UpdateRW();
	m_pHook->UpdateRwFrame();
	CWorld::Remove(m_pHook);
	CWorld::Add(m_pHook);
}
