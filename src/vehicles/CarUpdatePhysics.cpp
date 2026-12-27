#include "common.h"

#include "main.h"
#include "General.h"
#include "Pad.h"
#include "ModelIndices.h"
#include "VisibilityPlugins.h"
#include "DMAudio.h"
#include "Camera.h"
#include "Rubbish.h"
#include "Particle.h"
#include "World.h"
#include "SurfaceTable.h"
#include "HandlingMgr.h"
#include "Record.h"
#include "Remote.h"
#include "Population.h"
#include "CarCtrl.h"
#include "CarAI.h"
#include "Garages.h"
#include "Ped.h"
#include "Automobile.h"
#include "Wanted.h"
#include "PlayerPed.h"
#include "CarUpdateHelpers.h"
#include "CarUpdateParts.h"
#include "CarUpdatePhysics.h"

// defined in Automobile.cpp
extern bool bAllCarCheat;

#pragma optimize("", off) // that's what R* did

static float
FindTraction(CAutomobile *car)
{
	float traction;
	if(car->GetStatus() == STATUS_PHYSICS)
		traction = 0.004f * car->m_fTraction;
	else
		traction = 0.004f;
	traction *= car->pHandling->fTractionMultiplier / 4.0f;
	traction /= car->m_fForceMultiplier;
	return traction;
}

static void
SpinFrontWheelsInAir(CAutomobile *car, float acceleration)
{
	if(car->m_aWheelTimer[CARWHEEL_FRONT_LEFT] <= 0.0f){
		SpinWheelInAir(car, CARWHEEL_FRONT_LEFT, mod_HandlingManager.HasFrontWheelDrive(car->pHandling->nIdentifier) && acceleration != 0.0f, acceleration);
	}
	if(car->m_aWheelTimer[CARWHEEL_FRONT_RIGHT] <= 0.0f){
		SpinWheelInAir(car, CARWHEEL_FRONT_RIGHT, mod_HandlingManager.HasFrontWheelDrive(car->pHandling->nIdentifier) && acceleration != 0.0f, acceleration);
	}
}

static void
SpinRearWheelsInAir(CAutomobile *car, float acceleration)
{
	if(car->m_aWheelTimer[CARWHEEL_REAR_LEFT] <= 0.0f){
		SpinWheelInAir(car, CARWHEEL_REAR_LEFT, mod_HandlingManager.HasRearWheelDrive(car->pHandling->nIdentifier) && acceleration != 0.0f, acceleration);
	}
	if(car->m_aWheelTimer[CARWHEEL_REAR_RIGHT] <= 0.0f){
		SpinWheelInAir(car, CARWHEEL_REAR_RIGHT, mod_HandlingManager.HasRearWheelDrive(car->pHandling->nIdentifier) && acceleration != 0.0f, acceleration);
	}
}

static float
FindDriveAcceleration(CAutomobile *car, bool strongGrip1, float &fwdSpeed)
{
	bool gripCheat = true;
	fwdSpeed = DotProduct(car->m_vecMoveSpeed, car->GetForward());
	if(!strongGrip1 && !CVehicle::bCheat3)
		gripCheat = false;
	float acceleration = car->pHandling->Transmission.CalculateDriveAcceleration(car->m_fGasPedal, car->m_nCurrentGear, car->m_fChangeGearTime, fwdSpeed, gripCheat);
	acceleration /= car->m_fForceMultiplier;

	// unused
	if(IsRemoteControlledAircraft(car))
		acceleration = 0.0f;
	return acceleration;
}

static void
FindContactSpeeds(CAutomobile *car, CVector *contactPoints, CVector *contactSpeeds)
{
	int i;

	for(i = 0; i < 4; i++){
		contactSpeeds[i] = car->GetSpeed(contactPoints[i]);
		if(car->m_aGroundPhysical[i]){
			// subtract movement of physical we're standing on
			contactSpeeds[i] -= car->m_aGroundPhysical[i]->GetSpeed(car->m_aGroundOffset[i]);
#ifndef FIX_BUGS
			// this shouldn't be reset because we still need it below
			car->m_aGroundPhysical[i] = nil;
#endif
		}
	}
}

static void
ControlFlying(CAutomobile *car)
{
	if(car->GetStatus() != STATUS_PLAYER && car->GetStatus() != STATUS_PLAYER_REMOTE && car->GetStatus() != STATUS_PHYSICS){
		if(car->GetModelIndex() == MI_MIAMI_RCRAIDER || car->GetModelIndex() == MI_MIAMI_SPARROW)
			car->m_aWheelSpeed[0] = Max(car->m_aWheelSpeed[0]-0.0005f, 0.0f);
	}else if(IsFlyingDodo(car)){
#ifdef ALT_DODO_CHEAT
		if (car->bAltDodoCheat)
			car->FlyingControl(FLIGHT_MODEL_SEAPLANE);
		else
#endif
			car->FlyingControl(FLIGHT_MODEL_DODO);
	}else if(car->GetModelIndex() == MI_MIAMI_RCBARON){
		car->FlyingControl(FLIGHT_MODEL_RCPLANE);
	}else if(IsControlledAsHelicopter(car)){
#ifdef ALLCARSHELI_CHEAT
		if (bAllCarCheat)
			car->FlyingControl(FLIGHT_MODEL_HELI);
		else
#endif
		{
			SpinRotorAndFly(car);
		}
	}
}

void
MoveCarByPhysics(CAutomobile *car, float &brake, const CarSituation &situation)
{
	int i;

	// This has to be done if ProcessEntityCollision wasn't called
	MoveAgainWhileColliding(car);

	car->CPhysical::ProcessControl();

	car->ProcessBuoyancy();

	// Rescale spring ratios, i.e. subtract wheel radius
	RescaleSpringRatios(car);

	float fwdSpeed = Abs(DotProduct(car->m_vecMoveSpeed, car->GetForward()));
	CVector contactPoints[4];	// relative to model
	CVector contactSpeeds[4];	// speed at contact points
	CVector springDirections[4];	// normalized, in world space

	for(i = 0; i < 4; i++){
		// Set spring under certain circumstances
		SetSpringOfDamagedWheel(car, i, fwdSpeed);

		// get points and directions if spring is compressed
		FindSpringDirection(car, situation.colModel, i, { springDirections, contactPoints });
	}

	// Make springs push up vehicle
	PushUpWithSprings(car, situation.colModel, springDirections, contactPoints);

	// Get speed at contact points
	FindContactSpeeds(car, contactPoints, contactSpeeds);

	// dampen springs
	DampenSprings(car, springDirections, contactPoints, contactSpeeds);

	// Get speed at contact points again
	FindContactSpeedsAndLeaveGround(car, contactPoints, contactSpeeds);


	float acceleration = FindDriveAcceleration(car, situation.strongGrip1, fwdSpeed);

	brake = car->m_fBrakePedal * car->pHandling->fBrakeDeceleration * CTimer::GetTimeStep();
	bool neutralHandling = !!(car->pHandling->Flags & HANDLING_NEUTRALHANDLING);
	float brakeBiasFront = neutralHandling ? 1.0f : 2.0f*car->pHandling->fBrakeBias;
	float brakeBiasRear  = neutralHandling ? 1.0f : 2.0f*(1.0f-car->pHandling->fBrakeBias);
	float tractionBiasFront = neutralHandling ? 1.0f : 2.0f*car->pHandling->fTractionBias;
	float tractionBiasRear  = neutralHandling ? 1.0f : 2.0f-tractionBiasFront;

	// Count how many wheels are touching the ground

	car->m_nWheelsOnGround = 0;
	car->m_nDriveWheelsOnGroundPrev = car->m_nDriveWheelsOnGround;
	car->m_nDriveWheelsOnGround = 0;

	for(i = 0; i < 4; i++){
		UpdateWheelTimer(car, i);
	}

	float traction = FindTraction(car);
	if(CVehicle::bCheat3)
		traction *= 4.0f;

	if(FindPlayerVehicle() && FindPlayerVehicle() == car){
		ActivateBombOfPlayer(car);
	}else if(situation.strongGrip1 || CVehicle::bCheat3){
		ImproveGrip(situation.strongGrip2, traction, acceleration);
	}

	static float fThrust;
	static tWheelState WheelState[4];

	// Process front wheels on ground

	if(car->m_aWheelTimer[CARWHEEL_FRONT_LEFT] > 0.0f || car->m_aWheelTimer[CARWHEEL_FRONT_RIGHT] > 0.0f){
		float s = Sin(car->m_fSteerAngle);
		float c = Cos(car->m_fSteerAngle);
		CVector wheelFwd = Multiply3x3(car->GetMatrix(), CVector(-s, c, 0.0f));
		CVector wheelRight = Multiply3x3(car->GetMatrix(), CVector(c, s, 0.0f));

		if(car->m_aWheelTimer[CARWHEEL_FRONT_LEFT] > 0.0f){
			fThrust = FindFrontWheelThrust(car, acceleration);

			float adhesion = SetWheelSurfaceAndFindAdhesion(car, CARWHEEL_FRONT_LEFT, traction);
			WheelState[CARWHEEL_FRONT_LEFT] = car->m_aWheelState[CARWHEEL_FRONT_LEFT];

			if(car->Damage.GetWheelStatus(CARWHEEL_FRONT_LEFT) == WHEEL_STATUS_BURST)
				car->ProcessWheel(wheelFwd, wheelRight,
					contactSpeeds[CARWHEEL_FRONT_LEFT], contactPoints[CARWHEEL_FRONT_LEFT],
					car->m_nWheelsOnGround, fThrust,
					brake*brakeBiasFront,
					adhesion*tractionBiasFront*car->Damage.m_fWheelDamageEffect,
					CARWHEEL_FRONT_LEFT,
					&car->m_aWheelSpeed[CARWHEEL_FRONT_LEFT],
					&WheelState[CARWHEEL_FRONT_LEFT],
					WHEEL_STATUS_BURST);
			else
				car->ProcessWheel(wheelFwd, wheelRight,
					contactSpeeds[CARWHEEL_FRONT_LEFT], contactPoints[CARWHEEL_FRONT_LEFT],
					car->m_nWheelsOnGround, fThrust,
					brake*brakeBiasFront,
					adhesion*tractionBiasFront,
					CARWHEEL_FRONT_LEFT,
					&car->m_aWheelSpeed[CARWHEEL_FRONT_LEFT],
					&WheelState[CARWHEEL_FRONT_LEFT],
					WHEEL_STATUS_OK);
		}

		if(car->m_aWheelTimer[CARWHEEL_FRONT_RIGHT] > 0.0f){
			fThrust = FindFrontWheelThrust(car, acceleration);

			float adhesion = SetWheelSurfaceAndFindAdhesion(car, CARWHEEL_FRONT_RIGHT, traction);
			WheelState[CARWHEEL_FRONT_RIGHT] = car->m_aWheelState[CARWHEEL_FRONT_RIGHT];

			if(car->Damage.GetWheelStatus(CARWHEEL_FRONT_RIGHT) == WHEEL_STATUS_BURST)
				car->ProcessWheel(wheelFwd, wheelRight,
					contactSpeeds[CARWHEEL_FRONT_RIGHT], contactPoints[CARWHEEL_FRONT_RIGHT],
					car->m_nWheelsOnGround, fThrust,
					brake*brakeBiasFront,
					adhesion*tractionBiasFront*car->Damage.m_fWheelDamageEffect,
					CARWHEEL_FRONT_RIGHT,
					&car->m_aWheelSpeed[CARWHEEL_FRONT_RIGHT],
					&WheelState[CARWHEEL_FRONT_RIGHT],
					WHEEL_STATUS_BURST);
			else
				car->ProcessWheel(wheelFwd, wheelRight,
					contactSpeeds[CARWHEEL_FRONT_RIGHT], contactPoints[CARWHEEL_FRONT_RIGHT],
					car->m_nWheelsOnGround, fThrust,
					brake*brakeBiasFront,
					adhesion*tractionBiasFront,
					CARWHEEL_FRONT_RIGHT,
					&car->m_aWheelSpeed[CARWHEEL_FRONT_RIGHT],
					&WheelState[CARWHEEL_FRONT_RIGHT],
					WHEEL_STATUS_OK);
		}
	}

	// Process front wheels off ground

	SpinFrontWheelsInAir(car, acceleration);

	// Process rear wheels

	if(car->m_aWheelTimer[CARWHEEL_REAR_LEFT] > 0.0f || car->m_aWheelTimer[CARWHEEL_REAR_RIGHT] > 0.0f){
		CVector wheelFwd = car->GetForward();
		CVector wheelRight = car->GetRight();

#ifdef FIX_BUGS
		// Not sure if this is needed, but brake usually has timestep as a factor
		if(car->bIsHandbrakeOn)
			brake = 20000.0f * CTimer::GetTimeStepFix();
#else
		if(car->bIsHandbrakeOn)
			brake = 20000.0f;
#endif

		if(car->m_aWheelTimer[CARWHEEL_REAR_LEFT] > 0.0f){
			fThrust = FindRearWheelThrust(car, acceleration);

			float adhesion = SetWheelSurfaceAndFindAdhesion(car, CARWHEEL_REAR_LEFT, traction);
			WheelState[CARWHEEL_REAR_LEFT] = car->m_aWheelState[CARWHEEL_REAR_LEFT];

			if(car->Damage.GetWheelStatus(CARWHEEL_REAR_LEFT) == WHEEL_STATUS_BURST)
				car->ProcessWheel(wheelFwd, wheelRight,
					contactSpeeds[CARWHEEL_REAR_LEFT], contactPoints[CARWHEEL_REAR_LEFT],
					car->m_nWheelsOnGround, fThrust,
					brake*brakeBiasRear,
					adhesion*tractionBiasRear*car->Damage.m_fWheelDamageEffect,
					CARWHEEL_REAR_LEFT,
					&car->m_aWheelSpeed[CARWHEEL_REAR_LEFT],
					&WheelState[CARWHEEL_REAR_LEFT],
					WHEEL_STATUS_BURST);
			else
				car->ProcessWheel(wheelFwd, wheelRight,
					contactSpeeds[CARWHEEL_REAR_LEFT], contactPoints[CARWHEEL_REAR_LEFT],
					car->m_nWheelsOnGround, fThrust,
					brake*brakeBiasRear,
					adhesion*tractionBiasRear,
					CARWHEEL_REAR_LEFT,
					&car->m_aWheelSpeed[CARWHEEL_REAR_LEFT],
					&WheelState[CARWHEEL_REAR_LEFT],
					WHEEL_STATUS_OK);
		}

		if(car->m_aWheelTimer[CARWHEEL_REAR_RIGHT] > 0.0f){
			fThrust = FindRearWheelThrust(car, acceleration);

			float adhesion = SetWheelSurfaceAndFindAdhesion(car, CARWHEEL_REAR_RIGHT, traction);
			WheelState[CARWHEEL_REAR_RIGHT] = car->m_aWheelState[CARWHEEL_REAR_RIGHT];

			if(car->Damage.GetWheelStatus(CARWHEEL_REAR_RIGHT) == WHEEL_STATUS_BURST)
				car->ProcessWheel(wheelFwd, wheelRight,
					contactSpeeds[CARWHEEL_REAR_RIGHT], contactPoints[CARWHEEL_REAR_RIGHT],
					car->m_nWheelsOnGround, fThrust,
					brake*brakeBiasRear,
					adhesion*tractionBiasRear*car->Damage.m_fWheelDamageEffect,
					CARWHEEL_REAR_RIGHT,
					&car->m_aWheelSpeed[CARWHEEL_REAR_RIGHT],
					&WheelState[CARWHEEL_REAR_RIGHT],
					WHEEL_STATUS_BURST);
			else
				car->ProcessWheel(wheelFwd, wheelRight,
					contactSpeeds[CARWHEEL_REAR_RIGHT], contactPoints[CARWHEEL_REAR_RIGHT],
					car->m_nWheelsOnGround, fThrust,
					brake*brakeBiasRear,
					adhesion*tractionBiasRear,
					CARWHEEL_REAR_RIGHT,
					&car->m_aWheelSpeed[CARWHEEL_REAR_RIGHT],
					&WheelState[CARWHEEL_REAR_RIGHT],
					WHEEL_STATUS_OK);
		}
	}

	// Process rear wheels off ground

	SpinRearWheelsInAir(car, acceleration);

	UpdateWheelPositions(car, situation.colModel);
	for(i = 0; i < 4; i++)
		car->m_aWheelState[i] = WheelState[i];

	// Process horn

	ProcessHorn(car);

	// Flying

	ControlFlying(car);
}
