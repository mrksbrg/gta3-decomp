#include "common.h"
#include "CarAI.h"
#include "CarCtrl.h"
#include "General.h"
#include "HandlingMgr.h"
#include "Wanted.h"
#include "Pools.h"
#include "World.h"

static uint8
RamOrBlockPlayer(int32 lowest)
{
	return (CGeneral::GetRandomNumber() & 3) >= lowest ? MISSION_RAMPLAYER_FARAWAY : MISSION_BLOCKPLAYER_FARAWAY;
}

static uint8
FindMissionForHighWantedLevel(int32 level)
{
	switch (level){
	case 4: 
	case 5:
	case 6: return RamOrBlockPlayer(1);
	default: return MISSION_BLOCKPLAYER_FARAWAY;
	}
}

static uint8
FindMissionForWantedLevel(int32 level)
{
	switch (level){
	case 0:
	case 1: return MISSION_BLOCKPLAYER_FARAWAY;
	case 2: return RamOrBlockPlayer(3);
	case 3: return RamOrBlockPlayer(2);
	default: return FindMissionForHighWantedLevel(level);
	}
}

uint8 CCarAI::FindPoliceCarMissionForWantedLevel()
{
	return FindMissionForWantedLevel(CWorld::Players[CWorld::PlayerInFocus].m_pPed->m_pWanted->GetWantedLevel());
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

struct tChaseSpeeds
{
	uint8 closeBy;
	uint8 middle;
	uint8 top;
	uint8 middleOnFoot;
};

static void
SetSpeedForStars(CVehicle *pVehicle, float distanceToPlayer, const tChaseSpeeds &speeds)
{
	if (FindPlayerVehicle()){
		if (distanceToPlayer < 10.0f)
			pVehicle->AutoPilot.m_nCruiseSpeed = speeds.closeBy;
		else if (distanceToPlayer < 20.0f)
			pVehicle->AutoPilot.m_nCruiseSpeed = speeds.middle;
		else
			pVehicle->AutoPilot.m_nCruiseSpeed = speeds.top;
	}else{
		SetSpeedForPlayerOnFoot(pVehicle, distanceToPlayer, speeds.middleOnFoot, speeds.top);
	}
}

void CCarAI::MellowOutChaseSpeed(CVehicle* pVehicle)
{
	if (CWorld::Players[CWorld::PlayerInFocus].m_pPed->m_pWanted->GetWantedLevel() == 1){
		float distanceToPlayer = (pVehicle->GetPosition() - FindPlayerCoors()).Magnitude();
		SetSpeedForStars(pVehicle, distanceToPlayer, { 15, 22, 25, 13 });
	}else if (CWorld::Players[CWorld::PlayerInFocus].m_pPed->m_pWanted->GetWantedLevel() == 2){
		float distanceToPlayer = (pVehicle->GetPosition() - FindPlayerCoors()).Magnitude();
		SetSpeedForStars(pVehicle, distanceToPlayer, { 27, 30, 34, 18 });
	}
}
