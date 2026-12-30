#include "common.h"

#include "Script.h"
#include "ScriptCommands.h"

#include "AnimBlendAssociation.h"
#include "CarCtrl.h"
#include "Garages.h"
#include "General.h"
#include "Heli.h"
#include "Hud.h"
#include "ParticleObject.h"
#include "Phones.h"
#include "Pools.h"
#include "RpAnimBlend.h"
#include "Streaming.h"
#include "TxdStore.h"
#include "World.h"
#include "Zones.h"

static int
FindCarForCarPark(int index, int model)
{
	switch (model) {
	case MI_LANDSTAL:
	case MI_LINERUN:
	case MI_FIRETRUCK:
	case MI_TRASH:
	case MI_STRETCH:
	case MI_MULE:
	case MI_AMBULAN:
	case MI_FBICAR:
	case MI_MRWHOOP:
	case MI_BFINJECT:
	case MI_CORPSE:
	case MI_POLICE:
	case MI_ENFORCER:
	case MI_SECURICA:
	case MI_PREDATOR:
	case MI_BUS:
	case MI_RHINO:
	case MI_BARRACKS:
	case MI_TRAIN:
	case MI_CHOPPER:
	case MI_DODO:
	case MI_COACH:
	case MI_RCBANDIT:
	case MI_BELLYUP:
	case MI_MRWONGS:
	case MI_MAFIA:
	case MI_YARDIE:
	case MI_YAKUZA:
	case MI_DIABLOS:
	case MI_COLUMB:
	case MI_HOODS:
	case MI_AIRTRAIN:
	case MI_DEADDODO:
	case MI_SPEEDER:
	case MI_REEFER:
	case MI_PANLANT:
	case MI_FLATBED:
	case MI_YANKEE:
	case MI_ESCAPE:
	case MI_BORGNINE:
	case MI_TOYZ:
	case MI_GHOST:
	case MI_MIAMI_RCBARON:
	case MI_MIAMI_RCRAIDER:
		model = -1;
		break;
	case MI_IDAHO:
	case MI_STINGER:
	case MI_PEREN:
	case MI_SENTINEL:
	case MI_PATRIOT:
	case MI_MANANA:
	case MI_INFERNUS:
	case MI_BLISTA:
	case MI_PONY:
	case MI_CHEETAH:
	case MI_MOONBEAM:
	case MI_ESPERANT:
	case MI_TAXI:
	case MI_KURUMA:
	case MI_BOBCAT:
	case MI_BANSHEE:
	case MI_CABBIE:
	case MI_STALLION:
	case MI_RUMPO:
	case 151:
	case 152:
	case 153:
		break;
	default:
		printf("CREATE_RANDOM_CAR_FOR_CAR_PARK - Unknown car model %d\n", CStreaming::ms_vehiclesLoaded[index]);
		model = -1;
		break;
	}
	return model;
}

static int
FindModelForCarPark(CVehicleModelInfo *pVehicleInfo, int index, int model)
{
	if (pVehicleInfo->m_vehicleType == VEHICLE_TYPE_CAR) {
		model = FindCarForCarPark(index, model);
	}
	else
		model = -1;
	return model;
}

int8 CRunningScript::CreateRandomCarForCarPark()
{
	CollectParameters(&m_nIp, 4);
	if (CCarCtrl::NumRandomCars >= 30)
		return 0;
	int attempts;
	int model = -1;
	int index = CGeneral::GetRandomNumberInRange(0, 50);
	for (attempts = 0; attempts < 50; attempts++) {
		if (model != -1)
			break;
		model = CStreaming::ms_vehiclesLoaded[index];
		if (model == -1)
			continue;
		// desperatly want to believe this was inlined :|
		CBaseModelInfo* pInfo = CModelInfo::GetModelInfo(model);
		script_assert(pInfo->GetModelType() == MITYPE_VEHICLE);
		CVehicleModelInfo* pVehicleInfo = (CVehicleModelInfo*)pInfo;
		model = FindModelForCarPark(pVehicleInfo, index, model);
		if (++index >= 50)
			index = 0;
	}
	if (model == -1)
		return 0;
	CVehicle* car;
	if (!CModelInfo::IsBikeModel(model))
		car = new CAutomobile(model, RANDOM_VEHICLE);
	CVector pos = *(CVector*)&ScriptParams[0];
	pos.z += car->GetDistanceFromCentreOfMassToBaseOfModel();
	car->SetPosition(pos);
	car->SetHeading(DEGTORAD(*(float*)&ScriptParams[3]));
	CTheScripts::ClearSpaceForMissionEntity(pos, car);
	car->SetStatus(STATUS_ABANDONED);
	car->bIsLocked = false;
	car->bIsCarParkVehicle = true;
	CCarCtrl::JoinCarWithRoadSystem(car);
	car->AutoPilot.m_nCarMission = MISSION_NONE;
	car->AutoPilot.m_nTempAction = TEMPACT_NONE;
	car->AutoPilot.m_nDrivingStyle = DRIVINGSTYLE_STOP_FOR_CARS;
	car->AutoPilot.m_nCruiseSpeed = car->AutoPilot.m_fMaxTrafficSpeed = 9.0f;
	car->AutoPilot.m_nCurrentLane = car->AutoPilot.m_nNextLane = 0;
	car->bEngineOn = false;
	car->m_nZoneLevel = CTheZones::GetLevelFromPosition(&pos);
	CWorld::Add(car);
	return 0;
}
