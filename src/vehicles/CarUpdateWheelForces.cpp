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
#include "CarUpdateFlying.h"
#include "CarUpdateWheelForces.h"

#pragma optimize("", off) // that's what R* did

void
ProcessWheelOnGround(CAutomobile *car, int wheel, float thrust, WheelForces forces)
{
	float adhesion = SetWheelSurfaceAndFindAdhesion(car, wheel, forces.traction);
	*forces.wheelState = car->m_aWheelState[wheel];

	if(car->Damage.GetWheelStatus(wheel) == WHEEL_STATUS_BURST)
		car->ProcessWheel(forces.wheelFwd, forces.wheelRight,
			forces.contactSpeeds[wheel], forces.contactPoints[wheel],
			car->m_nWheelsOnGround, thrust,
			forces.brake*forces.brakeBias,
			adhesion*forces.tractionBias*car->Damage.m_fWheelDamageEffect,
			wheel,
			&car->m_aWheelSpeed[wheel],
			forces.wheelState,
			WHEEL_STATUS_BURST);
	else
		car->ProcessWheel(forces.wheelFwd, forces.wheelRight,
			forces.contactSpeeds[wheel], forces.contactPoints[wheel],
			car->m_nWheelsOnGround, thrust,
			forces.brake*forces.brakeBias,
			adhesion*forces.tractionBias,
			wheel,
			&car->m_aWheelSpeed[wheel],
			forces.wheelState,
			WHEEL_STATUS_OK);
}
