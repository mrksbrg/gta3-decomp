#include "common.h"

#include "Garages.h"
#include "main.h"

static bool
IsHideOutToClose(int i)
{
	return CGarages::aGarages[i].m_eGarageState != GS_FULLYCLOSED &&
		(CGarages::aGarages[i].m_eGarageType != GARAGE_HIDEOUT_ONE || !CGarages::aGarages[i].IsAnyCarBlockingDoor());
}

static void
CloseHideOutGarage(int i)
{
	if (IsHideOutToClose(i)) {
		CGarages::aGarages[i].m_eGarageState = GS_FULLYCLOSED;
		switch (CGarages::aGarages[i].m_eGarageType) {
		case GARAGE_HIDEOUT_ONE:
			CGarages::aGarages[i].StoreAndRemoveCarsForThisHideout(CGarages::aCarsInSafeHouse1, NUM_GARAGE_STORED_CARS);
			CGarages::aGarages[i].RemoveCarsBlockingDoorNotInside();
			break;
		case GARAGE_HIDEOUT_TWO:
			CGarages::aGarages[i].StoreAndRemoveCarsForThisHideout(CGarages::aCarsInSafeHouse2, NUM_GARAGE_STORED_CARS);
			CGarages::aGarages[i].RemoveCarsBlockingDoorNotInside();
			break;
		case GARAGE_HIDEOUT_THREE:
			CGarages::aGarages[i].StoreAndRemoveCarsForThisHideout(CGarages::aCarsInSafeHouse3, NUM_GARAGE_STORED_CARS);
			CGarages::aGarages[i].RemoveCarsBlockingDoorNotInside();
			break;
		default:
			break;
		}
	}
}

void CGarages::CloseHideOutGaragesBeforeSave()
{
	for (int i = 0; i < NUM_GARAGES; i++) {
		if (aGarages[i].m_eGarageType != GARAGE_HIDEOUT_ONE &&
			aGarages[i].m_eGarageType != GARAGE_HIDEOUT_TWO &&
			aGarages[i].m_eGarageType != GARAGE_HIDEOUT_THREE)
			continue;
		CloseHideOutGarage(i);
		aGarages[i].m_fDoorPos = 0.0f;
		aGarages[i].UpdateDoorsHeight();
	}
}

static bool
IsPointInsideGarage(const CVector &point, int i)
{
	return point.x > CGarages::aGarages[i].m_fX1 && point.x < CGarages::aGarages[i].m_fX2 &&
		point.y > CGarages::aGarages[i].m_fY1 && point.y < CGarages::aGarages[i].m_fY2 &&
		point.z > CGarages::aGarages[i].m_fZ1 && point.z < CGarages::aGarages[i].m_fZ2;
}

bool CGarages::IsPointWithinHideOutGarage(Const CVector& point)
{
	for (int i = 0; i < NUM_GARAGES; i++) {
		switch (aGarages[i].m_eGarageType) {
		case GARAGE_HIDEOUT_ONE:
		case GARAGE_HIDEOUT_TWO:
		case GARAGE_HIDEOUT_THREE:
			if (IsPointInsideGarage(point, i))
				return true;
		default: break;
		}
	}
	return false;
}

bool CGarages::IsPointWithinAnyGarage(Const CVector& point)
{
	for (int i = 0; i < NUM_GARAGES; i++) {
		switch (aGarages[i].m_eGarageType) {
		case GARAGE_NONE:
			continue;
		default:
			if (IsPointInsideGarage(point, i))
				return true;
		}
	}
	return false;
}
