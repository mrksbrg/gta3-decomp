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
#include "OneOf.h"

void
FindGripForChase(CAutomobile *car, bool &strongGrip1, bool &strongGrip2)
{
	if(IsAttackingWantedPlayer(car)){

		strongGrip1 = true;
		if(FindPlayerSpeed().Magnitude() > 0.4f &&
			car->m_vecMoveSpeed.Magnitude() < 0.3f)
			strongGrip2 = true;
		else if((car->GetPosition() - FindPlayerCoors()).Magnitude() > 50.0f)
			strongGrip2 = true;
	}
}

void
SetSpringOfDamagedWheel(CAutomobile *car, int i, float fwdSpeed)
{
	if(car->Damage.GetWheelStatus(i) == WHEEL_STATUS_MISSING)
		car->m_aSuspensionSpringRatio[i] = 1.0f;
	else if(car->Damage.GetWheelStatus(i) == WHEEL_STATUS_BURST){
		// wheel more bumpy the faster we are
		if(CGeneral::GetRandomNumberInRange(0, (uint16)(40*fwdSpeed) + 98) < 100){
			car->m_aSuspensionSpringRatio[i] += 0.3f*(car->m_aSuspensionLineLength[i]-car->m_aSuspensionSpringLength[i])/car->m_aSuspensionSpringLength[i];
			if(car->m_aSuspensionSpringRatio[i] > 1.0f)
				car->m_aSuspensionSpringRatio[i] = 1.0f;
		}
	}
}

void
ImproveGrip(bool strongGrip2, float &traction, float &acceleration)
{
	traction *= 1.2f;
	acceleration *= 1.4f;
	if(strongGrip2 || CVehicle::bCheat3){
		traction *= 1.3f;
		acceleration *= 1.4f;
	}
}

float
FindRearWheelThrust(CAutomobile *car, float acceleration)
{
	if(mod_HandlingManager.HasRearWheelDrive(car->pHandling->nIdentifier))
		return acceleration;
	return 0.0f;
}

static void
ShakeAtLeast(float &surfShake, float limit, float shake)
{
	if(surfShake < limit)
		surfShake = shake;
}

void
ShakeBySurface(CAutomobile *car, int i, float &surfShake)
{
	uint8 surf = car->m_aWheelColPoints[i].surfaceB;
	if(IsOneOf(surf, SURFACE_GRAVEL, SURFACE_WATER, SURFACE_HEDGE)){
		ShakeAtLeast(surfShake, 0.2f, 0.3f);
	}else if(surf == SURFACE_MUD_DRY || surf == SURFACE_SAND){
		ShakeAtLeast(surfShake, 0.1f, 0.2f);
	}else if(surf == SURFACE_GRASS){
		ShakeAtLeast(surfShake, 0.05f, 0.1f);
	}
}
