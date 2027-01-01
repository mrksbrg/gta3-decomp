#include "common.h"

#include "CarGen.h"

#include "Automobile.h"
#include "Boat.h"
#include "Camera.h"
#include "CarCtrl.h"
#include "CutsceneMgr.h"
#include "General.h"
#include "Pools.h"
#include "Streaming.h"
#include "Timer.h"
#include "Vehicle.h"
#include "World.h"
#include "SaveBuf.h"

static void
PlaceBoat(CBoat *pBoat, CVector &pos)
{
	if (pos.z <= -100.0f)
		pos.z = CWorld::FindGroundZForCoord(pos.x, pos.y);
	pos.z += pBoat->GetDistanceFromCentreOfMassToBaseOfModel();
	pBoat->SetPosition(pos);
}

static void
StopCountingIfUsedUp(uint32 usesRemaining)
{
	if (usesRemaining == 0)
		--CTheCarGenerators::CurrentActiveCount;
}

static void
PlaceOnGroundIfFound(CVector &pos, const CColPoint &cp, bool groundFound)
{
	if (groundFound)
		pos.z = cp.point.z;
}

static void
FindGround(CVector &pos, bool &groundFound)
{
	if (pos.z > -100.0f){
		pos.z = CWorld::FindGroundZFor3DCoord(pos.x, pos.y, pos.z, &groundFound);
	}else{
		groundFound = false;
		CColPoint cp;
		CEntity* pEntity;
		groundFound = CWorld::ProcessVerticalLine(CVector(pos.x, pos.y, 1000.0f), -1000.0f,
			{ &cp, &pEntity, true, false, false, false, false, false }, nil);
		PlaceOnGroundIfFound(pos, cp, groundFound);
	}
}

static bool
HasChosenColours(const int16 &color1, const int16 &color2)
{
	return color1 != -1 && color2;
}

static void
PaintInChosenColours(CVehicle *vehicle, const int16 &color1, const int16 &color2)
{
	if (HasChosenColours(color1, color2)) {
		vehicle->m_currentColour1 = color1;
		vehicle->m_currentColour2 = color2;
	}
}

static void
CountUse(uint16 &usesRemaining)
{
#ifdef FIX_BUGS
	if (usesRemaining < UINT16_MAX)
		--usesRemaining;
#else
	if (usesRemaining < ~0)
		--usesRemaining;
#endif
}

void CCarGenerator::DoInternalProcessing()
{
	if (CheckForBlockage()) {
		m_nTimer += 4;
		StopCountingIfUsedUp(m_nUsesRemaining);
		return;
	}
	if (CCarCtrl::NumParkedCars >= 10)
		return;
	CStreaming::RequestModel(m_nModelIndex, STREAMFLAGS_DEPENDENCY);
	if (!CStreaming::HasModelLoaded(m_nModelIndex))
		return;
	if (CModelInfo::IsBoatModel(m_nModelIndex)){
		CBoat* pBoat = new CBoat(m_nModelIndex, PARKED_VEHICLE);
		pBoat->SetIsStatic(false);
		pBoat->bEngineOn = false;
		CVector pos = m_vecPos;
		PlaceBoat(pBoat, pos);
		pBoat->SetOrientation(0.0f, 0.0f, DEGTORAD(m_fAngle));
		pBoat->SetStatus(STATUS_ABANDONED);
		pBoat->m_nDoorLock = CARLOCK_UNLOCKED;
		CWorld::Add(pBoat);
		if (CGeneral::GetRandomNumberInRange(0, 100) < m_nAlarm)
			pBoat->m_nAlarmState = -1;
		if (CGeneral::GetRandomNumberInRange(0, 100) < m_nDoorlock)
			pBoat->m_nDoorLock = CARLOCK_LOCKED;
		PaintInChosenColours(pBoat, m_nColor1, m_nColor2);
		m_nVehicleHandle = CPools::GetVehiclePool()->GetIndex(pBoat);
	}else{
		bool groundFound;
		CVector pos = m_vecPos;
		FindGround(pos, groundFound);
		if (!groundFound) {
			debug("CCarGenerator::DoInternalProcessing - can't find ground z for new car x = %f y = %f \n", m_vecPos.x, m_vecPos.y);
		}else{
			CAutomobile* pCar;

			// So game crashes if it's bike :D
			if (((CVehicleModelInfo*)CModelInfo::GetModelInfo(m_nModelIndex))->m_vehicleType != VEHICLE_TYPE_BIKE)
				pCar = new CAutomobile(m_nModelIndex, PARKED_VEHICLE);

			pCar->SetIsStatic(false);
			pCar->bEngineOn = false;
			pos.z += pCar->GetDistanceFromCentreOfMassToBaseOfModel();
			pCar->SetPosition(pos);
			pCar->SetOrientation(0.0f, 0.0f, DEGTORAD(m_fAngle));
			pCar->SetStatus(STATUS_ABANDONED);
			pCar->bLightsOn = false;
			pCar->m_nDoorLock = CARLOCK_UNLOCKED;
			CWorld::Add(pCar);
			if (CGeneral::GetRandomNumberInRange(0, 100) < m_nAlarm)
				pCar->m_nAlarmState = -1;
			if (CGeneral::GetRandomNumberInRange(0, 100) < m_nDoorlock)
				pCar->m_nDoorLock = CARLOCK_LOCKED;
			PaintInChosenColours(pCar, m_nColor1, m_nColor2);
			m_nVehicleHandle = CPools::GetVehiclePool()->GetIndex(pCar);
		}
	}
	CountUse(m_nUsesRemaining);
	m_nTimer = CalcNextGen();
	StopCountingIfUsedUp(m_nUsesRemaining);
}
