#pragma once

void CheckJumpCutToMode(CCamera *cam, int16 ReqMode, bool &switchByJumpCut);
void InterpolateBetweenTopDownModes(CCamera *cam, int16 ReqMode, bool &switchByJumpCut);
void CheckJumpCutToTarget(CCamera *cam, int16 ReqMode, bool stairs, bool &switchByJumpCut);
void TurnOnObbeCam(CCamera *cam);
void ResetFlagsOfFrame(CCamera *cam);
void ChangeCarZoom(CCamera *cam);
void SmoothZoomOfCar(CCamera *cam, float &CloseInCarHeightTarget);
void ChooseModeByCarZoom(CCamera *cam, int16 &ReqMode);
void ChooseModeOfPedByPlace(CCamera *cam, int16 &ReqMode);
void ChooseModeOfPlayer(CCamera *cam, int16 &ReqMode);
void FixCameraForSyphon(int16 &ReqMode, float &fixedModeDist);
void PlaceFixedCamOnce(CCamera *cam, float fixedModeDist, float camAngle, bool &PlaceForFixedWhenSniperFound);
void CheckArrestOfPlayer(CCamera *cam, int LastPedState, bool &startArrestCam);
void KeepCarCamOnString(CCamera *cam, int16 &ReqMode);
void ChooseCarZoomValue(CCamera *cam, int16 &ReqMode);
#ifdef GTA_PC_CONTROLS
void ToggleTopDownZoomOfPed(CCamera *cam);
#endif
