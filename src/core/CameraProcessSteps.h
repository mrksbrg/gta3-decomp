#pragma once

float FindBetaOfDirection(const CVector &dir);
#ifndef PS2_CAM_TRANSITION
float FindCatchUpInter(CCamera *camera, float fractionInter);
#endif
#ifndef PS2_CAM_TRANSITION
float FindFractionOfTransition(CCamera *camera);
#endif
#ifndef PS2_CAM_TRANSITION
float FindStopMovingInter(CCamera *camera, float fractionInter);
#endif
bool IsInTippedCar(int mode);
bool IsLookingAroundInVehicle(CCamera *camera);
void KeepTrackOfSpeed(CCamera *camera);
#ifndef PS2_CAM_TRANSITION
void LookJustAtPlayer(CCamera *camera, CVector &CamSource, float inter, float PlayerMinDist);
#endif
void MakeAxesUpright(CCamera *camera, CVector &CamFront, CVector &CamUp);
void MoveInFrontOfWall(CCamera *camera, CVector &CamSource);
void MoveRwCamera(CCamera *camera);
void ProcessDebugCamera(CCamera *camera);
void ProcessFades(CCamera *camera);
void ProcessShake(CCamera *camera);
void SetLodDistance(CCamera *camera);
void StopFinishedTransition(CCamera *camera);
void SwitchWorldViewer(CCamera *camera);
#ifdef PS2_CAM_TRANSITION
void TakeOldCameraValues(CCamera *camera, bool WasPreviouslyInterSyhonFollowPed, const CVector &PreviousFudgedTargetCoors);
#endif
void TurnCamBack(CCamera *camera);
void TurnOtherCamBack(CCamera *camera);
void UpdateDistanceToWater(CCamera *camera);
void UpdateTargets(CCamera *camera);
