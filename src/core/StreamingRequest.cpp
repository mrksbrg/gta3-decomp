#include "common.h"
#include "CutsceneMgr.h"
#include "CdStream.h"
#include "Streaming.h"
#include "StreamingRequestShared.h"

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
