#pragma once

void ContinueMove(CPed *ped, CAnimBlendAssociation *currentAssoc, float animTime, FightMove &curMove);
bool FindCurrentMove(CPed *ped, CAnimBlendAssociation *&currentAssoc);
bool IsPlayerNotAttacking(CPed *ped);
void StepOrWait(CPed *ped);
void StopFightOfPlayer(CPed *ped, CAnimBlendAssociation *currentAssoc);
bool StrikesDuringMove(CPed *ped, float animTime, FightMove &curMove);
