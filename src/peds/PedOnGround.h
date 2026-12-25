#pragma once

bool IsInReachOfKick(float angleDiff, float distance);
void GetAngleFromAttackerTo(CPed *attacker, CPed *currentPed, float &angleDiff);
bool LiesInReach(float angleDiff, float distance);
void RememberFirst(bool &found, CPed *&firstPed, CPed *currentPed);
void RememberPedInFront(CPed *currentPed, float angleDiff, bool &foundBelow, CPed *&pedBelow);
PedOnGroundState CheckForPedsOnGroundToAttack(CPed *attacker, CPed **pedOnGround);
