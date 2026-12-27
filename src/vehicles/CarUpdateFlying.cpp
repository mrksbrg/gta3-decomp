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

// defined in Automobile.cpp
extern bool bAllCarCheat;

#pragma optimize("", off) // that's what R* did

static bool
IsNotDriven(CAutomobile *car)
{
	return car->GetStatus() != STATUS_PLAYER && car->GetStatus() != STATUS_PLAYER_REMOTE && car->GetStatus() != STATUS_PHYSICS;
}

static void
SlowDownRotor(CAutomobile *car)
{
	if(car->GetModelIndex() == MI_MIAMI_RCRAIDER || car->GetModelIndex() == MI_MIAMI_SPARROW)
		car->m_aWheelSpeed[0] = Max(car->m_aWheelSpeed[0]-0.0005f, 0.0f);
}

static void
FlyDodo(CAutomobile *car)
{
#ifdef ALT_DODO_CHEAT
	if (car->bAltDodoCheat)
		car->FlyingControl(FLIGHT_MODEL_SEAPLANE);
	else
#endif
		car->FlyingControl(FLIGHT_MODEL_DODO);
}

void
ControlFlying(CAutomobile *car)
{
	if(IsNotDriven(car)){
		SlowDownRotor(car);
	}else if(IsFlyingDodo(car)){
		FlyDodo(car);
	}else if(car->GetModelIndex() == MI_MIAMI_RCBARON){
		car->FlyingControl(FLIGHT_MODEL_RCPLANE);
	}else if(IsControlledAsHelicopter(car)){
#ifdef ALLCARSHELI_CHEAT
		if (bAllCarCheat)
			car->FlyingControl(FLIGHT_MODEL_HELI);
		else
#endif
		{
			SpinRotorAndFly(car);
		}
	}
}
