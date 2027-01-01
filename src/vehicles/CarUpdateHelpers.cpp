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

// defined in Automobile.cpp
extern bool bAllCarCheat;

extern CVector vecDAMAGE_ENGINE_POS_SMALL;
extern CVector vecDAMAGE_ENGINE_POS_BIG;

#pragma optimize("", off) // that's what R* did

bool
IsAttackingWantedPlayer(CAutomobile *car)
{
	return FindPlayerVehicle() && car != FindPlayerVehicle() && FindPlayerPed()->m_pWanted->GetWantedLevel() > 3 &&
	       (car->AutoPilot.m_nCarMission == MISSION_RAMPLAYER_FARAWAY || car->AutoPilot.m_nCarMission == MISSION_RAMPLAYER_CLOSE ||
	       car->AutoPilot.m_nCarMission == MISSION_BLOCKPLAYER_FARAWAY || car->AutoPilot.m_nCarMission == MISSION_BLOCKPLAYER_CLOSE) &&
	       FindPlayerSpeed().Magnitude() > 0.3f;
}

bool
IsFlyingDodo(CAutomobile *car)
{
	return (car->GetModelIndex() == MI_DODO || CVehicle::bAllDodosCheat) &&
	       car->m_vecMoveSpeed.Magnitude() > 0.0f && CTimer::GetTimeStep() > 0.0f;
}

bool
IsRemoteControlledAircraft(CAutomobile *car)
{
	return car->GetModelIndex() == MI_MIAMI_RCBARON ||
	       car->GetModelIndex() == MI_MIAMI_RCRAIDER ||
	       car->GetModelIndex() == MI_MIAMI_SPARROW;
}

bool
IsControlledAsHelicopter(CAutomobile *car)
{
	return car->GetModelIndex() == MI_MIAMI_RCRAIDER || car->GetModelIndex() == MI_MIAMI_SPARROW || bAllCarCheat;
}

bool
ShouldClearRoadForSiren(CAutomobile *car)
{
	return car->m_bSirenOrAlarm && (CTimer::GetFrameCounter()&7) == 5 &&
	       car->UsesSiren(car->GetModelIndex()) && car->GetModelIndex() != MI_MRWHOOP;
}

bool
IsNearlyStationary(CAutomobile *car)
{
	return Abs(car->m_vecMoveSpeed.x) < 0.005f &&
	       Abs(car->m_vecMoveSpeed.y) < 0.005f &&
	       Abs(car->m_vecMoveSpeed.z) < 0.005f;
}

bool
IsSlowBelowSeaLevel(CAutomobile *car)
{
	return car->GetPosition().z < -0.6f &&
	       Abs(car->m_vecMoveSpeed.x) < 0.05f &&
	       Abs(car->m_vecMoveSpeed.y) < 0.05f;
}

static bool
IsAbandonedOrWreckedAndNotStuck(CAutomobile *car)
{
	return !car->bIsStuck && (car->GetStatus() == STATUS_ABANDONED || car->GetStatus() == STATUS_WRECKED);
}

bool
ShouldDriverLeaveUpsideDownCar(CAutomobile *car)
{
	return !car->pDriver->IsPlayer() &&
	       !(car->pDriver->m_leader && car->pDriver->m_leader->bInVehicle) &&
	       car->pDriver->CharCreatedBy != MISSION_CHAR;
}

static bool
IsControllableByPlayer(CAutomobile *car, bool playerRemote)
{
	return playerRemote ||
	       car->pDriver && car->pDriver->GetPedState() != PED_EXIT_CAR && car->pDriver->GetPedState() != PED_DRAG_FROM_CAR;
}

bool
IsStandingOnSafePhysical(CAutomobile *car, int32 wheel)
{
	return car->m_aGroundPhysical[wheel] && !CWorld::bForceProcessControl && car->m_aGroundPhysical[wheel]->bIsInSafePosition;
}

bool
IsRollingFreely(CAutomobile *car, bool skipPhysics, float brake)
{
	return !skipPhysics &&
	       (car->m_fGasPedal == 0.0f && brake == 0.0f || car->GetStatus() == STATUS_WRECKED);
}

static bool
IsAlmostStatic(CAutomobile *car, const CStaticLimits &limits, bool makeStatic)
{
	return car->m_vecMoveSpeedAvg.MagnitudeSqr() <= sq(limits.moveSpeedLimit*CTimer::GetTimeStep()) &&
	       car->m_vecTurnSpeedAvg.MagnitudeSqr() <= sq(limits.turnSpeedLimit*CTimer::GetTimeStep()) &&
	       car->m_fDistanceTravelled < limits.distanceLimit ||
	       makeStatic;
}

static bool
ShouldMakeStatic(CAutomobile *car)
{
	return !car->bVehicleColProcessed &&
	       car->m_vecMoveSpeed.IsZero() &&
	       // BUG? m_aSuspensionSpringRatioPrev[3] is checked twice in the game. also, why 3?
	       car->m_aSuspensionSpringRatioPrev[3] != 1.0f;
}

void
PushUpWithSprings(CAutomobile *car, CColModel *colModel, CVector *springDirections, CVector *contactPoints)
{
	int i;

	for(i = 0; i < 4; i++){
		if(car->m_aSuspensionSpringRatio[i] < 1.0f){
			float bias = car->pHandling->fSuspensionBias;
			if(i == CARWHEEL_REAR_LEFT || i == CARWHEEL_REAR_RIGHT)
				bias = 1.0f - bias;

			car->ApplySpringCollision({ car->pHandling->fSuspensionForceLevel,
				car->m_aSuspensionSpringRatio[i], bias },
				springDirections[i], contactPoints[i]);
			car->m_aWheelSkidmarkMuddy[i] =
				car->m_aWheelColPoints[i].surfaceB == SURFACE_GRASS ||
				car->m_aWheelColPoints[i].surfaceB == SURFACE_MUD_DRY ||
				car->m_aWheelColPoints[i].surfaceB == SURFACE_SAND;
		}else{
			contactPoints[i] = Multiply3x3(car->GetMatrix(), colModel->lines[i].p1);
		}
	}
}

float
SetWheelSurfaceAndFindAdhesion(CAutomobile *car, int32 wheel, float traction)
{
	car->m_aWheelColPoints[wheel].surfaceA = SURFACE_WHEELBASE;
	float adhesion = CSurfaceTable::GetAdhesiveLimit(car->m_aWheelColPoints[wheel])*traction;
	if(car->GetStatus() == STATUS_PLAYER)
		adhesion *= CSurfaceTable::GetWetMultiplier(car->m_aWheelColPoints[wheel].surfaceB);
	return adhesion;
}

void
ProcessSimpleCar(CAutomobile *car)
{
	int i;
	float wheelRot;

	CCarAI::UpdateCarAI(car);
	car->CPhysical::ProcessControl();
	CCarCtrl::UpdateCarOnRails(car);

	car->m_nWheelsOnGround = 4;
	car->m_nDriveWheelsOnGroundPrev = car->m_nDriveWheelsOnGround;
	car->m_nDriveWheelsOnGround = 4;

	car->pHandling->Transmission.CalculateGearForSimpleCar(car->AutoPilot.m_fMaxTrafficSpeed/50.0f, car->m_nCurrentGear);

	wheelRot = car->ProcessWheelRotation(WHEEL_STATE_NORMAL, car->GetForward(), car->m_vecMoveSpeed, 0.35f);
	for(i = 0; i < 4; i++)
		car->m_aWheelRotation[i] += wheelRot;

	car->PlayHornIfNecessary();
	car->ReduceHornCounter();
	car->bVehicleColProcessed = false;
}

void
ReleaseControlsAndBrake(CAutomobile *car, float brakePedal, bool isHandbrakeOn)
{
	car->m_fBrakePedal = brakePedal;
	car->bIsHandbrakeOn = isHandbrakeOn;

	car->m_fSteerAngle = 0.0f;
	car->m_fGasPedal = 0.0f;
	car->m_nCarHornTimer = 0;
}

void
ResetCollision(CAutomobile *car)
{
	car->bHasContacted = false;
	car->bIsInSafePosition = false;
	car->bWasPostponed = false;
	car->bHasHitWall = false;
	car->m_nCollisionRecords = 0;
	car->bHasCollided = false;
	car->bVehicleColProcessed = false;
	car->m_nDamagePieceType = 0;
	car->m_fDamageImpulse = 0.0f;
	car->m_pDamageEntity = nil;
	car->m_vecTurnFriction = CVector(0.0f, 0.0f, 0.0f);
	car->m_vecMoveFriction = CVector(0.0f, 0.0f, 0.0f);
}

void
UpdateWheelPositions(CAutomobile *car, CColModel *colModel)
{
	int i;

	for(i = 0; i < 4; i++){
		float wheelPos = colModel->lines[i].p0.z;
		if(car->m_aSuspensionSpringRatio[i] > 0.0f)
			wheelPos -= car->m_aSuspensionSpringRatio[i]*car->m_aSuspensionSpringLength[i];
		car->m_aWheelPosition[i] += (wheelPos - car->m_aWheelPosition[i])*0.75f;
	}
}

void
MoveToEngine(CAutomobile *car, CVector &damagePos)
{
	switch(car->Damage.GetDoorStatus(DOOR_BONNET)){
	case DOOR_STATUS_OK:
	case DOOR_STATUS_SMASHED:
		// Bonnet is still there, smoke comes out at the edge
		damagePos += vecDAMAGE_ENGINE_POS_SMALL;
		break;
	case DOOR_STATUS_SWINGING:
	case DOOR_STATUS_MISSING:
		// Bonnet is gone, smoke comes out at the engine
		damagePos += vecDAMAGE_ENGINE_POS_BIG;
		break;
	}
}

void
RescaleSpringRatios(CAutomobile *car)
{
	int i;

	for(i = 0; i < 4; i++){
		// wheel radius in relation to suspension line
		float wheelRadius = 1.0f - car->m_aSuspensionSpringLength[i]/car->m_aSuspensionLineLength[i];
		// rescale such that 0.0 is fully compressed and 1.0 is fully extended
		car->m_aSuspensionSpringRatio[i] = (car->m_aSuspensionSpringRatio[i]-wheelRadius)/(1.0f-wheelRadius);
	}
}

static void
CountWheelOnGround(CAutomobile *car, int i)
{
	car->m_nWheelsOnGround++;
	switch(car->pHandling->Transmission.nDriveType){
	case '4':
		car->m_nDriveWheelsOnGround++;
		break;
	case 'F':
		if(i == CARWHEEL_FRONT_LEFT || i == CARWHEEL_FRONT_RIGHT)
			car->m_nDriveWheelsOnGround++;
		break;
	case 'R':
		if(i == CARWHEEL_REAR_LEFT || i == CARWHEEL_REAR_RIGHT)
			car->m_nDriveWheelsOnGround++;
		break;
	}
}

void
BurnUntilExplosion(CAutomobile *car)
{
	car->m_fFireBlowUpTimer += CTimer::GetTimeStepInMilliseconds();
	if(car->m_fFireBlowUpTimer > 5000.0f){
		CWorld::Players[CWorld::PlayerInFocus].AwardMoneyForExplosion(car);
		car->BlowUpCar(car->m_pSetOnFireEntity);
	}
}

void
FindContactSpeedsAndLeaveGround(CAutomobile *car, CVector *contactPoints, CVector *contactSpeeds)
{
	int i;

	for(i = 0; i < 4; i++){
		contactSpeeds[i] = car->GetSpeed(contactPoints[i]);
		if(car->m_aGroundPhysical[i]){
			// subtract movement of physical we're standing on
			contactSpeeds[i] -= car->m_aGroundPhysical[i]->GetSpeed(car->m_aGroundOffset[i]);
			car->m_aGroundPhysical[i] = nil;
		}
	}
}

void
ShakeBySuspension(CAutomobile *car, int i, float &suspShake)
{
	float suspChange = car->m_aSuspensionSpringRatioPrev[i] - car->m_aSuspensionSpringRatio[i];
	if(suspChange > 0.3f){
		DMAudio.PlayOneShot(car->m_audioEntityId, SOUND_CAR_JUMP, suspChange);
		if(suspChange > suspShake)
			suspShake = suspChange;
	}
}

static bool
IsRcBanditLost(CAutomobile *car, CVector &pos)
{
	return car->RcbanditCheckHitWheels() || car->bIsInWater || CPopulation::IsPointInSafeZone(&pos);
}

void
ProcessPlayerControl(CAutomobile *car, bool playerRemote)
{
	if(IsControllableByPlayer(car, playerRemote)){
		// process control input if controlled by player
		if(playerRemote || car->pDriver->m_nPedType == PEDTYPE_PLAYER1)
			car->ProcessControlInputs(0);

		car->PruneReferences();

		if(car->GetStatus() == STATUS_PLAYER && !CRecordDataForChase::IsRecording())
			car->DoDriveByShootings();
	}
}

void
BlowUpRcBanditIfLost(CAutomobile *car)
{
	if(car->GetModelIndex() == MI_RCBANDIT){
		CVector pos = car->GetPosition();
		// FindPlayerCoors unused
		if(IsRcBanditLost(car, pos)){
			if(CPopulation::IsPointInSafeZone(&pos))
				CGarages::TriggerMessage("HM2_5", -1, 5000, -1);
			CRemote::TakeRemoteControlledCarFromPlayer();
			car->BlowUpCar(FindPlayerPed());
		}
	}
}

void
MoveAgainWhileColliding(CAutomobile *car)
{
	int i;
	if(!car->bVehicleColProcessed){
		CMatrix mat(car->GetMatrix());
		car->bIsStuck = false;
		car->bHasContacted = false;
		car->bIsInSafePosition = false;
		car->bWasPostponed = false;
		car->bHasHitWall = false;
		car->m_fDistanceTravelled = 0.0f;
		car->m_bIsVehicleBeingShifted = false;
		car->bSkipLineCol = false;
		car->ApplyMoveSpeed();
		car->ApplyTurnSpeed();
		for(i = 0; car->CheckCollision() && i < 5; i++){
			car->GetMatrix() = mat;
			car->ApplyMoveSpeed();
			car->ApplyTurnSpeed();
		}
		car->bIsInSafePosition = true;
		car->bIsStuck = false;			
	}
}

static void
StopAfterStaticFrames(CAutomobile *car, bool makeStatic, bool &skipPhysics)
{
	car->m_nStaticFrames++;

	if(car->m_nStaticFrames > 10 || makeStatic)
		if(!CCarCtrl::MapCouldMoveInThisArea(car->GetPosition().x, car->GetPosition().y)){
			if(!makeStatic || car->m_nStaticFrames > 10)
				car->m_nStaticFrames = 10;

			skipPhysics = true;

			car->m_vecMoveSpeed = CVector(0.0f, 0.0f, 0.0f);
			car->m_vecTurnSpeed = CVector(0.0f, 0.0f, 0.0f);
		}
}

void
SetHornTimer(CAutomobile *car)
{
	if(Pads[0].bHornHistory[(Pads[0].iCurrHornHistory+CPad::HORNHISTORY_SIZE-1) % CPad::HORNHISTORY_SIZE] &&
	   Pads[0].bHornHistory[(Pads[0].iCurrHornHistory+CPad::HORNHISTORY_SIZE-2) % CPad::HORNHISTORY_SIZE])
		car->m_nCarHornTimer = 1;
	else
		car->m_nCarHornTimer = 0;
}

void
StopIfStaticForLong(CAutomobile *car, bool &skipPhysics)
{
	if(IsAbandonedOrWreckedAndNotStuck(car)){
		bool makeStatic = false;
		float moveSpeedLimit, turnSpeedLimit, distanceLimit;

		if(ShouldMakeStatic(car))
			makeStatic = true;

		if(car->GetStatus() == STATUS_WRECKED){
			moveSpeedLimit = 0.006f;
			turnSpeedLimit = 0.0015f;
			distanceLimit = 0.015f;
		}else{
			moveSpeedLimit = 0.003f;
			turnSpeedLimit = 0.0009f;
			distanceLimit = 0.005f;
		}

		car->m_vecMoveSpeedAvg = (car->m_vecMoveSpeedAvg + car->m_vecMoveSpeed)/2.0f;
		car->m_vecTurnSpeedAvg = (car->m_vecTurnSpeedAvg + car->m_vecTurnSpeed)/2.0f;

		if(IsAlmostStatic(car, { moveSpeedLimit, turnSpeedLimit, distanceLimit }, makeStatic)){
			StopAfterStaticFrames(car, makeStatic, skipPhysics);
		}else
			car->m_nStaticFrames = 0;
	}
}

bool
CanSeeCrimesOfPlayer(CAutomobile *car)
{
	return car->GetStatus() != STATUS_ABANDONED && car->GetStatus() != STATUS_WRECKED &&
		car->GetStatus() != STATUS_PLAYER && car->GetStatus() != STATUS_PLAYER_REMOTE && car->GetStatus() != STATUS_PLAYER_DISABLED;
}

bool
ShouldPassengerLeaveUpsideDownCar(CAutomobile *car, int i)
{
	return !car->pPassengers[i]->IsPlayer() &&
		!(car->pPassengers[i]->m_leader && car->pPassengers[i]->m_leader->bInVehicle) &&
		car->pPassengers[i]->CharCreatedBy != MISSION_CHAR;
}

bool
HasPassengersUpsideDown(CAutomobile *car)
{
	return car->m_nNumPassengers != 0 && car->IsUpsideDown() && car->CanPedEnterCar();
}

static void
SpinWheelForward(CAutomobile *car, int wheel)
{
	if(car->m_aWheelSpeed[wheel] < 2.0f)
		car->m_aWheelSpeed[wheel] -= 0.2f;
}

static void
AccelerateWheelInAir(CAutomobile *car, int wheel, float acceleration)
{
	if(acceleration > 0.0f){
		SpinWheelForward(car, wheel);
	}else{
		if(car->m_aWheelSpeed[wheel] > -2.0f)
			car->m_aWheelSpeed[wheel] += 0.1f;
	}
}

void
UpdateWheelTimer(CAutomobile *car, int i)
{
	if(car->m_aSuspensionSpringRatio[i] < 1.0f)
		car->m_aWheelTimer[i] = 4.0f;
	else
		car->m_aWheelTimer[i] = Max(car->m_aWheelTimer[i]-CTimer::GetTimeStep(), 0.0f);

	if(car->m_aWheelTimer[i] > 0.0f){
		CountWheelOnGround(car, i);
	}
}

void
FindSpringDirection(CAutomobile *car, CColModel *colModel, int i, const CSpringContacts &springs)
{
	if(car->m_aSuspensionSpringRatio[i] < 1.0f){
		springs.contactPoints[i] = car->m_aWheelColPoints[i].point - car->GetPosition();
		springs.springDirections[i] = Multiply3x3(car->GetMatrix(), colModel->lines[i].p1 - colModel->lines[i].p0);
		springs.springDirections[i].Normalise();
	}
}

void
DampenSprings(CAutomobile *car, CVector *springDirections, CVector *contactPoints, CVector *contactSpeeds)
{
	for(int i = 0; i < 4; i++)
		if(car->m_aSuspensionSpringRatio[i] < 1.0f)
			car->ApplySpringDampening(car->pHandling->fSuspensionDampingLevel,
				springDirections[i], contactPoints[i], contactSpeeds[i]);
}

float
FindFrontWheelThrust(CAutomobile *car, float acceleration)
{
	if(mod_HandlingManager.HasFrontWheelDrive(car->pHandling->nIdentifier))
		return acceleration;
	return 0.0f;
}

void
SpinWheelInAir(CAutomobile *car, int wheel, bool isDriven, float acceleration)
{
	if(isDriven){
		AccelerateWheelInAir(car, wheel, acceleration);
	}else{
		car->m_aWheelSpeed[wheel] *= 0.95f;
	}
	car->m_aWheelRotation[wheel] += car->m_aWheelSpeed[wheel];
}

void
ScanForCrimesIfPolice(CAutomobile *car)
{
	switch(car->GetModelIndex())
	case MI_FBICAR:
	case MI_POLICE:
	case MI_ENFORCER:
	case MI_SECURICA:
	case MI_RHINO:
	case MI_BARRACKS:
		car->ScanForCrimes();
}

void
SetCentreOfMass(CAutomobile *car, bool strongGrip1)
{
	if(strongGrip1 || car->bCheat3)
		car->m_vecCentreOfMass.z = 0.3f*car->m_aSuspensionSpringLength[0] + -1.0f*car->m_fHeightAboveRoad;
	else if(car->pHandling->Flags & HANDLING_NONPLAYER_STABILISER && car->GetStatus() == STATUS_PHYSICS)
		car->m_vecCentreOfMass.z = car->pHandling->CentreOfMass.z - 0.2f*car->pHandling->Dimension.z;
	else
		car->m_vecCentreOfMass.z = car->pHandling->CentreOfMass.z;
}

#pragma optimize("", on)
