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

#ifndef MASTER
extern uint64 timeProcessingTXD;
extern uint64 timeProcessingDFF;
#endif

#ifdef USE_CUSTOM_ALLOCATOR
RpAtomic*
RegisterAtomicMemPtrsCB(RpAtomic *atomic, void *data)
{
#if THIS_IS_COMPATIBLE_WITH_GTA3_RW31
	// not quite sure what's going on here:
	// gta3's RW 3.1 allocates separate memory for geometry data of RpGeometry.
	// Is that a R* change? rpDefaultGeometryInstance also depends on it
	RpGeometry *geo = RpAtomicGetGeometry(atomic);
	if(geo->triangles)
		REGISTER_MEMPTR(&geo->triangles);
	if(geo->matList.materials)
		REGISTER_MEMPTR(&geo->matList.materials);
	if(geo->preLitLum)
		REGISTER_MEMPTR(&geo->preLitLum);
	if(geo->texCoords[0])
		REGISTER_MEMPTR(&geo->texCoords[0]);
	if(geo->texCoords[1])
		REGISTER_MEMPTR(&geo->texCoords[1]);
#else
	// normally RpGeometry is allocated in one block (excluding morph targets)
	// so we don't really have allocated pointers in the struct.
	// NB: in librw we actually do it in two allocations (geometry itself and data)
	// so we could conceivably come up with something here
#endif
	return atomic;
}

#endif
static void
FinishModel(CBaseModelInfo *mi, int32 streamId)
{
	POP_MEMID();
	CStreaming::UpdateMemoryUsed();

	// Txd no longer needed unless we only read part of the file
	if(CStreaming::ms_aInfoForModel[streamId].m_loadState != STREAMSTATE_STARTED)
		CTxdStore::RemoveRefWithoutDelete(mi->GetTxdSlot());
}

static bool
StartLoadOfVehicle(RwStream *stream, int32 streamId)
{
	bool success;
	CModelInfo::GetModelInfo(streamId)->AddRef();
	success = CFileLoader::StartLoadClumpFile(stream, streamId);
	if(success)
		CStreaming::ms_aInfoForModel[streamId].m_loadState = STREAMSTATE_STARTED;
	return success;
}

static bool
IsSmallSimpleModel(CBaseModelInfo *mi, CSimpleModelInfo *smi)
{
	return mi->IsSimple() && !smi->m_isBigBuilding;
}

static void
AddModelToLoadedList(CBaseModelInfo *mi, int32 streamId)
{
	// Vehicles and Peds not in loaded list
	if (mi->GetModelType() != MITYPE_VEHICLE && mi->GetModelType() != MITYPE_PED) {
		CSimpleModelInfo *smi = (CSimpleModelInfo*)mi;

		// Set fading for some objects
		if(IsSmallSimpleModel(mi, smi)){
			if(CStreaming::ms_aInfoForModel[streamId].m_flags & STREAMFLAGS_NOFADE)
				smi->m_alpha = 255;
			else
				smi->m_alpha = 0;
		}

		if((CStreaming::ms_aInfoForModel[streamId].m_flags & STREAMFLAGS_CANT_REMOVE) == 0)
			CStreaming::ms_aInfoForModel[streamId].AddToList(&CStreaming::ms_startLoadedList);
	}
}

static void
ReportSlowLoad(int32 streamId, uint32 timeDiff)
{
	if(streamId < STREAM_OFFSET_TXD)
		debug("model %s took %d ms\n", CModelInfo::GetModelInfo(streamId)->GetModelName(), timeDiff);
	else
		debug("txd %s took %d ms\n", CTxdStore::GetTxdName(streamId - STREAM_OFFSET_TXD), timeDiff);
}

static bool
LoadTxd(RwStream *stream, int32 streamId, int cdsize)
{
	bool success;
	if(CStreaming::ms_bLoadingBigModel || cdsize > 200){
		success = CTxdStore::StartLoadTxd(streamId - STREAM_OFFSET_TXD, stream);
		if(success)
			CStreaming::ms_aInfoForModel[streamId].m_loadState = STREAMSTATE_STARTED;
	}else
		success = CTxdStore::LoadTxd(streamId - STREAM_OFFSET_TXD, stream);
	return success;
}

static bool
RequestAgain(int32 streamId, RwStream *stream, RwMemory &mem)
{
	CStreaming::RemoveModel(streamId);
	CStreaming::ReRequestModel(streamId);
	RwStreamClose(stream, &mem);
	return false;
}

static void
AddToLoadedList(int32 streamId)
{
	if(streamId < STREAM_OFFSET_TXD){
		// Model
		AddModelToLoadedList(CModelInfo::GetModelInfo(streamId), streamId);
	}else{
		// Txd
		if((CStreaming::ms_aInfoForModel[streamId].m_flags & STREAMFLAGS_CANT_REMOVE) == 0)
			CStreaming::ms_aInfoForModel[streamId].AddToList(&CStreaming::ms_startLoadedList);
	}
}

static void
MarkAsLoaded(int32 streamId)
{
	if(CStreaming::ms_aInfoForModel[streamId].m_loadState != STREAMSTATE_STARTED){
		CStreaming::ms_aInfoForModel[streamId].m_loadState = STREAMSTATE_LOADED;
#ifndef USE_CUSTOM_ALLOCATOR
		CStreaming::ms_memoryUsed += CStreaming::ms_aInfoForModel[streamId].GetCdSize() * CDSTREAM_SECTOR_SIZE;
#endif
	}
}

bool
CStreaming::ConvertBufferToObject(int8 *buf, int32 streamId)
{
	RwMemory mem;
	RwStream *stream;
	int cdsize;
	uint32 startTime, endTime, timeDiff;
	CBaseModelInfo *mi;
	bool success;

	startTime = CTimer::GetCurrentTimeInCycles() / CTimer::GetCyclesPerMillisecond();

	cdsize = ms_aInfoForModel[streamId].GetCdSize();
	mem.start = (uint8*)buf;
	mem.length = cdsize * CDSTREAM_SECTOR_SIZE;
	stream = RwStreamOpen(rwSTREAMMEMORY, rwSTREAMREAD, &mem);

	if(streamId < STREAM_OFFSET_TXD){
		// Model
		mi = CModelInfo::GetModelInfo(streamId);

		// Txd has to be loaded
#ifdef FIX_BUGS
		if(!HasTxdLoaded(mi->GetTxdSlot())){
#else
		// texDict will exist even if only first part has loaded
		if(CTxdStore::GetSlot(mi->GetTxdSlot())->texDict == nil){
#endif
			debug("failed to load %s because TXD %s is not in memory\n", mi->GetModelName(), CTxdStore::GetTxdName(mi->GetTxdSlot()));
			RemoveModel(streamId);
#ifndef FIX_BUGS
			// if we're just waiting for it to load, don't remove this
			RemoveTxd(mi->GetTxdSlot());
#endif
			ReRequestModel(streamId);
			RwStreamClose(stream, &mem);
			return false;
		}

		// Set Txd to use
		CTxdStore::AddRef(mi->GetTxdSlot());

		PUSH_MEMID(MEMID_STREAM_MODELS);
		CTxdStore::SetCurrentTxd(mi->GetTxdSlot());
		if(mi->IsSimple()){
			success = CFileLoader::LoadAtomicFile(stream, streamId);
#ifdef USE_CUSTOM_ALLOCATOR
			RegisterAtomicMemPtrsCB(((CSimpleModelInfo*)mi)->m_atomics[0], nil);
#endif
		} else if (mi->GetModelType() == MITYPE_VEHICLE) {
			// load vehicles in two parts
			success = StartLoadOfVehicle(stream, streamId);
		}else{
			success = CFileLoader::LoadClumpFile(stream, streamId);
#ifdef USE_CUSTOM_ALLOCATOR
			if(success)
				RpClumpForAllAtomics((RpClump*)mi->GetRwObject(), RegisterAtomicMemPtrsCB, nil);
#endif
		}
		FinishModel(mi, streamId);

		if(!success){
			debug("Failed to load %s\n", CModelInfo::GetModelInfo(streamId)->GetModelName());
			return RequestAgain(streamId, stream, mem);
		}
	}else{
		// Txd
		assert(streamId < NUMSTREAMINFO);
		if((ms_aInfoForModel[streamId].m_flags & STREAMFLAGS_KEEP_IN_MEMORY) == 0 &&
		   !IsTxdUsedByRequestedModels(streamId - STREAM_OFFSET_TXD)){
			RemoveModel(streamId);
			RwStreamClose(stream, &mem);
			return false;
		}

		PUSH_MEMID(MEMID_STREAM_TEXUTRES);
		success = LoadTxd(stream, streamId, cdsize);
		POP_MEMID();
		UpdateMemoryUsed();

		if(!success){
			debug("Failed to load %s.txd\n", CTxdStore::GetTxdName(streamId - STREAM_OFFSET_TXD));
			return RequestAgain(streamId, stream, mem);
		}
	}

	RwStreamClose(stream, &mem);

	// We shouldn't even end up here unless load was successful
	if(!success){
		ReRequestModel(streamId);
		if(streamId < STREAM_OFFSET_TXD)
			debug("Failed to load %s.dff\n", mi->GetModelName());
		else
			debug("Failed to load %s.txd\n", CTxdStore::GetTxdName(streamId - STREAM_OFFSET_TXD));
		return false;
	}

	AddToLoadedList(streamId);

	// Mark objects as loaded
	MarkAsLoaded(streamId);

	endTime = CTimer::GetCurrentTimeInCycles() / CTimer::GetCyclesPerMillisecond();
	timeDiff = endTime - startTime;
	if(timeDiff > 5){
		ReportSlowLoad(streamId, timeDiff);
	}

	return true;
}

static bool
FinishLoadOfTxd(RwStream *stream, int32 streamId)
{
	bool success;

	CTxdStore::AddRef(streamId - STREAM_OFFSET_TXD);
	PUSH_MEMID(MEMID_STREAM_TEXUTRES);
	success = CTxdStore::FinishLoadTxd(streamId - STREAM_OFFSET_TXD, stream);
	POP_MEMID();
	CTxdStore::RemoveRefWithoutDelete(streamId - STREAM_OFFSET_TXD);
	return success;
}

static void
ReportSlowFinish(int32 streamId, uint32 timeDiff)
{
	if(streamId < STREAM_OFFSET_TXD)
		debug("finish model %s took %d ms\n", CModelInfo::GetModelInfo(streamId)->GetModelName(), timeDiff);
	else
		debug("finish txd %s took %d ms\n", CTxdStore::GetTxdName(streamId - STREAM_OFFSET_TXD), timeDiff);
}

bool
CStreaming::FinishLoadingLargeFile(int8 *buf, int32 streamId)
{
	RwMemory mem;
	RwStream *stream;
	uint32 startTime, endTime, timeDiff;
	CBaseModelInfo *mi;
	bool success;

	startTime = CTimer::GetCurrentTimeInCycles() / CTimer::GetCyclesPerMillisecond();

	if(ms_aInfoForModel[streamId].m_loadState != STREAMSTATE_STARTED){
		if(streamId < STREAM_OFFSET_TXD)
			CModelInfo::GetModelInfo(streamId)->RemoveRef();
		return false;
	}

	mem.start = (uint8*)buf;
	mem.length = ms_aInfoForModel[streamId].GetCdSize() * CDSTREAM_SECTOR_SIZE;
	stream = RwStreamOpen(rwSTREAMMEMORY, rwSTREAMREAD, &mem);

	if(streamId < STREAM_OFFSET_TXD){
		// Model
		mi = CModelInfo::GetModelInfo(streamId);
		PUSH_MEMID(MEMID_STREAM_MODELS);
		CTxdStore::SetCurrentTxd(mi->GetTxdSlot());
		success = CFileLoader::FinishLoadClumpFile(stream, streamId);
		if(success){
#ifdef USE_CUSTOM_ALLOCATOR
			RpClumpForAllAtomics((RpClump*)mi->GetRwObject(), RegisterAtomicMemPtrsCB, nil);
#endif
			success = AddToLoadedVehiclesList(streamId);
		}
		POP_MEMID();
		mi->RemoveRef();
		CTxdStore::RemoveRefWithoutDelete(mi->GetTxdSlot());
	}else{
		// Txd
		success = FinishLoadOfTxd(stream, streamId);
	}

	RwStreamClose(stream, &mem);

	ms_aInfoForModel[streamId].m_loadState = STREAMSTATE_LOADED;	// only done if success on PS2
#ifndef USE_CUSTOM_ALLOCATOR
	ms_memoryUsed += ms_aInfoForModel[streamId].GetCdSize() * CDSTREAM_SECTOR_SIZE;
#endif

	if(!success){
		RemoveModel(streamId);
		ReRequestModel(streamId);
		UpdateMemoryUsed();	// directly after pop on PS2
		return false;
	}

	UpdateMemoryUsed();	// directly after pop on PS2

	endTime = CTimer::GetCurrentTimeInCycles() / CTimer::GetCyclesPerMillisecond();
	timeDiff = endTime - startTime;
	if(timeDiff > 5){
		ReportSlowFinish(streamId, timeDiff);
	}

	return true;
}
