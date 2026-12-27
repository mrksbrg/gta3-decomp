#include "common.h"

#include "Script.h"
#include "CarCtrl.h"
#include "Cranes.h"
#include "SpecialFX.h"
#include "BuildingSwap.h"

void
FindBuildingSwap(CBuilding *pBuilding, int &i, bool &found)
{
	while (i < MAX_NUM_BUILDING_SWAPS && !found) {
		if (CTheScripts::BuildingSwapArray[i].m_pBuilding == pBuilding)
			found = true;
		else
			i++;
	}
}

void
ChangeBuildingSwap(tBuildingSwap &swap, int32 new_model)
{
	if (swap.m_nOldModel == new_model) {
		swap.m_pBuilding = nil;
		swap.m_nOldModel = swap.m_nNewModel = -1;
	}
	else {
		swap.m_nNewModel = new_model;
	}
}
