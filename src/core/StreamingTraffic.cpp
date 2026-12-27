#include "common.h"

#include "General.h"
#include "Pad.h"
#include "Hud.h"
#include "Text.h"
#include "Clock.h"
#include "Renderer.h"
#include "ModelInfo.h"
#include "TxdStore.h"
#include "ModelIndices.h"
#include "Pools.h"
#include "Wanted.h"
#include "Directory.h"
#include "RwHelper.h"
#include "World.h"
#include "Entity.h"
#include "FileMgr.h"
#include "FileLoader.h"
#include "Zones.h"
#include "ZoneCull.h"
#include "Radar.h"
#include "Camera.h"
#include "Record.h"
#include "CarCtrl.h"
#include "Population.h"
#include "Gangs.h"
#include "CutsceneMgr.h"
#include "CdStream.h"
#include "Streaming.h"
#ifdef FIX_BUGS
#include "Replay.h"
#endif
#include "main.h"
#include "Frontend.h"
#include "Font.h"
#include "MemoryMgr.h"
#include "MemoryHeap.h"

extern int32 desiredNumVehiclesLoaded;

static bool
CanRemoveVehicle(int id)
{
	return id != -1 &&
		(CStreaming::ms_aInfoForModel[id].m_flags & STREAMFLAGS_CANT_REMOVE) == 0 && CModelInfo::GetModelInfo(id)->GetNumRefs() == 0 &&
		CStreaming::ms_aInfoForModel[id].m_loadState == STREAMSTATE_LOADED;
}

bool
CStreaming::RemoveLoadedVehicle(void)
{
	int i, id;

	for(i = 0; i < MAXVEHICLESLOADED; i++){
		ms_lastVehicleDeleted++;
		if(ms_lastVehicleDeleted == MAXVEHICLESLOADED)
			ms_lastVehicleDeleted = 0;
		id = ms_vehiclesLoaded[ms_lastVehicleDeleted];
		if(CanRemoveVehicle(id))
			goto found;
	}
	return false;
found:
	RemoveModel(ms_vehiclesLoaded[ms_lastVehicleDeleted]);
	ms_numVehiclesLoaded--;
	ms_vehiclesLoaded[ms_lastVehicleDeleted] = -1;
	return true;
}

int32
CStreaming::GetAvailableVehicleSlot(void)
{
	int i;
	for(i = 0; i < MAXVEHICLESLOADED; i++)
		if(ms_vehiclesLoaded[i] == -1)
			return i;
	return -1;
}

static bool
IsVehicleUnused(int id)
{
	return id != -1 &&
		(CStreaming::ms_aInfoForModel[id].m_flags & STREAMFLAGS_CANT_REMOVE) == 0 && CModelInfo::GetModelInfo(id)->GetNumRefs() == 0;
}

static void
GoToNextVehicleSlot(void)
{
	CStreaming::ms_lastVehicleDeleted++;
	if(CStreaming::ms_lastVehicleDeleted == MAXVEHICLESLOADED)
		CStreaming::ms_lastVehicleDeleted = 0;
}

static int
FindFreeVehicleSlot(void)
{
	int i;
	for(i = 0; i < MAXVEHICLESLOADED; i++){
		if(CStreaming::ms_vehiclesLoaded[CStreaming::ms_lastVehicleDeleted] == -1)
			break;
		GoToNextVehicleSlot();
	}
	return i;
}

static int
FindVehicleToRemove(void)
{
	for(int i = 0; i < MAXVEHICLESLOADED; i++){
		int id = CStreaming::ms_vehiclesLoaded[CStreaming::ms_lastVehicleDeleted];
		if(IsVehicleUnused(id))
			return id;
		GoToNextVehicleSlot();
	}
	return -1;
}

static bool
MakeRoomForVehicle(void)
{
	// find vehicle we can remove
	int id = FindVehicleToRemove();
	if(id == -1){
		// didn't find anything, try a free slot
		id = CStreaming::GetAvailableVehicleSlot();
		if(id == -1)
			return false;
		CStreaming::ms_lastVehicleDeleted = id;
		// this is more than we wanted actually
		CStreaming::ms_numVehiclesLoaded++;
	}else
		CStreaming::RemoveModel(id);
	return true;
}

bool
CStreaming::AddToLoadedVehiclesList(int32 modelId)
{
	int i;

	if(ms_numVehiclesLoaded < desiredNumVehiclesLoaded){
		// still room for vehicles
		i = FindFreeVehicleSlot();
		assert(ms_vehiclesLoaded[ms_lastVehicleDeleted] == -1);
		ms_numVehiclesLoaded++;
	}else if(!MakeRoomForVehicle())
		return false;	// still no luck

	ms_vehiclesLoaded[ms_lastVehicleDeleted++] = modelId;
	if(ms_lastVehicleDeleted == MAXVEHICLESLOADED)
		ms_lastVehicleDeleted = 0;
	return true;
}

void
CStreaming::LoadInitialPeds(void)
{
	RequestModel(MI_COP, STREAMFLAGS_DONT_REMOVE);
	RequestModel(MI_MALE01, STREAMFLAGS_DONT_REMOVE);
	RequestModel(MI_TAXI_D, STREAMFLAGS_DONT_REMOVE);
}

void
CStreaming::LoadInitialVehicles(void)
{
	int id;

	ms_numVehiclesLoaded = 0;
	ms_lastVehicleDeleted = 0;

	if(CModelInfo::GetModelInfo("taxi", &id))
		RequestModel(id, STREAMFLAGS_DONT_REMOVE);
	if(CModelInfo::GetModelInfo("police", &id))
		RequestModel(id, STREAMFLAGS_DONT_REMOVE);
}

static void
StreamCarWithPeds(bool required, int32 car, int32 ped)
{
	if(required){
		CStreaming::RequestModel(car, STREAMFLAGS_DONT_REMOVE);
		CStreaming::RequestModel(ped, STREAMFLAGS_DONT_REMOVE);
	}else{
		CStreaming::SetModelIsDeletable(car);
		if(!CStreaming::HasModelLoaded(car))
			CStreaming::SetModelIsDeletable(ped);
	}
}

static void
StreamSwat(void)
{
	StreamCarWithPeds(FindPlayerPed()->m_pWanted->AreSwatRequired(), MI_ENFORCER, MI_SWAT);
}

static void
StreamFbi(void)
{
	StreamCarWithPeds(FindPlayerPed()->m_pWanted->AreFbiRequired(), MI_FBICAR, MI_FBI);
}

static void
StreamArmy(void)
{
	if(FindPlayerPed()->m_pWanted->AreArmyRequired()){
		CStreaming::RequestModel(MI_RHINO, STREAMFLAGS_DONT_REMOVE);
		CStreaming::RequestModel(MI_BARRACKS, STREAMFLAGS_DONT_REMOVE);
		CStreaming::RequestModel(MI_ARMY, STREAMFLAGS_DONT_REMOVE);
	}else{
		CStreaming::SetModelIsDeletable(MI_RHINO);
		CStreaming::SetModelIsDeletable(MI_BARRACKS);
		if(!CStreaming::HasModelLoaded(MI_RHINO) && !CStreaming::HasModelLoaded(MI_BARRACKS))
			CStreaming::SetModelIsDeletable(MI_ARMY);
	}
}

static void
StreamLawEnforcement(void)
{
	StreamSwat();

	StreamFbi();

	StreamArmy();
}

static void
RequestAnotherCar(int &modelQualityClass, int &timeBeforeNextLoad)
{
	int i, model;

	for(i = 1; i <= 10; i++){
		model =  CCarCtrl::ChooseCarModel(modelQualityClass);
		modelQualityClass++;
		if(modelQualityClass >= CCarCtrl::TOTAL_CUSTOM_CLASSES)
			modelQualityClass = 0;

		// check if we want to load this model
		if(CStreaming::ms_aInfoForModel[model].m_loadState == STREAMSTATE_NOTLOADED &&
		   ((CVehicleModelInfo*)CModelInfo::GetModelInfo(model))->m_level & (1 << (CGame::currLevel-1)))
			break;
	}

	if(i <= 10){
		CStreaming::RequestModel(model, STREAMFLAGS_DEPENDENCY);
		timeBeforeNextLoad = 500;
	}
}

static bool
IsReplayRunning(void)
{
	return CRecordDataForGame::IsRecording() ||
		CRecordDataForGame::IsPlayingBack()
#ifdef FIX_BUGS
		|| CReplay::IsPlayingBack()
#endif
		;
}

void
CStreaming::StreamVehiclesAndPeds(void)
{
	static int timeBeforeNextLoad = 0;
	static int modelQualityClass = 0;

	if(IsReplayRunning())
		return;

	StreamLawEnforcement();

	if(FindPlayerPed()->m_pWanted->NumOfHelisRequired() > 0)
		RequestModel(MI_CHOPPER, STREAMFLAGS_DONT_REMOVE);
	else
		SetModelIsDeletable(MI_CHOPPER);

	if(timeBeforeNextLoad >= 0)
		timeBeforeNextLoad--;
	else if(ms_numVehiclesLoaded <= desiredNumVehiclesLoaded){
		RequestAnotherCar(modelQualityClass, timeBeforeNextLoad);
	}
}

static void
ReleasePedOfGroup(int i)
{
	if(CPopulation::ms_pPedGroups[CStreaming::ms_currentPedGrp].models[i] != -1){
		CStreaming::SetModelIsDeletable(CPopulation::ms_pPedGroups[CStreaming::ms_currentPedGrp].models[i]);
		CStreaming::SetModelTxdIsDeletable(CPopulation::ms_pPedGroups[CStreaming::ms_currentPedGrp].models[i]);
	}
}

static void
RequestPedOfGroup(int i)
{
	if(CPopulation::ms_pPedGroups[CStreaming::ms_currentPedGrp].models[i] != -1)
		CStreaming::RequestModel(CPopulation::ms_pPedGroups[CStreaming::ms_currentPedGrp].models[i], STREAMFLAGS_DONT_REMOVE);
}

static void
StreamGangPeds(int i, uint16 gangsToLoad, uint16 bit)
{
	if(gangsToLoad & bit && (CStreaming::ms_loadedGangs & bit) == 0){
		CStreaming::RequestModel(MI_GANG01 + i*2, STREAMFLAGS_DONT_REMOVE);
		CStreaming::RequestModel(MI_GANG01 + i*2 + 1, STREAMFLAGS_DONT_REMOVE);
		CStreaming::ms_loadedGangs |= bit;
	}else if((gangsToLoad & bit) == 0 && CStreaming::ms_loadedGangs & bit){
		CStreaming::SetModelIsDeletable(MI_GANG01 + i*2);
		CStreaming::SetModelIsDeletable(MI_GANG01 + i*2 + 1);
		CStreaming::SetModelTxdIsDeletable(MI_GANG01 + i*2);
		CStreaming::SetModelTxdIsDeletable(MI_GANG01 + i*2 + 1);
		CStreaming::ms_loadedGangs &= ~bit;
	}
}

static void
StreamGangCar(int i, uint16 gangCarsToLoad, uint16 bit)
{
	if(gangCarsToLoad & bit && (CStreaming::ms_loadedGangCars & bit) == 0){
		CStreaming::RequestModel(CGangs::GetGangInfo(i)->m_nVehicleMI, STREAMFLAGS_DONT_REMOVE);
	}else if((gangCarsToLoad & bit) == 0 && CStreaming::ms_loadedGangCars & bit){
		CStreaming::SetModelIsDeletable(CGangs::GetGangInfo(i)->m_nVehicleMI);
		CStreaming::SetModelTxdIsDeletable(CGangs::GetGangInfo(i)->m_nVehicleMI);
	}
}

static bool
AreGangsLoaded(uint16 gangCarsToLoad, uint16 gangsToLoad)
{
	return gangsToLoad == CStreaming::ms_loadedGangs && gangCarsToLoad == CStreaming::ms_loadedGangCars;
}

static void
AddGangIf(bool isWanted, int i, uint16 &gangs)
{
	if(isWanted) gangs |= 1<<i;
}

static void
ChooseGangsOfZone(const CZoneInfo &info, uint16 &gangsToLoad, uint16 &gangCarsToLoad)
{
	gangsToLoad = 0;
	gangCarsToLoad = 0;
	AddGangIf(info.gangDensity[0] != 0, 0, gangsToLoad);
	AddGangIf(info.gangDensity[1] != 0, 1, gangsToLoad);
	AddGangIf(info.gangDensity[2] != 0, 2, gangsToLoad);
	AddGangIf(info.gangDensity[3] != 0, 3, gangsToLoad);
	AddGangIf(info.gangDensity[4] != 0, 4, gangsToLoad);
	AddGangIf(info.gangDensity[5] != 0, 5, gangsToLoad);
	AddGangIf(info.gangDensity[6] != 0, 6, gangsToLoad);
	AddGangIf(info.gangDensity[7] != 0, 7, gangsToLoad);
	AddGangIf(info.gangDensity[8] != 0, 8, gangsToLoad);
	AddGangIf(info.gangThreshold[0] != info.copDensity, 0, gangCarsToLoad);
	AddGangIf(info.gangThreshold[1] != info.gangThreshold[0], 1, gangCarsToLoad);
	AddGangIf(info.gangThreshold[2] != info.gangThreshold[1], 2, gangCarsToLoad);
	AddGangIf(info.gangThreshold[3] != info.gangThreshold[2], 3, gangCarsToLoad);
	AddGangIf(info.gangThreshold[4] != info.gangThreshold[3], 4, gangCarsToLoad);
	AddGangIf(info.gangThreshold[5] != info.gangThreshold[4], 5, gangCarsToLoad);
	AddGangIf(info.gangThreshold[6] != info.gangThreshold[5], 6, gangCarsToLoad);
	AddGangIf(info.gangThreshold[7] != info.gangThreshold[6], 7, gangCarsToLoad);
	AddGangIf(info.gangThreshold[8] != info.gangThreshold[7], 8, gangCarsToLoad);
}

void
CStreaming::StreamZoneModels(const CVector &pos)
{
	int i;
	uint16 gangsToLoad, gangCarsToLoad, bit;
	CZoneInfo info;

	CTheZones::GetZoneInfoForTimeOfDay(&pos, &info);

	if(info.pedGroup != ms_currentPedGrp){

		// unload pevious group
		if(ms_currentPedGrp != -1)
			for(i = 0; i < NUMMODELSPERPEDGROUP; i++){
				ReleasePedOfGroup(i);
			}

		ms_currentPedGrp = info.pedGroup;

		for(i = 0; i < NUMMODELSPERPEDGROUP; i++){
			RequestPedOfGroup(i);
		}
	}
	RequestModel(MI_MALE01, STREAMFLAGS_DONT_REMOVE);

	ChooseGangsOfZone(info, gangsToLoad, gangCarsToLoad);

	if(AreGangsLoaded(gangCarsToLoad, gangsToLoad))
		return;

	// This makes things simpler than the game does it
	gangsToLoad |= gangCarsToLoad;

	for(i = 0; i < NUM_GANGS; i++){
		bit = 1<<i;

		StreamGangPeds(i, gangsToLoad, bit);

		StreamGangCar(i, gangCarsToLoad, bit);
	}
	ms_loadedGangCars = gangCarsToLoad;
}

static void
ReleaseGang(int i)
{
	CStreaming::SetModelIsDeletable(MI_GANG01 + i*2);
	CStreaming::SetModelIsDeletable(MI_GANG01 + i*2 + 1);
	if(CGangs::GetGangInfo(i)->m_nVehicleMI != -1)
		CStreaming::SetModelIsDeletable(CGangs::GetGangInfo(i)->m_nVehicleMI);
}

void
CStreaming::RemoveCurrentZonesModels(void)
{
	int i;

	if(ms_currentPedGrp != -1)
		for(i = 0; i < 8; i++){
			if(CPopulation::ms_pPedGroups[ms_currentPedGrp].models[i] == -1)
				break;
			if(CPopulation::ms_pPedGroups[ms_currentPedGrp].models[i] != MI_MALE01)
				SetModelIsDeletable(CPopulation::ms_pPedGroups[ms_currentPedGrp].models[i]);
		}

	for(i = 0; i < NUM_GANGS; i++){
		ReleaseGang(i);
	}

	ms_currentPedGrp = -1;
	ms_loadedGangs = 0;
	ms_loadedGangCars = 0;
}
