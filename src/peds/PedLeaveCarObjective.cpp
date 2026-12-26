#include "common.h"

#include "main.h"
#include "RpAnimBlend.h"
#include "Ped.h"
#include "AnimBlendAssociation.h"
#include "General.h"
#include "ZoneCull.h"
#include "Pad.h"
#include "Pickups.h"
#include "PedRoutes.h"
#include "CopPed.h"
#include "CarCtrl.h"
#include "CarAI.h"
#include "Zones.h"
#include "Automobile.h"
#include "HandlingMgr.h"
#include "DMAudio.h"
#include "Wanted.h"
#include "PlayerPed.h"
#include "World.h"

static void
LeaveVehicle(CPed *ped)
{
	if (ped->m_pMyVehicle->IsTrain())
		ped->SetExitTrain(ped->m_pMyVehicle);
#ifdef VC_PED_PORTS
	else if (ped->m_pMyVehicle->IsBoat())
		ped->SetExitBoat(ped->m_pMyVehicle);
#endif
	else
		ped->SetExitCar(ped->m_pMyVehicle, 0);
}

static bool
IsNotLeavingYet(CPed *ped)
{
	return ped->m_nPedState != PED_EXIT_CAR && ped->m_nPedState != PED_DRAG_FROM_CAR && ped->m_nPedState != PED_EXIT_TRAIN;
}

static bool
MayGetOutAtThisSpeed(CPed *ped)
{
	return ped->m_nPedType != PEDTYPE_COP
#ifdef VC_PED_PORTS
		|| ped->m_pMyVehicle->IsBoat()
#endif
		|| ped->m_pMyVehicle->m_vecMoveSpeed.MagnitudeSqr2D() < sq(0.005f);
}

static bool
IsInVehicleToLeave(CPed *ped)
{
	return ped->InVehicle()
#ifdef VC_PED_PORTS
		&& (FindPlayerPed() != ped || !CPad::GetPad(0)->GetAccelerate()
			|| ped->bBusJacked)
#endif
		;
}

void
CPed::LeaveCarWhenAllowed(void)
{
	if (CTimer::GetTimeInMilliseconds() > m_leaveCarTimer) {
		if (IsInVehicleToLeave(this)) {
			if (IsNotLeavingYet(this)
				&& MayGetOutAtThisSpeed(this)) {
				LeaveVehicle(this);
			}
		} else {
			RestorePreviousObjective();
		}
	}
}
