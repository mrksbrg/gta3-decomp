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
#include "ValueTable.h"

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
static const ValueRow<uint32, uint8> RadioCategories[] = {
	{ MI_MALE01, 3 },
	{ MI_FEMALE03, 3 },
	{ MI_PROSTITUTE2, 3 },
	{ MI_WORKER1, 3 },
	{ MI_MOD_MAN, 3 },
	{ MI_MOD_WOM, 3 },
	{ MI_ST_WOM, 3 },
	{ MI_FAN_WOM, 3 },
	{ MI_TAXI_D, 9 },
	{ MI_PIMP, 9 },
	{ MI_MALE02, 9 },
	{ MI_FEMALE02, 9 },
	{ MI_FATFEMALE01, 9 },
	{ MI_FATFEMALE02, 9 },
	{ MI_DOCKER1, 9 },
	{ MI_WORKER2, 9 },
	{ MI_FAN_MAN2, 9 },
	{ MI_GANG01, 1 },
	{ MI_GANG02, 1 },
	{ MI_SCUM_MAN, 1 },
	{ MI_SCUM_WOM, 1 },
	{ MI_HOS_WOM, 1 },
	{ MI_CONST1, 1 },
	{ MI_GANG03, 4 },
	{ MI_GANG04, 4 },
	{ MI_GANG07, 4 },
	{ MI_GANG08, 4 },
	{ MI_CT_MAN2, 4 },
	{ MI_CT_WOM2, 4 },
	{ MI_B_MAN3, 4 },
	{ MI_SHOPPER3, 4 },
	{ MI_GANG05, 5 },
	{ MI_GANG06, 5 },
	{ MI_GANG11, 5 },
	{ MI_GANG12, 5 },
	{ MI_CRIMINAL02, 5 },
	{ MI_B_WOM2, 5 },
	{ MI_ST_MAN, 5 },
	{ MI_HOS_MAN, 5 },
	{ MI_FATMALE01, 6 },
	{ MI_LI_MAN2, 6 },
	{ MI_SHOPPER1, 6 },
	{ MI_CAS_MAN, 6 },
	{ MI_PROSTITUTE, 2 },
	{ MI_P_WOM2, 2 },
	{ MI_LI_WOM2, 2 },
	{ MI_B_WOM3, 2 },
	{ MI_CAS_WOM, 2 },
	{ MI_P_WOM1, 7 },
	{ MI_DOCKER2, 7 },
	{ MI_STUD_MAN, 7 },
	{ MI_CT_MAN1, 8 },
	{ MI_CT_WOM1, 8 },
	{ MI_LI_MAN1, 8 },
	{ MI_LI_WOM1, 8 },
	{ MI_B_MAN1, 8 },
	{ MI_B_MAN2, 8 },
	{ MI_B_WOM1, 8 },
	{ MI_SHOPPER2, 8 },
	{ MI_STUD_WOM, 8 },
};

uint8
CPed::GetPedRadioCategory(uint32 modelIndex)
{
	return FindValue<uint32, uint8>(RadioCategories, modelIndex, 0);
}

static bool
IsNotAICarDriver(CPed *ped)
{
	return ped->IsPlayer() || !ped->m_pMyVehicle || ped->m_pMyVehicle->pDriver != ped;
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
#ifdef GTA_PC
	if (DMAudio.IsMP3RadioChannelAvailable()) {
		if (CGeneral::GetRandomNumber() & 15) {
			for (orderInCat = 0; orderInCat < 4; orderInCat++) {
				if (m_pMyVehicle->m_nRadioStation == radiosPerRadioCategories[category][orderInCat])
					break;
			}
		} else {
			m_pMyVehicle->m_nRadioStation = USERTRACK;
		}
	} else
#endif
	{
		for (orderInCat = 0; orderInCat < 4; orderInCat++) {
			if (m_pMyVehicle->m_nRadioStation == radiosPerRadioCategories[category][orderInCat])
				break;
		}
	}
	if (orderInCat == 4) {
#ifdef GTA_PC
		if (DMAudio.IsMP3RadioChannelAvailable()) {
			if (CGeneral::GetRandomNumber() & 15)
				m_pMyVehicle->m_nRadioStation = radiosPerRadioCategories[category][CGeneral::GetRandomNumber() & 3];
			else
				m_pMyVehicle->m_nRadioStation = USERTRACK;
		} else
#endif
		{
			m_pMyVehicle->m_nRadioStation = radiosPerRadioCategories[category][CGeneral::GetRandomNumber() & 3];
		}
	}
}
