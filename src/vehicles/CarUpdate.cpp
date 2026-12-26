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

// defined in Automobile.cpp
extern bool bAllCarCheat;

CVector vecDAMAGE_ENGINE_POS_SMALL(-0.1f, -0.1f, 0.0f);
CVector vecDAMAGE_ENGINE_POS_BIG(-0.5f, -0.3f, 0.0f);

#pragma optimize("", off) // that's what R* did

static bool
IsAttackingWantedPlayer(CAutomobile *car)
{
	return FindPlayerVehicle() && car != FindPlayerVehicle() && FindPlayerPed()->m_pWanted->GetWantedLevel() > 3 &&
	       (car->AutoPilot.m_nCarMission == MISSION_RAMPLAYER_FARAWAY || car->AutoPilot.m_nCarMission == MISSION_RAMPLAYER_CLOSE ||
	       car->AutoPilot.m_nCarMission == MISSION_BLOCKPLAYER_FARAWAY || car->AutoPilot.m_nCarMission == MISSION_BLOCKPLAYER_CLOSE) &&
	       FindPlayerSpeed().Magnitude() > 0.3f;
}

static bool
IsFlyingDodo(CAutomobile *car)
{
	return (car->GetModelIndex() == MI_DODO || CVehicle::bAllDodosCheat) &&
	       car->m_vecMoveSpeed.Magnitude() > 0.0f && CTimer::GetTimeStep() > 0.0f;
}

static bool
IsRemoteControlledAircraft(CAutomobile *car)
{
	return car->GetModelIndex() == MI_MIAMI_RCBARON ||
	       car->GetModelIndex() == MI_MIAMI_RCRAIDER ||
	       car->GetModelIndex() == MI_MIAMI_SPARROW;
}

static bool
IsControlledAsHelicopter(CAutomobile *car)
{
	return car->GetModelIndex() == MI_MIAMI_RCRAIDER || car->GetModelIndex() == MI_MIAMI_SPARROW || bAllCarCheat;
}

static bool
ShouldClearRoadForSiren(CAutomobile *car)
{
	return car->m_bSirenOrAlarm && (CTimer::GetFrameCounter()&7) == 5 &&
	       car->UsesSiren(car->GetModelIndex()) && car->GetModelIndex() != MI_MRWHOOP;
}

static bool
IsNearlyStationary(CAutomobile *car)
{
	return Abs(car->m_vecMoveSpeed.x) < 0.005f &&
	       Abs(car->m_vecMoveSpeed.y) < 0.005f &&
	       Abs(car->m_vecMoveSpeed.z) < 0.005f;
}

static bool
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

static bool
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

static bool
IsStandingOnSafePhysical(CAutomobile *car, int32 wheel)
{
	return car->m_aGroundPhysical[wheel] && !CWorld::bForceProcessControl && car->m_aGroundPhysical[wheel]->bIsInSafePosition;
}

static bool
IsRollingFreely(CAutomobile *car, bool skipPhysics, float brake)
{
	return !skipPhysics &&
	       (car->m_fGasPedal == 0.0f && brake == 0.0f || car->GetStatus() == STATUS_WRECKED);
}

struct CStaticLimits
{
	float moveSpeedLimit;
	float turnSpeedLimit;
	float distanceLimit;
};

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

static void
PushUpWithSprings(CAutomobile *car, CColModel *colModel, CVector *springDirections, CVector *contactPoints)
{
	int i;

	for(i = 0; i < 4; i++){
		if(car->m_aSuspensionSpringRatio[i] < 1.0f){
			float bias = car->pHandling->fSuspensionBias;
			if(i == CARWHEEL_REAR_LEFT || i == CARWHEEL_REAR_RIGHT)
				bias = 1.0f - bias;

			car->ApplySpringCollision(car->pHandling->fSuspensionForceLevel,
				springDirections[i], contactPoints[i],
				car->m_aSuspensionSpringRatio[i], bias);
			car->m_aWheelSkidmarkMuddy[i] =
				car->m_aWheelColPoints[i].surfaceB == SURFACE_GRASS ||
				car->m_aWheelColPoints[i].surfaceB == SURFACE_MUD_DRY ||
				car->m_aWheelColPoints[i].surfaceB == SURFACE_SAND;
		}else{
			contactPoints[i] = Multiply3x3(car->GetMatrix(), colModel->lines[i].p1);
		}
	}
}

static float
SetWheelSurfaceAndFindAdhesion(CAutomobile *car, int32 wheel, float traction)
{
	car->m_aWheelColPoints[wheel].surfaceA = SURFACE_WHEELBASE;
	float adhesion = CSurfaceTable::GetAdhesiveLimit(car->m_aWheelColPoints[wheel])*traction;
	if(car->GetStatus() == STATUS_PLAYER)
		adhesion *= CSurfaceTable::GetWetMultiplier(car->m_aWheelColPoints[wheel].surfaceB);
	return adhesion;
}

static void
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

static void
ReleaseControlsAndBrake(CAutomobile *car, float brakePedal, bool isHandbrakeOn)
{
	car->m_fBrakePedal = brakePedal;
	car->bIsHandbrakeOn = isHandbrakeOn;

	car->m_fSteerAngle = 0.0f;
	car->m_fGasPedal = 0.0f;
	car->m_nCarHornTimer = 0;
}

static void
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

static void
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

static void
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

static void
BurnUntilExplosion(CAutomobile *car)
{
	car->m_fFireBlowUpTimer += CTimer::GetTimeStepInMilliseconds();
	if(car->m_fFireBlowUpTimer > 5000.0f){
		CWorld::Players[CWorld::PlayerInFocus].AwardMoneyForExplosion(car);
		car->BlowUpCar(car->m_pSetOnFireEntity);
	}
}

static void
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

static void
ShakeBySuspension(CAutomobile *car, int i, float &suspShake)
{
	float suspChange = car->m_aSuspensionSpringRatioPrev[i] - car->m_aSuspensionSpringRatio[i];
	if(suspChange > 0.3f){
		DMAudio.PlayOneShot(car->m_audioEntityId, SOUND_CAR_JUMP, suspChange);
		if(suspChange > suspShake)
			suspShake = suspChange;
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

static bool
IsRcBanditLost(CAutomobile *car, CVector &pos)
{
	return car->RcbanditCheckHitWheels() || car->bIsInWater || CPopulation::IsPointInSafeZone(&pos);
}

static void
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

static void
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

static void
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

static void
SetHornTimer(CAutomobile *car)
{
	if(Pads[0].bHornHistory[(Pads[0].iCurrHornHistory+CPad::HORNHISTORY_SIZE-1) % CPad::HORNHISTORY_SIZE] &&
	   Pads[0].bHornHistory[(Pads[0].iCurrHornHistory+CPad::HORNHISTORY_SIZE-2) % CPad::HORNHISTORY_SIZE])
		car->m_nCarHornTimer = 1;
	else
		car->m_nCarHornTimer = 0;
}

static void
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

static bool
CanSeeCrimesOfPlayer(CAutomobile *car)
{
	return car->GetStatus() != STATUS_ABANDONED && car->GetStatus() != STATUS_WRECKED &&
		car->GetStatus() != STATUS_PLAYER && car->GetStatus() != STATUS_PLAYER_REMOTE && car->GetStatus() != STATUS_PLAYER_DISABLED;
}

static bool
ShouldPassengerLeaveUpsideDownCar(CAutomobile *car, int i)
{
	return !car->pPassengers[i]->IsPlayer() &&
		!(car->pPassengers[i]->m_leader && car->pPassengers[i]->m_leader->bInVehicle) &&
		car->pPassengers[i]->CharCreatedBy != MISSION_CHAR;
}

static bool
HasPassengersUpsideDown(CAutomobile *car)
{
	return car->m_nNumPassengers != 0 && car->IsUpsideDown() && car->CanPedEnterCar();
}

static void
AccelerateWheelInAir(CAutomobile *car, int wheel, float acceleration)
{
	if(acceleration > 0.0f){
		if(car->m_aWheelSpeed[wheel] < 2.0f)
			car->m_aWheelSpeed[wheel] -= 0.2f;
	}else{
		if(car->m_aWheelSpeed[wheel] > -2.0f)
			car->m_aWheelSpeed[wheel] += 0.1f;
	}
}

static void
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

struct CSpringContacts
{
	CVector *springDirections;
	CVector *contactPoints;
};

static void
FindSpringDirection(CAutomobile *car, CColModel *colModel, int i, const CSpringContacts &springs)
{
	if(car->m_aSuspensionSpringRatio[i] < 1.0f){
		springs.contactPoints[i] = car->m_aWheelColPoints[i].point - car->GetPosition();
		springs.springDirections[i] = Multiply3x3(car->GetMatrix(), colModel->lines[i].p1 - colModel->lines[i].p0);
		springs.springDirections[i].Normalise();
	}
}

static void
DampenSprings(CAutomobile *car, CVector *springDirections, CVector *contactPoints, CVector *contactSpeeds)
{
	for(int i = 0; i < 4; i++)
		if(car->m_aSuspensionSpringRatio[i] < 1.0f)
			car->ApplySpringDampening(car->pHandling->fSuspensionDampingLevel,
				springDirections[i], contactPoints[i], contactSpeeds[i]);
}

static float
FindFrontWheelThrust(CAutomobile *car, float acceleration)
{
	if(mod_HandlingManager.HasFrontWheelDrive(car->pHandling->nIdentifier))
		return acceleration;
	return 0.0f;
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
	if(IsAttackingWantedPlayer(this)){

		strongGrip1 = true;
		if(FindPlayerSpeed().Magnitude() > 0.4f &&
			m_vecMoveSpeed.Magnitude() < 0.3f)
			strongGrip2 = true;
		else if((GetPosition() - FindPlayerCoors()).Magnitude() > 50.0f)
			strongGrip2 = true;
	}

	if(bIsBus)
		ProcessAutoBusDoors();

	ProcessCarAlarm();

	// Scan if this car sees the player committing any crimes
	if(CanSeeCrimesOfPlayer(this)){
		switch(GetModelIndex())
		case MI_FBICAR:
		case MI_POLICE:
		case MI_ENFORCER:
		case MI_SECURICA:
		case MI_RHINO:
		case MI_BARRACKS:
			ScanForCrimes();
	}

	// Process driver
	if(pDriver){
		if(!bDriverLastFrame && m_bombType == CARBOMB_ONIGNITIONACTIVE){
			// If someone enters the car and there is a bomb, detonate
			m_nBombTimer = 1000;
			m_pBlowUpEntity = m_pBombRigger;
			if(m_pBlowUpEntity)
				m_pBlowUpEntity->RegisterReference((CEntity**)&m_pBlowUpEntity);
			DMAudio.PlayOneShot(m_audioEntityId, SOUND_BOMB_TICK, 1.0f);
		}
		bDriverLastFrame = true;

		if(IsUpsideDown() && CanPedEnterCar()){
			if(ShouldDriverLeaveUpsideDownCar(this))
				pDriver->SetObjective(OBJECTIVE_LEAVE_CAR, this);
		}
	}else
		bDriverLastFrame = false;

	// Process passengers
	if(HasPassengersUpsideDown(this)){
		for(i = 0; i < m_nNumMaxPassengers; i++)
			if(pPassengers[i])
				if(ShouldPassengerLeaveUpsideDownCar(this, i))
					pPassengers[i]->SetObjective(OBJECTIVE_LEAVE_CAR, this);
	}

	CRubbish::StirUp(this);

	// blend in clump
	int clumpAlpha = CVisibilityPlugins::GetClumpAlpha((RpClump*)m_rwObject);
	if(bFadeOut){
		clumpAlpha -= 8;
		if(clumpAlpha < 0)
			clumpAlpha = 0;
	}else if(clumpAlpha < 255){
		clumpAlpha += 16;
		if(clumpAlpha > 255)
			clumpAlpha = 255;
	}
	CVisibilityPlugins::SetClumpAlpha((RpClump*)m_rwObject, clumpAlpha);

	AutoPilot.m_bSlowedDownBecauseOfCars = false;
	AutoPilot.m_bSlowedDownBecauseOfPeds = false;

	// Set Center of Mass to make car more stable
	if(strongGrip1 || bCheat3)
		m_vecCentreOfMass.z = 0.3f*m_aSuspensionSpringLength[0] + -1.0f*m_fHeightAboveRoad;
	else if(pHandling->Flags & HANDLING_NONPLAYER_STABILISER && GetStatus() == STATUS_PHYSICS)
		m_vecCentreOfMass.z = pHandling->CentreOfMass.z - 0.2f*pHandling->Dimension.z;
	else
		m_vecCentreOfMass.z = pHandling->CentreOfMass.z;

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
		if(CVehicle::bCheat3){
			// Make vehicle jump when horn is sounded
			if(GetStatus() == STATUS_PLAYER && m_vecMoveSpeed.MagnitudeSqr() > sq(0.2f) &&
			// BUG: game checks [0] four times, instead of all wheels
			   m_aSuspensionSpringRatio[0] < 1.0f &&
			   CPad::GetPad(0)->HornJustDown()){

				DMAudio.PlayOneShot(m_audioEntityId, SOUND_CAR_HYDRAULIC_1, 0.0f);
				DMAudio.PlayOneShot(m_audioEntityId, SOUND_CAR_JUMP, 1.0f);

				CParticle::AddParticle(PARTICLE_ENGINE_STEAM,
					m_aWheelColPoints[0].point + 0.5f*GetUp(),
					1.3f*m_vecMoveSpeed, nil, 2.5f);
				CParticle::AddParticle(PARTICLE_ENGINE_SMOKE,
					m_aWheelColPoints[0].point + 0.5f*GetUp(),
					1.2f*m_vecMoveSpeed, nil, 2.0f);

				CParticle::AddParticle(PARTICLE_ENGINE_STEAM,
					m_aWheelColPoints[2].point + 0.5f*GetUp(),
					1.3f*m_vecMoveSpeed, nil, 2.5f);
				CParticle::AddParticle(PARTICLE_ENGINE_SMOKE,
					m_aWheelColPoints[2].point + 0.5f*GetUp(),
					1.2f*m_vecMoveSpeed, nil, 2.0f);

				CParticle::AddParticle(PARTICLE_ENGINE_STEAM,
					m_aWheelColPoints[0].point + 0.5f*GetUp() - GetForward(),
					1.3f*m_vecMoveSpeed, nil, 2.5f);
				CParticle::AddParticle(PARTICLE_ENGINE_SMOKE,
					m_aWheelColPoints[0].point + 0.5f*GetUp() - GetForward(),
					1.2f*m_vecMoveSpeed, nil, 2.0f);

				CParticle::AddParticle(PARTICLE_ENGINE_STEAM,
					m_aWheelColPoints[2].point + 0.5f*GetUp() - GetForward(),
					1.3f*m_vecMoveSpeed, nil, 2.5f);
				CParticle::AddParticle(PARTICLE_ENGINE_SMOKE,
					m_aWheelColPoints[2].point + 0.5f*GetUp() - GetForward(),
					1.2f*m_vecMoveSpeed, nil, 2.0f);

				ApplyMoveForce(CVector(0.0f, 0.0f, 1.0f)*m_fMass*0.4f);
				ApplyTurnForce(GetUp()*m_fMass*0.035f, GetForward()*1.0f);
			}
		}
		break;
	}

	if(skipPhysics){
		ResetCollision(this);
	}else{

		// This has to be done if ProcessEntityCollision wasn't called
		MoveAgainWhileColliding(this);

		CPhysical::ProcessControl();

		ProcessBuoyancy();

		// Rescale spring ratios, i.e. subtract wheel radius
		RescaleSpringRatios(this);

		float fwdSpeed = Abs(DotProduct(m_vecMoveSpeed, GetForward()));
		CVector contactPoints[4];	// relative to model
		CVector contactSpeeds[4];	// speed at contact points
		CVector springDirections[4];	// normalized, in world space

		for(i = 0; i < 4; i++){
			// Set spring under certain circumstances
			if(Damage.GetWheelStatus(i) == WHEEL_STATUS_MISSING)
				m_aSuspensionSpringRatio[i] = 1.0f;
			else if(Damage.GetWheelStatus(i) == WHEEL_STATUS_BURST){
				// wheel more bumpy the faster we are
				if(CGeneral::GetRandomNumberInRange(0, (uint16)(40*fwdSpeed) + 98) < 100){
					m_aSuspensionSpringRatio[i] += 0.3f*(m_aSuspensionLineLength[i]-m_aSuspensionSpringLength[i])/m_aSuspensionSpringLength[i];
					if(m_aSuspensionSpringRatio[i] > 1.0f)
						m_aSuspensionSpringRatio[i] = 1.0f;
				}
			}

			// get points and directions if spring is compressed
			FindSpringDirection(this, colModel, i, { springDirections, contactPoints });
		}

		// Make springs push up vehicle
		PushUpWithSprings(this, colModel, springDirections, contactPoints);

		// Get speed at contact points
		for(i = 0; i < 4; i++){
			contactSpeeds[i] = GetSpeed(contactPoints[i]);
			if(m_aGroundPhysical[i]){
				// subtract movement of physical we're standing on
				contactSpeeds[i] -= m_aGroundPhysical[i]->GetSpeed(m_aGroundOffset[i]);
#ifndef FIX_BUGS
				// this shouldn't be reset because we still need it below
				m_aGroundPhysical[i] = nil;
#endif
			}
		}

		// dampen springs
		DampenSprings(this, springDirections, contactPoints, contactSpeeds);

		// Get speed at contact points again
		FindContactSpeedsAndLeaveGround(this, contactPoints, contactSpeeds);


		bool gripCheat = true;
		fwdSpeed = DotProduct(m_vecMoveSpeed, GetForward());
		if(!strongGrip1 && !CVehicle::bCheat3)
			gripCheat = false;
		float acceleration = pHandling->Transmission.CalculateDriveAcceleration(m_fGasPedal, m_nCurrentGear, m_fChangeGearTime, fwdSpeed, gripCheat);
		acceleration /= m_fForceMultiplier;

		// unused
		if(IsRemoteControlledAircraft(this))
			acceleration = 0.0f;

		brake = m_fBrakePedal * pHandling->fBrakeDeceleration * CTimer::GetTimeStep();
		bool neutralHandling = !!(pHandling->Flags & HANDLING_NEUTRALHANDLING);
		float brakeBiasFront = neutralHandling ? 1.0f : 2.0f*pHandling->fBrakeBias;
		float brakeBiasRear  = neutralHandling ? 1.0f : 2.0f*(1.0f-pHandling->fBrakeBias);
		float tractionBiasFront = neutralHandling ? 1.0f : 2.0f*pHandling->fTractionBias;
		float tractionBiasRear  = neutralHandling ? 1.0f : 2.0f-tractionBiasFront;

		// Count how many wheels are touching the ground

		m_nWheelsOnGround = 0;
		m_nDriveWheelsOnGroundPrev = m_nDriveWheelsOnGround;
		m_nDriveWheelsOnGround = 0;

		for(i = 0; i < 4; i++){
			UpdateWheelTimer(this, i);
		}

		float traction = FindTraction(this);
		if(CVehicle::bCheat3)
			traction *= 4.0f;

		if(FindPlayerVehicle() && FindPlayerVehicle() == this){
			if(CPad::GetPad(0)->CarGunJustDown()){
				if(m_bombType == CARBOMB_TIMED){
					m_bombType = CARBOMB_TIMEDACTIVE;
					m_nBombTimer = 7000;
					m_pBlowUpEntity = FindPlayerPed();
					CGarages::TriggerMessage("GA_12", -1, 3000, -1);
					DMAudio.PlayOneShot(m_audioEntityId, SOUND_BOMB_TIMED_ACTIVATED, 1.0f);
				}else if(m_bombType == CARBOMB_ONIGNITION){
					m_bombType = CARBOMB_ONIGNITIONACTIVE;
					CGarages::TriggerMessage("GA_12", -1, 3000, -1);
					DMAudio.PlayOneShot(m_audioEntityId, SOUND_BOMB_ONIGNITION_ACTIVATED, 1.0f);
				}
			}
		}else if(strongGrip1 || CVehicle::bCheat3){
			traction *= 1.2f;
			acceleration *= 1.4f;
			if(strongGrip2 || CVehicle::bCheat3){
				traction *= 1.3f;
				acceleration *= 1.4f;
			}
		}

		static float fThrust;
		static tWheelState WheelState[4];

		// Process front wheels on ground

		if(m_aWheelTimer[CARWHEEL_FRONT_LEFT] > 0.0f || m_aWheelTimer[CARWHEEL_FRONT_RIGHT] > 0.0f){
			float s = Sin(m_fSteerAngle);
			float c = Cos(m_fSteerAngle);
			CVector wheelFwd = Multiply3x3(GetMatrix(), CVector(-s, c, 0.0f));
			CVector wheelRight = Multiply3x3(GetMatrix(), CVector(c, s, 0.0f));

			if(m_aWheelTimer[CARWHEEL_FRONT_LEFT] > 0.0f){
				fThrust = FindFrontWheelThrust(this, acceleration);

				float adhesion = SetWheelSurfaceAndFindAdhesion(this, CARWHEEL_FRONT_LEFT, traction);
				WheelState[CARWHEEL_FRONT_LEFT] = m_aWheelState[CARWHEEL_FRONT_LEFT];

				if(Damage.GetWheelStatus(CARWHEEL_FRONT_LEFT) == WHEEL_STATUS_BURST)
					ProcessWheel(wheelFwd, wheelRight,
						contactSpeeds[CARWHEEL_FRONT_LEFT], contactPoints[CARWHEEL_FRONT_LEFT],
						m_nWheelsOnGround, fThrust,
						brake*brakeBiasFront,
						adhesion*tractionBiasFront*Damage.m_fWheelDamageEffect,
						CARWHEEL_FRONT_LEFT,
						&m_aWheelSpeed[CARWHEEL_FRONT_LEFT],
						&WheelState[CARWHEEL_FRONT_LEFT],
						WHEEL_STATUS_BURST);
				else
					ProcessWheel(wheelFwd, wheelRight,
						contactSpeeds[CARWHEEL_FRONT_LEFT], contactPoints[CARWHEEL_FRONT_LEFT],
						m_nWheelsOnGround, fThrust,
						brake*brakeBiasFront,
						adhesion*tractionBiasFront,
						CARWHEEL_FRONT_LEFT,
						&m_aWheelSpeed[CARWHEEL_FRONT_LEFT],
						&WheelState[CARWHEEL_FRONT_LEFT],
						WHEEL_STATUS_OK);
			}

			if(m_aWheelTimer[CARWHEEL_FRONT_RIGHT] > 0.0f){
				fThrust = FindFrontWheelThrust(this, acceleration);

				float adhesion = SetWheelSurfaceAndFindAdhesion(this, CARWHEEL_FRONT_RIGHT, traction);
				WheelState[CARWHEEL_FRONT_RIGHT] = m_aWheelState[CARWHEEL_FRONT_RIGHT];

				if(Damage.GetWheelStatus(CARWHEEL_FRONT_RIGHT) == WHEEL_STATUS_BURST)
					ProcessWheel(wheelFwd, wheelRight,
						contactSpeeds[CARWHEEL_FRONT_RIGHT], contactPoints[CARWHEEL_FRONT_RIGHT],
						m_nWheelsOnGround, fThrust,
						brake*brakeBiasFront,
						adhesion*tractionBiasFront*Damage.m_fWheelDamageEffect,
						CARWHEEL_FRONT_RIGHT,
						&m_aWheelSpeed[CARWHEEL_FRONT_RIGHT],
						&WheelState[CARWHEEL_FRONT_RIGHT],
						WHEEL_STATUS_BURST);
				else
					ProcessWheel(wheelFwd, wheelRight,
						contactSpeeds[CARWHEEL_FRONT_RIGHT], contactPoints[CARWHEEL_FRONT_RIGHT],
						m_nWheelsOnGround, fThrust,
						brake*brakeBiasFront,
						adhesion*tractionBiasFront,
						CARWHEEL_FRONT_RIGHT,
						&m_aWheelSpeed[CARWHEEL_FRONT_RIGHT],
						&WheelState[CARWHEEL_FRONT_RIGHT],
						WHEEL_STATUS_OK);
			}
		}

		// Process front wheels off ground

		if(m_aWheelTimer[CARWHEEL_FRONT_LEFT] <= 0.0f){
			if(mod_HandlingManager.HasFrontWheelDrive(pHandling->nIdentifier) && acceleration != 0.0f){
				AccelerateWheelInAir(this, CARWHEEL_FRONT_LEFT, acceleration);
			}else{
				m_aWheelSpeed[CARWHEEL_FRONT_LEFT] *= 0.95f;
			}
			m_aWheelRotation[CARWHEEL_FRONT_LEFT] += m_aWheelSpeed[CARWHEEL_FRONT_LEFT];
		}
		if(m_aWheelTimer[CARWHEEL_FRONT_RIGHT] <= 0.0f){
			if(mod_HandlingManager.HasFrontWheelDrive(pHandling->nIdentifier) && acceleration != 0.0f){
				AccelerateWheelInAir(this, CARWHEEL_FRONT_RIGHT, acceleration);
			}else{
				m_aWheelSpeed[CARWHEEL_FRONT_RIGHT] *= 0.95f;
			}
			m_aWheelRotation[CARWHEEL_FRONT_RIGHT] += m_aWheelSpeed[CARWHEEL_FRONT_RIGHT];
		}

		// Process rear wheels

		if(m_aWheelTimer[CARWHEEL_REAR_LEFT] > 0.0f || m_aWheelTimer[CARWHEEL_REAR_RIGHT] > 0.0f){
			CVector wheelFwd = GetForward();
			CVector wheelRight = GetRight();

#ifdef FIX_BUGS
			// Not sure if this is needed, but brake usually has timestep as a factor
			if(bIsHandbrakeOn)
				brake = 20000.0f * CTimer::GetTimeStepFix();
#else
			if(bIsHandbrakeOn)
				brake = 20000.0f;
#endif

			if(m_aWheelTimer[CARWHEEL_REAR_LEFT] > 0.0f){
				if(mod_HandlingManager.HasRearWheelDrive(pHandling->nIdentifier))
					fThrust = acceleration;
				else
					fThrust = 0.0f;

				float adhesion = SetWheelSurfaceAndFindAdhesion(this, CARWHEEL_REAR_LEFT, traction);
				WheelState[CARWHEEL_REAR_LEFT] = m_aWheelState[CARWHEEL_REAR_LEFT];

				if(Damage.GetWheelStatus(CARWHEEL_REAR_LEFT) == WHEEL_STATUS_BURST)
					ProcessWheel(wheelFwd, wheelRight,
						contactSpeeds[CARWHEEL_REAR_LEFT], contactPoints[CARWHEEL_REAR_LEFT],
						m_nWheelsOnGround, fThrust,
						brake*brakeBiasRear,
						adhesion*tractionBiasRear*Damage.m_fWheelDamageEffect,
						CARWHEEL_REAR_LEFT,
						&m_aWheelSpeed[CARWHEEL_REAR_LEFT],
						&WheelState[CARWHEEL_REAR_LEFT],
						WHEEL_STATUS_BURST);
				else
					ProcessWheel(wheelFwd, wheelRight,
						contactSpeeds[CARWHEEL_REAR_LEFT], contactPoints[CARWHEEL_REAR_LEFT],
						m_nWheelsOnGround, fThrust,
						brake*brakeBiasRear,
						adhesion*tractionBiasRear,
						CARWHEEL_REAR_LEFT,
						&m_aWheelSpeed[CARWHEEL_REAR_LEFT],
						&WheelState[CARWHEEL_REAR_LEFT],
						WHEEL_STATUS_OK);
			}

			if(m_aWheelTimer[CARWHEEL_REAR_RIGHT] > 0.0f){
				if(mod_HandlingManager.HasRearWheelDrive(pHandling->nIdentifier))
					fThrust = acceleration;
				else
					fThrust = 0.0f;

				float adhesion = SetWheelSurfaceAndFindAdhesion(this, CARWHEEL_REAR_RIGHT, traction);
				WheelState[CARWHEEL_REAR_RIGHT] = m_aWheelState[CARWHEEL_REAR_RIGHT];

				if(Damage.GetWheelStatus(CARWHEEL_REAR_RIGHT) == WHEEL_STATUS_BURST)
					ProcessWheel(wheelFwd, wheelRight,
						contactSpeeds[CARWHEEL_REAR_RIGHT], contactPoints[CARWHEEL_REAR_RIGHT],
						m_nWheelsOnGround, fThrust,
						brake*brakeBiasRear,
						adhesion*tractionBiasRear*Damage.m_fWheelDamageEffect,
						CARWHEEL_REAR_RIGHT,
						&m_aWheelSpeed[CARWHEEL_REAR_RIGHT],
						&WheelState[CARWHEEL_REAR_RIGHT],
						WHEEL_STATUS_BURST);
				else
					ProcessWheel(wheelFwd, wheelRight,
						contactSpeeds[CARWHEEL_REAR_RIGHT], contactPoints[CARWHEEL_REAR_RIGHT],
						m_nWheelsOnGround, fThrust,
						brake*brakeBiasRear,
						adhesion*tractionBiasRear,
						CARWHEEL_REAR_RIGHT,
						&m_aWheelSpeed[CARWHEEL_REAR_RIGHT],
						&WheelState[CARWHEEL_REAR_RIGHT],
						WHEEL_STATUS_OK);
			}
		}

		// Process rear wheels off ground

		if(m_aWheelTimer[CARWHEEL_REAR_LEFT] <= 0.0f){
			if(mod_HandlingManager.HasRearWheelDrive(pHandling->nIdentifier) && acceleration != 0.0f){
				AccelerateWheelInAir(this, CARWHEEL_REAR_LEFT, acceleration);
			}else{
				m_aWheelSpeed[CARWHEEL_REAR_LEFT] *= 0.95f;
			}
			m_aWheelRotation[CARWHEEL_REAR_LEFT] += m_aWheelSpeed[CARWHEEL_REAR_LEFT];
		}
		if(m_aWheelTimer[CARWHEEL_REAR_RIGHT] <= 0.0f){
			if(mod_HandlingManager.HasRearWheelDrive(pHandling->nIdentifier) && acceleration != 0.0f){
				AccelerateWheelInAir(this, CARWHEEL_REAR_RIGHT, acceleration);
			}else{
				m_aWheelSpeed[CARWHEEL_REAR_RIGHT] *= 0.95f;
			}
			m_aWheelRotation[CARWHEEL_REAR_RIGHT] += m_aWheelSpeed[CARWHEEL_REAR_RIGHT];
		}

		UpdateWheelPositions(this, colModel);
		for(i = 0; i < 4; i++)
			m_aWheelState[i] = WheelState[i];

		// Process horn

		if(GetStatus() != STATUS_PLAYER){
			ReduceHornCounter();
		}else{
			if(GetModelIndex() == MI_MRWHOOP){
				if(Pads[0].bHornHistory[Pads[0].iCurrHornHistory] &&
				   !Pads[0].bHornHistory[(Pads[0].iCurrHornHistory+CPad::HORNHISTORY_SIZE-1) % CPad::HORNHISTORY_SIZE]){
					m_bSirenOrAlarm = !m_bSirenOrAlarm;
					printf("m_bSirenOrAlarm toggled to %d\n", m_bSirenOrAlarm);
				}
			}else if(UsesSiren(GetModelIndex())){
				if(Pads[0].bHornHistory[Pads[0].iCurrHornHistory]){
					SetHornTimer(this);
				}else if(Pads[0].bHornHistory[(Pads[0].iCurrHornHistory+CPad::HORNHISTORY_SIZE-1) % CPad::HORNHISTORY_SIZE] &&
				         !Pads[0].bHornHistory[(Pads[0].iCurrHornHistory+1) % CPad::HORNHISTORY_SIZE]){
					m_nCarHornTimer = 0;
					m_bSirenOrAlarm = !m_bSirenOrAlarm;
				}else
					m_nCarHornTimer = 0;
			}else if(GetModelIndex() != MI_YARDIE && !CVehicle::bCheat3){
				if(Pads[0].GetHorn())
					m_nCarHornTimer = 1;
				else
					m_nCarHornTimer = 0;
			}
		}

		// Flying

		if(GetStatus() != STATUS_PLAYER && GetStatus() != STATUS_PLAYER_REMOTE && GetStatus() != STATUS_PHYSICS){
			if(GetModelIndex() == MI_MIAMI_RCRAIDER || GetModelIndex() == MI_MIAMI_SPARROW)
				m_aWheelSpeed[0] = Max(m_aWheelSpeed[0]-0.0005f, 0.0f);
		}else if(IsFlyingDodo(this)){
#ifdef ALT_DODO_CHEAT
			if (bAltDodoCheat)
				FlyingControl(FLIGHT_MODEL_SEAPLANE);
			else
#endif
				FlyingControl(FLIGHT_MODEL_DODO);
		}else if(GetModelIndex() == MI_MIAMI_RCBARON){
			FlyingControl(FLIGHT_MODEL_RCPLANE);
		}else if(IsControlledAsHelicopter(this)){
#ifdef ALLCARSHELI_CHEAT
			if (bAllCarCheat)
				FlyingControl(FLIGHT_MODEL_HELI);
			else
#endif
			{
				if (CPad::GetPad(0)->GetCircleJustDown())
					m_aWheelSpeed[0] = Max(m_aWheelSpeed[0] - 0.03f, 0.0f);
				if (m_aWheelSpeed[0] < 0.22f)
					m_aWheelSpeed[0] += 0.0001f;
				if (m_aWheelSpeed[0] > 0.15f)
					FlyingControl(FLIGHT_MODEL_HELI);
			}
		}
	}



	// Process car on fire
	// A similar calculation of damagePos is done elsewhere for smoke

	uint8 engineStatus = Damage.GetEngineStatus();
	CVector damagePos = ((CVehicleModelInfo*)CModelInfo::GetModelInfo(GetModelIndex()))->m_positions[CAR_POS_HEADLIGHTS];

	MoveToEngine(this, damagePos);

	// move fire forward if in first person
	if(this == FindPlayerVehicle() && TheCamera.GetLookingForwardFirstPerson())
		if(m_fHealth < 250.0f && GetStatus() != STATUS_WRECKED){
			if(GetModelIndex() == MI_FIRETRUCK)
				damagePos += CVector(0.0f, 3.0f, -0.2f);
			else
				damagePos += CVector(0.0f, 1.2f, -0.8f);
		}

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

		uint8 surf = m_aWheelColPoints[i].surfaceB;
		if(surf == SURFACE_GRAVEL || surf == SURFACE_WATER || surf == SURFACE_HEDGE){
			if(surfShake < 0.2f)
				surfShake = 0.3f;
		}else if(surf == SURFACE_MUD_DRY || surf == SURFACE_SAND){
			if(surfShake < 0.1f)
				surfShake = 0.2f;
		}else if(surf == SURFACE_GRASS){
			if(surfShake < 0.05f)
				surfShake = 0.1f;
		}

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

	float heading;
	if(GetPosition().x > 1900.0f){
		if(m_vecMoveSpeed.x > 0.0f)
			m_vecMoveSpeed.x *= -1.0f;
		heading = GetForward().Heading();
		if(heading > 0.0f)	// going west
			SetHeading(-heading);
	}else if(GetPosition().x < -1900.0f){
		if(m_vecMoveSpeed.x < 0.0f)
			m_vecMoveSpeed.x *= -1.0f;
		heading = GetForward().Heading();
		if(heading < 0.0f)	// going east
			SetHeading(-heading);
	}
	if(GetPosition().y > 1900.0f){
		if(m_vecMoveSpeed.y > 0.0f)
			m_vecMoveSpeed.y *= -1.0f;
		heading = GetForward().Heading();
		if(heading < HALFPI && heading > 0.0f)
			SetHeading(PI-heading);
		else if(heading > -HALFPI && heading < 0.0f)
			SetHeading(-PI-heading);
	}else if(GetPosition().y < -1900.0f){
		if(m_vecMoveSpeed.y < 0.0f)
			m_vecMoveSpeed.y *= -1.0f;
		heading = GetForward().Heading();
		if(heading > HALFPI)
			SetHeading(PI-heading);
		else if(heading < -HALFPI)
			SetHeading(-PI-heading);
	}

	if(bInfiniteMass){
		m_vecMoveSpeed = CVector(0.0f, 0.0f, 0.0f);
		m_vecTurnSpeed = CVector(0.0f, 0.0f, 0.0f);
		m_vecMoveFriction = CVector(0.0f, 0.0f, 0.0f);
		m_vecTurnFriction = CVector(0.0f, 0.0f, 0.0f);
	}else if(IsRollingFreely(this, skipPhysics, brake)){
		if(IsNearlyStationary(this)){
			m_vecMoveSpeed = CVector(0.0f, 0.0f, 0.0f);
			m_vecTurnSpeed.z = 0.0f;
		}
	}
}

#pragma optimize("", on)
