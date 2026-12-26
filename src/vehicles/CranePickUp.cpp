#include "common.h"
#include "Cranes.h"
#include "Camera.h"
#include "DMAudio.h"
#include "Garages.h"
#include "General.h"
#include "Entity.h"
#include "ModelIndices.h"
#include "Replay.h"
#include "Object.h"
#include "World.h"
#include "SaveBuf.h"

#define CAR_MOVING_SPEED_THRESHOLD (0.01f)
#define MESSAGE_SHOW_DURATION (4000)

static bool
IsMoving(CVehicle *pVehicle)
{
	return Abs(pVehicle->GetMoveSpeed().x) >= CAR_MOVING_SPEED_THRESHOLD ||
		Abs(pVehicle->GetMoveSpeed().y) >= CAR_MOVING_SPEED_THRESHOLD ||
		Abs(pVehicle->GetMoveSpeed().z) >= CAR_MOVING_SPEED_THRESHOLD;
}

static bool
IsOutOfUse(CVehicle *pVehicle)
{
	return pVehicle->GetStatus() == STATUS_WRECKED || pVehicle->m_fHealth < 250.0f;
}

static bool
IsNoUsableCar(CVehicle *pVehicle)
{
	return !pVehicle->IsCar() || IsOutOfUse(pVehicle);
}

static bool
IsOutsidePickupArea(CCrane *crane, CVehicle *pVehicle)
{
	return pVehicle->GetPosition().x < crane->m_fPickupX1 || pVehicle->GetPosition().x > crane->m_fPickupX2 ||
		pVehicle->GetPosition().y < crane->m_fPickupY1 || pVehicle->GetPosition().y > crane->m_fPickupY2;
}

static void
ExplainModelRefusal(CCrane *crane, CVehicle *pVehicle)
{
	if (!crane->m_bIsMilitaryCrane)
		CGarages::TriggerMessage("CR_1", -1, MESSAGE_SHOW_DURATION, -1); // Crane cannot lift this vehicle.
	else if (crane->DoesCranePickUpThisCarType(pVehicle->GetModelIndex()))
		CGarages::TriggerMessage("GA_20", -1, MESSAGE_SHOW_DURATION, -1); // We got more of these than we can shift. Sorry man, no deal.
	else
		CGarages::TriggerMessage("GA_19", -1, MESSAGE_SHOW_DURATION, -1); // We're not interested in that model.
}

static void
ExplainRefusal(CCrane *crane, CVehicle *pVehicle)
{
	if (!pVehicle->bCraneMessageDone) {
		pVehicle->bCraneMessageDone = true;
		ExplainModelRefusal(crane, pVehicle);
	}
}

static bool
IsTakenByMilitary(CCrane *crane, CVehicle *pVehicle)
{
	return crane->m_bIsMilitaryCrane && CCranes::DoesMilitaryCraneHaveThisOneAlready(pVehicle->GetModelIndex());
}

static bool
IsCarOfNoUse(CCrane *crane, CVehicle *pVehicle)
{
	return !crane->DoesCranePickUpThisCarType(pVehicle->GetModelIndex()) ||
		IsTakenByMilitary(crane, pVehicle);
}

static void
KeepPickedUpVehicle(CCrane *crane, CVehicle *pVehicle)
{
	crane->m_pVehiclePickedUp = pVehicle;
	pVehicle->RegisterReference((CEntity**)&crane->m_pVehiclePickedUp);
}

static void
PickUpVehicle(CCrane *crane, CVehicle *pVehicle)
{
	KeepPickedUpVehicle(crane, pVehicle);
	crane->m_nCraneState = CCrane::GOING_TOWARDS_TARGET;
}

static bool
IsNotReadyForPickup(CCrane *crane, CVehicle *pVehicle)
{
	return IsOutsidePickupArea(crane, pVehicle) || pVehicle->pDriver || IsMoving(pVehicle) || IsNoUsableCar(pVehicle);
}

static void
PickUpIfUseful(CCrane *crane, CVehicle *pVehicle)
{
	if (IsNotReadyForPickup(crane, pVehicle))
		return;
	if (IsCarOfNoUse(crane, pVehicle)) {
		ExplainRefusal(crane, pVehicle);
	}
	else {
		PickUpVehicle(crane, pVehicle);
	}
}

void CCrane::FindCarInSectorList(CPtrList* pList)
{
	CPtrNode* node;
	for (node = pList->first; node; node = node->next) {
		CVehicle* pVehicle = (CVehicle*)node->item;
		if (pVehicle->m_scanCode == CWorld::GetCurrentScanCode())
			continue;
		pVehicle->m_scanCode = CWorld::GetCurrentScanCode();
		PickUpIfUseful(this, pVehicle);
	}
}

static bool IsWantedByMilitaryCrane(uint32 mi)
{
	return mi == MI_FIRETRUCK ||
		mi == MI_AMBULAN ||
		mi == MI_ENFORCER ||
		mi == MI_FBICAR ||
		mi == MI_RHINO ||
		mi == MI_BARRACKS ||
		mi == MI_POLICE;
}

static bool
IsCarForCrusher(uint32 mi)
{
	return mi != MI_FIRETRUCK &&
		mi != MI_TRASH &&
#ifdef FIX_BUGS
		mi != MI_COACH &&
#else
		mi != MI_BLISTA &&
#endif
		mi != MI_SECURICA &&
		mi != MI_BUS &&
		mi != MI_DODO &&
		mi != MI_RHINO;
}

bool CCrane::DoesCranePickUpThisCarType(uint32 mi)
{
	if (m_bIsCrusher) {
		return IsCarForCrusher(mi);
	}
	if (m_bIsMilitaryCrane) {
		return IsWantedByMilitaryCrane(mi);
	}
	return true;
}

bool CCranes::DoesMilitaryCraneHaveThisOneAlready(uint32 mi)
{
	switch (mi) {
	case MI_FIRETRUCK: return (CarsCollectedMilitaryCrane & 1);
	case MI_AMBULAN: return (CarsCollectedMilitaryCrane & 2);
	case MI_ENFORCER: return (CarsCollectedMilitaryCrane & 4);
	case MI_FBICAR: return (CarsCollectedMilitaryCrane & 8);
	case MI_RHINO: return (CarsCollectedMilitaryCrane & 0x10);
	case MI_BARRACKS: return (CarsCollectedMilitaryCrane & 0x20);
	case MI_POLICE: return (CarsCollectedMilitaryCrane & 0x40);
	default: break;
	}
	return false;
}

void CCranes::RegisterCarForMilitaryCrane(uint32 mi)
{
	switch (mi) {
	case MI_FIRETRUCK: CarsCollectedMilitaryCrane |= 1; break;
	case MI_AMBULAN: CarsCollectedMilitaryCrane |= 2; break;
	case MI_ENFORCER: CarsCollectedMilitaryCrane |= 4; break;
	case MI_FBICAR: CarsCollectedMilitaryCrane |= 8; break;
	case MI_RHINO: CarsCollectedMilitaryCrane |= 0x10; break;
	case MI_BARRACKS: CarsCollectedMilitaryCrane |= 0x20; break;
	case MI_POLICE: CarsCollectedMilitaryCrane |= 0x40; break;
	default: break;
	}
}

bool CCranes::HaveAllCarsBeenCollectedByMilitaryCrane()
{
	return (CarsCollectedMilitaryCrane & 0x7F) == 0x7F;
}
