#pragma once

bool HasPassenger(CVehicle *pVehicle);
bool IsVehicleEmpty(CVehicle *pVehicle, bool bHasPassenger);
#ifdef MISSION_REPLAY
bool IsKeptInSave(CVehicle *pVehicle, bool bForceSaving);
#endif
#ifdef MISSION_REPLAY
bool IsCarOfQuickSave(CVehicle *pVehicle);
#endif
void CountMissionVehicles(int nPoolSize, int &nNumCars, int &nNumBoats);
