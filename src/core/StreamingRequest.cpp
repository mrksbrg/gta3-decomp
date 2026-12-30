#include "common.h"
#include "CutsceneMgr.h"
#include "CdStream.h"
#include "Streaming.h"

inline bool
ModelNotLoaded(int32 modelId)
{
	CStreamingInfo *si = &CStreaming::ms_aInfoForModel[modelId];
	return si->m_loadState != STREAMSTATE_LOADED && si->m_loadState != STREAMSTATE_READING;
}

inline bool TxdNotLoaded(int32 txdId) { return ModelNotLoaded(txdId + STREAM_OFFSET_TXD); }

// Find stream id of next requested file in cdimage
static bool
ShouldSkipModel(bool priority, CStreamingInfo *si)
{
	return priority && CStreaming::ms_numPriorityRequests != 0 && !si->IsPriority();
}

static bool
IsNextOnDisc(int32 lastPosn, uint32 posn, uint32 posnNext)
{
	return posn < posnNext && posn >= (uint32)lastPosn;
}

static void
WrapAround(int &streamIdNext, int streamIdFirst, int32 lastPosn)
{
	if(streamIdNext == -1)
		streamIdNext = streamIdFirst;

	if(streamIdNext == -1 && CStreaming::ms_numPriorityRequests != 0){
		// try non-priority files
		CStreaming::ms_numPriorityRequests = 0;
		streamIdNext = CStreaming::GetNextFileOnCd(lastPosn, false);
	}
}

static bool
RequestMissingTxd(int streamId)
{
	if(streamId < STREAM_OFFSET_TXD){
		int txdId = CModelInfo::GetModelInfo(streamId)->GetTxdSlot();
		if(TxdNotLoaded(txdId)){
			CStreaming::ReRequestTxd(txdId);
			return true;
		}
	}
	return false;
}

static void
NoteFirstFile(int streamId, uint32 posn, int &streamIdFirst, uint32 &posnFirst)
{
	if(posn < posnFirst){
		// find first requested file in image
		streamIdFirst = streamId;
		posnFirst = posn;
	}
}

int32
CStreaming::GetNextFileOnCd(int32 lastPosn, bool priority)
{
	CStreamingInfo *si, *next;
	int streamId;
	uint32 posn, size;
	int streamIdFirst, streamIdNext;
	uint32 posnFirst, posnNext;

	streamIdFirst = -1;
	streamIdNext = -1;
	posnFirst = UINT32_MAX;
	posnNext = UINT32_MAX;

	for(si = ms_startRequestedList.m_next; si != &ms_endRequestedList; si = next){
		next = si->m_next;
		streamId = si - ms_aInfoForModel;

		// only priority requests if there are any
		if(ShouldSkipModel(priority, si))
			continue;

		// request Txd if necessary
		if(RequestMissingTxd(streamId))
			continue;

		if(ms_aInfoForModel[streamId].GetCdPosnAndSize(posn, size)){
			NoteFirstFile(streamId, posn, streamIdFirst, posnFirst);
			if(IsNextOnDisc(lastPosn, posn, posnNext)){
				// find first requested file after last read position
				streamIdNext = streamId;
				posnNext = posn;
			}
		}else{
			// empty file
			DecrementRef(streamId);
			si->RemoveFromList();
			si->m_loadState = STREAMSTATE_LOADED;
		}
	}

	WrapAround(streamIdNext, streamIdFirst, lastPosn);

	return streamIdNext;
}

// Make channel read from disc
static bool
MustModelWait(int haveBigFile, int havePed, int streamId)
{
	return havePed && CModelInfo::GetModelInfo(streamId)->GetModelType() == MITYPE_PED ||
		haveBigFile && CModelInfo::GetModelInfo(streamId)->GetModelType() == MITYPE_VEHICLE ||
		TxdNotLoaded(CModelInfo::GetModelInfo(streamId)->GetTxdSlot());
}

static void
NoteKindOfModel(int streamId, int &haveBigFile, int &havePed)
{
	if (CModelInfo::GetModelInfo(streamId)->GetModelType() == MITYPE_PED)
		havePed = 1;
	if (CModelInfo::GetModelInfo(streamId)->GetModelType() == MITYPE_VEHICLE)
		haveBigFile = 1;
}

static void
ClearSlotsFrom(int32 ch, int i)
{
	for(; i < 4; i++)
		CStreaming::ms_channel[ch].streamIds[i] = -1;
}

static bool
IsSecondBigFile(int haveBigFile, uint32 size)
{
	return haveBigFile && size > 200;
}

static bool
MustBigModelWait(int32 ch, uint32 size)
{
	if(size > (uint32)CStreaming::ms_streamingBufferSize){
		// Can only load big models on channel 0, and 1 has to be idle
		if(ch == 1 || CStreaming::ms_channel[1].state != CHANNELSTATE_IDLE)
			return true;
		CStreaming::ms_bLoadingBigModel = true;
	}
	return false;
}

static bool
MustFileWait(int haveBigFile, int havePed, int streamId, uint32 size)
{
	if(streamId < STREAM_OFFSET_TXD)
		return MustModelWait(haveBigFile, havePed, streamId);
	return IsSecondBigFile(haveBigFile, size);
}

static void
NoteKindOfFile(int streamId, uint32 size, int &haveBigFile, int &havePed)
{
	if(streamId < STREAM_OFFSET_TXD){
		NoteKindOfModel(streamId, haveBigFile, havePed);
	}else{
		if(size > 200)
			haveBigFile = 1;
	}
}

static bool
IsNothingToRead(int streamId)
{
	return streamId == -1 || CStreaming::ms_aInfoForModel[streamId].m_loadState != STREAMSTATE_INQUEUE;
}

static bool
IsTxdStillWanted(int streamId)
{
	return CStreaming::ms_aInfoForModel[streamId].m_flags & STREAMFLAGS_KEEP_IN_MEMORY ||
		CStreaming::IsTxdUsedByRequestedModels(streamId - STREAM_OFFSET_TXD);
}

static bool
MustUrgentFilesGoFirst(int streamId)
{
	return CStreaming::ms_numPriorityRequests != 0 && !CStreaming::ms_aInfoForModel[streamId].IsPriority();
}

static void
ReadChannel(int32 ch, int imgOffset, uint32 posn, int totalSize)
{
	// Now read the data
	assert(!(CStreaming::ms_bLoadingBigModel && ch == 1));	// this would clobber the buffer
	if(CdStreamRead(ch, CStreaming::ms_pStreamingBuffer[ch], imgOffset+posn, totalSize) == STREAM_NONE)
		debug("FUCKFUCKFUCK\n");
	CStreaming::ms_channel[ch].state = CHANNELSTATE_READING;
	CStreaming::ms_channel[ch].field24 = 0;
	CStreaming::ms_channel[ch].size = totalSize;
	CStreaming::ms_channel[ch].position = imgOffset+posn;
	CStreaming::ms_channel[ch].numTries = 0;
}

static void
GatherAdjacentFiles(int32 ch, int streamId, int &totalSize, int &i)
{
	uint32 unused, size;
	int haveBigFile, havePed;

	haveBigFile = 0;
	havePed = 0;
	totalSize = 0;
	for(i = 0; i < 4; i++){
		// no more files we can read
		if(IsNothingToRead(streamId))
			break;

		// also stop at non-priority files
		CStreaming::ms_aInfoForModel[streamId].GetCdPosnAndSize(unused, size);
		if(MustUrgentFilesGoFirst(streamId))
			break;

		// Can't load certain combinations of files together
		if(MustFileWait(haveBigFile, havePed, streamId, size))
			break;

		// Now add the file
		CStreaming::ms_channel[ch].streamIds[i] = streamId;
		CStreaming::ms_channel[ch].offsets[i] = totalSize;
		totalSize += size;

		// To big for buffer, remove again
		if(totalSize > CStreaming::ms_streamingBufferSize && i > 0){
			totalSize -= size;
			break;
		}
		NoteKindOfFile(streamId, size, haveBigFile, havePed);
		CStreaming::ms_aInfoForModel[streamId].m_loadState = STREAMSTATE_READING;
		CStreaming::ms_aInfoForModel[streamId].RemoveFromList();
		CStreaming::DecrementRef(streamId);

		streamId = CStreaming::ms_aInfoForModel[streamId].m_nextID;
	}
}

void
CStreaming::RequestModelStream(int32 ch)
{
	int lastPosn, imgOffset, streamId;
	int totalSize;
	uint32 posn, size;
	int i;

	lastPosn = CdStreamGetLastPosn();
	imgOffset = GetCdImageOffset(lastPosn);
	streamId = GetNextFileOnCd(lastPosn - imgOffset, true);

	if(streamId == -1)
		return;

	// remove Txds that aren't requested anymore
	while(streamId >= STREAM_OFFSET_TXD){
		if(IsTxdStillWanted(streamId))
			break;
		RemoveModel(streamId);
		// so try next file
		ms_aInfoForModel[streamId].GetCdPosnAndSize(posn, size);
		streamId = GetNextFileOnCd(posn + size, true);
	}

	if(streamId == -1)
		return;

	ms_aInfoForModel[streamId].GetCdPosnAndSize(posn, size);
	if(MustBigModelWait(ch, size))
		return;

	// Load up to 4 adjacent files
	GatherAdjacentFiles(ch, streamId, totalSize, i);

	// clear remaining slots
	ClearSlotsFrom(ch, i);
	ReadChannel(ch, imgOffset, posn, totalSize);
}
