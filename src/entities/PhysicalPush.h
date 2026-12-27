#pragma once

void BreakOrLoosen(CPhysical *A, CPhysical *B, CColPoint &colpoint, float impulseA);
void BreakOrMove(CPhysical *A, CPhysical *B, CColPoint &colpoint, float impulseA);
void DampHitVehicle(CPhysical *B, const CColPoint &colpoint, CVector &fB, CVector &pointposB);
void DampVehicleImpulse(CPhysical *A, const CColPoint &colpoint, CVector &fA, CVector &pointposA);
float GetBounce(CPhysical *A);
float GetMassFactorAgainst(CPhysical *A, CPhysical *B, bool &ispedcontactA);
float GetMassFactorOfHitBody(CPhysical *A, CPhysical *B, bool &ispedcontactB);
float GetSpeedAfterHit(CPhysical *A, CPhysical *B, float speedA, float speedSum);
bool IsDamagedByImpact(CObject *object, float impulse);
bool IsTornLoose(CPhysical *A, CPhysical *B, CObject *Bobj, float impulseA);
void NoteDamage(CPhysical *B, CObject *Bobj);
void PushBackHeavyBody(CPhysical *A, CVector &fA, const CVector &pointposA, bool ispedcontactA);
void PushBackLightly(CPhysical *A, CColPoint &colpoint, const CVector &pointposA, const float &impulseA);
void PushBackPed(CPhysical *B, CVector &fB, float speedA, bool ispedcontactA);
void PushBody(CPhysical *B, const CVector &fB, const CVector &pointposB);
void PushHeavyBody(CPhysical *B, const CVector &fB, const CVector &pointposB, bool ispedcontactB);
void PushHittingBody(CPhysical *A, const CVector &fA, const CVector &pointposA);
void PushOffObject(CPhysical *A, CColPoint &colpoint, const CVector &pointposA, float impulseA);
void TouchGlass(CPhysical *B, float impulseA);
