#include "common.h"

#include "main.h"
#include "Pools.h"
#include "Particle.h"
#include "RpAnimBlend.h"
#include "Bones.h"
#include "Ped.h"
#include "AnimBlendAssociation.h"
#include "Fire.h"
#include "DMAudio.h"
#include "General.h"
#include "VisibilityPlugins.h"
#include "HandlingMgr.h"
#include "Replay.h"
#include "Radar.h"
#include "PedPlacement.h"
#include "Shadows.h"
#include "Weather.h"
#include "ZoneCull.h"
#include "Population.h"
#include "Pad.h"
#include "Phones.h"
#include "TrafficLights.h"
#include "CopPed.h"
#include "Script.h"
#include "CarCtrl.h"
#include "Garages.h"
#include "WaterLevel.h"
#include "Timecycle.h"
#include "ParticleObject.h"
#include "Floater.h"
#include "Range2D.h"
#include "Wanted.h"
#include "SaveBuf.h"

static bool
IsComingAlong(CPed *driver, CPed *nearPed)
{
	return nearPed->m_nPedType == driver->m_nPedType && nearPed->m_objective == OBJECTIVE_ENTER_CAR_AS_PASSENGER && nearPed->m_carInObjective == driver->m_carInObjective;
}

bool
CPed::CanPedDriveOff(void)
{
	if (m_nPedState != PED_DRIVING || m_lookTimer > CTimer::GetTimeInMilliseconds())
		return false;

	for (int i = 0; i < m_numNearPeds; i++) {
		CPed *nearPed = m_nearPeds[i];
		if (IsComingAlong(this, nearPed)) {
			m_lookTimer = CTimer::GetTimeInMilliseconds() + 1000;
			return false;
		}
	}
	return true;
}

// These categories are purely random, most of ped models have no correlation. So I don't think making an enum.
static bool
IsNotAICarDriver(CPed *ped)
{
	return ped->IsPlayer() || !ped->m_pMyVehicle || ped->m_pMyVehicle->pDriver != ped;
}

static void
ChooseRadioStation(CPed *ped, const uint8 (*stations)[4], uint8 category)
{
#ifdef GTA_PC
	if (DMAudio.IsMP3RadioChannelAvailable()) {
		if (CGeneral::GetRandomNumber() & 15)
			ped->m_pMyVehicle->m_nRadioStation = stations[category][CGeneral::GetRandomNumber() & 3];
		else
			ped->m_pMyVehicle->m_nRadioStation = USERTRACK;
	} else
#endif
	{
		ped->m_pMyVehicle->m_nRadioStation = stations[category][CGeneral::GetRandomNumber() & 3];
	}
}

#ifdef GTA_PC
static void
FindStationOrOwnMusic(CPed *ped, const uint8 (*stations)[4], uint8 category, uint8 &orderInCat)
{
	if (CGeneral::GetRandomNumber() & 15) {
		for (orderInCat = 0; orderInCat < 4; orderInCat++) {
			if (ped->m_pMyVehicle->m_nRadioStation == stations[category][orderInCat])
				break;
		}
	} else {
		ped->m_pMyVehicle->m_nRadioStation = USERTRACK;
	}
}
#endif

static uint8
FindRadioStation(CPed *ped, const uint8 (*stations)[4], uint8 category)
{
	uint8 orderInCat = 0; // BUG: this wasn't initialized
#ifdef GTA_PC
	if (DMAudio.IsMP3RadioChannelAvailable()) {
		FindStationOrOwnMusic(ped, stations, category, orderInCat);
	} else
#endif
	{
		for (orderInCat = 0; orderInCat < 4; orderInCat++) {
			if (ped->m_pMyVehicle->m_nRadioStation == stations[category][orderInCat])
				break;
		}
	}
	return orderInCat;
}

void
CPed::SetRadioStation(void)
{
	static const uint8 radiosPerRadioCategories[10][4] = {
		{JAH_RADIO, RISE_FM, GAME_FM, MSX_FM},
		{HEAD_RADIO, DOUBLE_CLEF, LIPS_106, FLASHBACK},
		{RISE_FM, GAME_FM, MSX_FM, FLASHBACK},
		{HEAD_RADIO, RISE_FM, LIPS_106, MSX_FM},
		{HEAD_RADIO, RISE_FM, MSX_FM, FLASHBACK},
		{JAH_RADIO, RISE_FM, LIPS_106, FLASHBACK},
		{HEAD_RADIO, RISE_FM, LIPS_106, FLASHBACK},
		{HEAD_RADIO, JAH_RADIO, LIPS_106, FLASHBACK},
		{HEAD_RADIO, DOUBLE_CLEF, LIPS_106, FLASHBACK},
		{CHATTERBOX, HEAD_RADIO, LIPS_106, GAME_FM}
	};
	uint8 orderInCat = 0; // BUG: this wasn't initialized

	if (IsNotAICarDriver(this))
		return;

	uint8 category = GetPedRadioCategory(GetModelIndex());
	orderInCat = FindRadioStation(this, radiosPerRadioCategories, category);
	if (orderInCat == 4) {
		ChooseRadioStation(this, radiosPerRadioCategories, category);
	}
}
