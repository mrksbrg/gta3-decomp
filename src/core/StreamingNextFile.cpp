#include "common.h"
#include "CutsceneMgr.h"
#include "CdStream.h"
#include "Streaming.h"
#include "StreamingRequestShared.h"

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

// The first requested file on the disc, and the first one behind the last read position
struct FilesToRead
{
	int streamIdFirst;
	int streamIdNext;
	uint32 posnFirst;
	uint32 posnNext;
};

static void
NoteFile(int streamId, uint32 posn, int32 lastPosn, FilesToRead &files)
{
	NoteFirstFile(streamId, posn, files.streamIdFirst, files.posnFirst);
	if(IsNextOnDisc(lastPosn, posn, files.posnNext)){
		// find first requested file after last read position
		files.streamIdNext = streamId;
		files.posnNext = posn;
	}
}

int32
CStreaming::GetNextFileOnCd(int32 lastPosn, bool priority)
{
	CStreamingInfo *si, *next;
	int streamId;
	uint32 posn, size;
	FilesToRead files = { -1, -1, UINT32_MAX, UINT32_MAX };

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
			NoteFile(streamId, posn, lastPosn, files);
		}else{
			// empty file
			DecrementRef(streamId);
			si->RemoveFromList();
			si->m_loadState = STREAMSTATE_LOADED;
		}
	}

	WrapAround(files.streamIdNext, files.streamIdFirst, lastPosn);

	return files.streamIdNext;
}
