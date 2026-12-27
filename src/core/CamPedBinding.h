#pragma once

void StopRotatingAtTarget(CCam *cam, float DeltaBeta);
void KeepDistance(CCam *cam, const CVector &Dist, float Length, const CVector &TargetCoors);
void FindStickAngle(float StickX, float StickY, float &StickAngle);
