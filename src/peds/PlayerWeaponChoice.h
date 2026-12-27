#pragma once

bool IsNotInFirstPersonWeaponMode(void);
bool IsAimingThroughScope();
bool IsNotAimingThroughScope();
bool IsWeaponToFallBackTo(CPlayerPed *player);
void TakeSelectedWeapon(CPlayerPed *player);
void SkipToLastWeapon(CPlayerPed *player);
bool SwitchesToNextWeapon(CPlayerPed *player, CPad *padUsed);
bool SwitchesToPreviousWeapon(CPlayerPed *player, CPad *padUsed);
