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
#include "CarUpdateShake.h"
#include "CarUpdateFire.h"

CVector vecDAMAGE_ENGINE_POS_SMALL(-0.1f, -0.1f, 0.0f);
CVector vecDAMAGE_ENGINE_POS_BIG(-0.5f, -0.3f, 0.0f);

#pragma optimize("", off) // that's what R* did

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
BlowUpRcCarByButton(CAutomobile *car)
{
#ifdef FIX_BUGS
	if (CPad::GetPad(0)->CarGunJustDown()) {
#else
	if (CPad::GetPad(0)->WeaponJustDown()) {
#endif
		car->BlowUpCar(FindPlayerPed());
		CRemote::TakeRemoteControlledCarFromPlayer();
	}
}

static void
LeaveUpsideDownCarWithPassengers(CAutomobile *car)
{
	int i;

	if(HasPassengersUpsideDown(car)){
		for(i = 0; i < car->m_nNumMaxPassengers; i++)
			LeaveUpsideDownCar(car, i);
	}
}

static void
CheckRemoteCar(CAutomobile *car, bool &playerRemote)
{
	BlowUpRcCarByButton(car);

	BlowUpRcBanditIfLost(car);

	if(CWorld::Players[CWorld::PlayerInFocus].m_pRemoteVehicle == car)
		playerRemote = true;
}

static CColModel *
FindColModel(CAutomobile *car)
{
	CColModel *colModel;

	if(car->bUsingSpecialColModel)
		colModel = &CWorld::Players[CWorld::PlayerInFocus].m_ColModel;
	else
		colModel = car->GetColModel();
	return colModel;
}

static void
MoveCarUnlessStatic(CAutomobile *car, float &brake, bool skipPhysics, const CarSituation &situation)
{
	if(skipPhysics){
		ResetCollision(car);
	}else{

		MoveCarByPhysics(car, brake, situation);
	}
}

static void
SlowTurningBelowSeaLevel(CAutomobile *car)
{
	if(IsSlowBelowSeaLevel(car))
		car->m_vecTurnSpeed *= Pow(0.95f, CTimer::GetTimeStep());
}

static void
ScanForCrimesOfPlayer(CAutomobile *car)
{
	if(CanSeeCrimesOfPlayer(car)){
		ScanForCrimesIfPolice(car);
	}
}

static void
ClearRoadForSiren(CAutomobile *car)
{
	if(ShouldClearRoadForSiren(car))
		CCarAI::MakeWayForCarWithSiren(car);
}

static bool
IsDoneAfterStatus(CAutomobile *car)
{
	bool playerRemote = false;
	switch(car->GetStatus()){
	case STATUS_PLAYER_REMOTE:
		CheckRemoteCar(car, playerRemote);
		// fall through
	case STATUS_PLAYER:
		ProcessPlayerControl(car, playerRemote);
		break;

	case STATUS_SIMPLE:
		ProcessSimpleCar(car);
		// that's all we do for simple vehicles
		return true;

	case STATUS_PHYSICS:
		CCarAI::UpdateCarAI(car);
		CCarCtrl::SteerAICarWithPhysics(car);
		car->PlayHornIfNecessary();
		break;

	case STATUS_ABANDONED:
		ReleaseControlsAndBrake(car, 0.2f, false);
		break;

	case STATUS_WRECKED:
		ReleaseControlsAndBrake(car, 0.05f, true);
		break;

	case STATUS_PLAYER_DISABLED:
		ReleaseControlsAndBrake(car, 1.0f, true);
		break;
	default: break;
	}
	return false;
}

void
CAutomobile::ProcessControl(void)
{
	int i;
	CColModel *colModel;
	float brake = 0.0f;

	colModel = FindColModel(this);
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
	ScanForCrimesOfPlayer(this);

	// Process driver
	ProcessDriver(this);

	// Process passengers
	LeaveUpsideDownCarWithPassengers(this);

	CRubbish::StirUp(this);

	// blend in clump
	BlendClump(this);

	AutoPilot.m_bSlowedDownBecauseOfCars = false;
	AutoPilot.m_bSlowedDownBecauseOfPeds = false;

	// Set Center of Mass to make car more stable
	SetCentreOfMass(this, strongGrip1);

	// Process depending on status

	if(IsDoneAfterStatus(this))
		return;

	// what's going on here?
	SlowTurningBelowSeaLevel(this);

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

	MoveCarUnlessStatic(this, brake, skipPhysics, { colModel, strongGrip1, strongGrip2 });



	// Process car on fire
	// A similar calculation of damagePos is done elsewhere for smoke

	ProcessCarFire(this);

	ProcessDelayedExplosion();


	ClearRoadForSiren(this);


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
