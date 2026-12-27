#pragma once

void FindGripForChase(CAutomobile *car, bool &strongGrip1, bool &strongGrip2);
void ProcessDriver(CAutomobile *car);
void BlendClump(CAutomobile *car);
void SetSpringOfDamagedWheel(CAutomobile *car, int i, float fwdSpeed);
void ActivateBombOfPlayer(CAutomobile *car);
void ImproveGrip(bool strongGrip2, float &traction, float &acceleration);
float FindRearWheelThrust(CAutomobile *car, float acceleration);
void ProcessHorn(CAutomobile *car);
void SpinRotorAndFly(CAutomobile *car);
void MoveFireForwardInFirstPerson(CAutomobile *car, CVector &damagePos);
void ShakeBySurface(CAutomobile *car, int i, float &surfShake);
void TurnAroundAtEdgeX(CAutomobile *car);
void TurnAroundAtEdgeY(CAutomobile *car);
void StopIfFixedOrStationary(CAutomobile *car, bool skipPhysics, float brake);
