#include "common.h"
#include "Pools.h"
#include "CarCtrl.h"
#ifdef MISSION_REPLAY
#include "GenericGameStorage.h"
#endif
#include "SaveBuf.h"
#include "Streaming.h"
#include "World.h"

#ifndef COMPATIBLE_SAVES
static void
CopyLoadedVehicle(CVehicle *&pVehicle, CVehicle *pBufferVehicle)
{
	pVehicle->VehicleCreatedBy = pBufferVehicle->VehicleCreatedBy;
	pVehicle->m_currentColour1 = pBufferVehicle->m_currentColour1;
	pVehicle->m_currentColour2 = pBufferVehicle->m_currentColour2;
	pVehicle->m_nAlarmState = pBufferVehicle->m_nAlarmState;
	pVehicle->m_nNumMaxPassengers = pBufferVehicle->m_nNumMaxPassengers;
	pVehicle->field_1D0[0] = pBufferVehicle->field_1D0[0];
	pVehicle->field_1D0[1] = pBufferVehicle->field_1D0[1];
	pVehicle->field_1D0[2] = pBufferVehicle->field_1D0[2];
	pVehicle->field_1D0[3] = pBufferVehicle->field_1D0[3];
	pVehicle->m_fSteerAngle = pBufferVehicle->m_fSteerAngle;
	pVehicle->m_fGasPedal = pBufferVehicle->m_fGasPedal;
	pVehicle->m_fBrakePedal = pBufferVehicle->m_fBrakePedal;
	pVehicle->bIsLawEnforcer = pBufferVehicle->bIsLawEnforcer;
	pVehicle->bIsLocked = pBufferVehicle->bIsLocked;
	pVehicle->bEngineOn = pBufferVehicle->bEngineOn;
	pVehicle->bIsHandbrakeOn = pBufferVehicle->bIsHandbrakeOn;
	pVehicle->bLightsOn = pBufferVehicle->bLightsOn;
	pVehicle->bFreebies = pBufferVehicle->bFreebies;
	pVehicle->m_fHealth = pBufferVehicle->m_fHealth;
	pVehicle->m_nCurrentGear = pBufferVehicle->m_nCurrentGear;
	pVehicle->m_fChangeGearTime = pBufferVehicle->m_fChangeGearTime;
	pVehicle->m_nTimeOfDeath = pBufferVehicle->m_nTimeOfDeath;
#ifdef FIX_BUGS //must be copypaste
	pVehicle->m_nBombTimer = pBufferVehicle->m_nBombTimer;
#else
	pVehicle->m_nTimeOfDeath = pBufferVehicle->m_nTimeOfDeath;
#endif
	pVehicle->m_nDoorLock = pBufferVehicle->m_nDoorLock;
	pVehicle->SetStatus(pBufferVehicle->GetStatus());
	pVehicle->SetType(pBufferVehicle->GetType());
	(pVehicle->GetAddressOfEntityProperties())[0] = (pBufferVehicle->GetAddressOfEntityProperties())[0];
	(pVehicle->GetAddressOfEntityProperties())[1] = (pBufferVehicle->GetAddressOfEntityProperties())[1];
	pVehicle->AutoPilot = pBufferVehicle->AutoPilot;
}
#endif

void CPools::LoadVehiclePool(uint8* buf, uint32 size)
{
INITSAVEBUF
	int nNumCars, nNumBoats;
	ReadSaveBuf(&nNumCars, buf);
	ReadSaveBuf(&nNumBoats, buf);
	for (int i = 0; i < nNumCars + nNumBoats; i++) {
		uint32 type;
		int16 model;
		int32 slot;

		ReadSaveBuf(&type, buf);
		ReadSaveBuf(&model, buf);
		CStreaming::RequestModel(model, STREAMFLAGS_DEPENDENCY);
		CStreaming::LoadAllRequestedModels(false);
		ReadSaveBuf(&slot, buf);
		CVehicle* pVehicle;
#ifdef COMPATIBLE_SAVES
		if (type == VEHICLE_TYPE_BOAT)
			pVehicle = new(slot) CBoat(model, RANDOM_VEHICLE);
		else if (type == VEHICLE_TYPE_CAR)
			pVehicle = new(slot) CAutomobile(model, RANDOM_VEHICLE);
		else
			assert(0);
		--CCarCtrl::NumRandomCars;
		pVehicle->Load(buf);
		CWorld::Add(pVehicle);
#else
		char* vbuf = new char[Max(CAutomobile::nSaveStructSize, CBoat::nSaveStructSize)];
		if (type == VEHICLE_TYPE_BOAT) {
			memcpy(vbuf, buf, sizeof(CBoat));
			SkipSaveBuf(buf, sizeof(CBoat));
			CBoat* pBoat = new(slot) CBoat(model, RANDOM_VEHICLE);
			pVehicle = pBoat;
			--CCarCtrl::NumRandomCars;
		}
		else if (type == VEHICLE_TYPE_CAR) {
			memcpy(vbuf, buf, sizeof(CAutomobile));
			SkipSaveBuf(buf, sizeof(CAutomobile));
			CStreaming::RequestModel(model, 0); // is it needed?
			CStreaming::LoadAllRequestedModels(false);
			CAutomobile* pAutomobile = new(slot) CAutomobile(model, RANDOM_VEHICLE);
			pVehicle = pAutomobile;
			CCarCtrl::NumRandomCars--; // why?
			pAutomobile->Damage = ((CAutomobile*)vbuf)->Damage;
			pAutomobile->SetupDamageAfterLoad();
		}
		else
			assert(0);
		CVehicle* pBufferVehicle = (CVehicle*)vbuf;
		pVehicle->GetMatrix() = pBufferVehicle->GetMatrix();
		CopyLoadedVehicle(pVehicle, pBufferVehicle);
		CWorld::Add(pVehicle);
		delete[] vbuf;
#endif
	}
VALIDATESAVEBUF(size)
}

static bool
HasPassenger(CVehicle *pVehicle)
{
	bool bHasPassenger = false;
	for (int j = 0; j < ARRAY_SIZE(pVehicle->pPassengers); j++) {
		if (pVehicle->pPassengers[j])
			bHasPassenger = true;
	}
	return bHasPassenger;
}

static bool
IsCarOrBoat(CVehicle *pVehicle)
{
	return pVehicle->IsCar() || pVehicle->IsBoat();
}

#ifdef COMPATIBLE_SAVES
static void
SaveVehicle(uint8 *&buf, CVehicle *pVehicle)
{
	WriteSaveBuf(buf, pVehicle->m_vehType);
	WriteSaveBuf(buf, pVehicle->GetModelIndex());
	WriteSaveBuf(buf, CPools::GetVehicleRef(pVehicle));
	pVehicle->Save(buf);
}
#endif

static bool
IsVehicleEmpty(CVehicle *pVehicle, bool bHasPassenger)
{
	return !pVehicle->pDriver && !bHasPassenger;
}

#ifdef MISSION_REPLAY
static bool
IsKeptInSave(CVehicle *pVehicle, bool bForceSaving)
{
	return pVehicle->VehicleCreatedBy == MISSION_VEHICLE || bForceSaving;
}
#endif

#ifdef MISSION_REPLAY
static bool
IsCarOfQuickSave(CVehicle *pVehicle)
{
	return CWorld::Players[CWorld::PlayerInFocus].m_pPed->m_pMyVehicle == pVehicle && IsQuickSave;
}
#endif

static void
CountMissionVehicle(CVehicle *pVehicle, int &nNumCars, int &nNumBoats)
{
	bool bHasPassenger = HasPassenger(pVehicle);
#ifdef MISSION_REPLAY
	bool bForceSaving = IsCarOfQuickSave(pVehicle);
#ifdef FIX_BUGS
	if ((IsVehicleEmpty(pVehicle, bHasPassenger)) || bForceSaving) {
#else
	if (!pVehicle->pDriver && !bHasPassenger) {
#endif
		if (pVehicle->IsCar() && IsKeptInSave(pVehicle, bForceSaving))
			++nNumCars;
		if (pVehicle->IsBoat() && IsKeptInSave(pVehicle, bForceSaving))
			++nNumBoats;
#else
	if (!pVehicle->pDriver && !bHasPassenger) {
		if (pVehicle->IsCar() && pVehicle->VehicleCreatedBy == MISSION_VEHICLE)
			++nNumCars;
		if (pVehicle->IsBoat() && pVehicle->VehicleCreatedBy == MISSION_VEHICLE)
			++nNumBoats;
#endif
	}
}

static void
CountMissionVehicles(int nPoolSize, int &nNumCars, int &nNumBoats)
{
	for (int i = 0; i < nPoolSize; i++) {
		CVehicle* pVehicle = CPools::GetVehiclePool()->GetSlot(i);
		if (!pVehicle)
			continue;
		CountMissionVehicle(pVehicle, nNumCars, nNumBoats);
	}
}

static void
SaveMissionVehicle(uint8 *&buf, CVehicle *pVehicle)
{
	bool bHasPassenger = HasPassenger(pVehicle);
#ifdef MISSION_REPLAY
	bool bForceSaving = IsCarOfQuickSave(pVehicle);
#endif
#if defined FIX_BUGS && defined MISSION_REPLAY
	if (IsVehicleEmpty(pVehicle, bHasPassenger) || bForceSaving) {
#else
	if (!pVehicle->pDriver && !bHasPassenger) {
#endif
#ifdef COMPATIBLE_SAVES
#ifdef MISSION_REPLAY
		if (IsCarOrBoat(pVehicle) && IsKeptInSave(pVehicle, bForceSaving)) {
#else
		if ((pVehicle->IsCar() || pVehicle->IsBoat()) && pVehicle->VehicleCreatedBy == MISSION_VEHICLE) {
#endif
			SaveVehicle(buf, pVehicle);
		}
#else
#ifdef MISSION_REPLAY
		if (pVehicle->IsCar() && IsKeptInSave(pVehicle, bForceSaving)) {
#else
		if (pVehicle->IsCar() && pVehicle->VehicleCreatedBy == MISSION_VEHICLE) {
#endif
			WriteSaveBuf(buf, pVehicle->m_vehType);
			WriteSaveBuf(buf, pVehicle->GetModelIndex());
			WriteSaveBuf(buf, CPools::GetVehicleRef(pVehicle));
			memcpy(buf, pVehicle, sizeof(CAutomobile));
			SkipSaveBuf(buf, sizeof(CAutomobile));
		}
#ifdef MISSION_REPLAY
		if (pVehicle->IsBoat() && IsKeptInSave(pVehicle, bForceSaving)) {
#else
		if (pVehicle->IsBoat() && pVehicle->VehicleCreatedBy == MISSION_VEHICLE) {
#endif
			WriteSaveBuf(buf, pVehicle->m_vehType);
			WriteSaveBuf(buf, pVehicle->GetModelIndex());
			WriteSaveBuf(buf, CPools::GetVehicleRef(pVehicle));
			memcpy(buf, pVehicle, sizeof(CBoat));
			SkipSaveBuf(buf, sizeof(CBoat));
		}
#endif
	}
}

void CPools::SaveVehiclePool(uint8* buf, uint32* size)
{
INITSAVEBUF
	int nNumCars = 0;
	int nNumBoats = 0;
	int nPoolSize = GetVehiclePool()->GetSize();
	CountMissionVehicles(nPoolSize, nNumCars, nNumBoats);
	*size = nNumCars * (sizeof(uint32) + sizeof(int16) + sizeof(int32) + CAutomobile::nSaveStructSize) + sizeof(int) +
		nNumBoats * (sizeof(uint32) + sizeof(int16) + sizeof(int32) + CBoat::nSaveStructSize) + sizeof(int);
	WriteSaveBuf(buf, nNumCars);
	WriteSaveBuf(buf, nNumBoats);
	for (int i = 0; i < nPoolSize; i++) {
		CVehicle* pVehicle = GetVehiclePool()->GetSlot(i);
		if (!pVehicle)
			continue;
		SaveMissionVehicle(buf, pVehicle);
	}
VALIDATESAVEBUF(*size)
}
