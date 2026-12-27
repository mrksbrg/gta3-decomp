#pragma once

struct KillReport
{
	CEntity *damagedBy;
	CPlayerPed *player;
	eWeaponType method;
	bool headShot;
};

bool AnnoysPlayer(CPed *ped, CPlayerPed *player);
float CalcHealthImpact(CPed *ped, float damage);
void DecideWhetherLimbStays(CPed *ped, eWeaponType method, bool &dontRemoveLimb);
void DieInVehicle(CPed *ped, CPlayerPed *player);
void DieOnFoot(CPed *ped, AnimationId dieAnim, float dieDelta, float dieSpeed);
void FindAnimOfCarHit(CPed *ped, ePedPieceTypes pedPiece, int random, AnimationId &dieAnim);
void FindAnimOfHit(uint8 direction, AnimationId &dieAnim);
void FindAnimOfHitOnFloor(CPed *ped, AnimationId &dieAnim);
void FindAnimOfShot(eWeaponType method, uint8 direction, AnimationId &dieAnim);
void FlyFromCar(CEntity *damagedBy, eWeaponType method, float &dieDelta, float &dieSpeed);
bool IsNotDownYet(CPed *ped, AnimationId &dieAnim, float &dieDelta, float &dieSpeed);
bool IsUntouchable(CPed *ped, eWeaponType method);
void LeaveAirWhenDrowned(CPed *ped, eWeaponType method);
#ifdef VC_PED_PORTS
void LeaveCarOrDieInside(CPed *ped, AnimationId dieAnim, float dieDelta, float dieSpeed);
#endif
bool LoseLimb(CPed *ped, PedNode limb, uint8 direction);
void RegisterDeath(CPed *ped, const KillReport &kill);
#ifdef VC_PED_PORTS
void RegisterKillInCar(CPed *ped, CEntity *damagedBy, eWeaponType method, bool headShot);
#endif
void RememberDamageToHealth(CPed *ped, CPlayerPed *player, eWeaponType method, float healthImpact);
void ShieldWithArmour(CPed *ped, CPlayerPed *player, eWeaponType method, float &healthImpact);
#ifdef VC_PED_PORTS
void StopCarOfDeadDriver(CPed *ped);
#endif
bool SurvivesDamage(CPed *ped, float healthImpact, bool willLinger);
void TearApart(CPed *ped, float healthImpact, uint8 direction, bool &willLinger);
#ifdef VC_PED_PORTS
void TellPeopleInCar(CPed *ped, CEntity *damagedBy);
#endif
