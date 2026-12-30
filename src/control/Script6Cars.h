#pragma once

int8 HasMilitaryCraneCollectedAllCars(CRunningScript *script, int32);
int8 SetUpsidedownCarNotDamaged(CRunningScript *script, int32);
int8 GetCarColours(CRunningScript *script, int32);
int8 BlowUpRcBuggy(CRunningScript *script, int32);
int8 SwitchVehicleWeapons(CRunningScript *script, int32);
int8 IsCarDoorClosed(CRunningScript *script, int32);
int8 DoesGarageContainCar(CRunningScript *script, int32);
int8 SetCarAvoidLevelTransitions(CRunningScript *script, int32);
int8 IsCarPassengerSeatFree(CRunningScript *script, int32);
int8 GetChaseCar(CRunningScript *script, int32);
int8 GetCarModel(CRunningScript *script, int32);
int8 SetCarIgnoreLevelTransitions(CRunningScript *script, int32);
int8 MakeCraigsCarABitStronger(CRunningScript *script, int32);
int8 SetJamesCarOnPathToPlayer(CRunningScript *script, int32);
#if GTA_VERSION > GTA3_PS2_160
int8 SetAllOccupantsOfCarLeaveCar(CRunningScript *script, int32);
int8 GetClosestCarNodeWithHeadingTowardsPoint(CRunningScript *script, int32);
int8 GetClosestCarNodeWithHeadingAwayPoint(CRunningScript *script, int32);
int8 SetCarChangeLane(CRunningScript *script, int32);
int8 ClearCarLastWeaponDamage(CRunningScript *script, int32);
int8 GetDriverOfCar(CRunningScript *script, int32);
int8 GiveRemoteControlledModelToPlayer(CRunningScript *script, int32);
int8 SetCarHandbrakeTurnLeft(CRunningScript *script, int32);
int8 SetCarHandbrakeTurnRight(CRunningScript *script, int32);
int8 SetCarHandbrakeStop(CRunningScript *script, int32);
#endif
