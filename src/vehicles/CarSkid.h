#pragma once

void AddRubberSmoke(CAutomobile *car, int i);
void BurnRubber(CAutomobile *car, int i, int drawParticles);
void FindDirectionOfSmoke(CAutomobile *car, float fwdSpeed, CVector &dir);
bool IsRearWheelSkidding(CAutomobile *car);
void LeaveSkidmark(CAutomobile *car, int i);
bool LeavesMark(int i, bool rearSkidding);
void SkidWithWheel(CAutomobile *car, int i, int drawParticles);
void SmokeFromMiddleWheel(CAutomobile *car, int wheel, int id, const CVector &offset);
void SmokeFromToyWheel(CAutomobile *car, int i);
