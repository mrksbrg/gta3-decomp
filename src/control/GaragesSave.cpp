#include "common.h"

#include "Garages.h"
#include "main.h"
#ifdef FIX_BUGS
#include "Boat.h"
#endif
#include "Replay.h"
#include "Streaming.h"
#include "Vehicle.h"
#include "World.h"
#include "SaveBuf.h"

#define LIMIT_CARS_IN_INDUSTRIAL (1)
#define LIMIT_CARS_IN_COMMERCIAL (2)
#define LIMIT_CARS_IN_SUBURBAN (3)

void CStoredCar::StoreCar(CVehicle* pVehicle)
{
	m_nModelIndex = pVehicle->GetModelIndex();
	m_vecPos = pVehicle->GetPosition();
	m_vecAngle = pVehicle->GetForward();
	m_nPrimaryColor = pVehicle->m_currentColour1;
	m_nSecondaryColor = pVehicle->m_currentColour2;
	m_nRadioStation = pVehicle->m_nRadioStation;
	m_nVariationA = pVehicle->m_aExtras[0];
	m_nVariationB = pVehicle->m_aExtras[1];
	m_nFlags = 0;
	if (pVehicle->bBulletProof) m_nFlags |= FLAG_BULLETPROOF;
	if (pVehicle->bFireProof) m_nFlags |= FLAG_FIREPROOF;
	if (pVehicle->bExplosionProof) m_nFlags |= FLAG_EXPLOSIONPROOF;
	if (pVehicle->bCollisionProof) m_nFlags |= FLAG_COLLISIONPROOF;
	if (pVehicle->bMeleeProof) m_nFlags |= FLAG_MELEEPROOF;
	if (pVehicle->IsCar())
		m_nCarBombType = ((CAutomobile*)pVehicle)->m_bombType;
}

static void
SetDirectionOfVehicle(CVehicle *pVehicle, const CVector &vecAngle)
{
	pVehicle->GetForward() = vecAngle;
	pVehicle->GetRight() = CVector(vecAngle.y, -vecAngle.x, 0.0f);
	pVehicle->GetUp() = CVector(0.0f, 0.0f, 1.0f);
}

void CStoredCar::RestoreProofs(CVehicle* pVehicle)
{
	if (m_nFlags & FLAG_BULLETPROOF) pVehicle->bBulletProof = true;
	if (m_nFlags & FLAG_FIREPROOF) pVehicle->bFireProof = true;
	if (m_nFlags & FLAG_EXPLOSIONPROOF) pVehicle->bExplosionProof = true;
	if (m_nFlags & FLAG_COLLISIONPROOF) pVehicle->bCollisionProof = true;
	if (m_nFlags & FLAG_MELEEPROOF) pVehicle->bMeleeProof = true;
}

CVehicle* CStoredCar::RestoreCar()
{
	CStreaming::RequestModel(m_nModelIndex, STREAMFLAGS_DEPENDENCY);
	if (!CStreaming::HasModelLoaded(m_nModelIndex))
		return nil;
#ifdef FIX_BUGS
	CVehicleModelInfo* pModelInfo = (CVehicleModelInfo*)CModelInfo::GetModelInfo(m_nModelIndex);
	assert(pModelInfo);
	if (pModelInfo->m_numComps != 0)
#endif
	{
		CVehicleModelInfo::SetComponentsToUse(m_nVariationA, m_nVariationB);
	}
#ifdef FIX_BUGS
	CVehicle* pVehicle;
	if (CModelInfo::IsBoatModel(m_nModelIndex))
		pVehicle = new CBoat(m_nModelIndex, RANDOM_VEHICLE);
	else
		pVehicle = new CAutomobile(m_nModelIndex, RANDOM_VEHICLE);
#else
	CVehicle* pVehicle = new CAutomobile(m_nModelIndex, RANDOM_VEHICLE);
#endif
	pVehicle->SetPosition(m_vecPos);
	pVehicle->SetStatus(STATUS_ABANDONED);
	SetDirectionOfVehicle(pVehicle, m_vecAngle);
	pVehicle->pDriver = nil;
	pVehicle->m_currentColour1 = m_nPrimaryColor;
	pVehicle->m_currentColour2 = m_nSecondaryColor;
	pVehicle->m_nRadioStation = m_nRadioStation;
	pVehicle->bFreebies = false;
#ifdef FIX_BUGS
	if (pVehicle->IsCar())
#endif
	{
		((CAutomobile*)pVehicle)->m_bombType = m_nCarBombType;
#ifdef FIX_BUGS
		if (m_nCarBombType != CARBOMB_NONE)
			((CAutomobile*)pVehicle)->m_pBombRigger = FindPlayerPed();
#endif
	}
	pVehicle->bHasBeenOwnedByPlayer = true;
	pVehicle->m_nDoorLock = CARLOCK_UNLOCKED;
	RestoreProofs(pVehicle);
	return pVehicle;
}

static void
RemoveVehicle(CVehicle *pVehicle)
{
	CWorld::Remove(pVehicle);
	delete pVehicle;
}

static bool
IsNotCar(CVehicle *pVehicle)
{
	return !pVehicle || !pVehicle->IsCar();
}

static bool
IsVehicleInside(CGarage *garage, CVehicle *pVehicle)
{
	return pVehicle->GetPosition().x > garage->m_fX1 && pVehicle->GetPosition().x < garage->m_fX2 &&
		pVehicle->GetPosition().y > garage->m_fY1 && pVehicle->GetPosition().y < garage->m_fY2 &&
		pVehicle->GetPosition().z > garage->m_fZ1 && pVehicle->GetPosition().z < garage->m_fZ2;
}

static bool
IsVehicleToStore(CGarage *garage, CVehicle *pVehicle)
{
	if (!pVehicle)
		return false;
	if (!IsVehicleInside(garage, pVehicle))
		return false;
	return !(pVehicle->VehicleCreatedBy == MISSION_VEHICLE);
}

void CGarage::StoreAndRemoveCarsForThisHideout(CStoredCar* aCars, int32 nMax)
{
	for (int i = 0; i < NUM_GARAGE_STORED_CARS; i++)
		aCars[i].Clear();
	int i = CPools::GetVehiclePool()->GetSize();
	int index = 0;
	while (i--) {
		CVehicle* pVehicle = CPools::GetVehiclePool()->GetSlot(i);
		if (!IsVehicleToStore(this, pVehicle))
			continue;
		if (index < Max(NUM_GARAGE_STORED_CARS, nMax) && !EntityHasASphereWayOutsideGarage(pVehicle, 1.0f))
			aCars[index++].StoreCar(pVehicle);
		CWorld::Players[CWorld::PlayerInFocus].CancelPlayerEnteringCars(pVehicle);
		RemoveVehicle(pVehicle);
	}
	// why?
	for (i = index; i < NUM_GARAGE_STORED_CARS; i++)
		aCars[i].Clear();
}

static void
RestoreStoredCars(CStoredCar *aCars)
{
	for (int i = 0; i < NUM_GARAGE_STORED_CARS; i++) {
		if (!aCars[i].HasCar())
			continue;
		CVehicle* pVehicle = aCars[i].RestoreCar();
		if (pVehicle) {
			CWorld::Add(pVehicle);
			aCars[i].Clear();
		}
	}
}

bool CGarage::RestoreCarsForThisHideout(CStoredCar* aCars)
{
	RestoreStoredCars(aCars);
	for (int i = 0; i < NUM_GARAGE_STORED_CARS; i++) {
		if (aCars[i].HasCar())
			return false;
	}
	return true;
}

static void
DeleteWreckedCar(CVehicle *pVehicle)
{
	if (pVehicle->GetStatus() == STATUS_WRECKED || pVehicle->GetUp().z < 0.5f) {
		RemoveVehicle(pVehicle);
	}
}

void CGarage::TidyUpGarage()
{
	uint32 i = CPools::GetVehiclePool()->GetSize();
#ifdef FIX_BUGS
	while (i--) {
#else
	while (--i) {
#endif
		CVehicle* pVehicle = CPools::GetVehiclePool()->GetSlot(i);
		if (IsNotCar(pVehicle))
			continue;
		if (IsVehicleInside(this, pVehicle)) {
			DeleteWreckedCar(pVehicle);
		}
	}
}

static bool
IsNotWreckInGarage(CGarage *garage, CVehicle *pVehicle)
{
	return !pVehicle->IsCar() || pVehicle->GetStatus() != STATUS_WRECKED || !garage->IsEntityTouching3D(pVehicle);
}

static bool
IsSphereBesideGarage(CGarage *self, CVector &pos, float radius)
{
	return pos.x + radius < self->m_fX1 || pos.x - radius > self->m_fX2 ||
		pos.y + radius < self->m_fY1 || pos.y - radius > self->m_fY2;
}

static bool
IsSphereOutsideGarage(CGarage *garage, CVector &pos, float radius)
{
	return IsSphereBesideGarage(garage, pos, radius) ||
		pos.z + radius < garage->m_fZ1 || pos.z - radius > garage->m_fZ2;
}

static void
RemoveIfSphereIsOutside(CGarage *garage, CVector &pos, float radius, bool &bRemove)
{
	if (IsSphereOutsideGarage(garage, pos, radius)) {
		bRemove = true;
	}
}

static void
RemoveIfAnySphereIsOutside(CGarage *garage, CVehicle *pVehicle, CColModel *pColModel, bool &bRemove)
{
	for (int i = 0; i < pColModel->numSpheres; i++) {
		CVector pos = pVehicle->GetMatrix() * pColModel->spheres[i].center;
		float radius = pColModel->spheres[i].radius;
		RemoveIfSphereIsOutside(garage, pos, radius, bRemove);
	}
}

static void
RemoveCarOutsideGarage(CGarage *garage, CVehicle *pVehicle)
{
	bool bRemove = false;
	if (garage->m_eGarageState != GS_FULLYCLOSED) {
		CColModel* pColModel = pVehicle->GetColModel();
		RemoveIfAnySphereIsOutside(garage, pVehicle, pColModel, bRemove);
	}
	else
		bRemove = true;
	if (bRemove) {
		// no MISSION_VEHICLE check???
		RemoveVehicle(pVehicle);
	}
}

void CGarage::TidyUpGarageClose()
{
	uint32 i = CPools::GetVehiclePool()->GetSize();
#ifdef FIX_BUGS
	while (i--) {
#else
	while (--i) {
#endif
		CVehicle* pVehicle = CPools::GetVehiclePool()->GetSlot(i);
		if (IsNotCar(pVehicle))
			continue;
		if (IsNotWreckInGarage(this, pVehicle))
			continue;
		RemoveCarOutsideGarage(this, pVehicle);
	}
}

int32 CGarages::CountCarsInHideoutGarage(uint8 type)
{
	int32 total = 0;
	for (int i = 0; i < NUM_GARAGE_STORED_CARS; i++) {
		switch (type) {
		case GARAGE_HIDEOUT_ONE:
			total += (aCarsInSafeHouse1[i].HasCar());
			break;
		case GARAGE_HIDEOUT_TWO:
			total += (aCarsInSafeHouse2[i].HasCar());
			break;
		case GARAGE_HIDEOUT_THREE:
			total += (aCarsInSafeHouse3[i].HasCar());
			break;
		default: break;
		}
	}
	return total;
}

int32 CGarages::FindMaxNumStoredCarsForGarage(uint8 type)
{
	switch (type) {
	case GARAGE_HIDEOUT_ONE:
		return LIMIT_CARS_IN_INDUSTRIAL;
	case GARAGE_HIDEOUT_TWO:
		return LIMIT_CARS_IN_COMMERCIAL;
	case GARAGE_HIDEOUT_THREE:
		return LIMIT_CARS_IN_SUBURBAN;
	default: break;
	}
	return 0;
}

static void
SaveCarsInSafeHouses(uint8 *&buf)
{
	for (int i = 0; i < NUM_GARAGE_STORED_CARS; i++) {
		WriteSaveBuf(buf, CGarages::aCarsInSafeHouse1[i]);
		WriteSaveBuf(buf, CGarages::aCarsInSafeHouse2[i]);
		WriteSaveBuf(buf, CGarages::aCarsInSafeHouse3[i]);
	}
}

static void
SaveCarTypesCollected(uint8 *&buf)
{
	for (int i = 0; i < TOTAL_COLLECTCARS_GARAGES; i++)
		WriteSaveBuf(buf, CGarages::CarTypesCollected[i]);
}

static void
SaveCollectedCounters(uint8 *&buf)
{
	WriteSaveBuf(buf, CGarages::CarsCollected);
	WriteSaveBuf(buf, CGarages::BankVansCollected);
	WriteSaveBuf(buf, CGarages::PoliceCarsCollected);
}

void CGarages::Save(uint8 * buf, uint32 * size)
{
#ifdef FIX_GARAGE_SIZE
	INITSAVEBUF
	*size = (6 * sizeof(uint32) + TOTAL_COLLECTCARS_GARAGES * sizeof(*CarTypesCollected) + sizeof(uint32) + 3 * NUM_GARAGE_STORED_CARS * sizeof(CStoredCar) + NUM_GARAGES * sizeof(CGarage));
#else
	* size = 5484;
#endif
#if !defined THIS_IS_STUPID && !defined FIX_GARAGE_SIZE && defined COMPATIBLE_SAVES
	memset(buf + 5240, 0, *size - 5240); // garbage data is written otherwise
#endif
	CloseHideOutGaragesBeforeSave();
	WriteSaveBuf(buf, NumGarages);
	WriteSaveBuf(buf, (uint32)BombsAreFree);
	WriteSaveBuf(buf, (uint32)RespraysAreFree);
	SaveCollectedCounters(buf);
	SaveCarTypesCollected(buf);
	WriteSaveBuf(buf, LastTimeHelpMessage);
	SaveCarsInSafeHouses(buf);
	for (int i = 0; i < NUM_GARAGES; i++) {
#ifdef COMPATIBLE_SAVES
		WriteSaveBuf(buf, aGarages[i].m_eGarageType);
		WriteSaveBuf(buf, aGarages[i].m_eGarageState);
		WriteSaveBuf(buf, aGarages[i].field_2);
		WriteSaveBuf(buf, aGarages[i].m_bClosingWithoutTargetCar);
		WriteSaveBuf(buf, aGarages[i].m_bDeactivated);
		WriteSaveBuf(buf, aGarages[i].m_bResprayHappened);
		ZeroSaveBuf(buf, 2);
		WriteSaveBuf(buf, aGarages[i].m_nTargetModelIndex);
		ZeroSaveBuf(buf, 4 + 4);
		WriteSaveBuf(buf, aGarages[i].m_bDoor1PoolIndex);
		WriteSaveBuf(buf, aGarages[i].m_bDoor2PoolIndex);
		WriteSaveBuf(buf, aGarages[i].m_bDoor1IsDummy);
		WriteSaveBuf(buf, aGarages[i].m_bDoor2IsDummy);
		WriteSaveBuf(buf, aGarages[i].m_bRecreateDoorOnNextRefresh);
		WriteSaveBuf(buf, aGarages[i].m_bRotatedDoor);
		WriteSaveBuf(buf, aGarages[i].m_bCameraFollowsPlayer);
		ZeroSaveBuf(buf, 1);
		WriteSaveBuf(buf, aGarages[i].m_fX1);
		WriteSaveBuf(buf, aGarages[i].m_fX2);
		WriteSaveBuf(buf, aGarages[i].m_fY1);
		WriteSaveBuf(buf, aGarages[i].m_fY2);
		WriteSaveBuf(buf, aGarages[i].m_fZ1);
		WriteSaveBuf(buf, aGarages[i].m_fZ2);
		WriteSaveBuf(buf, aGarages[i].m_fDoorPos);
		WriteSaveBuf(buf, aGarages[i].m_fDoorHeight);
		WriteSaveBuf(buf, aGarages[i].m_fDoor1X);
		WriteSaveBuf(buf, aGarages[i].m_fDoor1Y);
		WriteSaveBuf(buf, aGarages[i].m_fDoor2X);
		WriteSaveBuf(buf, aGarages[i].m_fDoor2Y);
		WriteSaveBuf(buf, aGarages[i].m_fDoor1Z);
		WriteSaveBuf(buf, aGarages[i].m_fDoor2Z);
		WriteSaveBuf(buf, aGarages[i].m_nTimeToStartAction);
		WriteSaveBuf(buf, aGarages[i].m_bCollectedCarsState);
		ZeroSaveBuf(buf, 3 + 4 + 4);
		ZeroSaveBuf(buf, sizeof(aGarages[i].m_sStoredCar));
#else
		WriteSaveBuf(buf, aGarages[i]);
#endif
	}
#ifdef FIX_GARAGE_SIZE
	VALIDATESAVEBUF(*size);
#endif
}

static void
LoadCarsInSafeHouses(uint8 *&buf)
{
	for (int i = 0; i < NUM_GARAGE_STORED_CARS; i++) {
		ReadSaveBuf(&CGarages::aCarsInSafeHouse1[i], buf);
		ReadSaveBuf(&CGarages::aCarsInSafeHouse2[i], buf);
		ReadSaveBuf(&CGarages::aCarsInSafeHouse3[i], buf);
	}
}

static bool
LoadFlag(uint8 *&buf)
{
	int32 tempInt;
	ReadSaveBuf(&tempInt, buf);
	return tempInt ? true : false;
}

static void
UpdateDoorOfGarage(CGarage &garage)
{
	if (garage.m_eGarageType == GARAGE_CRUSHER)
		garage.UpdateCrusherAngle();
	else
		garage.UpdateDoorsHeight();
}

static void
LoadCarTypesCollected(uint8 *&buf)
{
	for (int i = 0; i < TOTAL_COLLECTCARS_GARAGES; i++)
		ReadSaveBuf(&CGarages::CarTypesCollected[i], buf);
}

static void
LoadCollectedCounters(uint8 *&buf)
{
	ReadSaveBuf(&CGarages::CarsCollected, buf);
	ReadSaveBuf(&CGarages::BankVansCollected, buf);
	ReadSaveBuf(&CGarages::PoliceCarsCollected, buf);
}

static void
ResetMessageTimesAndCamera(void)
{
	CGarages::MessageEndTime = 0;
	CGarages::bCamShouldBeOutisde = false;
	CGarages::MessageStartTime = 0;
}

void CGarages::Load(uint8* buf, uint32 size)
{
#ifdef FIX_GARAGE_SIZE
	INITSAVEBUF
	assert(size == (6 * sizeof(uint32) + TOTAL_COLLECTCARS_GARAGES * sizeof(*CarTypesCollected) + sizeof(uint32) + 3 * NUM_GARAGE_STORED_CARS * sizeof(CStoredCar) + NUM_GARAGES * sizeof(CGarage)));
#else
	assert(size == 5484);
#endif
	CloseHideOutGaragesBeforeSave();
	ReadSaveBuf(&NumGarages, buf);
	BombsAreFree = LoadFlag(buf);
	RespraysAreFree = LoadFlag(buf);
	LoadCollectedCounters(buf);
	LoadCarTypesCollected(buf);
	ReadSaveBuf(&LastTimeHelpMessage, buf);
	LoadCarsInSafeHouses(buf);
	for (int i = 0; i < NUM_GARAGES; i++) {
#ifdef COMPATIBLE_SAVES
		ReadSaveBuf(&aGarages[i].m_eGarageType, buf);
		ReadSaveBuf(&aGarages[i].m_eGarageState, buf);
		ReadSaveBuf(&aGarages[i].field_2, buf);
		ReadSaveBuf(&aGarages[i].m_bClosingWithoutTargetCar, buf);
		ReadSaveBuf(&aGarages[i].m_bDeactivated, buf);
		ReadSaveBuf(&aGarages[i].m_bResprayHappened, buf);
		SkipSaveBuf(buf, 2);
		ReadSaveBuf(&aGarages[i].m_nTargetModelIndex, buf);
		SkipSaveBuf(buf, 4 + 4);
		ReadSaveBuf(&aGarages[i].m_bDoor1PoolIndex, buf);
		ReadSaveBuf(&aGarages[i].m_bDoor2PoolIndex, buf);
		ReadSaveBuf(&aGarages[i].m_bDoor1IsDummy, buf);
		ReadSaveBuf(&aGarages[i].m_bDoor2IsDummy, buf);
		ReadSaveBuf(&aGarages[i].m_bRecreateDoorOnNextRefresh, buf);
		ReadSaveBuf(&aGarages[i].m_bRotatedDoor, buf);
		ReadSaveBuf(&aGarages[i].m_bCameraFollowsPlayer, buf);
		SkipSaveBuf(buf, 1);
		ReadSaveBuf(&aGarages[i].m_fX1, buf);
		ReadSaveBuf(&aGarages[i].m_fX2, buf);
		ReadSaveBuf(&aGarages[i].m_fY1, buf);
		ReadSaveBuf(&aGarages[i].m_fY2, buf);
		ReadSaveBuf(&aGarages[i].m_fZ1, buf);
		ReadSaveBuf(&aGarages[i].m_fZ2, buf);
		ReadSaveBuf(&aGarages[i].m_fDoorPos, buf);
		ReadSaveBuf(&aGarages[i].m_fDoorHeight, buf);
		ReadSaveBuf(&aGarages[i].m_fDoor1X, buf);
		ReadSaveBuf(&aGarages[i].m_fDoor1Y, buf);
		ReadSaveBuf(&aGarages[i].m_fDoor2X, buf);
		ReadSaveBuf(&aGarages[i].m_fDoor2Y, buf);
		ReadSaveBuf(&aGarages[i].m_fDoor1Z, buf);
		ReadSaveBuf(&aGarages[i].m_fDoor2Z, buf);
		ReadSaveBuf(&aGarages[i].m_nTimeToStartAction, buf);
		ReadSaveBuf(&aGarages[i].m_bCollectedCarsState, buf);
		SkipSaveBuf(buf, 3 + 4 + 4);
		SkipSaveBuf(buf, sizeof(aGarages[i].m_sStoredCar));
#else
		ReadSaveBuf(&aGarages[i], buf);
#endif
		aGarages[i].m_pDoor1 = nil;
		aGarages[i].m_pDoor2 = nil;
		aGarages[i].m_pTarget = nil;
		aGarages[i].field_96 = nil;
		aGarages[i].m_bRecreateDoorOnNextRefresh = true;
		aGarages[i].RefreshDoorPointers(true);
		UpdateDoorOfGarage(aGarages[i]);
	}
#ifdef FIX_GARAGE_SIZE
	VALIDATESAVEBUF(size);
#endif

	ResetMessageTimesAndCamera();
}
