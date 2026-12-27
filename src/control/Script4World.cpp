#include "common.h"

#include "Script.h"
#include "CarCtrl.h"
#include "Cranes.h"
#include "SpecialFX.h"

int32 CTheScripts::GetNewUniqueScriptSphereIndex(int32 index)
{
	if (ScriptSphereArray[index].m_Index >= UINT16_MAX - 1)
		ScriptSphereArray[index].m_Index = 1;
	else
		ScriptSphereArray[index].m_Index++;
	return (uint16)index | ScriptSphereArray[index].m_Index << 16;
}

int32 CTheScripts::GetActualScriptSphereIndex(int32 index)
{
	if (index == -1)
		return -1;
	uint16 check = (uint32)index >> 16;
	uint16 array_idx = index & (0xFFFF);
	script_assert(array_idx < ARRAY_SIZE(ScriptSphereArray));
	if (check != ScriptSphereArray[array_idx].m_Index)
		return -1;
	return array_idx;
}

void CTheScripts::DrawScriptSpheres()
{
	for (int i = 0; i < MAX_NUM_SCRIPT_SPHERES; i++) {
		if (ScriptSphereArray[i].m_bInUse)
			C3dMarkers::PlaceMarkerSet(CMarkerName(ScriptSphereArray[i].m_Id, MARKERTYPE_CYLINDER), ScriptSphereArray[i].m_vecCenter, ScriptSphereArray[i].m_fRadius,
				{ SPHERE_MARKER_R, SPHERE_MARKER_G, SPHERE_MARKER_B, SPHERE_MARKER_A, SPHERE_MARKER_PULSE_PERIOD, SPHERE_MARKER_PULSE_FRACTION, 0 });
	}
}

static void
FindFreeScriptSphere(int16 &i)
{
	for (i = 0; i < MAX_NUM_SCRIPT_SPHERES; i++) {
		if (!CTheScripts::ScriptSphereArray[i].m_bInUse)
			break;
	}
}

int32 CTheScripts::AddScriptSphere(int32 id, CVector pos, float radius)
{
	int16 i = 0;
	FindFreeScriptSphere(i);
#ifdef FIX_BUGS
	if (i == MAX_NUM_SCRIPT_SPHERES)
		return -1;
#endif
	ScriptSphereArray[i].m_bInUse = true;
	ScriptSphereArray[i].m_Id = id;
	ScriptSphereArray[i].m_vecCenter = pos;
	ScriptSphereArray[i].m_fRadius = radius;
	return GetNewUniqueScriptSphereIndex(i);
}

void CTheScripts::RemoveScriptSphere(int32 index)
{
	index = GetActualScriptSphereIndex(index);
	if (index == -1)
		return;
	ScriptSphereArray[index].m_bInUse = false;
	ScriptSphereArray[index].m_Id = 0;
}

static void
StoreBuildingSwap(tBuildingSwap &swap, CBuilding *pBuilding, int32 old_model, int32 new_model)
{
	swap.m_pBuilding = pBuilding;
	swap.m_nNewModel = new_model;
	swap.m_nOldModel = old_model;
}

static void
FindFreeBuildingSwap(int &i, bool &found)
{
	i = 0;
	while (i < MAX_NUM_BUILDING_SWAPS && !found) {
		if (CTheScripts::BuildingSwapArray[i].m_pBuilding == nil)
			found = true;
		else
			i++;
	}
}

static void
FindBuildingSwap(CBuilding *pBuilding, int &i, bool &found)
{
	while (i < MAX_NUM_BUILDING_SWAPS && !found) {
		if (CTheScripts::BuildingSwapArray[i].m_pBuilding == pBuilding)
			found = true;
		else
			i++;
	}
}

static void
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

void CTheScripts::AddToBuildingSwapArray(CBuilding* pBuilding, int32 old_model, int32 new_model)
{
	int i = 0;
	bool found = false;
	FindBuildingSwap(pBuilding, i, found);
	if (found) {
		ChangeBuildingSwap(BuildingSwapArray[i], new_model);
	}
	else {
		FindFreeBuildingSwap(i, found);
		if (found) {
			StoreBuildingSwap(BuildingSwapArray[i], pBuilding, old_model, new_model);
		}
	}
}

static void
AddToFreeInvisibilitySetting(int &i, bool &found, CEntity *pEntity)
{
	i = 0;
	while (i < MAX_NUM_INVISIBILITY_SETTINGS && !found) {
		if (CTheScripts::InvisibilitySettingArray[i] == nil)
			found = true;
		else
			i++;
	}
	if (found)
		CTheScripts::InvisibilitySettingArray[i] = pEntity;
}

static void
FindInvisibilitySetting(int &i, bool &found, CEntity *pEntity)
{
	while (i < MAX_NUM_INVISIBILITY_SETTINGS && !found) {
		if (CTheScripts::InvisibilitySettingArray[i] == pEntity)
			found = true;
		else
			i++;
	}
}

void CTheScripts::AddToInvisibilitySwapArray(CEntity* pEntity, bool remove)
{
	int i = 0;
	bool found = false;
	FindInvisibilitySetting(i, found, pEntity);
	if (found) {
		if (remove)
			InvisibilitySettingArray[i] = nil;
	}
	else if (!remove) {
		AddToFreeInvisibilitySetting(i, found, pEntity);
	}
}

void CTheScripts::UndoBuildingSwaps()
{
	for (int i = 0; i < MAX_NUM_BUILDING_SWAPS; i++) {
		if (BuildingSwapArray[i].m_pBuilding) {
			BuildingSwapArray[i].m_pBuilding->ReplaceWithNewModel(BuildingSwapArray[i].m_nOldModel);
			BuildingSwapArray[i].m_pBuilding = nil;
			BuildingSwapArray[i].m_nOldModel = BuildingSwapArray[i].m_nNewModel = -1;
		}
	}
}

void CTheScripts::UndoEntityInvisibilitySettings()
{
	for (int i = 0; i < MAX_NUM_INVISIBILITY_SETTINGS; i++) {
		if (InvisibilitySettingArray[i]) {
			InvisibilitySettingArray[i]->bIsVisible = true;
			InvisibilitySettingArray[i] = nil;
		}
	}
}
