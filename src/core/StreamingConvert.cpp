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

static void
RemoveRefOfModel(int32 streamId)
{
	if(streamId < STREAM_OFFSET_TXD)
		CModelInfo::GetModelInfo(streamId)->RemoveRef();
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
		RemoveRefOfModel(streamId);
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
