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

// defined in Automobile.cpp
extern bool bAllCarCheat;

CVector vecDAMAGE_ENGINE_POS_SMALL(-0.1f, -0.1f, 0.0f);
CVector vecDAMAGE_ENGINE_POS_BIG(-0.5f, -0.3f, 0.0f);

#pragma optimize("", off) // that's what R* did

static void
ShakePad(CAutomobile *car, float suspShake, float surfShake)
{
	if((suspShake > 0.0f || surfShake > 0.0f) && car->GetStatus() == STATUS_PLAYER){
		float speed = car->m_vecMoveSpeed.MagnitudeSqr();
		if(speed > sq(0.1f)){
			speed = Sqrt(speed);
			if(suspShake > 0.0f){
				uint8 freq = Min(200.0f*suspShake*speed*2000.0f/car->m_fMass + 100.0f, 250.0f);
				CPad::GetPad(0)->StartShake(20000.0f*CTimer::GetTimeStep()/freq, freq);
			}else{
				uint8 freq = Min(200.0f*surfShake*speed*2000.0f/car->m_fMass + 40.0f, 150.0f);
				CPad::GetPad(0)->StartShake(5000.0f*CTimer::GetTimeStep()/freq, freq);
			}
		}
	}
}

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

struct CarSituation
{
	CColModel *colModel;
	bool strongGrip1;
	bool strongGrip2;
};

static void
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
CAutomobile::ProcessControl(void)
{
	int i;
	CColModel *colModel;
	float brake = 0.0f;

	if(bUsingSpecialColModel)
		colModel = &CWorld::Players[CWorld::PlayerInFocus].m_ColModel;
	else
		colModel = GetColModel();
	bWarnedPeds = false;

	// skip if the collision isn't for the current level
	if(colModel->level > LEVEL_GENERIC && colModel->level != CCollision::ms_collisionInMemory)
		return;

	// Improve grip of vehicles in certain cases
	bool strongGrip1 = false;
	bool strongGrip2 = false;
	FindGripForChase(this, strongGrip1, strongGrip2);

	if(bIsBus)
		ProcessAutoBusDoors();

	ProcessCarAlarm();

	// Scan if this car sees the player committing any crimes
	if(CanSeeCrimesOfPlayer(this)){
		ScanForCrimesIfPolice(this);
	}

	// Process driver
	ProcessDriver(this);

	// Process passengers
	if(HasPassengersUpsideDown(this)){
		for(i = 0; i < m_nNumMaxPassengers; i++)
			if(pPassengers[i])
				if(ShouldPassengerLeaveUpsideDownCar(this, i))
					pPassengers[i]->SetObjective(OBJECTIVE_LEAVE_CAR, this);
	}

	CRubbish::StirUp(this);

	// blend in clump
	BlendClump(this);

	AutoPilot.m_bSlowedDownBecauseOfCars = false;
	AutoPilot.m_bSlowedDownBecauseOfPeds = false;

	// Set Center of Mass to make car more stable
	SetCentreOfMass(this, strongGrip1);

	// Process depending on status

	bool playerRemote = false;
	switch(GetStatus()){
	case STATUS_PLAYER_REMOTE:
#ifdef FIX_BUGS
		if (CPad::GetPad(0)->CarGunJustDown()) {
#else
		if (CPad::GetPad(0)->WeaponJustDown()) {
#endif
			BlowUpCar(FindPlayerPed());
			CRemote::TakeRemoteControlledCarFromPlayer();
		}

		BlowUpRcBanditIfLost(this);

		if(CWorld::Players[CWorld::PlayerInFocus].m_pRemoteVehicle == this)
			playerRemote = true;
		// fall through
	case STATUS_PLAYER:
		ProcessPlayerControl(this, playerRemote);
		break;

	case STATUS_SIMPLE:
		ProcessSimpleCar(this);
		// that's all we do for simple vehicles
		return;

	case STATUS_PHYSICS:
		CCarAI::UpdateCarAI(this);
		CCarCtrl::SteerAICarWithPhysics(this);
		PlayHornIfNecessary();
		break;

	case STATUS_ABANDONED:
		ReleaseControlsAndBrake(this, 0.2f, false);
		break;

	case STATUS_WRECKED:
		ReleaseControlsAndBrake(this, 0.05f, true);
		break;

	case STATUS_PLAYER_DISABLED:
		ReleaseControlsAndBrake(this, 1.0f, true);
		break;
	default: break;
	}

	// what's going on here?
	if(IsSlowBelowSeaLevel(this))
		m_vecTurnSpeed *= Pow(0.95f, CTimer::GetTimeStep());

	// Skip physics if object is found to have been static recently
	bool skipPhysics = false;
	StopIfStaticForLong(this, skipPhysics);

	// Postpone
	for(i = 0; i < 4; i++)
		if(IsStandingOnSafePhysical(this, i)){
			bWasPostponed = true;
			return;
		}

	VehicleDamage(0.0f, 0);

	// special control
	switch(GetModelIndex()){
	case MI_FIRETRUCK:
		FireTruckControl();
		break;
	case MI_RHINO:
		TankControl();
		BlowUpCarsInPath();
		break;
	case MI_YARDIE:
	// beta also had esperanto here it seems
		HydraulicControl();
		break;
	default:
		JumpWhenHornSounds();
		break;
	}

	if(skipPhysics){
		ResetCollision(this);
	}else{

		MoveCarByPhysics(this, brake, { colModel, strongGrip1, strongGrip2 });
	}



	// Process car on fire
	// A similar calculation of damagePos is done elsewhere for smoke

	uint8 engineStatus = Damage.GetEngineStatus();
	CVector damagePos = ((CVehicleModelInfo*)CModelInfo::GetModelInfo(GetModelIndex()))->m_positions[CAR_POS_HEADLIGHTS];

	MoveToEngine(this, damagePos);

	// move fire forward if in first person
	MoveFireForwardInFirstPerson(this, damagePos);

	damagePos = GetMatrix()*damagePos;
	damagePos.z += 0.15f;

	if(m_fHealth < 250.0f && GetStatus() != STATUS_WRECKED){
		// Car is on fire

		CParticle::AddParticle(PARTICLE_CARFLAME, damagePos,
			CVector(0.0f, 0.0f, CGeneral::GetRandomNumberInRange(0.01125f, 0.09f)),
			nil, 0.9f);

		CVector coors = damagePos;
		coors.x += CGeneral::GetRandomNumberInRange(-0.5625f, 0.5625f),
		coors.y += CGeneral::GetRandomNumberInRange(-0.5625f, 0.5625f),
		coors.z += CGeneral::GetRandomNumberInRange(0.5625f, 2.25f);
		CParticle::AddParticle(PARTICLE_CARFLAME_SMOKE, coors, CVector(0.0f, 0.0f, 0.0f));

		CParticle::AddParticle(PARTICLE_ENGINE_SMOKE2, damagePos, CVector(0.0f, 0.0f, 0.0f), nil, 0.5f);

		// Blow up car after 5 seconds
		BurnUntilExplosion(this);
	}else
		m_fFireBlowUpTimer = 0.0f;

	// Decrease car health if engine is damaged badly
	if(engineStatus > ENGINE_STATUS_ON_FIRE && m_fHealth > 250.0f)
		m_fHealth -= 2.0f;

	ProcessDelayedExplosion();


	if(ShouldClearRoadForSiren(this))
		CCarAI::MakeWayForCarWithSiren(this);


	// Find out how much to shake the pad depending on suspension and ground surface

	float suspShake = 0.0f;
	float surfShake = 0.0f;
	for(i = 0; i < 4; i++){
		ShakeBySuspension(this, i, suspShake);

		ShakeBySurface(this, i, surfShake);

		m_aSuspensionSpringRatioPrev[i] = m_aSuspensionSpringRatio[i];
		m_aSuspensionSpringRatio[i] = 1.0f;
	}

	// Shake pad

	ShakePad(this, suspShake, surfShake);

	bVehicleColProcessed = false;

	if(!bWarnedPeds)
		CCarCtrl::ScanForPedDanger(this);


	// Turn around at the edge of the world
	// TODO: make the numbers defines

	TurnAroundAtEdgeX(this);
	TurnAroundAtEdgeY(this);

	StopIfFixedOrStationary(this, skipPhysics, brake);
}

#pragma optimize("", on)
