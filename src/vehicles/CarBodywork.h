#pragma once

void DamageBodywork(CAutomobile *car, uint16 damagedPiece, float impulse);
void PlaySoundIfLightBroke(CAutomobile *car, int *oldLightStatus);
void StoreLightStatus(CAutomobile *car, int *oldLightStatus);
