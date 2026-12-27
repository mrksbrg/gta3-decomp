#pragma once

bool CanProcessObjective(CPed *ped);
bool CanFleeFromCar(CPed *ped);
void FindDistanceToTarget(CPed *ped, const CVector &carOrOurPos, CVector &distWithTarget);
void EndObjectiveIfOver(CPed *ped);
void FleeOnFoot(CPed *ped);
void FollowRoute(CPed *ped);
void SolicitVehicle(CPed *ped);
void HailTaxi(CPed *ped);
bool TravelsByCar(CPed *ped, const CVector &distWithTarget);
void LeaveCarOrFlee(CPed *ped);
void WalkToArea(CPed *ped, CVector &distWithTarget);
void GoToIceCreamVan(CPed *ped);
void WalkInFormation(CPed *ped, const CVector &carOrOurPos, CVector &distWithTarget);
void GoToCharIfAny(CPed *ped, const CVector &distWithTarget);
bool HuntsByCarIfAnyTarget(CPed *ped, const CVector &distWithTarget);
bool FindOwnPosition(CPed *ped, CVector &carOrOurPos);
void ClearObjectiveInTime(CPed *ped);
bool GivesUpRideOrWaits(CPed *ped);
