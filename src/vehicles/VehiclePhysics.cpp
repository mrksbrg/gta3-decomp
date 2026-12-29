#include "common.h"
#include "main.h"
#include "General.h"
#include "Timer.h"
#include "Pad.h"
#include "Vehicle.h"
#include "Pools.h"
#include "HandlingMgr.h"
#include "CarCtrl.h"
#include "Population.h"
#include "ModelIndices.h"
#include "World.h"
#include "Lights.h"
#include "PointLights.h"
#include "Renderer.h"
#include "DMAudio.h"
#include "Radar.h"
#include "Fire.h"
#include "Darkel.h"
#include "SaveBuf.h"

float
CVehicle::GetHeightAboveRoad(void)
{
	return -1.0f * GetColModel()->boundingBox.min.z;
}

float fBurstSpeedMax = 0.3f;
float fBurstTyreMod = 0.1f;

static void
SetSlipState(tWheelState *wheelState, bool bDriving, float contactSpeedFwd)
{
	if(*wheelState != WHEEL_STATE_FIXED){
		if(bDriving && contactSpeedFwd < 0.2f)
			*wheelState = WHEEL_STATE_SPINNING;
		else
			*wheelState = WHEEL_STATE_SKIDDING;
	}
}

static void
HoldWithHandbrake(CVehicle *veh, float &brake)
{
	if(veh->GetModelIndex() == MI_RCBANDIT)
		brake = 0.2f * mod_HandlingManager.fWheelFriction / veh->pHandling->fMass;
	else
		brake = mod_HandlingManager.fWheelFriction / veh->pHandling->fMass;
}

static void
KeepBelow(float limit, float &force)
{
	if(force > limit)
		force = limit;
}

static void
KeepWithinLimit(float limit, float &force)
{
	if(force > 0.0f)
		KeepBelow(limit, force);
	else if(force < -limit)
		force = -limit;
}

static void
PushCarAtWheel(CVehicle *veh, const CVector &direction, float speed, CVector &wheelContactPoint)
{
	float impulse = speed*veh->m_fMass;
	float turnImpulse = speed*veh->GetMass(wheelContactPoint, direction);

	veh->ApplyMoveForce(impulse * direction);
	veh->ApplyTurnForce(turnImpulse * direction, wheelContactPoint);
}

static void
BlockWheelWhenMoving(tWheelState *wheelState, float contactSpeedFwd)
{
	if(Abs(contactSpeedFwd) > 0.005f)
		*wheelState = WHEEL_STATE_FIXED;
}

static void
HoldWhenNotBraking(CVehicle *veh, bool bBraking, float &brake)
{
	if(!bBraking){
		if(veh->m_fGasPedal < 0.01f){
			HoldWithHandbrake(veh, brake);
#ifdef FIX_BUGS
			brake *= CTimer::GetTimeStepFix();
#endif
		}
	}
}

static void
PullAtBurstTyre(uint16 wheelStatus, float &right, float contactSpeedFwd)
{
	if(wheelStatus == WHEEL_STATUS_BURST){
		float fwdspeed = Min(contactSpeedFwd, fBurstSpeedMax);
		right += fwdspeed * CGeneral::GetRandomNumberInRange(-fBurstTyreMod, fBurstTyreMod);
	}
}

static void
LowerAdhesion(CVehicle *veh, bool bAlreadySkidding, float &adhesion)
{
	adhesion *= CTimer::GetTimeStep();
	if(bAlreadySkidding)
		adhesion *= veh->pHandling->fTractionLoss;
}

static void
ResetWheelState(tWheelState *wheelState, bool &bAlreadySkidding)
{
	if(*wheelState != WHEEL_STATE_NORMAL)
		bAlreadySkidding = true;
	*wheelState = WHEEL_STATE_NORMAL;
}

static float
FindTractionLoss(CVehicle *veh, bool bAlreadySkidding)
{
	return bAlreadySkidding ? 1.0f : veh->pHandling->fTractionLoss;
}

static void
CutThrustWhenBraking(float brake, bool &bBraking, float &thrust)
{
	bBraking = brake != 0.0f;
	if(bBraking)
		thrust = 0.0f;
}

void
CVehicle::ProcessWheel(CVector &wheelFwd, CVector &wheelRight, CVector &wheelContactSpeed, CVector &wheelContactPoint,
	int32 wheelsOnGround, float thrust, float brake, float adhesion, int8 wheelId, float *wheelSpeed, tWheelState *wheelState, uint16 wheelStatus)
{
	// BUG: using statics here is probably a bad idea
	static bool bAlreadySkidding = false;	// this is never reset
	static bool bBraking;
	static bool bDriving;

#ifdef FIX_SIGNIFICANT_BUGS
	bAlreadySkidding = false;
#endif

	// how much force we want to apply in these axes
	float fwd = 0.0f;
	float right = 0.0f;

	CutThrustWhenBraking(brake, bBraking, thrust);
	bDriving = thrust != 0.0f;

	float contactSpeedFwd = DotProduct(wheelContactSpeed, wheelFwd);
	float contactSpeedRight = DotProduct(wheelContactSpeed, wheelRight);

	ResetWheelState(wheelState, bAlreadySkidding);

	LowerAdhesion(this, bAlreadySkidding, adhesion);

	// moving sideways
	if(contactSpeedRight != 0.0f){
		// exert opposing force
		right = -contactSpeedRight/wheelsOnGround;
		// BUG?
		// contactSpeedRight is independent of framerate but right has timestep as a factor
		// so we probably have to fix this
		// fixing this causes jittery cars at 15fps, and causes the car to move backwards slowly at 18fps
		// at 19fps, the effects are gone ...
		//right *= CTimer::GetTimeStepFix();

		PullAtBurstTyre(wheelStatus, right, contactSpeedFwd);
	}

	if(bDriving){
		fwd = thrust;

		// limit sideways force (why?)
		KeepWithinLimit(adhesion, right);
	}else if(contactSpeedFwd != 0.0f){
		fwd = -contactSpeedFwd/wheelsOnGround;
#ifdef FIX_BUGS
		// contactSpeedFwd is independent of framerate but fwd has timestep as a factor
		// so we probably have to fix this
		// better get rid of it here too
		//fwd *= CTimer::GetTimeStepFix();
#endif

		HoldWhenNotBraking(this, bBraking, brake);

		if(brake > adhesion){
			BlockWheelWhenMoving(wheelState, contactSpeedFwd);
		}else {
			KeepWithinLimit(brake, fwd);
		}
	}

	float speedSq = sq(right) + sq(fwd);
	if(sq(adhesion) < speedSq){
		SetSlipState(wheelState, bDriving, contactSpeedFwd);

		float l = Sqrt(speedSq);
		float tractionLoss = FindTractionLoss(this, bAlreadySkidding);
		right *= adhesion * tractionLoss / l;
		fwd *= adhesion * tractionLoss / l;
	}

	if(fwd != 0.0f || right != 0.0f){
		CVector direction = fwd*wheelFwd + right*wheelRight;
		float speed = direction.Magnitude();
		direction.Normalise();

		PushCarAtWheel(this, direction, speed, wheelContactPoint);
	}
}

void
CVehicle::ProcessBikeWheel(CVector &wheelFwd, CVector &wheelRight, CVector &wheelContactSpeed, CVector &wheelContactPoint, int32 wheelsOnGround, float thrust,
                           float brake, float adhesion, int8 wheelId, float *wheelSpeed, tWheelState *wheelState, eBikeWheelSpecial special, uint16 wheelStatus)
{
	// TODO: mobile code
}

float
CVehicle::ProcessWheelRotation(tWheelState state, const CVector &fwd, const CVector &speed, float radius)
{
	float angularVelocity;
	switch(state){
	case WHEEL_STATE_SPINNING:
		angularVelocity = -1.1f;	// constant speed forward
		break;
	case WHEEL_STATE_FIXED:
		angularVelocity = 0.0f;		// not moving
		break;
	default:
		angularVelocity = -DotProduct(fwd, speed) / radius;	// forward speed
		break;
	}
	return angularVelocity * CTimer::GetTimeStep();
}
