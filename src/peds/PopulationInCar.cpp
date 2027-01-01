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

static void
ChooseCivilianForCar(CVehicleModelInfo *carModelInfo, int defaultModel, const CZoneInfo &zoneInfo, int &preferredModel)
{
	int i = 15;
	for(; i >= 0; i--) {
		// Should return random model each time
		preferredModel = CPopulation::ChooseCivilianOccupation(zoneInfo.pedGroup);
		if (preferredModel == -1)
			preferredModel = defaultModel;

		if (((CPedModelInfo*)CModelInfo::GetModelInfo(preferredModel))->m_carsCanDrive & (1 << carModelInfo->m_vehicleClass))
			break;
	}
	if (i == -1)
		preferredModel = defaultModel;
}

static bool
IsModelMissing(bool imSureThatModelIsLoaded, int model)
{
	return !imSureThatModelIsLoaded && !((CPedModelInfo*)CModelInfo::GetModelInfo(model))->GetRwObject();
}

static void
ArmUnlessCop(CPed *newPed, int pedType)
{
	// what??
	if (pedType != PEDTYPE_COP) {
		newPed->SetCurrentWeapon(WEAPONTYPE_COLT45);
		newPed->RemoveWeaponModel(CWeaponInfo::GetWeaponInfo(newPed->GetWeapon()->m_eWeaponType)->m_nModelId);
	}
}

static void
FindGangOfCar(CVehicle *car, int &gangOfPed)
{
	while (gangOfPed < NUM_GANGS && CGangs::GetGangInfo(gangOfPed)->m_nVehicleMI != car->GetModelIndex())
		gangOfPed++;
}

static void
SitInCar(CPed *newPed, CVehicle *car)
{
	// Miami leftover
	if (car->m_vehType == VEHICLE_TYPE_BIKE) {
		newPed->m_pVehicleAnim = CAnimManager::BlendAnimation(newPed->GetClump(), ASSOCGRP_STD, ((CBike*)car)->m_bikeSitAnimation, 100.0f);
	} else 

	// FIX: Make peds comfortable while driving car/boat
#ifdef FIX_BUGS
	{
		newPed->m_pVehicleAnim = CAnimManager::BlendAnimation(newPed->GetClump(), ASSOCGRP_STD, car->GetDriverAnim(), 100.0f);
	}
#else
	{
		newPed->m_pVehicleAnim = CAnimManager::BlendAnimation(newPed->GetClump(), ASSOCGRP_STD, ANIM_STD_CAR_SIT, 100.0f);
	}
#endif
}

struct DriverOfCar
{
	int16 carModel;
	int32 preferredModel;
	int32 pedType;
};

static const DriverOfCar DriversOfServiceCars[] = {
	{ MI_FIRETRUCK, 0, PEDTYPE_FIREMAN },
	{ MI_AMBULAN, 0, PEDTYPE_EMERGENCY },
	{ MI_FBICAR, COP_FBI, PEDTYPE_COP },
	{ MI_POLICE, COP_STREET, PEDTYPE_COP },
	{ MI_ENFORCER, COP_SWAT, PEDTYPE_COP },
	{ MI_RHINO, COP_ARMY, PEDTYPE_COP },
	{ MI_BARRACKS, COP_ARMY, PEDTYPE_COP },
};

static const DriverOfCar*
FindDriverOfServiceCar(int16 carModel)
{
	for (const DriverOfCar &row : DriversOfServiceCars)
		if (row.carModel == carModel)
			return &row;
	return nil;
}

// The model for when no other fits, and the zone where the car is
struct SearchForOccupant
{
	int defaultModel;
	CZoneInfo *zoneInfo;
};

static void
ChooseGangMemberOrCivilian(CVehicle *car, const SearchForOccupant &search, int &preferredModel, int &pedType)
{
	int gangOfPed = 0;

	FindGangOfCar(car, gangOfPed);

	if (gangOfPed < NUM_GANGS) {
		pedType = gangOfPed + PEDTYPE_GANG1;
		preferredModel = CPopulation::ChooseGangOccupation(gangOfPed);
	} else if (gangOfPed == NUM_GANGS) {
	    CVehicleModelInfo *carModelInfo = ((CVehicleModelInfo *)CModelInfo::GetModelInfo(car->GetModelIndex()));
		ChooseCivilianForCar(carModelInfo, search.defaultModel, *search.zoneInfo, preferredModel);

		pedType = ((CPedModelInfo*)CModelInfo::GetModelInfo(preferredModel))->m_pedType;
	}
}

CPed*
CPopulation::AddPedInCar(CVehicle* car)
{
	int defaultModel = MI_MALE01;
	bool imSureThatModelIsLoaded = true;
	CVector coors = FindPlayerCoors();
	CZoneInfo zoneInfo;
	int pedType;

	// May be eCopType, model index or non-sense(for medic), AddPed knows that by looking to ped type.
	int preferredModel;
	int16 carModel;

	CTheZones::GetZoneInfoForTimeOfDay(&coors, &zoneInfo);
	carModel = car->GetModelIndex();
	const DriverOfCar *driver = FindDriverOfServiceCar(carModel);
	if (driver != nil) {
		preferredModel = driver->preferredModel;
		pedType = driver->pedType;
	} else switch (carModel) {
		case MI_TAXI:
		case MI_CABBIE:
		case MI_BORGNINE:
			if (CGeneral::GetRandomTrueFalse()) {
				pedType = PEDTYPE_CIVMALE;
				preferredModel = MI_TAXI_D;
				break;
			}
			defaultModel = MI_TAXI_D;

			// fall through
		default:
			imSureThatModelIsLoaded = false;
			ChooseGangMemberOrCivilian(car, { defaultModel, &zoneInfo }, preferredModel, pedType);
			break;
	}
	if (IsModelMissing(imSureThatModelIsLoaded, preferredModel)) {
		preferredModel = defaultModel;
		pedType = ((CPedModelInfo*)CModelInfo::GetModelInfo(defaultModel))->m_pedType;
	}

	CPed *newPed = CPopulation::AddPed((ePedType)pedType, preferredModel, car->GetPosition());
	newPed->bUsesCollision = false;

	ArmUnlessCop(newPed, pedType);
	
	SitInCar(newPed, car);
	
	newPed->StopNonPartialAnims();
	return newPed;
}
