#pragma once

#ifdef PS2_CAM_TRANSITION
void FindCamsAtPlayer(CCamera *camera, bool &lookingAtPlayerNow, bool &wasLookingAtPlayer);
#endif
#ifdef PS2_CAM_TRANSITION
bool IsPedBeforeAndAfter(CCamera *camera);
#endif
#ifdef PS2_CAM_TRANSITION
void TurnTheShortWay(CCamera *camera, float &DeltaBeta);
#endif
#ifdef PS2_CAM_TRANSITION
void WaitWhenFar(CCamera *camera, bool &setWait);
#endif
#ifdef PS2_CAM_TRANSITION
void KeepAwayFromPlayer(CCamera *camera, CVector &CamSource, float Beta);
#endif
#ifdef PS2_CAM_TRANSITION
void PullOutOfWall(CCamera *camera, CVector &CamSource);
#endif
#ifdef PS2_CAM_TRANSITION
void KeepMinDistance(CCamera *camera, CVector &CamSource);
#endif
#ifdef PS2_CAM_TRANSITION
void SetAxesAcross(const CVector &CamFront, CVector &CamUp, CVector &CamRight);
#endif
