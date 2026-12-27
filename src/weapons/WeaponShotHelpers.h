#pragma once

void ShowShotOfAK47(CWeapon *weapon, CEntity *shooter, CVector *fireSource, const CVector2D &ahead);
void ShowShotOfM16(CWeapon *weapon, CEntity *shooter, CVector *fireSource, const CVector2D &ahead);
void MissTargetALittle(CVector &target, int32 inaccuracy);
bool IsMovingOnBothAxes(const CVector &vel);
void AimStraightAhead(CEntity *shooter, CVector *fireSource, CWeaponInfo *info, CVector &target);
void MakeSparksOnHeli(eWeaponType weaponType, CVector *source, CVector *target);
