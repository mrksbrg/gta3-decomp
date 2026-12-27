#pragma once

// What is left of a speed after this time step, for each friction that a kind of particles can have
struct FrictionOverTime
{
	float fFricDeccel50;
	float fFricDeccel80;
	float fFricDeccel90;
	float fFricDeccel95;
	float fFricDeccel96;
	float fFricDeccel99;
};

void AnimateParticle(CParticle *particle, tParticleSystemData *psystem);
bool BecomesSteam(tParticleSystemData *psystem, const CVector &moveStep, bool &bRemoveParticle);
bool EndsOnGround(CParticle *particle, tParticleSystemData *psystem, bool &bRemoveParticle);
void FadeParticleToBlack(CParticle *particle, tParticleSystemData *psystem);
bool FadesAway(CParticle *particle, tParticleSystemData *psystem, bool &bRemoveParticle);
bool IsParticleGone(CParticle *particle, tParticleSystemData *psystem, bool &bRemoveParticle);
void KeepParticleAboveGround(CParticle *particle, tParticleSystemData *psystem, CVector &moveStep);
void MoveAroundCentre(CParticle *particle, CVector &moveStep);
void PullParticleDown(CParticle *particle, tParticleSystemData *psystem);
void PushParticleUp(CParticle *particle, tParticleSystemData *psystem);
void SlowParticleDown(CParticle *particle, tParticleSystemData *psystem, const FrictionOverTime &friction);
