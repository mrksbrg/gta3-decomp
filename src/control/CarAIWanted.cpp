#include "common.h"
#include "CarAI.h"
#include "CarCtrl.h"
#include "General.h"
#include "HandlingMgr.h"
#include "Wanted.h"
#include "Pools.h"
#include "World.h"

uint8 CCarAI::FindPoliceCarMissionForWantedLevel()
{
	switch (CWorld::Players[CWorld::PlayerInFocus].m_pPed->m_pWanted->GetWantedLevel()){
	case 0:
	case 1: return MISSION_BLOCKPLAYER_FARAWAY;
	case 2: return (CGeneral::GetRandomNumber() & 3) >= 3 ? MISSION_RAMPLAYER_FARAWAY : MISSION_BLOCKPLAYER_FARAWAY;
	case 3: return (CGeneral::GetRandomNumber() & 3) >= 2 ? MISSION_RAMPLAYER_FARAWAY : MISSION_BLOCKPLAYER_FARAWAY;
	case 4: 
	case 5:
	case 6: return (CGeneral::GetRandomNumber() & 3) >= 1 ? MISSION_RAMPLAYER_FARAWAY : MISSION_BLOCKPLAYER_FARAWAY;
	default: return MISSION_BLOCKPLAYER_FARAWAY;
	}
}

static void
SetSpeedForPlayerOnFoot(CVehicle *pVehicle, float distanceToPlayer, uint8 middleSpeed, uint8 topSpeed)
{
	if (distanceToPlayer < 20.0f)
		pVehicle->AutoPilot.m_nCruiseSpeed = 5;
	else if (distanceToPlayer < 40.0f)
		pVehicle->AutoPilot.m_nCruiseSpeed = middleSpeed;
	else
		pVehicle->AutoPilot.m_nCruiseSpeed = topSpeed;
}

static void
SetSpeedForOneStar(CVehicle *pVehicle, float distanceToPlayer)
{
	if (FindPlayerVehicle()){
		if (distanceToPlayer < 10.0f)
			pVehicle->AutoPilot.m_nCruiseSpeed = 15;
		else if (distanceToPlayer < 20.0f)
			pVehicle->AutoPilot.m_nCruiseSpeed = 22;
		else
			pVehicle->AutoPilot.m_nCruiseSpeed = 25;
	}else{
		SetSpeedForPlayerOnFoot(pVehicle, distanceToPlayer, 13, 25);
	}
}

static void
SetSpeedForTwoStars(CVehicle *pVehicle, float distanceToPlayer)
{
	if (FindPlayerVehicle()) {
		if (distanceToPlayer < 10.0f)
			pVehicle->AutoPilot.m_nCruiseSpeed = 27;
		else if (distanceToPlayer < 20.0f)
			pVehicle->AutoPilot.m_nCruiseSpeed = 30;
		else
			pVehicle->AutoPilot.m_nCruiseSpeed = 34;
	}
	else {
		SetSpeedForPlayerOnFoot(pVehicle, distanceToPlayer, 18, 34);
	}
}

void CCarAI::MellowOutChaseSpeed(CVehicle* pVehicle)
{
	if (CWorld::Players[CWorld::PlayerInFocus].m_pPed->m_pWanted->GetWantedLevel() == 1){
		float distanceToPlayer = (pVehicle->GetPosition() - FindPlayerCoors()).Magnitude();
		SetSpeedForOneStar(pVehicle, distanceToPlayer);
	}else if (CWorld::Players[CWorld::PlayerInFocus].m_pPed->m_pWanted->GetWantedLevel() == 2){
		float distanceToPlayer = (pVehicle->GetPosition() - FindPlayerCoors()).Magnitude();
		SetSpeedForTwoStars(pVehicle, distanceToPlayer);
	}
}
