#include "common.h"

#include "main.h"
#include "General.h"
#include "Pad.h"
#include "ModelIndices.h"
#include "VisibilityPlugins.h"
#include "DMAudio.h"
#include "Camera.h"
#include "Rubbish.h"
#include "Particle.h"
#include "World.h"
#include "SurfaceTable.h"
#include "HandlingMgr.h"
#include "Record.h"
#include "Remote.h"
#include "Population.h"
#include "CarCtrl.h"
#include "CarAI.h"
#include "Garages.h"
#include "Ped.h"
#include "Automobile.h"
#include "Wanted.h"
#include "PlayerPed.h"
#include "CarUpdateHelpers.h"
#include "CarUpdateParts.h"
#include "CarUpdatePhysics.h"
#include "CarUpdateShake.h"

#pragma optimize("", off) // that's what R* did

static bool
IsPlayerCarShaken(CAutomobile *car, float suspShake, float surfShake)
{
	return (suspShake > 0.0f || surfShake > 0.0f) && car->GetStatus() == STATUS_PLAYER;
}

static void
ShakePad(CAutomobile *car, float suspShake, float surfShake)
{
	if(IsPlayerCarShaken(car, suspShake, surfShake)){
		float speed = car->m_vecMoveSpeed.MagnitudeSqr();
		if(speed > sq(0.1f)){
			speed = Sqrt(speed);
			if(suspShake > 0.0f){
				uint8 freq = Min(200.0f*suspShake*speed*2000.0f/car->m_fMass + 100.0f, 250.0f);
				CPad::GetPad(0)->StartShake(20000.0f*CTimer::GetTimeStep()/freq, freq);
			}else{
				uint8 freq = Min(200.0f*surfShake*speed*2000.0f/car->m_fMass + 40.0f, 150.0f);
				CPad::GetPad(0)->StartShake(5000.0f*CTimer::GetTimeStep()/freq, freq);
			}
		}
	}
}

void
ShakePadByGround(CAutomobile *car)
{
	int i;

	float suspShake = 0.0f;
	float surfShake = 0.0f;
	for(i = 0; i < 4; i++){
		ShakeBySuspension(car, i, suspShake);

		ShakeBySurface(car, i, surfShake);

		car->m_aSuspensionSpringRatioPrev[i] = car->m_aSuspensionSpringRatio[i];
		car->m_aSuspensionSpringRatio[i] = 1.0f;
	}

	// Shake pad

	ShakePad(car, suspShake, surfShake);
}
