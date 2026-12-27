#include "common.h"

#include "main.h"
#include "Pad.h"
#include "DMAudio.h"
#include "Particle.h"
#include "Automobile.h"

#pragma optimize("", off) // that's what R* did

static bool
ShouldJumpWithHorn(CAutomobile *car)
{
	return car->GetStatus() == STATUS_PLAYER && car->m_vecMoveSpeed.MagnitudeSqr() > sq(0.2f) &&
		// BUG: game checks [0] four times, instead of all wheels
		car->m_aSuspensionSpringRatio[0] < 1.0f &&
		CPad::GetPad(0)->HornJustDown();
}

void
CAutomobile::JumpWhenHornSounds(void)
{
	if(CVehicle::bCheat3){
		// Make vehicle jump when horn is sounded
		if(ShouldJumpWithHorn(this)){

			DMAudio.PlayOneShot(m_audioEntityId, SOUND_CAR_HYDRAULIC_1, 0.0f);
			DMAudio.PlayOneShot(m_audioEntityId, SOUND_CAR_JUMP, 1.0f);

			CParticle::AddParticle(PARTICLE_ENGINE_STEAM,
				m_aWheelColPoints[0].point + 0.5f*GetUp(),
				1.3f*m_vecMoveSpeed, nil, 2.5f);
			CParticle::AddParticle(PARTICLE_ENGINE_SMOKE,
				m_aWheelColPoints[0].point + 0.5f*GetUp(),
				1.2f*m_vecMoveSpeed, nil, 2.0f);

			CParticle::AddParticle(PARTICLE_ENGINE_STEAM,
				m_aWheelColPoints[2].point + 0.5f*GetUp(),
				1.3f*m_vecMoveSpeed, nil, 2.5f);
			CParticle::AddParticle(PARTICLE_ENGINE_SMOKE,
				m_aWheelColPoints[2].point + 0.5f*GetUp(),
				1.2f*m_vecMoveSpeed, nil, 2.0f);

			CParticle::AddParticle(PARTICLE_ENGINE_STEAM,
				m_aWheelColPoints[0].point + 0.5f*GetUp() - GetForward(),
				1.3f*m_vecMoveSpeed, nil, 2.5f);
			CParticle::AddParticle(PARTICLE_ENGINE_SMOKE,
				m_aWheelColPoints[0].point + 0.5f*GetUp() - GetForward(),
				1.2f*m_vecMoveSpeed, nil, 2.0f);

			CParticle::AddParticle(PARTICLE_ENGINE_STEAM,
				m_aWheelColPoints[2].point + 0.5f*GetUp() - GetForward(),
				1.3f*m_vecMoveSpeed, nil, 2.5f);
			CParticle::AddParticle(PARTICLE_ENGINE_SMOKE,
				m_aWheelColPoints[2].point + 0.5f*GetUp() - GetForward(),
				1.2f*m_vecMoveSpeed, nil, 2.0f);

			ApplyMoveForce(CVector(0.0f, 0.0f, 1.0f)*m_fMass*0.4f);
			ApplyTurnForce(GetUp()*m_fMass*0.035f, GetForward()*1.0f);
		}
	}
}

#pragma optimize("", on)
