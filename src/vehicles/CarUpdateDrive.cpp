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
#include "CarUpdateDrive.h"

#pragma optimize("", off) // that's what R* did

void
CountWheelsOnGround(CAutomobile *car)
{
	int i;

	car->m_nWheelsOnGround = 0;
	car->m_nDriveWheelsOnGroundPrev = car->m_nDriveWheelsOnGround;
	car->m_nDriveWheelsOnGround = 0;

	for(i = 0; i < 4; i++){
		UpdateWheelTimer(car, i);
	}
}

void
BrakeByHandbrake(CAutomobile *car, float &brake)
{
#ifdef FIX_BUGS
	// Not sure if this is needed, but brake usually has timestep as a factor
	if(car->bIsHandbrakeOn)
		brake = 20000.0f * CTimer::GetTimeStepFix();
#else
	if(car->bIsHandbrakeOn)
		brake = 20000.0f;
#endif
}

void
ImproveGripByCheatOrChase(CAutomobile *car, const CarSituation &situation, float &traction, float &acceleration)
{
	if(CVehicle::bCheat3)
		traction *= 4.0f;

	if(FindPlayerVehicle() && FindPlayerVehicle() == car){
		ActivateBombOfPlayer(car);
	}else if(situation.strongGrip1 || CVehicle::bCheat3){
		ImproveGrip(situation.strongGrip2, traction, acceleration);
	}
}
