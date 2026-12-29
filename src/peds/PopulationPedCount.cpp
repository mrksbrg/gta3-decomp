#include "common.h"
#include "Game.h"
#include "General.h"
#include "World.h"
#include "Population.h"
#include "CopPed.h"
#include "Wanted.h"
#include "FileMgr.h"
#include "Gangs.h"
#include "ModelIndices.h"
#include "Zones.h"
#include "CivilianPed.h"
#include "EmergencyPed.h"
#include "Replay.h"
#include "Camera.h"
#include "CutsceneMgr.h"
#include "CarCtrl.h"
#include "IniFile.h"
#include "VisibilityPlugins.h"
#include "PedPlacement.h"
#include "DummyObject.h"
#include "Script.h"
#include "Shadows.h"
#include "Bike.h"

struct tPedCounter
{
	ePedType pedType;
	uint32 *count;	// nil: not counted
};

static const tPedCounter aPedCounters[] = {
	{ PEDTYPE_PLAYER1, nil },
	{ PEDTYPE_PLAYER2, nil },
	{ PEDTYPE_PLAYER3, nil },
	{ PEDTYPE_PLAYER4, nil },
	{ PEDTYPE_UNUSED1, nil },
	{ PEDTYPE_SPECIAL, nil },
	{ PEDTYPE_CIVMALE, &CPopulation::ms_nNumCivMale },
	{ PEDTYPE_CIVFEMALE, &CPopulation::ms_nNumCivFemale },
	{ PEDTYPE_COP, &CPopulation::ms_nNumCop },
	{ PEDTYPE_GANG1, &CPopulation::ms_nNumGang1 },
	{ PEDTYPE_GANG2, &CPopulation::ms_nNumGang2 },
	{ PEDTYPE_GANG3, &CPopulation::ms_nNumGang3 },
	{ PEDTYPE_GANG4, &CPopulation::ms_nNumGang4 },
	{ PEDTYPE_GANG5, &CPopulation::ms_nNumGang5 },
	{ PEDTYPE_GANG6, &CPopulation::ms_nNumGang6 },
	{ PEDTYPE_GANG7, &CPopulation::ms_nNumGang7 },
	{ PEDTYPE_GANG8, &CPopulation::ms_nNumGang8 },
	{ PEDTYPE_GANG9, &CPopulation::ms_nNumGang9 },
	{ PEDTYPE_EMERGENCY, &CPopulation::ms_nNumEmergency },
	{ PEDTYPE_FIREMAN, &CPopulation::ms_nNumEmergency },
	{ PEDTYPE_CRIMINAL, &CPopulation::ms_nNumCivMale },
	{ PEDTYPE_PROSTITUTE, &CPopulation::ms_nNumCivFemale },
	{ PEDTYPE_UNUSED2, &CPopulation::ms_nNumDummy },
};

static void
DecreasePedCount(ePedType pedType)
{
	for (const tPedCounter &counter : aPedCounters) {
		if (counter.pedType == pedType) {
			if (counter.count)
				--*counter.count;
			return;
		}
	}
	Error("Unknown ped type, UpdatePedCount, Population.cpp");
}

static void
IncreasePedCount(ePedType pedType)
{
	switch (pedType) {
		case PEDTYPE_PLAYER1:
		case PEDTYPE_PLAYER2:
		case PEDTYPE_PLAYER3:
		case PEDTYPE_PLAYER4:
		case PEDTYPE_UNUSED1:
		case PEDTYPE_SPECIAL:
			return;
		case PEDTYPE_CIVMALE:
			++CPopulation::ms_nNumCivMale;
			break;
		case PEDTYPE_CIVFEMALE:
			++CPopulation::ms_nNumCivFemale;
			break;
		case PEDTYPE_COP:
			++CPopulation::ms_nNumCop;
			break;
		case PEDTYPE_GANG1:
			++CPopulation::ms_nNumGang1;
			break;
		case PEDTYPE_GANG2:
			++CPopulation::ms_nNumGang2;
			break;
		case PEDTYPE_GANG3:
			++CPopulation::ms_nNumGang3;
			break;
		case PEDTYPE_GANG4:
			++CPopulation::ms_nNumGang4;
			break;
		case PEDTYPE_GANG5:
			++CPopulation::ms_nNumGang5;
			break;
		case PEDTYPE_GANG6:
			++CPopulation::ms_nNumGang6;
			break;
		case PEDTYPE_GANG7:
			++CPopulation::ms_nNumGang7;
			break;
		case PEDTYPE_GANG8:
			++CPopulation::ms_nNumGang8;
			break;
		case PEDTYPE_GANG9:
			++CPopulation::ms_nNumGang9;
			break;
		case PEDTYPE_EMERGENCY:
		case PEDTYPE_FIREMAN:
			++CPopulation::ms_nNumEmergency;
			break;
		case PEDTYPE_CRIMINAL:
			++CPopulation::ms_nNumCivMale;
			break;
		case PEDTYPE_PROSTITUTE:
			++CPopulation::ms_nNumCivFemale;
			break;
		case PEDTYPE_UNUSED2:
			++CPopulation::ms_nNumDummy;
			break;
		default:
			Error("Unknown ped type, UpdatePedCount, Population.cpp");
			break;
	}
}

void
CPopulation::UpdatePedCount(ePedType pedType, bool decrease)
{
	if (decrease) {
		DecreasePedCount(pedType);
	} else {
		IncreasePedCount(pedType);
	}
}
