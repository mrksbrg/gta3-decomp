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

struct tCarModel
{
	int model;
};

static const tCarModel aModelsNotForCarPark[] = {
	{ MI_LANDSTAL },
	{ MI_LINERUN },
	{ MI_FIRETRUCK },
	{ MI_TRASH },
	{ MI_STRETCH },
	{ MI_MULE },
	{ MI_AMBULAN },
	{ MI_FBICAR },
	{ MI_MRWHOOP },
	{ MI_BFINJECT },
	{ MI_CORPSE },
	{ MI_POLICE },
	{ MI_ENFORCER },
	{ MI_SECURICA },
	{ MI_PREDATOR },
	{ MI_BUS },
	{ MI_RHINO },
	{ MI_BARRACKS },
	{ MI_TRAIN },
	{ MI_CHOPPER },
	{ MI_DODO },
	{ MI_COACH },
	{ MI_RCBANDIT },
	{ MI_BELLYUP },
	{ MI_MRWONGS },
	{ MI_MAFIA },
	{ MI_YARDIE },
	{ MI_YAKUZA },
	{ MI_DIABLOS },
	{ MI_COLUMB },
	{ MI_HOODS },
	{ MI_AIRTRAIN },
	{ MI_DEADDODO },
	{ MI_SPEEDER },
	{ MI_REEFER },
	{ MI_PANLANT },
	{ MI_FLATBED },
	{ MI_YANKEE },
	{ MI_ESCAPE },
	{ MI_BORGNINE },
	{ MI_TOYZ },
	{ MI_GHOST },
	{ MI_MIAMI_RCBARON },
	{ MI_MIAMI_RCRAIDER },
};

static const tCarModel aModelsForCarPark[] = {
	{ MI_IDAHO },
	{ MI_STINGER },
	{ MI_PEREN },
	{ MI_SENTINEL },
	{ MI_PATRIOT },
	{ MI_MANANA },
	{ MI_INFERNUS },
	{ MI_BLISTA },
	{ MI_PONY },
	{ MI_CHEETAH },
	{ MI_MOONBEAM },
	{ MI_ESPERANT },
	{ MI_TAXI },
	{ MI_KURUMA },
	{ MI_BOBCAT },
	{ MI_BANSHEE },
	{ MI_CABBIE },
	{ MI_STALLION },
	{ MI_RUMPO },
	{ 151 },
	{ 152 },
	{ 153 },
};

static bool
IsBarredFromCarPark(int model)
{
	for (const tCarModel &barred : aModelsNotForCarPark)
		if (barred.model == model)
			return true;
	return false;
}

static int
FindCarForCarPark(int index, int model)
{
	if (IsBarredFromCarPark(model)) {
		model = -1;
		return model;
	}

	for (const tCarModel &allowed : aModelsForCarPark)
		if (allowed.model == model)
			return model;

	printf("CREATE_RANDOM_CAR_FOR_CAR_PARK - Unknown car model %d\n", CStreaming::ms_vehiclesLoaded[index]);
	model = -1;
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

static int
FindRandomModelForCarPark(int index, int model)
{
	int attempts;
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
	return model;
}

int8 CRunningScript::CreateRandomCarForCarPark()
{
	CollectParameters(&m_nIp, 4);
	if (CCarCtrl::NumRandomCars >= 30)
		return 0;
	int model = -1;
	int index = CGeneral::GetRandomNumberInRange(0, 50);
	model = FindRandomModelForCarPark(index, model);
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
