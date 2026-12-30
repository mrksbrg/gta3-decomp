#include "common.h"

#include "CarCtrl.h"

#include "Automobile.h"
#include "Camera.h"
#include "CarAI.h"
#include "CarGen.h"
#include "Curves.h"
#include "CutsceneMgr.h"
#include "General.h"
#include "IniFile.h"
#include "ModelIndices.h"
#include "PathFind.h"
#include "PlayerInfo.h"
#include "PlayerPed.h"
#include "Wanted.h"
#include "Timer.h"
#include "VisibilityPlugins.h"
#include "Vehicle.h"
#include "World.h"
#include "Zones.h"
#include "CarCtrlSpawnClasses.h"

static void
ChooseCruiseSpeed(CAutomobile* pVehicle, int carClass)
{
	pVehicle->AutoPilot.m_nCruiseSpeed = CGeneral::GetRandomNumberInRange(9, 14);
	if (carClass == CCarCtrl::EXEC)
		pVehicle->AutoPilot.m_nCruiseSpeed = CGeneral::GetRandomNumberInRange(12, 18);
	else if (carClass == CCarCtrl::POOR || carClass == CCarCtrl::SPECIAL)
		pVehicle->AutoPilot.m_nCruiseSpeed = CGeneral::GetRandomNumberInRange(7, 10);
}

static void
StartCruising(CAutomobile* pVehicle)
{
	pVehicle->AutoPilot.m_fMaxTrafficSpeed = pVehicle->AutoPilot.m_nCruiseSpeed;
	pVehicle->AutoPilot.m_nCarMission = MISSION_CRUISE;
	pVehicle->AutoPilot.m_nTempAction = TEMPACT_NONE;
	pVehicle->AutoPilot.m_nDrivingStyle = DRIVINGSTYLE_STOP_FOR_CARS;
}

static void
SetUpCruisingCar(CAutomobile* pVehicle, int carClass)
{
	ChooseCruiseSpeed(pVehicle, carClass);
	CVehicleModelInfo* pVehicleInfo = pVehicle->GetModelInfo();
	if (pVehicleInfo->GetColModel()->boundingBox.max.y - pVehicle->GetModelInfo()->GetColModel()->boundingBox.min.y > 10.0f || carClass == CCarCtrl::BIG) {
		pVehicle->AutoPilot.m_nCruiseSpeed *= 3;
		pVehicle->AutoPilot.m_nCruiseSpeed /= 4;
	}
	StartCruising(pVehicle);
}

static void
SetUpPoliceCar(CAutomobile* pVehicle, int carModel)
{
	pVehicle->AutoPilot.m_nTempAction = TEMPACT_NONE;
	if (CWorld::Players[CWorld::PlayerInFocus].m_pPed->m_pWanted->GetWantedLevel() != 0){
		pVehicle->AutoPilot.m_nCruiseSpeed = CCarAI::FindPoliceCarSpeedForWantedLevel(pVehicle);
		pVehicle->AutoPilot.m_fMaxTrafficSpeed = pVehicle->AutoPilot.m_nCruiseSpeed / 2;
		pVehicle->AutoPilot.m_nCarMission = CCarAI::FindPoliceCarMissionForWantedLevel();
		pVehicle->AutoPilot.m_nDrivingStyle = DRIVINGSTYLE_AVOID_CARS;
	}else{
		pVehicle->AutoPilot.m_nCruiseSpeed = CGeneral::GetRandomNumberInRange(12, 16);
		pVehicle->AutoPilot.m_fMaxTrafficSpeed = pVehicle->AutoPilot.m_nCruiseSpeed;
		pVehicle->AutoPilot.m_nDrivingStyle = DRIVINGSTYLE_STOP_FOR_CARS;
		pVehicle->AutoPilot.m_nCarMission = MISSION_CRUISE;
	}
	if (carModel == MI_FBICAR){
		pVehicle->m_currentColour1 = 0;
		pVehicle->m_currentColour2 = 0;
		/* FBI cars are gray in carcols, but we want them black if they going after player. */
	}
}

struct tCruisingClass
{
	int carClass;
};

static const tCruisingClass aCruisingClasses[] = {
	{ CCarCtrl::POOR },
	{ CCarCtrl::RICH },
	{ CCarCtrl::EXEC },
	{ CCarCtrl::WORKER },
	{ CCarCtrl::SPECIAL },
	{ CCarCtrl::BIG },
	{ CCarCtrl::TAXI },
	{ CCarCtrl::MAFIA },
	{ CCarCtrl::TRIAD },
	{ CCarCtrl::DIABLO },
	{ CCarCtrl::YAKUZA },
	{ CCarCtrl::YARDIE },
	{ CCarCtrl::COLOMB },
	{ CCarCtrl::NINES },
	{ CCarCtrl::GANG8 },
	{ CCarCtrl::GANG9 },
};

void
SetUpCarOfClass(CAutomobile *pVehicle, int carClass, int carModel)
{
	for (const tCruisingClass &row : aCruisingClasses) {
		if (row.carClass == carClass) {
			SetUpCruisingCar(pVehicle, carClass);
			return;
		}
	}

	switch (carClass) {
	case CCarCtrl::COPS:
		SetUpPoliceCar(pVehicle, carModel);
	default:
		break;
	}
}
