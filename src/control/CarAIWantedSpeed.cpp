#include "common.h"
#include "CarAI.h"
#include "CarCtrl.h"
#include "General.h"
#include "HandlingMgr.h"
#include "Wanted.h"
#include "Pools.h"
#include "World.h"

static int32
FindSpeedForHighWantedLevel(int32 level, CVehicle *pVehicle)
{
	switch (level) {
	case 3: return GAME_SPEED_TO_CARAI_SPEED * pVehicle->pHandling->Transmission.fMaxVelocity * 0.9f;
	case 4: return GAME_SPEED_TO_CARAI_SPEED * pVehicle->pHandling->Transmission.fMaxVelocity * 1.2f;
	case 5: return GAME_SPEED_TO_CARAI_SPEED * pVehicle->pHandling->Transmission.fMaxVelocity * 1.25f;
	case 6: return GAME_SPEED_TO_CARAI_SPEED * pVehicle->pHandling->Transmission.fMaxVelocity * 1.3f;
	default: return 0;
	}
}

static int32
FindSpeedForWantedLevel(int32 level, CVehicle *pVehicle)
{
	switch (level) {
	case 0: return CGeneral::GetRandomNumberInRange(12, 16);
	case 1: return 25;
	case 2: return 34;
	default: return FindSpeedForHighWantedLevel(level, pVehicle);
	}
}

int32 CCarAI::FindPoliceCarSpeedForWantedLevel(CVehicle* pVehicle)
{
	return FindSpeedForWantedLevel(CWorld::Players[CWorld::PlayerInFocus].m_pPed->m_pWanted->GetWantedLevel(), pVehicle);
}
