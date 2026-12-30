#pragma once

void TurnDirection(int &direction);
float FindReach(CPed *ped, CPed *nearPed);
void StrengthenHit(CPed *ped, int &damageMult);
void DefendAgainstHit(CPed *ped, CPed *nearPed, int direction, int damageMult);
void EndHit(CPed *ped, CPed *nearPed, int damageMult, CVector &attackDistance);
