#pragma once

// What decides how a ped attacks somebody in a car: the weapon, the distance and the zone
struct CarAttack
{
	CWeaponInfo *wepInfo;
	float wepRange;
	float distWithTargetSc;
	bool killPlayerInNoPoliceZone;
};

// What decides how a ped attacks somebody on foot: the weapon, the distances and the zone
struct FootAttack
{
	CWeaponInfo *wepInfo;
	float wepRange;
	float distWithTargetSc;
	float maxDistToKeep;
	bool killPlayerInNoPoliceZone;
};

// How far the weapon reaches, and how far away the target is
struct TargetDistances
{
	float wepRange;
	float distWithTargetSc;
};

bool ArrestsPlayer(CPed *ped, float distWithTargetSc);
void AttackCarUnlessTaken(CPed *ped, CVehicle *vehOfTarget, const CarAttack &attack);
bool AttackOrFindBetterPlace(CPed *ped, const FootAttack &attack);
bool CannotStartToKill(CPed *ped);
bool FleesFromPlayersCops(CPed *ped);
float GetDistanceToKeep(CPed *ped, float &wepRange);
bool GetsCloserToTarget(CPed *ped, bool killPlayerInNoPoliceZone, const TargetDistances &distances, float maxDistToKeep);
void HitTargetWithGun(CPed *ped);
bool IsCarOfTargetOutOfReach(CPed *ped, CVehicle *vehOfTarget);
bool IsDoneWithTarget(CPed *ped);
bool IsTooCloseForGun(CWeaponInfo *wepInfo, float wepRange, float distWithTargetSc);
bool LeavesPlayerAlone(CPed *ped);
void LookAtTarget(CPed *ped);
bool TakesCoverFromTarget(CPed *ped, bool killPlayerInNoPoliceZone);
void TurnToTarget(CPed *ped);
bool WaitsAfterLeavingCar(CPed *ped);
