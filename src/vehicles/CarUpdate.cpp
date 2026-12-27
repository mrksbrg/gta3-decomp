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

static void
BurnIfBadlyDamaged(CAutomobile *car, const CVector &damagePos)
{
	if(car->m_fHealth < 250.0f && car->GetStatus() != STATUS_WRECKED){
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
		BurnUntilExplosion(car);
	}else
		car->m_fFireBlowUpTimer = 0.0f;
}

static void
UseSpecialControls(CAutomobile *car)
{
	switch(car->GetModelIndex()){
	case MI_FIRETRUCK:
		car->FireTruckControl();
		break;
	case MI_RHINO:
		car->TankControl();
		car->BlowUpCarsInPath();
		break;
	case MI_YARDIE:
	// beta also had esperanto here it seems
		car->HydraulicControl();
		break;
	default:
		car->JumpWhenHornSounds();
		break;
	}
}

static void
LeaveUpsideDownCar(CAutomobile *car, int i)
{
	if(car->pPassengers[i])
		if(ShouldPassengerLeaveUpsideDownCar(car, i))
			car->pPassengers[i]->SetObjective(OBJECTIVE_LEAVE_CAR, car);
}

static void
ShakePadByGround(CAutomobile *car)
{
	int i;

	float suspShake = 0.0f;
	float surfShake = 0.0f;
	for(i = 0; i < 4; i++){
		ShakeBySuspension(car, i, suspShake);

		ShakeBySurface(car, i, surfShake);

		car->m_aSuspensionSpringRatioPrev[i] = car->m_aSuspensionSpringRatio[i];
		car->m_aSuspensionSpringRatio[i] = 1.0f;
	}

	// Shake pad

	ShakePad(car, suspShake, surfShake);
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
			LeaveUpsideDownCar(this, i);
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
	UseSpecialControls(this);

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

	BurnIfBadlyDamaged(this, damagePos);

	// Decrease car health if engine is damaged badly
	if(engineStatus > ENGINE_STATUS_ON_FIRE && m_fHealth > 250.0f)
		m_fHealth -= 2.0f;

	ProcessDelayedExplosion();


	if(ShouldClearRoadForSiren(this))
		CCarAI::MakeWayForCarWithSiren(this);


	// Find out how much to shake the pad depending on suspension and ground surface

	ShakePadByGround(this);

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
