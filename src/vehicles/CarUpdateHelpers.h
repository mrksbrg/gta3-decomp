#pragma once

struct CStaticLimits
{
	float moveSpeedLimit;
	float turnSpeedLimit;
	float distanceLimit;
};

struct CSpringContacts
{
	CVector *springDirections;
	CVector *contactPoints;
};

bool IsAttackingWantedPlayer(CAutomobile *car);
bool IsFlyingDodo(CAutomobile *car);
bool IsRemoteControlledAircraft(CAutomobile *car);
bool IsControlledAsHelicopter(CAutomobile *car);
bool ShouldClearRoadForSiren(CAutomobile *car);
bool IsNearlyStationary(CAutomobile *car);
bool IsSlowBelowSeaLevel(CAutomobile *car);
bool ShouldDriverLeaveUpsideDownCar(CAutomobile *car);
bool IsStandingOnSafePhysical(CAutomobile *car, int32 wheel);
bool IsRollingFreely(CAutomobile *car, bool skipPhysics, float brake);
void PushUpWithSprings(CAutomobile *car, CColModel *colModel, CVector *springDirections, CVector *contactPoints);
float SetWheelSurfaceAndFindAdhesion(CAutomobile *car, int32 wheel, float traction);
void ProcessSimpleCar(CAutomobile *car);
void ReleaseControlsAndBrake(CAutomobile *car, float brakePedal, bool isHandbrakeOn);
void ResetCollision(CAutomobile *car);
void UpdateWheelPositions(CAutomobile *car, CColModel *colModel);
void MoveToEngine(CAutomobile *car, CVector &damagePos);
void RescaleSpringRatios(CAutomobile *car);
void BurnUntilExplosion(CAutomobile *car);
void FindContactSpeedsAndLeaveGround(CAutomobile *car, CVector *contactPoints, CVector *contactSpeeds);
void ShakeBySuspension(CAutomobile *car, int i, float &suspShake);
void ProcessPlayerControl(CAutomobile *car, bool playerRemote);
void BlowUpRcBanditIfLost(CAutomobile *car);
void MoveAgainWhileColliding(CAutomobile *car);
void SetHornTimer(CAutomobile *car);
void StopIfStaticForLong(CAutomobile *car, bool &skipPhysics);
bool CanSeeCrimesOfPlayer(CAutomobile *car);
bool ShouldPassengerLeaveUpsideDownCar(CAutomobile *car, int i);
bool HasPassengersUpsideDown(CAutomobile *car);
void UpdateWheelTimer(CAutomobile *car, int i);
void FindSpringDirection(CAutomobile *car, CColModel *colModel, int i, const CSpringContacts &springs);
void DampenSprings(CAutomobile *car, CVector *springDirections, CVector *contactPoints, CVector *contactSpeeds);
float FindFrontWheelThrust(CAutomobile *car, float acceleration);
void SpinWheelInAir(CAutomobile *car, int wheel, bool isDriven, float acceleration);
void ScanForCrimesIfPolice(CAutomobile *car);
void SetCentreOfMass(CAutomobile *car, bool strongGrip1);
