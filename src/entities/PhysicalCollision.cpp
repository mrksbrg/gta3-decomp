#include "common.h"
#include "World.h"
#include "Timer.h"
#include "ModelIndices.h"
#include "Treadable.h"
#include "Vehicle.h"
#include "Ped.h"
#include "Object.h"
#include "Glass.h"
#include "ParticleObject.h"
#include "Particle.h"
#include "SurfaceTable.h"
#include "PathFind.h"
#include "CarCtrl.h"
#include "DMAudio.h"
#include "Automobile.h"
#include "Physical.h"
#include "Bike.h"

bool
CPhysical::CheckCollision(void)
{
	CEntryInfoNode *node;

	bCollisionProcessed = false;
	CWorld::AdvanceCurrentScanCode();
	for(node = m_entryInfoList.first; node; node = node->next)
		if(ProcessCollisionSectorList(node->sector->m_lists))
			return true;
	return false;
}

// x is the number of units (m) we would like to step
#define NUMSTEPS(x) Ceil(Sqrt(distSq) * (1.0f/(x)))

static void
ResetSuspension(CPhysical *physical)
{
	if(physical->IsVehicle()){
		CVehicle *veh = (CVehicle*)physical;
		if(veh->m_vehType == VEHICLE_TYPE_CAR){
			CAutomobile *car = (CAutomobile*)physical;
			car->m_aSuspensionSpringRatio[0] = 1.0f;
			car->m_aSuspensionSpringRatio[1] = 1.0f;
			car->m_aSuspensionSpringRatio[2] = 1.0f;
			car->m_aSuspensionSpringRatio[3] = 1.0f;
		}else if(veh->m_vehType == VEHICLE_TYPE_BIKE){
			CBike* bike = (CBike*)physical;
			bike->m_aSuspensionSpringRatio[0] = 1.0f;
			bike->m_aSuspensionSpringRatio[1] = 1.0f;
			bike->m_aSuspensionSpringRatio[2] = 1.0f;
			bike->m_aSuspensionSpringRatio[3] = 1.0f;
		}
	}
}

static bool
HasPedJustLanded(CPhysical *phys, CPed *ped)
{
	return phys->IsPed() && phys->m_vecMoveSpeed.z == 0.0f &&
		!ped->bWasStanding &&
		ped->bIsStanding;
}

static bool
IsPlayer(CPhysical *physical, CPed *ped)
{
	return physical->GetStatus() == STATUS_PLAYER ||
		physical->IsPed() && ped->IsPlayer();
}

static bool
MovesInSteps(CPhysical *physical, CPed *ped, float distSq)
{
	return physical->IsPed() && (distSq >= sq(0.2f) || ped->IsPlayer());
}

static void
RestoreState(CPhysical *physical, CPed *ped, CMatrix &savedMatrix, float savedTimeStep)
{
	if(HasPedJustLanded(physical, ped))
		savedMatrix.GetPosition().z = physical->GetPosition().z;
	physical->GetMatrix() = savedMatrix;
	CTimer::SetTimeStep(savedTimeStep);
}

static bool
IsInSimplePhysics(CPhysical *physical)
{
	return physical->CheckCollision_SimpleCar() && physical->GetStatus() == STATUS_SIMPLE;
}

static void
LeaveSimplePhysicsOnCollision(CPhysical *physical)
{
	if(IsInSimplePhysics(physical)){
		physical->SetStatus(STATUS_PHYSICS);
		if(physical->IsVehicle())
			CCarCtrl::SwitchVehicleToRealPhysics((CVehicle*)physical);
	}
}

static void
SettleInSafePosition(CPhysical *physical)
{
	physical->bIsStuck = false;
	physical->bIsInSafePosition = true;
	physical->RemoveAndAdd();
}

static void
SetLamppostDistSq(CPhysical *physical, float &distSq)
{
	CVector speedUp = CVector(0.0f, 0.0f, 0.0f);
	CVector speedDown = CVector(0.0f, 0.0f, 0.0f);
	speedUp.z = physical->GetBoundRadius();
	speedDown.z = -speedUp.z;
	speedUp = Multiply3x3(physical->GetMatrix(), speedUp);
	speedDown = Multiply3x3(physical->GetMatrix(), speedDown);
	speedUp = physical->GetSpeed(speedUp);
	speedDown = physical->GetSpeed(speedDown);
	distSq = Max(speedUp.MagnitudeSqr(), speedDown.MagnitudeSqr()) * sq(CTimer::GetTimeStep());
}

static bool
IsLightThing(int responsecase)
{
	return responsecase == COLLRESPONSE_SMALLBOX || responsecase == COLLRESPONSE_FENCEPART;
}

static bool
IsFastVehicle(CPhysical *physical, float distSq)
{
	return physical->IsVehicle() && distSq >= sq(0.4f);
}

static int8
GetStepsOfPed(CPed *ped, float distSq)
{
	int8 n;

	if(ped->IsPlayer())
		n = Max(NUMSTEPS(0.2f), 2.0f);
	else
		n = NUMSTEPS(0.3f);
	return n;
}

static bool
IsMovingOrTurning(CPhysical *physical)
{
	return !physical->m_vecMoveSpeed.IsZero() ||
		!physical->m_vecTurnSpeed.IsZero();
}

static bool
MayHitSomething(CPhysical *physical, CPed *ped)
{
	return IsMovingOrTurning(physical) ||
#ifdef GTA_TRAIN
	   physical->bHitByTrain ||
#endif
	   IsPlayer(physical, ped);
}

// How far something moves in a time step, squared, and how long that time step is
struct TimedMove
{
	float distSq;
	float timeStep;
};

static void
DivideStep(const TimedMove &move, float longestMove, int8 &n, float &step)
{
	float distSq = move.distSq;
	if(distSq >= sq(longestMove)){
		n = NUMSTEPS(longestMove);
		step = move.timeStep / n;
	}
}

static void
DivideStepOfObject(CPhysical *physical, const TimedMove &move, int8 &n, float &step)
{
	float distSq = move.distSq;
	int responsecase = ((CObject*)physical)->m_nSpecialCollisionResponseCases;
	if(responsecase == COLLRESPONSE_LAMPOST){
		SetLamppostDistSq(physical, distSq);
		DivideStep({ distSq, move.timeStep }, 0.3f, n, step);
	}else if(responsecase == COLLRESPONSE_UNKNOWN5){
		if(distSq >= 0.009f){
			n = NUMSTEPS(0.09f);
			step = move.timeStep / n;
		}
	}else if(IsLightThing(responsecase)){
		DivideStep({ distSq, move.timeStep }, 0.15f, n, step);
	}else{
		DivideStep({ distSq, move.timeStep }, 0.3f, n, step);
	}
}

static int8
GetStepsOfVehicle(CPhysical *physical, float distSq)
{
	int8 n;
	if(physical->GetStatus() == STATUS_PLAYER)
		n = NUMSTEPS(0.2f);
	else
		n = distSq > 0.32f ? NUMSTEPS(0.3f) : NUMSTEPS(0.4f);
	return n;
}

static bool
CollidesAfterMove(CPhysical *physical, CPed *ped, const CMatrix &savedMatrix)
{
	if(MayHitSomething(physical, ped)){
		if(physical->IsVehicle())
			((CVehicle*)physical)->bVehicleColProcessed = true;
		if(physical->CheckCollision()){
			physical->GetMatrix() = savedMatrix;
			return true;
		}
	}
	return false;
}

static bool
SettlesWithoutCollision(CPhysical *physical)
{
	if(!physical->bUsesCollision){
		SettleInSafePosition(physical);
		return true;
	}

	if(physical->GetStatus() == STATUS_SIMPLE){
		LeaveSimplePhysicsOnCollision(physical);
		SettleInSafePosition(physical);
		return true;
	}

	return false;
}

void
CPhysical::ProcessCollision(void)
{
	int i;
	CPed *ped = (CPed*)this;

	m_fDistanceTravelled = 0.0f;
	m_bIsVehicleBeingShifted = false;
	bSkipLineCol = false;

	if(SettlesWithoutCollision(this))
		return;

	// Save current state
	CMatrix savedMatrix(GetMatrix());
	float savedTimeStep = CTimer::GetTimeStep();

	int8 n = 1;	// The number of steps we divide the time step into
	float step = 0.0f;	// divided time step
	float distSq = m_vecMoveSpeed.MagnitudeSqr() * sq(CTimer::GetTimeStep());

	if(MovesInSteps(this, ped, distSq)){
		n = GetStepsOfPed(ped, distSq);
		step = savedTimeStep / n;
	}else if(IsFastVehicle(this, distSq)){
		n = GetStepsOfVehicle(this, distSq);
		step = savedTimeStep / n;
	}else if(IsObject()){
		DivideStepOfObject(this, { distSq, savedTimeStep }, n, step);
	}

	for(i = 1; i < n; i++){
		CTimer::SetTimeStep(i * step);
		ApplyMoveSpeed();
		ApplyTurnSpeed();
		// TODO: get rid of copy paste?
		if(CheckCollision()){
			RestoreState(this, ped, savedMatrix, savedTimeStep);
			return;
		}
		RestoreState(this, ped, savedMatrix, savedTimeStep);
		ResetSuspension(this);
	}
	
	ApplyMoveSpeed();
	ApplyTurnSpeed();
	GetMatrix().Reorthogonalise();
	m_bIsVehicleBeingShifted = false;
	bSkipLineCol = false;
	if(CollidesAfterMove(this, ped, savedMatrix))
		return;
	bHitByTrain = false;
	m_fDistanceTravelled = (GetPosition() - savedMatrix.GetPosition()).Magnitude();
	bSkipLineCol = false;

	SettleInSafePosition(this);
}
