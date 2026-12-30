#pragma once

int8 IsCharInControl(CRunningScript *script, int32);
int8 CanPlayerStartMission(CRunningScript *script, int32);
int8 MakePlayerSafeForCutscene(CRunningScript *script, int32);
int8 SetThreatForPedType(CRunningScript *script, int32);
int8 ClearThreatForPedType(CRunningScript *script, int32);
int8 SetGangPedModelPreference(CRunningScript *script, int32);
int8 SetCharSay(CRunningScript *script, int32);
int8 SetCharAvoidLevelTransitions(CRunningScript *script, int32);
int8 IsThreatForPedType(CRunningScript *script, int32);
int8 SetCharIsChrisCriminal(CRunningScript *script, int32);
int8 IsPlayerSittingInAnyCar(CRunningScript *script, int32);
int8 SetCharSuffersCriticalHits(CRunningScript *script, int32);
int8 IsPlayerLiftingAPhone(CRunningScript *script, int32);
int8 IsCharSittingInAnyCar(CRunningScript *script, int32);
#if GTA_VERSION > GTA3_PS2_160
int8 IsPlayerTargettingAnyChar(CRunningScript *script, int32);
int8 IsPlayerTargettingChar(CRunningScript *script, int32);
int8 IsPlayerTargettingObject(CRunningScript *script, int32);
int8 AttachCharToCar(CRunningScript *script, int32);
int8 DetachCharFromCar(CRunningScript *script, int32);
int8 ClearCharLastWeaponDamage(CRunningScript *script, int32);
int8 GetRandomCopInArea(CRunningScript *script, int32);
int8 GetRandomCopInZone(CRunningScript *script, int32);
int8 SetCharObjFleeCar(CRunningScript *script, int32);
int8 GetNumberOfFollowers(CRunningScript *script, int32);
int8 GetCurrentPlayerWeapon(CRunningScript *script, int32);
int8 GetCurrentCharWeapon(CRunningScript *script, int32);
int8 LocateCharAnyMeansObject2d(CRunningScript *script, int32 command);
int8 IsCharOnAnyBike(CRunningScript *script, int32);
int8 IsPlayerOnAnyBike(CRunningScript *script, int32);
int8 IsCharLyingDown(CRunningScript *script, int32);
int8 CanCharSeeDeadChar(CRunningScript *script, int32);
#endif
