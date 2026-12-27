#pragma once

#ifdef FREE_CAM
void LimitPedCamDist(CVector &Dist, float MinDist, float MaxDist);
void UpdateAlphaAndRotation(CCam *cam, float BetaDiff, bool Shooting, float TargetOrientation);
void LookAroundPed(CCam *cam, const CVector &Dist, float GroundDist);
void SetNearClipForPedCol(float PedColDist);
void ResetFromTopDown(CCam *cam, CVector &Dist, const float MaxDist, const CVector &TargetCoors);
void PlaceCamBehindPed(CCam *cam, const float BaseOffset, float CamDist, CVector &TargetCoors);
bool IsShootingWithAim(CCam *cam);
void LimitFreeCamAngles(CCam *cam);
CEntity * MovePedCamOutOfWalls(CCam *cam, const CVector &TargetCoors);
void MovePedCamToCollision(CCam *cam, float PedColDist, const CColPoint &colPoint);
bool ShouldResetCarCam(CCam *cam);
struct CCarCamAlpha
{
	float target;
	float current;
};
bool ShouldLowerCarCam(uint8 camSetArrPos, const CCarCamAlpha &alpha, float carPosChange, float newDistance);
#ifdef GTA_PC_CONTROLS
bool IsMouseControllingCarCam(CPad *pad, uint8 nextDirectionIsForward);
bool IsMouseTurningCarCam(float mouseX, float mouseY);
#endif
bool IsCamAboveCar(CCam *cam, CVehicle *car);
float FindMaxAlphaAboveCar(CCam *cam, CVehicle *car, const CVector &TargetCoors, bool isCar);
void AddSteeringToCamMovement(CCam *cam, CPad *pad, CVehicle *car, float &yMovement);
void MoveCamOutOfWalls(CCam *cam, const CVector &TargetCoors);
float LimitToRange(float value, float min, float max);
uint8 FindCarCamSet(CVehicle *car, bool isBike, bool isPlane, bool isHeli);
float FindCarTargetBeta(CCam *cam, CVehicle *car, float betaChangeMult1, float betaChangeLimit);
void LimitCarCamAlpha(CCam *cam, float minAlphaAllowed, float maxAlphaAllowed);
void UpdateCarBetaSpeed(CCam *cam, float targetBetaWithStickBlendAmount, float newAngleSpeedMaxBlendAmount, float angleChangeStep);
bool IsPlayerLookingAway(CPad *pad);
void UpdateCarAlphaSpeed(CCam *cam, float alphaSpeedFromStickY, float newAngleSpeedMaxBlendAmount, float angleChangeStep);
void UpdateCarFOV(CCam *cam, CVehicle *car, bool isCarOrBike);
void RequestLookingBehind(CCam *cam, CPad *pad);
void RequestLookingForward(CCam *cam, CPad *pad);
float ShortenDistForNearZoom(uint8 camSetArrPos, float minDistForVehType);
float WrapToPositiveAngle(float angle);
void CorrectCarCamAlpha(CCam *cam, float zoomModeAlphaOffset, bool &alphaCorrected, float &yMovement);
void TurnOutOfGarage(CCam *cam);
void RaiseCarCamTarget(CVector &TargetCoors, float radiusToStayOutside, float &newDistance, float &zoomModeAlphaOffset);
void ChangeBetaByStep(CCam *cam, float betaSpeedFromStickX, bool mouseChangesBeta);
void SetFrontAndTurret(CCam *cam, const CVector&CameraTarget, const CVector &TargetCoors, CVehicle *car);
bool ShouldCorrectAlpha(CVehicle *car, bool isCar, float &xMovement, float &yMovement);
void PlaceCamBehindCar(CCam *cam, CVehicle *car);
void ApplyCarCamAngles(CCam *cam, float &lastAlpha, float &lastBeta);
void IgnoreMovementUnlessForward(uint8 nextDirectionIsForward, float &xMovement, float &yMovement);
CVector FindPosBehind(const CVector &TargetCoors, const CVector &nextFront, float distance);
void SlowDownUpwardMovement(float &yMovement);
void FindAlphaOffsetOfZoom(CVehicle *car, bool isHeli, uint8 alphaArrPos, float &zoomModeAlphaOffset);
void RaiseCarCamInPlaces(CCam *cam, uint8 camSetArrPos);
#endif
