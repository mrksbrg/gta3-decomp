#include "common.h"

#include "Script.h"
#include "ScriptCommands.h"

#include "CarCtrl.h"
#include "BulletInfo.h"
#include "General.h"
#include "Lines.h"
#include "Messages.h"
#include "Pad.h"
#include "Pools.h"
#include "Population.h"
#include "RpAnimBlend.h"
#include "SaveBuf.h"
#include "Shadows.h"
#include "SpecialFX.h"
#include "World.h"
#include "main.h"

#define SCRIPT_DATA_SIZE sizeof(CTheScripts::OnAMissionFlag) + sizeof(CTheScripts::BaseBriefIdForContact) + sizeof(CTheScripts::OnAMissionForContactFlag) +\
	sizeof(CTheScripts::CollectiveArray) + 4 * sizeof(uint32) * MAX_NUM_BUILDING_SWAPS + 2 * sizeof(uint32) * MAX_NUM_INVISIBILITY_SETTINGS + 5 * sizeof(uint32)

static void
SaveVariableSpace(uint8 *&buf, uint32 varSpace)
{
	WriteSaveBuf(buf, varSpace);
	for (uint32 i = 0; i < varSpace; i++)
		WriteSaveBuf(buf, CTheScripts::ScriptSpace[i]);
}

static void
SaveSizesOfScripts(uint8 *&buf, uint32 runningScripts)
{
	WriteSaveBuf(buf, CTheScripts::bUsingAMultiScriptFile);
	WriteSaveBuf(buf, (uint8)0);
	WriteSaveBuf(buf, (uint16)0);
	WriteSaveBuf(buf, CTheScripts::MainScriptSize);
	WriteSaveBuf(buf, CTheScripts::LargestMissionScriptSize);
	WriteSaveBuf(buf, CTheScripts::NumberOfMissionScripts);
	WriteSaveBuf(buf, (uint16)0);
	WriteSaveBuf(buf, runningScripts);
}

static void
CountRunningScripts(uint32 &runningScripts)
{
	for (CRunningScript* pScript = CTheScripts::pActiveScripts; pScript; pScript = pScript->GetNext())
		runningScripts++;
}

static void
SaveRunningScripts(uint8 *&buf)
{
	for (CRunningScript* pScript = CTheScripts::pActiveScripts; pScript; pScript = pScript->GetNext())
		pScript->Save(buf);
}

static void
FindTypeAndHandle(CEntity *pEntity, uint32 &type, uint32 &handle)
{
	if (!pEntity) {
		type = 0;
		handle = 0;
	} else {
		switch (pEntity->GetType()) {
		case ENTITY_TYPE_BUILDING:
			if (((CBuilding*)pEntity)->GetIsATreadable()) {
				type = 1;
				handle = CPools::GetTreadablePool()->GetJustIndex_NoFreeAssert((CTreadable*)pEntity) + 1;
			} else {
				type = 2;
				handle = CPools::GetBuildingPool()->GetJustIndex_NoFreeAssert((CBuilding*)pEntity) + 1;
			}
			break;
		case ENTITY_TYPE_OBJECT:
			type = 3;
			handle = CPools::GetObjectPool()->GetJustIndex_NoFreeAssert((CObject*)pEntity) + 1;
			break;
		case ENTITY_TYPE_DUMMY:
			type = 4;
			handle = CPools::GetDummyPool()->GetJustIndex_NoFreeAssert((CDummy*)pEntity) + 1;
		default: break;
		}
	}
}

static void
SaveInvisibilitySettings(uint8 *&buf)
{
	for (uint32 i = 0; i < MAX_NUM_INVISIBILITY_SETTINGS; i++) {
		CEntity* pEntity = CTheScripts::InvisibilitySettingArray[i];
		uint32 type = 0, handle = 0;
		FindTypeAndHandle(pEntity, type, handle);
		WriteSaveBuf(buf, type);
		WriteSaveBuf(buf, handle);
	}
}

void CTheScripts::SaveAllScripts(uint8* buf, uint32* size)
{
INITSAVEBUF
	uint32 varSpace = GetSizeOfVariableSpace();
	uint32 runningScripts = 0;
	CountRunningScripts(runningScripts);
	*size = CRunningScript::nSaveStructSize * runningScripts + varSpace + SCRIPT_DATA_SIZE + SAVE_HEADER_SIZE + 3 * sizeof(uint32);
	WriteSaveHeader(buf, 'S', 'C', 'R', '\0', *size - SAVE_HEADER_SIZE);
	SaveVariableSpace(buf, varSpace);
#ifdef CHECK_STRUCT_SIZES
	static_assert(SCRIPT_DATA_SIZE == 968, "CTheScripts::SaveAllScripts");
#endif
	uint32 script_data_size = SCRIPT_DATA_SIZE;
	WriteSaveBuf(buf, script_data_size);
	WriteSaveBuf(buf, OnAMissionFlag);
	for (uint32 i = 0; i < MAX_NUM_CONTACTS; i++) {
		WriteSaveBuf(buf, OnAMissionForContactFlag[i]);
		WriteSaveBuf(buf, BaseBriefIdForContact[i]);
	}
	for (uint32 i = 0; i < MAX_NUM_COLLECTIVES; i++)
		WriteSaveBuf(buf, CollectiveArray[i]);
	WriteSaveBuf(buf, NextFreeCollectiveIndex);
	for (uint32 i = 0; i < MAX_NUM_BUILDING_SWAPS; i++) {
		CBuilding* pBuilding = BuildingSwapArray[i].m_pBuilding;
		uint32 type, handle;
		if (!pBuilding) {
			type = 0;
			handle = 0;
		} else if (pBuilding->GetIsATreadable()) {
			type = 1;
			handle = CPools::GetTreadablePool()->GetJustIndex_NoFreeAssert((CTreadable*)pBuilding) + 1;
		} else {
			type = 2;
			handle = CPools::GetBuildingPool()->GetJustIndex_NoFreeAssert(pBuilding) + 1;
		}
		WriteSaveBuf(buf, type);
		WriteSaveBuf(buf, handle);
		WriteSaveBuf(buf, BuildingSwapArray[i].m_nNewModel);
		WriteSaveBuf(buf, BuildingSwapArray[i].m_nOldModel);
	}
	SaveInvisibilitySettings(buf);
	SaveSizesOfScripts(buf, runningScripts);
	SaveRunningScripts(buf);
VALIDATESAVEBUF(*size)
}

static void
LoadVariableSpace(uint8 *&buf, uint32 varSpace)
{
	for (uint32 i = 0; i < varSpace; i++)
		ReadSaveBuf(&CTheScripts::ScriptSpace[i], buf);
}

static void
LoadRunningScripts(uint8 *&buf)
{
	uint32 runningScripts;
	ReadSaveBuf(&runningScripts, buf);
	for (uint32 i = 0; i < runningScripts; i++)
		CTheScripts::StartNewScript(0)->Load(buf);
}

static void
FindInvisibleEntity(uint32 i, uint32 type, uint32 handle)
{
	switch (type) {
	case 0:
		CTheScripts::InvisibilitySettingArray[i] = nil;
		break;
	case 1:
		CTheScripts::InvisibilitySettingArray[i] = CPools::GetTreadablePool()->GetSlot(handle - 1);
		break;
	case 2:
		CTheScripts::InvisibilitySettingArray[i] = CPools::GetBuildingPool()->GetSlot(handle - 1);
		break;
	case 3:
		CTheScripts::InvisibilitySettingArray[i] = CPools::GetObjectPool()->GetSlot(handle - 1);
		break;
	case 4:
		CTheScripts::InvisibilitySettingArray[i] = CPools::GetDummyPool()->GetSlot(handle - 1);
		break;
	default:
		script_assert(false);
	}
}

static void
FindSwappedBuilding(uint32 i, uint32 type, uint32 handle)
{
	switch (type) {
	case 0:
		CTheScripts::BuildingSwapArray[i].m_pBuilding = nil;
		break;
	case 1:
		CTheScripts::BuildingSwapArray[i].m_pBuilding = CPools::GetTreadablePool()->GetSlot(handle - 1);
		break;
	case 2:
		CTheScripts::BuildingSwapArray[i].m_pBuilding = CPools::GetBuildingPool()->GetSlot(handle - 1);
		break;
	default:
		script_assert(false);
	}
}

static void
LoadInvisibilitySettings(uint8 *&buf)
{
	uint32 type, handle;

	for (uint32 i = 0; i < MAX_NUM_INVISIBILITY_SETTINGS; i++) {
		ReadSaveBuf(&type, buf);
		ReadSaveBuf(&handle, buf);
		FindInvisibleEntity(i, type, handle);
		if (CTheScripts::InvisibilitySettingArray[i])
			CTheScripts::InvisibilitySettingArray[i]->bIsVisible = false;
	}
}

void CTheScripts::LoadAllScripts(uint8* buf, uint32 size)
{
	Init();
INITSAVEBUF
	CheckSaveHeader(buf, 'S', 'C', 'R', '\0', size - SAVE_HEADER_SIZE);
	uint32 varSpace, type, handle;
	uint32 tmp;

	ReadSaveBuf(&varSpace, buf);
	LoadVariableSpace(buf, varSpace);
	ReadSaveBuf(&tmp, buf);
	script_assert(tmp == SCRIPT_DATA_SIZE);
	ReadSaveBuf(&OnAMissionFlag, buf);
	for (uint32 i = 0; i < MAX_NUM_CONTACTS; i++) {
		ReadSaveBuf(&OnAMissionForContactFlag[i], buf);
		ReadSaveBuf(&BaseBriefIdForContact[i], buf);
	}
	for (uint32 i = 0; i < MAX_NUM_COLLECTIVES; i++)
		ReadSaveBuf(&CollectiveArray[i], buf);
	ReadSaveBuf(&NextFreeCollectiveIndex, buf);
	for (uint32 i = 0; i < MAX_NUM_BUILDING_SWAPS; i++) {
		ReadSaveBuf(&type, buf);
		ReadSaveBuf(&handle, buf);
		FindSwappedBuilding(i, type, handle);
		ReadSaveBuf(&BuildingSwapArray[i].m_nNewModel, buf);
		ReadSaveBuf(&BuildingSwapArray[i].m_nOldModel, buf);
		if (BuildingSwapArray[i].m_pBuilding)
			BuildingSwapArray[i].m_pBuilding->ReplaceWithNewModel(BuildingSwapArray[i].m_nNewModel);
	}
	LoadInvisibilitySettings(buf);
	bool tmpBool;
	ReadSaveBuf(&tmpBool, buf);
	script_assert(tmpBool == bUsingAMultiScriptFile);
	SkipSaveBuf(buf, 3);
	ReadSaveBuf(&tmp, buf);
	script_assert(tmp == MainScriptSize);
	ReadSaveBuf(&tmp, buf);
	script_assert(tmp == LargestMissionScriptSize);
	uint16 tmp16;
	ReadSaveBuf(&tmp16, buf);
	script_assert(tmp16 == NumberOfMissionScripts);
	SkipSaveBuf(buf, 2);
	LoadRunningScripts(buf);
VALIDATESAVEBUF(size)
}

#undef SCRIPT_DATA_SIZE
