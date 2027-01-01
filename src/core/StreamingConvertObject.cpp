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
RpAtomic *RegisterAtomicMemPtrsCB(RpAtomic *atomic, void *data);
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

static bool
LoadModelFile(RwStream *stream, int32 streamId, CBaseModelInfo *&mi)
{
	bool success;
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
	return success;
}

static bool
LacksTxd(CBaseModelInfo *mi)
{
#ifdef FIX_BUGS
	return !CStreaming::HasTxdLoaded(mi->GetTxdSlot());
#else
	// texDict will exist even if only first part has loaded
	return CTxdStore::GetSlot(mi->GetTxdSlot())->texDict == nil;
#endif
}

static void
TryAgainWithTxd(CBaseModelInfo *mi, int32 streamId)
{
	debug("failed to load %s because TXD %s is not in memory\n", mi->GetModelName(), CTxdStore::GetTxdName(mi->GetTxdSlot()));
	CStreaming::RemoveModel(streamId);
#ifndef FIX_BUGS
	// if we're just waiting for it to load, don't remove this
	CStreaming::RemoveTxd(mi->GetTxdSlot());
#endif
	CStreaming::ReRequestModel(streamId);
}

static bool
IsTxdUnneeded(int32 streamId, RwStream *stream, RwMemory &mem)
{
	if((CStreaming::ms_aInfoForModel[streamId].m_flags & STREAMFLAGS_KEEP_IN_MEMORY) == 0 &&
	   !CStreaming::IsTxdUsedByRequestedModels(streamId - STREAM_OFFSET_TXD)){
		CStreaming::RemoveModel(streamId);
		RwStreamClose(stream, &mem);
		return true;
	}
	return false;
}

static void
ReportIfSlow(int32 streamId, uint32 startTime)
{
	uint32 endTime, timeDiff;

	endTime = CTimer::GetCurrentTimeInCycles() / CTimer::GetCyclesPerMillisecond();
	timeDiff = endTime - startTime;
	if(timeDiff > 5){
		ReportSlowLoad(streamId, timeDiff);
	}
}

bool
CStreaming::ConvertBufferToObject(int8 *buf, int32 streamId)
{
	RwMemory mem;
	RwStream *stream;
	int cdsize;
	uint32 startTime;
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
		if(LacksTxd(mi)){
			TryAgainWithTxd(mi, streamId);
			RwStreamClose(stream, &mem);
			return false;
		}

		// Set Txd to use
		CTxdStore::AddRef(mi->GetTxdSlot());

		PUSH_MEMID(MEMID_STREAM_MODELS);
		CTxdStore::SetCurrentTxd(mi->GetTxdSlot());
		success = LoadModelFile(stream, streamId, mi);
		FinishModel(mi, streamId);

		if(!success){
			debug("Failed to load %s\n", CModelInfo::GetModelInfo(streamId)->GetModelName());
			return RequestAgain(streamId, stream, mem);
		}
	}else{
		// Txd
		assert(streamId < NUMSTREAMINFO);
		if(IsTxdUnneeded(streamId, stream, mem))
			return false;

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

	ReportIfSlow(streamId, startTime);

	return true;
}
