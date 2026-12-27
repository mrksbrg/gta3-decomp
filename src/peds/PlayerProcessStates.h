#pragma once

void CheckHowLongPlayerStandsStill(CPlayerPed *player);
void PlaySoundOfWeaponWithoutZoom(CPlayerPed *player, CPad *padUsed);
void UpdateWeapon(CPlayerPed *player, CPad *padUsed);
void UpdateEvading(CPlayerPed *player);
void StandStillOrLand(CPlayerPed *player, CPad *padUsed);
bool IsStayingInCar(CPlayerPed *player);
bool IsOutOfAction(CPlayerPed *player);
bool ActByState(CPlayerPed *player, CPad *padUsed);
#ifdef PED_SKIN
void MoveBonesWhileHidden(CPlayerPed *player);
#endif
