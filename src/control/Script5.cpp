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

static bool
IsStateBetween(uint16 state, uint16 first, uint16 last)
{
	return state >= first && state <= last;
}

void CRunningScript::UpdateCompareFlag(bool flag)
{
	if (m_bNotFlag)
		flag = !flag;
	if (m_nAndOrState == ANDOR_NONE) {
		m_bCondResult = flag;
		return;
	}
	if (IsStateBetween(m_nAndOrState, ANDS_1, ANDS_8)) {
		m_bCondResult &= flag;
		if (m_nAndOrState == ANDS_1) {
			m_nAndOrState = ANDOR_NONE;
			return;
		}
	}
	else if (IsStateBetween(m_nAndOrState, ORS_1, ORS_8)) {
		m_bCondResult |= flag;
		if (m_nAndOrState == ORS_1) {
			m_nAndOrState = ANDOR_NONE;
			return;
		}
	}
	else {
		return;
	}
	m_nAndOrState--;
}

static void
AddMessageOfContact(int16 contact, int16 &messageId, bool &found)
{
	int contactFlagOffset = CTheScripts::OnAMissionForContactFlag[contact];
	if (contactFlagOffset && CTheScripts::ScriptSpace[contactFlagOffset] == 1) {
		messageId += CTheScripts::BaseBriefIdForContact[contact];
		found = true;
	}
}

static bool
IsRestarting(CPlayerInfo* pPlayer)
{
	return pPlayer->IsRestartingAfterDeath() || pPlayer->IsRestartingAfterArrest();
}

static void
ChooseFirstMessage(CPlayerInfo *pPlayer, int16 &messageId)
{
	if (pPlayer->IsRestartingAfterDeath())
		messageId = 0;
	else if (pPlayer->IsRestartingAfterArrest())
		messageId = 5;
	else
		messageId = 10;
}

static bool
CanMissionGoOn(CPlayerInfo* pPlayer)
{
	return !IsRestarting(pPlayer) && !CTheScripts::UpsideDownCars.AreAnyCarsUpsideDown();
}

static void
AddMessageOfMissionContact(int16 &messageId, bool &found)
{
	for (int16 contact = 0; !found && contact < MAX_NUM_CONTACTS; contact++) {
		AddMessageOfContact(contact, messageId, found);
	}
}

void CRunningScript::DoDeatharrestCheck()
{
	if (!m_bDeatharrestEnabled)
		return;
	if (!CTheScripts::IsPlayerOnAMission())
		return;
	CPlayerInfo* pPlayer = &CWorld::Players[CWorld::PlayerInFocus];
	if (CanMissionGoOn(pPlayer))
		return;
#ifdef MISSION_REPLAY
	if (AllowMissionReplay != MISSION_RETRY_STAGE_NORMAL)
		return;
	if (CanAllowMissionReplay())
		AllowMissionReplay = MISSION_RETRY_STAGE_WAIT_FOR_SCRIPT_TO_TERMINATE;
#endif
	script_assert(m_nStackPointer > 0);
	while (m_nStackPointer > 1)
		--m_nStackPointer;
	m_nIp = m_anStack[--m_nStackPointer];
	int16 messageId;
	ChooseFirstMessage(pPlayer, messageId);
	messageId += CGeneral::GetRandomNumberInRange(0, 5);
	bool found = false;
	AddMessageOfMissionContact(messageId, found);
	if (!found)
		messageId = 8001;
	char tmp[16];
	sprintf(tmp, "%d", messageId);
	CMessages::ClearSmallMessagesOnly();
	wchar* text = TheText.Get(tmp);
	// ...and do nothing about it
	*(int32*)&CTheScripts::ScriptSpace[CTheScripts::OnAMissionFlag] = 0;
	m_bDeatharrestExecuted = true;
	m_nWakeTime = 0;
}

int16 CRunningScript::GetPadState(uint16 pad, uint16 button)
{
	CPad* pPad = CPad::GetPad(pad);
	switch (button) {
	case 0: return pPad->NewState.LeftStickX;
	case 1: return pPad->NewState.LeftStickY;
	case 2: return pPad->NewState.RightStickX;
	case 3: return pPad->NewState.RightStickY;
	case 4: return pPad->NewState.LeftShoulder1;
	case 5: return pPad->NewState.LeftShoulder2;
	case 6: return pPad->NewState.RightShoulder1;
	case 7: return pPad->NewState.RightShoulder2;
	case 8: return pPad->NewState.DPadUp;
	case 9: return pPad->NewState.DPadDown;
	case 10: return pPad->NewState.DPadLeft;
	case 11: return pPad->NewState.DPadRight;
	case 12: return pPad->NewState.Start;
	case 13: return pPad->NewState.Select;
	case 14: return pPad->NewState.Square;
	case 15: return pPad->NewState.Triangle;
	case 16: return pPad->NewState.Cross;
	case 17: return pPad->NewState.Circle;
	case 18: return pPad->NewState.LeftShock;
	case 19: return pPad->NewState.RightShock;
	default: break;
	}
	return 0;
}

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
SaveInvisibilitySettings(uint8 *&buf)
{
	for (uint32 i = 0; i < MAX_NUM_INVISIBILITY_SETTINGS; i++) {
		CEntity* pEntity = CTheScripts::InvisibilitySettingArray[i];
		uint32 type, handle;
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

#ifdef COMPATIBLE_SAVES
static void
SaveScriptName(CRunningScript *script, uint8 *&buf)
{
	ZeroSaveBuf(buf, 8);
	for (int i = 0; i < 8; i++)
		WriteSaveBuf(buf, script->m_abScriptName[i]);
}
#endif

#ifdef COMPATIBLE_SAVES
static void
SaveScriptStack(CRunningScript *script, uint8 *&buf)
{
	for (int i = 0; i < MAX_STACK_DEPTH; i++)
		WriteSaveBuf(buf, script->m_anStack[i]);
	WriteSaveBuf(buf, script->m_nStackPointer);
	ZeroSaveBuf(buf, 2);
}
#endif

#ifdef COMPATIBLE_SAVES
static void
SaveScriptVariables(CRunningScript *script, uint8 *&buf)
{
	for (int i = 0; i < NUM_LOCAL_VARS + NUM_TIMERS; i++)
		WriteSaveBuf(buf, script->m_anLocalVariables[i]);
}
#endif

#ifdef COMPATIBLE_SAVES
static void
SaveScriptFlags(CRunningScript *script, uint8 *&buf)
{
	WriteSaveBuf(buf, script->m_bNotFlag);
	WriteSaveBuf(buf, script->m_bDeatharrestEnabled);
	WriteSaveBuf(buf, script->m_bDeatharrestExecuted);
	WriteSaveBuf(buf, script->m_bMissionFlag);
	ZeroSaveBuf(buf, 2);
}
#endif

void CRunningScript::Save(uint8*& buf)
{
#ifdef COMPATIBLE_SAVES
	SaveScriptName(this, buf);
	WriteSaveBuf(buf, m_nIp);
#ifdef CHECK_STRUCT_SIZES
	static_assert(MAX_STACK_DEPTH == 6, "Compatibility loss: MAX_STACK_DEPTH != 6");
#endif
	SaveScriptStack(this, buf);
#ifdef CHECK_STRUCT_SIZES
	static_assert(NUM_LOCAL_VARS + NUM_TIMERS == 18, "Compatibility loss: NUM_LOCAL_VARS + NUM_TIMERS != 18");
#endif
	SaveScriptVariables(this, buf);
	WriteSaveBuf(buf, m_bCondResult);
	WriteSaveBuf(buf, m_bIsMissionScript);
	WriteSaveBuf(buf, m_bSkipWakeTime);
	ZeroSaveBuf(buf, 1);
	WriteSaveBuf(buf, m_nWakeTime);
	WriteSaveBuf(buf, m_nAndOrState);
	SaveScriptFlags(this, buf);
#else
	WriteSaveBuf(buf, *this);
#endif
}

#ifdef COMPATIBLE_SAVES
static void
LoadScriptName(CRunningScript *script, uint8 *&buf)
{
	SkipSaveBuf(buf, 8);
	for (int i = 0; i < 8; i++)
		ReadSaveBuf(&script->m_abScriptName[i], buf);
}
#endif

#ifdef COMPATIBLE_SAVES
static void
LoadScriptStack(CRunningScript *script, uint8 *&buf)
{
	for (int i = 0; i < MAX_STACK_DEPTH; i++)
		ReadSaveBuf(&script->m_anStack[i], buf);
	ReadSaveBuf(&script->m_nStackPointer, buf);
	SkipSaveBuf(buf, 2);
}
#endif

#ifdef COMPATIBLE_SAVES
static void
LoadScriptVariables(CRunningScript *script, uint8 *&buf)
{
	for (int i = 0; i < NUM_LOCAL_VARS + NUM_TIMERS; i++)
		ReadSaveBuf(&script->m_anLocalVariables[i], buf);
}
#endif

#ifdef COMPATIBLE_SAVES
static void
LoadScriptFlags(CRunningScript *script, uint8 *&buf)
{
	ReadSaveBuf(&script->m_bNotFlag, buf);
	ReadSaveBuf(&script->m_bDeatharrestEnabled, buf);
	ReadSaveBuf(&script->m_bDeatharrestExecuted, buf);
	ReadSaveBuf(&script->m_bMissionFlag, buf);
	SkipSaveBuf(buf, 2);
}
#endif

void CRunningScript::Load(uint8*& buf)
{
#ifdef COMPATIBLE_SAVES
	LoadScriptName(this, buf);
	ReadSaveBuf(&m_nIp, buf);
#ifdef CHECK_STRUCT_SIZES
	static_assert(MAX_STACK_DEPTH == 6, "Compatibility loss: MAX_STACK_DEPTH != 6");
#endif
	LoadScriptStack(this, buf);
#ifdef CHECK_STRUCT_SIZES
	static_assert(NUM_LOCAL_VARS + NUM_TIMERS == 18, "Compatibility loss: NUM_LOCAL_VARS + NUM_TIMERS != 18");
#endif
	LoadScriptVariables(this, buf);
	ReadSaveBuf(&m_bCondResult, buf);
	ReadSaveBuf(&m_bIsMissionScript, buf);
	ReadSaveBuf(&m_bSkipWakeTime, buf);
	SkipSaveBuf(buf, 1);
	ReadSaveBuf(&m_nWakeTime, buf);
	ReadSaveBuf(&m_nAndOrState, buf);
	LoadScriptFlags(this, buf);
#else
	CRunningScript* n = next;
	CRunningScript* p = prev;
	ReadSaveBuf(this, buf);
	next = n;
	prev = p;
#endif
}

static void
RemoveOccupants(CVehicle *pVehicle)
{
	if (pVehicle->pDriver) {
		CPopulation::RemovePed(pVehicle->pDriver);
		pVehicle->pDriver = nil;
	}
	for (int i = 0; i < pVehicle->m_nNumMaxPassengers; i++) {
		if (pVehicle->pPassengers[i]) {
			CPopulation::RemovePed(pVehicle->pPassengers[i]);
			pVehicle->pPassengers[i] = 0;
			pVehicle->m_nNumPassengers--;
		}
	}
}

static void
DeleteEntityInTheWay(CEntity *pFound)
{
	switch (pFound->GetType()) {
	case ENTITY_TYPE_VEHICLE:
	{
		printf("Will try to delete a vehicle where a mission entity should be\n");
		CVehicle* pVehicle = (CVehicle*)pFound;
		if (pVehicle->bIsLocked || !pVehicle->CanBeDeleted())
			break;
		RemoveOccupants(pVehicle);
		CCarCtrl::RemoveFromInterestingVehicleList(pVehicle);
		CWorld::Remove(pVehicle);
		delete pVehicle;
		break;
	}
	case ENTITY_TYPE_PED:
	{
		CPed* pPed = (CPed*)pFound;
		if (pPed->IsPlayer() || !pPed->CanBeDeleted())
			break;
		CPopulation::RemovePed(pPed);
		printf("Deleted a ped where a mission entity should be\n");
		break;
	}
	default: break;
	}
}

static bool
IsPedInVehicle(CEntity *pEntity)
{
	return pEntity->IsPed() && ((CPed*)pEntity)->bInVehicle;
}

static int
CountCollisions(CEntity *pEntity, CEntity *pFound, CColPoint *aTempColPoints)
{
	if (pEntity->GetColModel()->numLines <= 0)
		return CCollision::ProcessColModels(pEntity->GetMatrix(), *pEntity->GetColModel(),
			pFound->GetMatrix(), *pFound->GetColModel(), aTempColPoints, nil, nil);
	float lines[4];
	lines[0] = lines[1] = lines[2] = lines[3] = 1.0f;
	CColPoint tmp[4];
	return CCollision::ProcessColModels(pEntity->GetMatrix(), *pEntity->GetColModel(),
		pFound->GetMatrix(), *pFound->GetColModel(), aTempColPoints,tmp, lines);
}

static bool
IsLeftOut(CEntity **aEntities, uint16 i, CEntity *pEntity)
{
	return aEntities[i] == pEntity || !aEntities[i];
}

static void
LeaveOutPedsInVehicles(int16 entities, CEntity **aEntities, CEntity *pEntity)
{
	for (uint16 i = 0; i < entities; i++) {
		if (aEntities[i] != pEntity && IsPedInVehicle(aEntities[i]))
			aEntities[i] = nil;
	}
}

void CTheScripts::ClearSpaceForMissionEntity(const CVector& pos, CEntity* pEntity)
{
	static CColPoint aTempColPoints[MAX_COLLISION_POINTS];
	int16 entities = 0;
	CEntity* aEntities[16];
	CWorld::FindObjectsKindaColliding(pos, pEntity->GetBoundRadius(), false, &entities, 16, aEntities, false, true, true, false, false);
	if (entities <= 0)
		return;
	LeaveOutPedsInVehicles(entities, aEntities, pEntity);
	for (uint16 i = 0; i < entities; i++) {
		if (IsLeftOut(aEntities, i, pEntity))
			continue;
		CEntity* pFound = aEntities[i];
		int cols;
		cols = CountCollisions(pEntity, pFound, aTempColPoints);
		if (cols <= 0)
			continue;
		DeleteEntityInTheWay(pFound);
	}
}

bool CTheScripts::IsPedStopped(CPed* pPed)
{
	if (pPed->bInVehicle)
		return IsVehicleStopped(pPed->m_pMyVehicle);
	return pPed->m_nMoveState == PEDMOVE_NONE || pPed->m_nMoveState == PEDMOVE_STILL;
}

static bool
IsPedStoppingOrJumping(CPed *pPed)
{
	return RpAnimBlendClumpGetAssociation(pPed->GetClump(), ANIM_STD_RUNSTOP1) ||
		RpAnimBlendClumpGetAssociation(pPed->GetClump(), ANIM_STD_RUNSTOP2) ||
		RpAnimBlendClumpGetAssociation(pPed->GetClump(), ANIM_STD_JUMP_LAUNCH) ||
		RpAnimBlendClumpGetAssociation(pPed->GetClump(), ANIM_STD_JUMP_GLIDE);
}

bool CTheScripts::IsPlayerStopped(CPlayerInfo* pPlayer)
{
	CPed* pPed = pPlayer->m_pPed;
	if (pPed->bInVehicle)
		return IsVehicleStopped(pPed->m_pMyVehicle);
	if (IsPedStoppingOrJumping(pPed))
		return false;
	return pPed->m_nMoveState == PEDMOVE_NONE || pPed->m_nMoveState == PEDMOVE_STILL;
}

bool CTheScripts::IsVehicleStopped(CVehicle* pVehicle)
{
	return 0.01f * CTimer::GetTimeStep() >= pVehicle->m_fDistanceTravelled;
}

static void
SendPedInCarOnTheirWay(CPed *pPed)
{
	if (!pPed->bInVehicle)
		return;
	if (pPed->m_pMyVehicle->pDriver == pPed) {
		if (pPed->m_pMyVehicle->m_vehType == VEHICLE_TYPE_CAR) {
			CCarCtrl::JoinCarWithRoadSystem(pPed->m_pMyVehicle);
			pPed->m_pMyVehicle->AutoPilot.m_nCarMission = MISSION_CRUISE;
		}
	}
	else if (pPed->m_pMyVehicle->m_vehType == VEHICLE_TYPE_CAR) {
		pPed->SetObjective(OBJECTIVE_LEAVE_CAR, pPed->m_pMyVehicle);
		pPed->bWanderPathAfterExitingCar = true;
	}
}

void CTheScripts::CleanUpThisPed(CPed* pPed)
{
	if (!pPed)
		return;
	if (pPed->CharCreatedBy != MISSION_CHAR)
		return;
	pPed->CharCreatedBy = RANDOM_CHAR;
	if (pPed->m_nPedType == PEDTYPE_PROSTITUTE)
		pPed->m_objectiveTimer = CTimer::GetTimeInMilliseconds() + 30000;
	SendPedInCarOnTheirWay(pPed);
	bool flees = false;
	PedState state;
	eMoveState ms;
	if (pPed->m_nPedState == PED_FLEE_ENTITY || pPed->m_nPedState == PED_FLEE_POS) {
		ms = pPed->m_nMoveState;
		state = pPed->m_nPedState;
		flees = true;
	}
	pPed->ClearObjective();
	pPed->bRespondsToThreats = true;
	pPed->bScriptObjectiveCompleted = false;
	pPed->ClearLeader();
	if (pPed->IsPedInControl())
		pPed->SetWanderPath(CGeneral::GetRandomNumber() & 7);
	if (flees) {
		pPed->SetPedState(state);
		pPed->SetMoveState(ms);
	}
	--CPopulation::ms_nTotalMissionPeds;
}

void CTheScripts::CleanUpThisVehicle(CVehicle* pVehicle)
{
	if (!pVehicle)
		return;
	if (pVehicle->VehicleCreatedBy != MISSION_VEHICLE)
		return;
	pVehicle->bIsLocked = false;
	CCarCtrl::RemoveFromInterestingVehicleList(pVehicle);
	pVehicle->VehicleCreatedBy = RANDOM_VEHICLE;
	++CCarCtrl::NumRandomCars;
	--CCarCtrl::NumMissionCars;
}

void CTheScripts::CleanUpThisObject(CObject* pObject)
{
	if (!pObject)
		return;
	if (pObject->ObjectCreatedBy != MISSION_OBJECT)
		return;
	pObject->ObjectCreatedBy = TEMP_OBJECT;
	pObject->m_nEndOfLifeTime = CTimer::GetTimeInMilliseconds() + 20000;
	pObject->m_nRefModelIndex = -1;
	pObject->bUseVehicleColours = false;
	++CObject::nNoTempObjects;
}

void CTheScripts::ReadObjectNamesFromScript()
{
	int32 varSpace = GetSizeOfVariableSpace();
	uint32 ip = varSpace + 8;
	NumberOfUsedObjects = Read2BytesFromScript(&ip);
	ip += 2;
	for (uint16 i = 0; i < NumberOfUsedObjects; i++) {
		for (int j = 0; j < USED_OBJECT_NAME_LENGTH; j++)
			UsedObjectArray[i].name[j] = ScriptSpace[ip++];
		UsedObjectArray[i].index = 0;
	}
}

static void
SetIndexIfNamed(char *name, int i, bool &found, int j)
{
	if (strcmp(name, CTheScripts::UsedObjectArray[i].name) == 0) {
		found = true;
		CTheScripts::UsedObjectArray[i].index = j;
	}
}

static void
CompareNameOfModel(char *name, int i, bool &found, int j)
{
	CBaseModelInfo* pModel = CModelInfo::GetModelInfo(j);
	if (!pModel)
		return;
	strcpy(name, pModel->GetModelName());
#ifdef FIX_BUGS
	for (int k = 0; k < USED_OBJECT_NAME_LENGTH && name[k]; k++)
#else
	for (int k = 0; k < USED_OBJECT_NAME_LENGTH; k++)
#endif
		name[k] = toupper(name[k]);
	SetIndexIfNamed(name, i, found, j);
}

void CTheScripts::UpdateObjectIndices()
{
	char name[USED_OBJECT_NAME_LENGTH];
	char error[112];
	for (int i = 1; i < NumberOfUsedObjects; i++) {
		bool found = false;
		for (int j = 0; j < MODELINFOSIZE && !found; j++) {
			CompareNameOfModel(name, i, found, j);
		}
		if (!found) {
			sprintf(error, "CTheScripts::UpdateObjectIndices - Couldn't find %s", UsedObjectArray[i].name);
			debug("%s\n", error);
		}
	}
}

void CTheScripts::ReadMultiScriptFileOffsetsFromScript()
{
	int32 varSpace = GetSizeOfVariableSpace();
	uint32 ip = varSpace + 3;
	int32 objectSize = Read4BytesFromScript(&ip);
	ip = objectSize + 8;
	MainScriptSize = Read4BytesFromScript(&ip);
	LargestMissionScriptSize = Read4BytesFromScript(&ip);
	NumberOfMissionScripts = Read2BytesFromScript(&ip);
	ip += 2;
	for (int i = 0; i < NumberOfMissionScripts; i++) {
		MultiScriptArray[i] = Read4BytesFromScript(&ip);
	}
}
