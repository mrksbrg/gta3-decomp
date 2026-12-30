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

int32
CPopulation::ChooseCivilianOccupation(int32 group)
{
	return ms_pPedGroups[group].models[CGeneral::GetRandomNumberInRange(0, NUMMODELSPERPEDGROUP)];
}

// returns eCopType
int32
CPopulation::ChoosePolicePedOccupation()
{
	CGeneral::GetRandomNumber();
	return COP_STREET;
}

int
CPopulation::ChooseGangOccupation(int gangId)
{
	int8 modelOverride = CGangs::GetGangPedModelOverride(gangId);

	// All gangs have 2 models
	int firstGangModel = 2 * gangId + MI_GANG01;

	// GetRandomNumberInRange never returns max. value
	if (modelOverride == -1)
		return CGeneral::GetRandomNumberInRange(firstGangModel, firstGangModel + 2);

	if (modelOverride != 0)
		return firstGangModel + 1;
	else
		return firstGangModel;
}

// More speed = wider area to spawn peds
float
CPopulation::PedCreationDistMultiplier()
{
	CVehicle *veh = FindPlayerVehicle();
	if (!veh)
		return 1.0f;

	float vehSpeed = veh->m_vecMoveSpeed.Magnitude2D();
	return Clamp(vehSpeed - 0.1f + 1.0f, 1.0f, 1.5f);
}

static void
GiveGangWeapon(CCivilianPed *ped, ePedType pedType)
{
	uint32 weapon;
	if (CGeneral::GetRandomNumberInRange(0, 100) >= 50)
		weapon = ped->GiveWeapon((eWeaponType)CGangs::GetGangInfo(pedType - PEDTYPE_GANG1)->m_Weapon2, 25001);
	else
		weapon = ped->GiveWeapon((eWeaponType)CGangs::GetGangInfo(pedType - PEDTYPE_GANG1)->m_Weapon1, 25001);
	ped->SetCurrentWeapon(weapon);
}

static void
PlacePed(CPed *ped, const CVector &coors)
{
	ped->SetPosition(coors);
	ped->SetOrientation(0.0f, 0.0f, 0.0f);
	CWorld::Add(ped);
}

static void
GiveRandomWeapon(CCivilianPed *ped)
{
	if (CPopulation::ms_bGivePedsWeapons) {
		eWeaponType weapon = (eWeaponType)CGeneral::GetRandomNumberInRange(WEAPONTYPE_UNARMED, WEAPONTYPE_DETONATOR);
		if (weapon != WEAPONTYPE_UNARMED) {
			ped->SetCurrentWeapon(ped->GiveWeapon(weapon, 25001));
		}
	}
}

static CPed*
AddPedWithJob(ePedType pedType, uint32 miOrCopType, CVector const &coors)
{
	switch (pedType) {
		case PEDTYPE_COP:
		{
			CCopPed *ped = new CCopPed((eCopType)miOrCopType);
			PlacePed(ped, coors);
			return ped;
		}
		case PEDTYPE_EMERGENCY:
		{
			CEmergencyPed *ped = new CEmergencyPed(PEDTYPE_EMERGENCY);
			PlacePed(ped, coors);
			return ped;
		}
		case PEDTYPE_FIREMAN:
		{
			CEmergencyPed *ped = new CEmergencyPed(PEDTYPE_FIREMAN);
			PlacePed(ped, coors);
			return ped;
		}
		default:
			Error("Unknown ped type, AddPed, Population.cpp");
			return nil;
	}
}

static CPed*
AddArmedPed(ePedType pedType, uint32 miOrCopType, CVector const &coors)
{
	CCivilianPed *ped = new CCivilianPed(pedType, miOrCopType);
	PlacePed(ped, coors);

	GiveGangWeapon(ped, pedType);
	return ped;
}

// The types of ped that belong to a gang
struct tGangPedType
{
	ePedType pedType;
};

static const tGangPedType aGangPedTypes[] = {
	{ PEDTYPE_GANG1 },
	{ PEDTYPE_GANG2 },
	{ PEDTYPE_GANG3 },
	{ PEDTYPE_GANG4 },
	{ PEDTYPE_GANG5 },
	{ PEDTYPE_GANG6 },
	{ PEDTYPE_GANG7 },
	{ PEDTYPE_GANG8 },
	{ PEDTYPE_GANG9 },
};

static CPed*
AddGangPed(ePedType pedType, uint32 miOrCopType, CVector const &coors)
{
	for (const tGangPedType &gang : aGangPedTypes) {
		if (gang.pedType == pedType) {
			return AddArmedPed(pedType, miOrCopType, coors);
		}
	}

	return AddPedWithJob(pedType, miOrCopType, coors);
}

CPed*
CPopulation::AddPed(ePedType pedType, uint32 miOrCopType, CVector const &coors)
{
	switch (pedType) {
		case PEDTYPE_CIVMALE:
		case PEDTYPE_CIVFEMALE:
		{
			CCivilianPed *ped = new CCivilianPed(pedType, miOrCopType);
			PlacePed(ped, coors);
			GiveRandomWeapon(ped);
			return ped;
		}
		case PEDTYPE_CRIMINAL:
		case PEDTYPE_PROSTITUTE:
		{
			CCivilianPed *ped = new CCivilianPed(pedType, miOrCopType);
			PlacePed(ped, coors);
			return ped;
		}
		default:
			return AddGangPed(pedType, miOrCopType, coors);
	}
}
