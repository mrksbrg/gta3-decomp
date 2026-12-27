#pragma once

void CheckIfPlayerInAreaIs3D(int32 command, bool &b3D);
void JudgePlayerInAreaCommand(int32 command, CPlayerInfo *pPlayerInfo, bool &result);
void RequirePlayerToStop(int32 command, CPlayerInfo *pPlayerInfo, bool &result, bool &decided);
void CheckIfPlayerInAngledAreaIs3D(int32 command, bool &b3D);
void JudgePlayerInAngledAreaCommand(int32 command, CPlayerInfo *pPlayerInfo, bool &result);
void RequirePlayerInAngledAreaToStop(int32 command, CPlayerInfo *pPlayerInfo, bool &result, bool &decided);
void CheckIfCharInAreaIs3D(int32 command, bool &b3D);
void JudgeCharInAreaCommand(int32 command, CPed *pPed, bool &result);
void RequireCharToStop(int32 command, CPed *pPed, bool &result, bool &decided);
void CheckIfCarInAreaIs3D(int32 command, bool &b3D);
void JudgeCarInAreaCommand(int32 command, bool &result);
void RequireCarToStop(int32 command, CVehicle *pVehicle, bool &result, bool &decided);
